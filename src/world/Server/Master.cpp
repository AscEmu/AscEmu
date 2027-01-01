/*
 * AscEmu Framework based on ArcEmu MMORPG Server
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (C) 2008-2012 ArcEmu Team <http://www.ArcEmu.org/>
 * Copyright (C) 2005-2007 Ascent Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Server/Master.h"
#include "Server/PacketBroadcast.hpp"

#include "BuildInfo.hpp"
#include "ClientDataVersion.hpp"
#include "ConfigMgr.hpp"
#include "DatabaseDefinition.hpp"
#include "Version/LayoutLimits.hpp"
#include "Version/VersionRegistry.hpp"
#include "World.h"
#include "WorldConf.h"
#include "WorldRunnable.h"
#include "WorldSession.h"
#include "Chat/Channel.hpp"
#include "Chat/ChannelMgr.hpp"
#include "Chat/ChatCommandHandler.hpp"
#include "Database/Database.hpp"
#include "Database/DatabaseUpdater.hpp"
#include "Database/Field.hpp"
#include "Logging/Log.hpp"
#include "Logging/Logger.hpp"
#include "Logging/MessageType.hpp"
#include "Logging/Severity.hpp"
#include "MapDefines.h"
#include "MMapManager.h"
#include "Management/AddonMgr.h"
#include "Management/AuctionMgr.hpp"
#include "Management/GameEventMgr.hpp"
#include "Management/MailMgr.h"
#include "Management/Loot/LootMgr.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Network/Network.hpp"
#include "Packets/SmsgServerMessage.h"
#include "Script/ScriptMgr.hpp"
#include "Server/BroadcastMgr.h"
#include "Server/EventMgr.h"
#include "Server/WorldSocket.hpp"
#include "Server/Console/ConsoleAuthMgr.h"
#include "Server/Console/ConsoleListener.h"
#include "Server/Console/ConsoleThread.h"
#include "Server/LogonCommClient/LogonCommHandler.h"
#include "Spell/SpellMgr.hpp"
#include "Storage/DayWatcherThread.h"
#include "Storage/MySQLDataStore.hpp"
#include "Utilities/Benchmark.hpp"
#include "Utilities/Util.hpp"
#include "Threading/ThreadPool.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <cstdarg>
#include <ctime>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <Windows.h>
#include <WinSock2.h>
#endif

#ifdef ASCEMU_USE_AE_DATABASE
    #include "Database/AE/DatabaseSelfTest.hpp"
#endif

using namespace WoW;
using namespace AscEmu::Packets;

namespace fs = std::filesystem;

namespace
{
    // DB version
    constexpr std::string_view REQUIRED_CHAR_DB_VERSION = "20261220-01_character_declined_surnames";
    constexpr std::string_view REQUIRED_WORLD_DB_VERSION = "20261212-00_skyborne_playercreateinfo";

    void printBanner()
    {
        sLogger.info("<< AscEmu {}/{}-{} {} :: World Server >>",
                     BuildInfo::hash, BuildInfo::config, BuildInfo::platform, BuildInfo::architecture);
        sLogger.info("========================================================");

        sLogger.info("The key combination <Ctrl-C> will safely shut down the server.");
    }

    void printDiagnostics()
    {
        const Expansion serverExpansion = g_serverExpansion;

        sLogger.info("Server Expansion: ID {} ({})", static_cast<uint32_t>(serverExpansion), getExpansionName(serverExpansion));

        const Version::ExpansionLayouts& layouts = Version::layouts();
        sLogger.info("Object values: object {}, unit {}, player {}, item {}, container {}, gameobject {}, dynamicobject {}, corpse {}",
                     layouts.object.valueCount(), layouts.unit.valueCount(), layouts.player.valueCount(), layouts.item.valueCount(),
                     layouts.container.valueCount(), layouts.gameObject.valueCount(), layouts.dynamicObject.valueCount(), layouts.corpse.valueCount());

        // the embedded value storage must hold the layout, a larger layout would write past it
        if (layouts.player.valueCount() > Version::kMaxPlayerValues || layouts.unit.valueCount() > Version::kMaxUnitValues)
        {
            sLogger.fatal("Object values: the layout exceeds the value storage (player {} of {}, unit {} of {})",
                          layouts.player.valueCount(), Version::kMaxPlayerValues, layouts.unit.valueCount(), Version::kMaxUnitValues);
            std::exit(1);
        }
    }

    void startRemoteConsole(AscEmu::Threading::AEThreadPool& threadPool)
    {
        sLogger.info("RemoteConsole : Starting...");
        if (StartConsoleListener())
        {
#ifdef _WIN32
            threadPool.addDedicatedThread(
                "RemoteConsoleListener",
                [listener = GetConsoleListener()](AscEmu::Threading::AEThread&)
                {
                    static_cast<void>(listener->runThread());
                }
            );
#endif
            sLogger.info("RemoteConsole : Now open.");
        }
        else
        {
            sLogger.warning("RemoteConsole : Not enabled or failed listen.");
        }
    }

    bool loadWorldConfiguration(const std::string& config_file)
    {
        sLogger.info("Config : Loading Config Files...");
        if (Config.MainConfig.openAndLoadConfigFile(config_file))
        {
            sLogger.info("Config : " CONFDIR "/world.conf loaded");
        }
        else
        {
            sLogger.failure("Config : error occurred loading " CONFDIR "/world.conf");
            sLogger.finalize();
            return false;
        }

        return true;
    }

    void startNetworkSubsystem()
    {
        sLogger.info("Network : Starting subsystem...");
        sSocketMgr.initialize();
    }

    void writePidFile()
    {
        if (std::ofstream pidFile{"worldserver.pid"})
        {
            uint32_t processId;

#ifdef _WIN32
            processId = GetCurrentProcessId();
#else
            processId = getpid();
#endif

            pidFile << processId;
        } // File is automatically closed when pidFile goes out of scope
    }

    void shutdownLootSystem()
    {
        sLogger.info("Shutdown : Initiated at {}", Util::GetDateTimeStringFromTimeStamp(static_cast<uint32_t>(UNIXTIME)));

        if (sLootMgr.isLoading())
        {
            sLogger.info("Shutdown : Waiting for loot to finish loading...");
            while (sLootMgr.isLoading())
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    /////////////////////////////////////////////////////////////////////////////
    // Testscript fo experimental filesystem

    void createExtendedLogDir()
    {
        Util::BenchmarkTime benchmark;

        if (std::string logDir = worldConfig.logger.extendedLogsDir; !logDir.empty())
            fs::create_directories(logDir);
    }

    void checkMapFileVersion(const fs::path& directory, const std::string& extension, const ClientData::FileStart& expectedStart)
    {
        const ClientData::MapCount maps = ClientData::countMaps(directory, extension, expectedStart);
        if (maps.outdated == 0)
            return;

        sLogger.failure("{} of {} maps in {} are not of version {} and are not used. Create this folder again with the tools of this version.",
            maps.outdated, maps.total, directory.generic_string(), CLIENT_DATA_VERSION);

        // Give user a chance to read the error message
        std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    }

    void checkDataVersion(const std::string& dir, const fs::path& path)
    {
        if (dir == "maps")
        {
            checkMapFileVersion(path, ".map", ClientData::MAP_START);
        }
        else if (dir == "vmaps")
        {
            checkMapFileVersion(path, ".vmtree", ClientData::VMAP_START);
        }
        else if (dir == "mmaps")
        {
            checkMapFileVersion(path, ".mmap", ClientData::MMAP_START);
        }
        else if (dir == "dbc")
        {
            // the server still reads them, a table that does not fit is reported when it is loaded
            if (const uint32_t version = ClientData::readVersionFile(path); version != CLIENT_DATA_VERSION)
                sLogger.failure("The tables in {} are of version {}, this server expects version {}. Extract them again.", path.generic_string(), version, CLIENT_DATA_VERSION);
        }
    }

    bool checkRequiredDirs()
    {
        std::vector<std::string> requiredDirs;
        requiredDirs.reserve(3);

        requiredDirs.emplace_back(CONFDIR);
        requiredDirs.emplace_back("dbc");
        requiredDirs.emplace_back("maps");

        std::string dataDir = worldConfig.server.dataDir;
        dataDir.erase(0, 2); //remove ./ from string

        for (const auto& dir : requiredDirs)
        {
            fs::path requiredPath = fs::current_path();

            if (dataDir.empty() || dir == CONFDIR)
            {
                requiredPath /= dir;
            }
            else
            {
                requiredPath /= dataDir;
                requiredPath /= dir;
            }

            if (fs::exists(requiredPath))
            {
                sLogger.info("Required dir {} found!", requiredPath.generic_string());
                checkDataVersion(dir, requiredPath);
            }
            else
            {
                sLogger.failure("Directory {} not found. Shutting down.", requiredPath.generic_string());
                return false;
            }
        }
        return true;
    }

    void checkAdditionalDirs()
    {
        std::vector<std::string> additionalDirs;

        if (worldConfig.terrainCollision.isCollisionEnabled)
            additionalDirs.emplace_back("vmaps");

        if (worldConfig.terrainCollision.isPathfindingEnabled)
        {
            // Check that vertical maps are also enabled
            if (!worldConfig.terrainCollision.isCollisionEnabled)
            {
                sLogger.failure("Pathfinding is enabled but collision is disabled. Disabling pathfinding.");
                worldConfig.terrainCollision.isPathfindingEnabled = false;

                // Give user a chance to read the error message
                std::this_thread::sleep_for(std::chrono::milliseconds(2000));
            }
            else
            {
                additionalDirs.emplace_back("mmaps");
            }
        }

        std::string dataDir = worldConfig.server.dataDir;
        dataDir.erase(0, 2); //remove ./ from string

        for (const auto& dir : additionalDirs)
        {
            fs::path additionalPath = fs::current_path();

            if (dataDir.empty() || dir == CONFDIR)
            {
                additionalPath /= dir;
            }
            else
            {
                additionalPath /= dataDir;
                additionalPath /= dir;
            }

            if (fs::exists(additionalPath))
            {
                sLogger.info("Required dir {} found!", additionalPath.generic_string());
                checkDataVersion(dir, additionalPath);
            }
            else
            {
                if (dir == "mmaps")
                {
                    sLogger.failure("Movement maps in {} not found. Disabling pathfinding.", additionalPath.generic_string());
                    worldConfig.terrainCollision.isPathfindingEnabled = false;
                }
                else if (dir == "vmaps")
                {
                    sLogger.failure("Vertical maps in {} not found. Disabling collision.", additionalPath.generic_string());
                    worldConfig.terrainCollision.isCollisionEnabled = false;
                }
                else
                {
                    sLogger.failure("Required dir {} not found!", additionalPath.generic_string());
                }

                // Give user a chance to read the error message
                std::this_thread::sleep_for(std::chrono::milliseconds(2000));
            }
        }

        // Check again that collision is also enabled if pathfinding is enabled
        // could happen if mmaps directory was found but vmaps directory wasn't found
        if (worldConfig.terrainCollision.isPathfindingEnabled && !worldConfig.terrainCollision.isCollisionEnabled)
        {
            sLogger.failure("Movement maps were found but collision was disabled. Disabling pathfinding.");
            worldConfig.terrainCollision.isPathfindingEnabled = false;

            // Give user a chance to read the error message
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
        }
    }

    /////////////////////////////////////////////////////////////////////////////
}

void Master::onSignal(int s)
{
    switch (s)
    {
#ifndef _WIN32
        case SIGHUP:
            sWorld.loadWorldConfigValues(true);
            break;
#endif
        case SIGINT:
        case SIGTERM:
        case SIGABRT:
#ifdef _WIN32
        case SIGBREAK:
#endif
            sMaster().stopEvent.store(true);
            break;
        default:
            // Explicitly ignore any other signals
            break;
    }

    (void)std::signal(s, onSignal);
}

Master& Master::getInstance()
{
    // Guaranteed to be destroyed and instantiated on first use. Thread-safe in C++11 and later.
    static Master mInstance; // NOLINT
    return mInstance;
}

Master::~Master() = default;

struct Addr
{
    unsigned short sa_family;
    /* sa_data */
    unsigned short Port;
    unsigned long IP; // inet_addr
    unsigned long unusedA;
    unsigned long unusedB;
};

bool Master::run(int /*argc*/, char** /*argv*/)
{
    std::string configFile = CONFDIR "/world.conf";

    // Thread-safe time initialization
    const auto now = std::chrono::system_clock::now();
    UNIXTIME = std::chrono::system_clock::to_time_t(now);
#ifdef _WIN32
    (void)localtime_s(&g_localTime, &UNIXTIME);
#else
    (void)localtime_r(&UNIXTIME, &g_localTime);
#endif

    sLogger.initializeLogger("world");
    printBanner();

#ifndef _WIN32
    if (geteuid() == 0 || getegid() == 0)
        sLogger.warning("You are running AscEmu as root. This is not needed, and may be a possible security risk. It is advised to hit CTRL+C now and start as a non-privileged user.");
#endif

    if (!loadWorldConfiguration(configFile))
        return false;

    // Force early instantiation to ensure correct destruction order
    (void)EventMgr::getInstance();

    sWorld.initialize();
    sWorld.loadWorldConfigValues();

    printDiagnostics();

    sLogger.setMinimumMessageType(static_cast<AscEmu::Logging::MessageType>(worldConfig.logger.minimumMessageType));

    sLogger.setDebugFlags(AscEmu::Logging::LF_OPCODE, worldConfig.logger.enableOpcodeLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_DB_TABLES, worldConfig.logger.enableDbTablesLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_MAP, worldConfig.logger.enableMapLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_MAP_CELL, worldConfig.logger.enableMapCellLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_MOVE, worldConfig.logger.enableMoveLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_SPELL, worldConfig.logger.enableSpellLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_SPELL_EFF, worldConfig.logger.enableSpellEffectLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_AURA, worldConfig.logger.enableAuraLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_AURA_EFF, worldConfig.logger.enableAuraEffectLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_SCRIPT_MGR, worldConfig.logger.enableScriptLog);
    sLogger.setDebugFlags(AscEmu::Logging::LF_CREATURE_AI, worldConfig.logger.enableCreatureAiLog);

    createExtendedLogDir();
    if (!checkRequiredDirs())
    {
        sLogger.finalize();
        return false;
    }

    checkAdditionalDirs();
    openCheatLogFiles();

    if (!startDB())
    {
        Database::cleanupLibs();
        sLogger.finalize();
        return false;
    }

#ifdef ASCEMU_USE_AE_DATABASE
    const auto testResult = AscEmu::AE::DbSelfTest::run(WorldDatabase, "ae_db_world");
    for (const auto& line : testResult.messages)
        sLogger.info("{}", line);

    if (!testResult.success)
        sLogger.failure("AE_DB self-test failed");
#endif

    // From here on, if we return false, we MUST clean up DB and ThreadPool!
    m_threadPool = std::make_unique<AscEmu::Threading::AEThreadPool>(
        "WorldServer",
        2,
        8,
        16
    );
    auto& threadPool = *m_threadPool;
    threadPool.start();

    auto startTime = Util::TimeNow();

    const std::string charDbName = worldConfig.charDb.dbName;
    DatabaseUpdater::initBaseIfNeeded(charDbName, "character", *databaseCharacter);
    DatabaseUpdater::checkAndApplyDBUpdatesIfNeeded("character", *databaseCharacter);

    const std::string worldDbName = worldConfig.worldDb.dbName;
    DatabaseUpdater::initBaseIfNeeded(worldDbName, "world", *databaseWorld);
    DatabaseUpdater::checkAndApplyDBUpdatesIfNeeded("world", *databaseWorld);

    if (!checkDBVersion())
    {
        threadPool.shutdown();
        threadPool.join();

        stopDB();
        sLogger.finalize();
        return false;
    }

    sVersionRegistry.initialize();
    WorldSession::registerOpcodeHandler();

    if (!sWorld.setInitialWorldSettings())
    {
        sLogger.failure("SetInitialWorldSettings() failed. Something went wrong? Exiting.");
        threadPool.shutdown();
        threadPool.join();

        stopDB();
        sLogger.finalize();
        return false;
    }

    sWorld.setWorldStartTime(static_cast<uint32_t>(UNIXTIME));

    worldRunnable = std::make_unique<WorldRunnable>();
    hookSignals();

    auto console = std::make_unique<ConsoleThread>();
    threadPool.addDedicatedThread(
        "WorldConsole",
        [consoleThread = console.get()](AscEmu::Threading::AEThread& thread)
        {
            consoleThread->run(thread);
        }
    );

    startNetworkSubsystem();

    sSocketMgr.SetThreadPool(threadPool);

    sSocketMgr.SpawnWorkerThreads();
    sScriptMgr.LoadScripts();
    sMapMgr.loadContinentScripts();
    sSpellMgr.loadSpellScripts();

    // the script and spell tables are complete, the maps may use them from here on
    sMapMgr.startContinentThreads();

    if (worldConfig.startup.enableSpellIdDump)
        sScriptMgr.DumpUnimplementedSpells();

    sLogger.info("Server : Ready for connections. Startup time: {} ms", static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));

    sGameEventMgrThread.initialize();
    startRemoteConsole(threadPool);

    writePidFile();

    sChannelMgr.initialize();
    sChannelMgr.setSeperatedChannels(!worldConfig.player.isInterfactionChannelEnabled);

    uint32_t mailFlags = 0;
    if (worldConfig.mail.isCostsForGmDisabled)
        mailFlags |= MAIL_FLAG_NO_COST_FOR_GM;

    if (worldConfig.mail.isCostsForEveryoneDisabled)
        mailFlags |= MAIL_FLAG_DISABLE_POSTAGE_COSTS;

    if (worldConfig.mail.isDelayItemsDisabled)
        mailFlags |= MAIL_FLAG_DISABLE_HOUR_DELAY_FOR_ITEMS;

    if (worldConfig.mail.isMessageExpiryDisabled)
        mailFlags |= MAIL_FLAG_NO_EXPIRY;

    if (worldConfig.player.isInterfactionMailEnabled)
        mailFlags |= MAIL_FLAG_CAN_SEND_TO_OPPOSITE_FACTION;

    if (worldConfig.mail.isInterfactionMailForGmEnabled)
        mailFlags |= MAIL_FLAG_CAN_SEND_TO_OPPOSITE_FACTION_GM;

    sMailSystem.config_flags = mailFlags;
    sMailSystem.StartMailSystem();

    //ThreadPool.Gobble();

    // the logonserver serves every client version, the realm registers there over LogonComm
    sLogonCommHandler.initialize();
    sLogonCommHandler.startLogonCommHandler(threadPool);

    // Create listener
    auto listenSocket = std::make_unique<ListenSocket<WorldSocket>>(worldConfig.listen.listenHost.c_str(), worldConfig.listen.listenPort);
    bool isListenerOpen = listenSocket->IsOpen();
#ifdef _WIN32
    if (isListenerOpen)
    {
        threadPool.addDedicatedThread(
            "WorldListenSocket",
            [socket = listenSocket.get()](AscEmu::Threading::AEThread&)
            {
                static_cast<void>(socket->runThread());
            }
        );
    }
#endif

    shutdownThreadPools(isListenerOpen);

    // Begin server shutdown
    unhookSignals();

    worldRunnable->threadShutdown();
    worldRunnable.reset();

    sLogger.debug(
        "ThreadPool: workers={}, dedicated={}, queued={}, completed={}",
        threadPool.workerCount(),
        threadPool.dedicatedThreadCount(),
        threadPool.queuedTaskCount(),
        threadPool.completedTaskCount()
    );

    console->stopThread();

    shutdownLootSystem();

    // Save while the database still takes queries: endThreads() stops the runtime, and a save after it
    // throws "DatabaseRuntime is stopping" out of Player::saveToDB (std::terminate, every player's progress
    // since the last save lost). endThreads() then flushes the queued writes.
    listenSocket->Close();
    CloseConsoleListener();

    // The maps stand still from here on. The save below and the logout further down run on this
    // thread and read and change what the map threads work on (with a thousand players the
    // logout crashed in the visibility data of a running map).
    sLogger.info("MapMgr : stopping map threads...");
    sMapMgr.stopMapThreads();

    sWorld.saveAllPlayersToDb();

    sLogger.info("Database : Clearing all pending queries...");
    databaseCharacter->endThreads();
    databaseWorld->endThreads();

    sLogger.info("Network : Shutting down network subsystem.");

    sSocketMgr.ShutdownThreads();

    sSocketMgr.CloseAll();

    serverShutdown.store(true);
    threadPool.shutdown();
    threadPool.join();

    sWorld.logoutAllPlayers();
    sLogonCommHandler.finalize();

    sLogger.info("AddonMgr : ~AddonMgr()");
    sAddonMgr.finalize();

    sLogger.info("AuctionMgr : ~AuctionMgr()");
    sAuctionMgr.finalize();

    sLogger.info("LootMgr : ~LootMgr()");
    sLootMgr.finalize();

    sLogger.info("ChatHandler : ~ChatHandler()");
    sChatHandler.finalize();

    sLogger.info("World : ~World()");
    sWorld.finalize();

    sScriptMgr.UnloadScripts();

    sLogger.info("Database : Closing Connections...");
    stopDB();

    sLogger.info("Network : Deleting Network Subsystem...");
    sSocketMgr.finalize();
    sSocketGarbageCollector.finalize();

    gmCommandLog = nullptr;
    anticheatLog = nullptr;
    playerLog = nullptr;

    if (std::remove("worldserver.pid") != 0)
    {
        sLogger.failure("Error deleting file worldserver.pid");
    }
    else
    {
        sLogger.debug("File worldserver.pid successfully deleted");
    }

    sLogger.info("Shutdown : Shutdown complete.");
    sLogger.finalize();

#ifdef _WIN32
    WSACleanup();
#endif

    return true;
}

bool Master::checkDBVersion()
{
    auto worldQueryResult = databaseWorld->queryNA("SELECT LastUpdate FROM world_db_version ORDER BY id DESC LIMIT 1;");
    if (!worldQueryResult)
    {
        sLogger.fatal("Database : World database is missing the table `world_db_version` OR the table doesn't contain any rows. Can't validate database version. Exiting.");
        sLogger.fatal("Database : You may need to update your database");
        return false;
    }

    Field* worldField = worldQueryResult->fetch();
    std::string_view worldDbVersion = worldField->asCString();

    sLogger.info("Database : Last world database update: {}", worldDbVersion);

    if (worldDbVersion != REQUIRED_WORLD_DB_VERSION)
    {
        sLogger.fatal("Database : Last world database update doesn't match the required one which is {}.", REQUIRED_WORLD_DB_VERSION);

        if (worldDbVersion < REQUIRED_WORLD_DB_VERSION)
        {
            sLogger.fatal("Database : You need to apply the world update queries that are newer than {}. Exiting.", worldDbVersion);
            sLogger.fatal("Database : You can find the world update queries in the sql/world_updates sub-directory of your AscEmu source directory.");
        }
        else
        {
            sLogger.fatal("Database : Your world database is probably too new for this AscEmu version, you need to update your server. Exiting.");
        }

        return false;
    }

    auto charQueryResult = databaseCharacter->queryNA("SELECT LastUpdate FROM character_db_version ORDER BY id DESC LIMIT 1;");
    if (!charQueryResult)
    {
        sLogger.fatal("Database : Character database is missing the table `character_db_version` OR the table doesn't contain any rows. Can't validate database version. Exiting.");
        sLogger.fatal("Database : You may need to update your database");
        return false;
    }

    Field* charField = charQueryResult->fetch();
    std::string_view charDbVersion = charField->asCString();

    sLogger.info("Database : Last character database update: {}", charDbVersion);

    if (charDbVersion != REQUIRED_CHAR_DB_VERSION)
    {
        sLogger.fatal("Database : Last character database update doesn't match the required one which is {}.", REQUIRED_CHAR_DB_VERSION);
        if (charDbVersion < REQUIRED_CHAR_DB_VERSION)
        {
            sLogger.fatal("Database : You need to apply the character update queries that are newer than {}. Exiting.", charDbVersion);
            sLogger.fatal("Database : You can find the character update queries in the sql/character_updates sub-directory of your AscEmu source directory.");
        }
        else
            sLogger.fatal("Database : Your character database is too new for this AscEmu version, you need to update your server. Exiting.");

        return false;
    }

    sLogger.info("Database : Database successfully validated.");

    return true;
}

bool Master::startDB()
{
    databaseWorld.reset();
    databaseCharacter.reset();

    auto isValidConfig = [](const auto& dbConfig) -> bool
    {
        return !dbConfig.user.empty() &&
            !dbConfig.password.empty() &&
            !dbConfig.host.empty() &&
            !dbConfig.dbName.empty() &&
            dbConfig.port != 0;
    };

    if (!isValidConfig(worldConfig.worldDb))
    {
        sLogger.fatal("Configs : One or more parameters were missing for WorldDatabase connection.");
        return false;
    }

    databaseWorld = Database::createDatabaseInterface();

    // Initialize it
    if (!databaseWorld->initialize(worldConfig.worldDb.host.c_str(),
                                   static_cast<uint32_t>(worldConfig.worldDb.port),
                                   worldConfig.worldDb.user.c_str(),
                                   worldConfig.worldDb.password.c_str(),
                                   worldConfig.worldDb.dbName.c_str(),
                                   worldConfig.worldDb.connections,
                                   16384,
                                   worldConfig.worldDb.isLegacyAuth))
    {
        sLogger.fatal("Configs : Connection to WorldDatabase failed. Check your database configurations!");
        return false;
    }

    if (!isValidConfig(worldConfig.charDb))
    {
        sLogger.fatal("Configs : One or more parameters were missing for CharacterDatabase connection.");
        return false;
    }

    databaseCharacter = Database::createDatabaseInterface();

    if (!databaseCharacter->initialize(worldConfig.charDb.host.c_str(),
                                       static_cast<uint32_t>(worldConfig.charDb.port),
                                       worldConfig.charDb.user.c_str(),
                                       worldConfig.charDb.password.c_str(),
                                       worldConfig.charDb.dbName.c_str(),
                                       worldConfig.charDb.connections,
                                       16384,
                                       worldConfig.charDb.isLegacyAuth))
    {
        sLogger.fatal("Configs : Connection to CharacterDatabase failed. Check your database configurations!");
        return false;
    }

    return true;
}

void Master::stopDB()
{
    databaseWorld.reset();
    databaseCharacter.reset();
    Database::cleanupLibs();
}

void Master::hookSignals()
{
    (void)std::signal(SIGINT, onSignal);
    (void)std::signal(SIGTERM, onSignal);
#ifdef _WIN32
    (void)std::signal(SIGBREAK, onSignal);
#else
    (void)std::signal(SIGHUP, onSignal);
    (void)std::signal(SIGUSR1, onSignal);
#endif
}

void Master::unhookSignals()
{
    (void)std::signal(SIGINT, SIG_DFL);
    (void)std::signal(SIGTERM, SIG_DFL);
#ifdef _WIN32
    (void)std::signal(SIGBREAK, SIG_DFL);
#else
    (void)std::signal(SIGHUP, SIG_DFL);
    (void)std::signal(SIGUSR1, SIG_DFL);
#endif
}

void Master::openCheatLogFiles()
{
    bool useTimeStamp = worldConfig.logger.enableTimeStamp;
    std::string logDir = worldConfig.logger.extendedLogsDir;

    anticheatLog = std::make_unique<SessionLog>(AscEmu::Logging::getFormattedFileName(logDir, "cheaters", useTimeStamp).c_str(), false);
    gmCommandLog = std::make_unique<SessionLog>(AscEmu::Logging::getFormattedFileName(logDir, "gmcommands", useTimeStamp).c_str(), false);
    playerLog = std::make_unique<SessionLog>(AscEmu::Logging::getFormattedFileName(logDir, "players", useTimeStamp).c_str(), false);

    // Helper lambda to deduplicate the open/close logic
    auto toggleLog = [](const std::unique_ptr<SessionLog>& log, bool isEnabled)
    {
        if (log->isSessionLogOpen())
        {
            if (!isEnabled) log->closeSessionLog();
        }
        else if (isEnabled)
        {
            log->openSessionLog();
        }
    };

    toggleLog(anticheatLog, worldConfig.logger.enableCheaterLog);
    toggleLog(gmCommandLog, worldConfig.logger.enableGmCommandLog);
    toggleLog(playerLog, worldConfig.logger.enablePlayerLog);
}

void Master::shutdownThreadPools(bool listenerSockCreate)
{
    uint32_t loopCounter = 0;
    auto lastTime = Util::TimeNow();
    uint32_t next_printout = Util::getMSTime();
    uint32_t next_send = Util::getMSTime();

    while (!stopEvent && listenerSockCreate)
    {
        auto begin = Util::TimeNow();
        auto diff = Util::GetTimeDifference(lastTime, begin);

        ++loopCounter;
        updatePeriodicStats(loopCounter);
        updateServerTime();

        sSocketGarbageCollector.Update();

        /* UPDATE */
        lastTime = Util::TimeNow();
        auto elapsedTime = Util::GetTimeDifference(begin, lastTime);
        if (processShutdownSequence(diff, next_printout, next_send))
        {
            break;
        }

        if (50 > elapsedTime)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50 - elapsedTime));
        }
    }
}

void Master::updatePeriodicStats(uint32_t currentLoop) const
{
    if (currentLoop % 10000 != 0) return; // Only run every ~5 mins

    sLogger.debug(
        "ThreadPool: workers={}, dedicated={}, queued={}, completed={}",
        getThreadPool().workerCount(),
        getThreadPool().dedicatedThreadCount(),
        getThreadPool().queuedTaskCount(),
        getThreadPool().completedTaskCount()
    );

#if !defined(_WIN32) && defined(__DEBUG__)
    if (std::ofstream uptimeFile{"worldserver.uptime"})
    {
        uptimeFile << sWorld.GetUptime() << " "
            << sWorld.GetSessionCount() << " "
            << sWorld.getPeakSessionCount() << " "
            << sWorld.getAcceptedConnections();
    }
#endif
}

void Master::updateServerTime() const
{
    const auto now = std::chrono::system_clock::now();
    std::time_t curTime = std::chrono::system_clock::to_time_t(now);

    if (UNIXTIME != curTime)
    {
        UNIXTIME = curTime;
#ifdef _WIN32
        (void)localtime_s(&g_localTime, &UNIXTIME);
#else
        (void)localtime_r(&UNIXTIME, &g_localTime);
#endif
    }
}

bool Master::processShutdownSequence(long long diff, uint32_t& next_printout, uint32_t& nextSend)
{
    if (!m_ShutdownEvent) return false;

    uint32_t currentMsTime = Util::getMSTime();

    // Logging
    if (currentMsTime >= next_printout)
    {
        if (m_ShutdownTimer >= 60000U && m_ShutdownTimer % 60000U == 0)
            sLogger.info("Server : Shutdown in {} minutes.", m_ShutdownTimer / 60000U);
        else if (m_ShutdownTimer < 60000U)
            sLogger.info("Server : Shutdown in {} seconds.", m_ShutdownTimer / 1000U);

        next_printout = currentMsTime + 500U;
    }

    // Broadcasting
    if (currentMsTime >= nextSend)
    {
        uint32_t timeLeft = m_ShutdownTimer / 1000U;
        if (timeLeft % 30U == 0 || timeLeft < 10U)
        {
            uint32_t messageType = m_restartEvent ? SERVER_MSG_RESTART_TIME : SERVER_MSG_SHUTDOWN_TIME;

            if (timeLeft > 0U)
            {
                uint32_t mins = timeLeft / 60U;
                uint32_t secs = timeLeft % 60U;
                std::string timeStr = std::format("{:02}:{:02}", mins, secs);

                SmsgServerMessage packet(messageType, timeStr);
                PacketBroadcast::sendFromWorld(sWorld, packet);
            }
        }
        nextSend = currentMsTime + 1000U;
    }

    // Timer Logic
    if (diff > 0)
    {
        if (std::cmp_greater_equal(diff, m_ShutdownTimer))
            return true; // Timer is done

        m_ShutdownTimer -= static_cast<uint32_t>(diff);
    }

    return false; // Continue looping
}

void Master::triggerShutdown(uint32_t timerMs, bool restart)
{
    m_ShutdownTimer = timerMs;
    m_ShutdownEvent = true;
    m_restartEvent = restart;
}

void Master::cancelShutdown()
{
    m_ShutdownEvent = false;
    m_ShutdownTimer = 5000;
    m_restartEvent = false;
}
