/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "World.h"
#include "Server/PacketBroadcast.hpp"

#include "Management/AddonMgr.h"
#include "Management/AuctionMgr.hpp"
#include "Management/CalendarMgr.hpp"
#include "Management/LFG/LFGMgr.hpp"
#include "Management/MeetingStone/MeetingStoneMgr.hpp"
#include "Management/Loot/LootMgr.hpp"
#include "Management/WordFilter.hpp"
#include "Management/WeatherMgr.hpp"
#include "Management/TaxiMgr.hpp"
#include "Management/ItemInterface.h"
#include "Chat/ChannelMgr.hpp"
#include "WorldSocket.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Debugging/CrashHandler.hpp"
#include "Storage/DayWatcherThread.h"
#include "BroadcastMgr.h"
#include "DatabaseDefinition.hpp"
#include "Spell/SpellMgr.hpp"
#include "Management/Guild/GuildMgr.hpp"
#include "Packets/SmsgPlaySound.h"
#include "Packets/SmsgAreaTriggerMessage.h"
#include "Packets/SmsgZoneUnderAttack.h"
#include "Version/VersionRegistry.hpp"
#include "Chat/ChatCommandHandler.hpp"
#include "Management/GameEventMgr.hpp"
#include "Objects/Units/Creatures/CreatureGroups.h"
#include "Objects/Units/Creatures/AIInterface.h"
#include "Movement/WaypointManager.h"
#include "Packets/SmsgMessageChat.h"
#include "Map/Management/MapMgr.hpp"
#include "Chat/CommandTableStorage.hpp"
#include "VMapFactory.h"
#include "VMapManager2.h"
#include "WorldSession.h"
#include "Management/MailMgr.h"
#include "Management/ObjectMgr.hpp"
#include "Management/QuestMgr.h"
#include "Management/TransporterHandler.hpp"
#include "Management/Battleground/BattlegroundMgr.hpp"
#include "Management/Tickets/TicketMgr.hpp"
#include "Movement/MovementGenerator.h"
#include "Objects/GameObject.h"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Players/Player.hpp"
#include "Spell/SpellInfo.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Storage/WDB/WDBStructures.hpp"

#include <exception>

#include "Management/Achievements/AchievementTrees.hpp"
#include "Server/CharacterBuildUpdater.hpp"
#include "Management/Conditions/PlayerConditions.hpp"
#include "Management/Conditions/WorldStateExpressions.hpp"
#include "Management/Guild/GuildFinderMgr.hpp"
#include "Management/BattlePets/BattlePetMgr.hpp"
#include "Server/ClientProtocol.hpp"

WoW::Expansion WoW::g_serverExpansion = WoW::Expansion::Unknown;

using namespace WoW;
using namespace AscEmu::Packets;

std::unique_ptr<DayWatcherThread> dw = nullptr;

std::unique_ptr<BroadcastMgr> broadcastMgr = nullptr;

extern void LoadGameObjectModelList(std::string const& dataPath);

World::World() = default;
World::~World() = default;

World& World::getInstance()
{
    static World mInstance;
    return mInstance;
}

void World::initialize()
{
    m_protocol.expansion = WoW::Expansion::Unknown;
    g_serverExpansion = WoW::Expansion::Unknown;

    //////////////////////////////////////////////////////////////////////////////////////////
    // Uptime
    mStartTime = 0;

    //////////////////////////////////////////////////////////////////////////////////////////
    // Player statistic
    mHordePlayersCount = 0;
    mAlliancePlayersCount = 0;

    //////////////////////////////////////////////////////////////////////////////////////////
    // InfoCore
    mTotalTrafficInKB = 0.0;
    mTotalTrafficOutKB = 0.0;
    mLastTotalTrafficInKB = 0.0;
    mLastTotalTrafficOutKB = 0.0;
    mLastTrafficQuery = 0;
    mAcceptedConnections = 0;
    mPeakSessionCount = 0;

    //////////////////////////////////////////////////////////////////////////////////////////
    // Session queue
    mQueueUpdateTimer = 5000;

    //////////////////////////////////////////////////////////////////////////////////////////
    // General Functions
    mEventableObjectHolder = std::make_unique<EventableObjectHolder>(WORLD_INSTANCE);
    m_holder = mEventableObjectHolder.get();
    m_event_Instanceid = mEventableObjectHolder->GetInstanceID();

    //////////////////////////////////////////////////////////////////////////////////////////
    // GM Ticket System
    mGmTicketSystemEnabled = true;
}

void World::finalize()
{
    // The maps first: their threads still update objects, and those use the data of the
    // managers that are taken apart below (transport paths, quests, weather, ...).
    sLogger.info("MapMgr : ~MapMgr()");
    sMapMgr.shutdown();

    sLogger.info("WorldLog : ~WorldLog()");
    sWorldPacketLog.finalize();
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        sLogger.info("TransportHandler : unload()");
        sTransportHandler.unload();
    }

    sLogger.info("TicketMgr : ~TicketMgr()");
    sTicketMgr.finalize();

    sLogger.info("LfgMgr : ~LfgMgr()");
    sLfgMgr.finalize();

    sLogger.info("MeetingStoneQueue : ~MeetingStoneQueue()");
    sMeetingStoneQueue.finalize();

    sLogger.info("ChannelMgr : ~ChannelMgr()");
    sChannelMgr.finalize();

    sLogger.info("QuestMgr : ~QuestMgr()");
    sQuestMgr.finalize();

    sLogger.info("WeatherMgr : ~WeatherMgr()");
    sWeatherMgr.finalize();

    sLogger.info("GuildMgr", "~GuildMgr()");
    sGuildMgr.finalize();


    sLogger.info("WordFilter : ~WordFilter()");
    g_chatFilter = nullptr;

    sLogger.info("SpellMgr : ~SpellMgr()");
    sSpellMgr.finalize();

    sLogger.info("MySQLDataStore : ~MySQLDataStore()");
    sMySQLStore.finalize();

    sLogger.info("Version::Registry : finalize()");
    sVersionRegistry.finalize();

    broadcastMgr.reset();

    mEventableObjectHolder = nullptr;

    dummySpellList.clear();

    // Finalizing ObjectMgr must be last
    sLogger.info("ObjectMgr : ~ObjectMgr()");
    sObjectMgr.finalize();
}

//////////////////////////////////////////////////////////////////////////////////////////
// WorldConfig
void World::loadWorldConfigValues(bool reload /*false*/)
{
    settings.loadWorldConfigValues(reload);

    if (!reload)
        applyConfigExpansion();

    settings.applyExpansionLevelCap();

    if (reload)
        sChannelMgr.loadConfigSettings();
}

void World::applyConfigExpansion()
{
    const uint32_t configVersionId = settings.server.clientVersion;
    Expansion expansion = expansionFromVersionId(configVersionId);

    if (expansion == Expansion::Unknown || !isValidExpansion(expansion))
    {
        constexpr Expansion fallbackExpansion = Expansion::_WotLK;
        sLogger.failure("world.conf ClientVersion {} is not a valid expansion id. Falling back to {} ({}).",
                        configVersionId, static_cast<uint32_t>(fallbackExpansion), getExpansionName(fallbackExpansion));
        expansion = fallbackExpansion;
    }

    g_serverExpansion = expansion;
    m_protocol.expansion = expansion;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Player statistic
uint32_t World::getPlayerCount()
{
    return (mHordePlayersCount + mAlliancePlayersCount);
}

void World::resetPlayerCount()
{
    mHordePlayersCount = 0;
    mAlliancePlayersCount = 0;
}

void World::incrementPlayerCount(uint32_t team)
{
    if (team == 1)
        mHordePlayersCount++;
    else
        mAlliancePlayersCount++;
}

void World::decrementPlayerCount(uint32_t team)
{
    if (team == 1)
        mHordePlayersCount--;
    else
        mAlliancePlayersCount--;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Uptime
void World::setWorldStartTime(uint32_t start_time)
{
    mStartTime = start_time;
}

uint32_t World::getWorldStartTime()
{
    return mStartTime;
}

uint32_t World::getWorldUptime()
{
    return static_cast<uint32_t>(UNIXTIME) - mStartTime;
}

std::string World::getWorldUptimeString()
{
    time_t pTime = UNIXTIME - mStartTime;
    tm* tmv = gmtime(&pTime);

    std::stringstream uptimeStream;
    uptimeStream << tmv->tm_yday << " days, " << tmv->tm_hour << " hours, " << tmv->tm_min << " minutes, " << tmv->tm_sec << " seconds.";

    return uptimeStream.str();
}

//////////////////////////////////////////////////////////////////////////////////////////
// InfoCore
void World::updateAllTrafficTotals()
{
    unsigned long sent = 0;
    unsigned long recieved = 0;

    double trafficIn = 0;
    double trafficOut = 0;

    mLastTrafficQuery = UNIXTIME;
    mLastTotalTrafficInKB = mTotalTrafficInKB;
    mLastTotalTrafficOutKB = mTotalTrafficOutKB;

    std::lock_guard guard(sObjectMgr.m_playerLock);
    for (const auto playerStorage : sObjectMgr.getPlayerStorage())
    {
        WorldSocket* socket = playerStorage.second->getSession()->GetSocket();
        if (!socket || !socket->isConnected() || socket->isDeleted())
            continue;

        socket->pollTraffic(&sent, &recieved);

        trafficIn += (static_cast<double>(recieved));
        trafficOut += (static_cast<double>(sent));
    }

    mTotalTrafficInKB += (trafficIn / 1024.0);
    mTotalTrafficOutKB += (trafficOut / 1024.0);
}

void World::setTotalTraffic(double* totalin, double* totalout)
{
    if (mLastTrafficQuery == 0 || mLastTrafficQuery <= (UNIXTIME - 10))
        updateAllTrafficTotals();

    *totalin = mTotalTrafficInKB;
    *totalout = mTotalTrafficOutKB;
}

void World::setLastTotalTraffic(double* totalin, double* totalout)
{
    *totalin = mLastTotalTrafficInKB;
    *totalout = mLastTotalTrafficOutKB;
}

float World::getCPUUsage()
{
    return m_perfcounter.currentCpuUsage();
}

float World::getRAMUsage()
{
    return m_perfcounter.currentRamUsage();
}

//////////////////////////////////////////////////////////////////////////////////////////
// Session functions
void World::addSession(std::unique_ptr<WorldSession> sessionHolder)
{
    if (sessionHolder)
    {
        std::lock_guard<std::mutex> guard(mSessionLock);

        auto* const worldSession = sessionHolder.get();
        const auto accountId = worldSession->GetAccountId();
        mActiveSessionMapStore[accountId] = std::move(sessionHolder);

        const auto activeCount = static_cast<uint32_t>(mActiveSessionMapStore.size());
        if (activeCount > getPeakSessionCount())
            setNewPeakSessionCount(activeCount);

        // TBC (2.4.3) does not use SMSG_ACCOUNT_DATA_TIMES during login
        if (worldSession->getClientProtocol().expansion != WoW::Expansion::_TBC)
            worldSession->sendAccountDataTimes(GLOBAL_CACHE_MASK);
    }
}

WorldSession* World::getSessionByAccountId(uint32_t accountId)
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    WorldSession* worldSession = nullptr;

    auto activeSessions = mActiveSessionMapStore.find(accountId);
    if (activeSessions != mActiveSessionMapStore.end())
        worldSession = activeSessions->second.get();


    return worldSession;
}

WorldSession* World::getSessionByAccountName(const std::string& accountName)
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    WorldSession* worldSession = nullptr;

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        if (accountName == activeSessions->second->GetAccountName())
        {
            worldSession = activeSessions->second.get();
            break;
        }
    }

    return worldSession;
}

void World::sendCharacterEnumToAccountSession(QueryResultVector& results, uint32_t accountId)
{
    WorldSession* worldSession = getSessionByAccountId(accountId);
    if (worldSession != nullptr)
        worldSession->characterEnumProc(results[0].result.get());
}

void World::loadAccountDataProcForId(QueryResultVector& results, uint32_t accountId)
{
    WorldSession* worldSession = getSessionByAccountId(accountId);
    if (worldSession != nullptr)
        worldSession->loadAccountDataProc(results[0].result.get());
}

size_t World::getSessionCount()
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    size_t ssize = mActiveSessionMapStore.size();

    return ssize;
}

void World::deleteSession(WorldSession* worldSession)
{
    if (!worldSession)
        return;

    removeGlobalSession(worldSession);

    std::lock_guard<std::mutex> guard(mSessionLock);
    mActiveSessionMapStore.erase(worldSession->GetAccountId());
}

void World::deleteSessions(std::list<WorldSession*>& slist)
{
    for (WorldSession* session : slist)
        removeGlobalSession(session);

    std::lock_guard<std::mutex> guard(mSessionLock);
    for (WorldSession* session : slist)
    {
        if (session)
            mActiveSessionMapStore.erase(session->GetAccountId());
    }
}

void World::disconnectSessionByAccountName(const std::string& accountName, WorldSession* worldSession)
{
    bool isUserFound = false;

    std::lock_guard<std::mutex> guard(mSessionLock);

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        WorldSession* session = activeSessions->second.get();
        if (accountName == session->GetAccountName())
        {
            isUserFound = true;
            worldSession->systemMessage("Disconnecting user with account `{}` IP `{}` Player `{}`.", 
                session->GetAccountNameS(), session->GetSocket() ? session->GetSocket()->getRemoteIp() : "noip",
                session->GetPlayer() ? session->GetPlayer()->getName() : "noplayer");

            session->Disconnect();
        }
    }

    if (!isUserFound)
        worldSession->systemMessage("There is nobody online with account [{}].", accountName);
}

void World::disconnectSessionByIp(const std::string& ipString, WorldSession* worldSession)
{
    bool isUserFound = false;

    std::lock_guard<std::mutex> guard(mSessionLock);

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        WorldSession* session = activeSessions->second.get();
        if (!session->GetSocket())
            continue;

        std::string ip2 = session->GetSocket()->getRemoteIp();
        if (ipString == ip2)
        {
            isUserFound = true;

            worldSession->systemMessage("Disconnecting user with account `{}` IP `{}` Player `{}`.",
                session->GetAccountNameS(), ip2, session->GetPlayer() ? session->GetPlayer()->getName() : "noplayer");

            session->Disconnect();
        }
    }

    if (!isUserFound)
        worldSession->systemMessage("There is nobody online with IP [{}].", ipString);
}

void World::disconnectSessionByPlayerName(const std::string& playerName, WorldSession* worldSession)
{
    bool isUserFound = false;

    std::lock_guard<std::mutex> guard(mSessionLock);

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        WorldSession* session = activeSessions->second.get();
        if (!session->GetPlayer())
            continue;

        if (playerName == session->GetPlayer()->getName())
        {
            isUserFound = true;

            worldSession->systemMessage("Disconnecting user with account `{}` IP `{}` Player `{}`.",
                session->GetAccountNameS(), session->GetSocket() ? session->GetSocket()->getRemoteIp() : "noip",
                session->GetPlayer() ? session->GetPlayer()->getName() : "noplayer");

            session->Disconnect();
        }
    }

    if (!isUserFound)
        worldSession->systemMessage("There is no body online with the name [{}]", playerName);
}

//////////////////////////////////////////////////////////////////////////////////////////
// GlobalSession functions - not used?
void World::addGlobalSession(WorldSession* worldSession)
{
    if (!worldSession)
        return;

    std::lock_guard<std::mutex> guard(globalSessionMutex);
    globalSessionSet.insert(worldSession);
}

void World::removeGlobalSession(WorldSession* worldSession)
{
    if (!worldSession)
        return;

    std::lock_guard<std::mutex> guard(globalSessionMutex);
    globalSessionSet.erase(worldSession);
}

void World::updateGlobalSession(uint32_t /*diff*/)
{
    std::vector<WorldSession*> sessions;
    {
        std::lock_guard<std::mutex> guard(globalSessionMutex);
        sessions.assign(globalSessionSet.begin(), globalSessionSet.end());
    }

    std::list<WorldSession*> erasableSessions;

    for (WorldSession* session : sessions)
    {
        if (!session)
            continue;

        // -1/UINT32_MAX is the only global owner. Instance 0 is a perfectly
        // valid overworld WorldMap and therefore belongs to its map thread.
        if (!session->IsGlobalUpdateOwner())
        {
            removeGlobalSession(session);
            continue;
        }

        const uint8_t result = session->Update(WorldSession::GLOBAL_SESSION_INSTANCE);

        // Ownership can change from inside an opcode handler (login/worldport).
        if (!session->IsGlobalUpdateOwner())
            removeGlobalSession(session);

        if (result != 0)
        {
            removeGlobalSession(session);
            if (result == 1)
                erasableSessions.push_back(session);
        }
    }

    deleteSessions(erasableSessions);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Session queue
void World::updateQueuedSessions(uint32_t diff)
{
    if (diff >= getQueueUpdateTimer())
    {
        mQueueUpdateTimer = settings.server.queueUpdateInterval;

        std::lock_guard lock(queueMutex);

        if (getQueuedSessions() == 0)
        {
            return;
        }

        while (mActiveSessionMapStore.size() < settings.getPlayerLimit() && getQueuedSessions())
        {
            QueuedWorldSocketList::iterator iter = mQueuedSessions.begin();
            WorldSocket* QueuedSocket = (*iter).first;
            auto&& sessionHolder = std::move((*iter).second);
            mQueuedSessions.erase(iter);

            if (QueuedSocket->getSession() && sessionHolder != nullptr)
            {
                std::lock_guard guard(QueuedSocket->getSession()->deleteMutex);
                QueuedSocket->sendAuthenticated(std::move(sessionHolder));
            }
        }

        if (getQueuedSessions() == 0)
        {
            return;
        }

        QueuedWorldSocketList::iterator iter = mQueuedSessions.begin();
        uint32_t queuPosition = 1;
        while (iter != mQueuedSessions.end())
        {
            (*iter).first->sendUpdateQueuePosition(queuPosition++);
            if (iter == mQueuedSessions.end())
                break;

            ++iter;
        }
    }
    else
    {
        mQueueUpdateTimer -= diff;
    }
}

uint32_t World::addQueuedSocket(WorldSocket* socket, std::unique_ptr<WorldSession> sessionHolder)
{
    std::lock_guard lock(queueMutex);

    mQueuedSessions.emplace_back(socket, std::move(sessionHolder));

    return getQueuedSessions();
}

void World::removeQueuedSocket(WorldSocket* socket)
{
    std::lock_guard lock(queueMutex);

    for (QueuedWorldSocketList::iterator iter = mQueuedSessions.begin(); iter != mQueuedSessions.end(); ++iter)
    {
        if ((*iter).first == socket)
        {
            mQueuedSessions.erase(iter);
            return;
        }
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Logins that wait until the old session of their account is saved and gone
void World::addWaitingLogin(WorldSocket* socket, uint32_t accountId, std::string const& accountName, std::string const& gmFlags,
    uint8_t accountFlags, std::string const& language, uint32_t muted)
{
    // the old session is gone after one or two updates, longer only while its character changes the map
    constexpr time_t maxWaitSeconds = 15;

    std::lock_guard lock(mWaitingLoginsMutex);

    mWaitingLogins.push_back({ socket, accountId, accountName, gmFlags, accountFlags, language, muted, static_cast<time_t>(UNIXTIME) + maxWaitSeconds });
}

void World::removeWaitingLogin(WorldSocket* socket)
{
    std::lock_guard lock(mWaitingLoginsMutex);

    mWaitingLogins.remove_if([socket](WaitingLogin const& login) { return login.socket == socket; });
}

void World::updateWaitingLogins()
{
    // onDisconnect takes the same lock, so no socket of the list goes away in here
    std::lock_guard lock(mWaitingLoginsMutex);

    std::list<WaitingLogin> readyLogins;
    for (auto itr = mWaitingLogins.begin(); itr != mWaitingLogins.end();)
    {
        const auto current = itr++;
        if (getSessionByAccountId(current->accountId) == nullptr || UNIXTIME >= current->refuseTime)
            readyLogins.splice(readyLogins.end(), mWaitingLogins, current);
    }

    for (auto const& login : readyLogins)
    {
        if (getSessionByAccountId(login.accountId) == nullptr)
            login.socket->completeAuthentication(login.accountId, login.accountName, login.gmFlags, login.accountFlags, login.language, login.muted);
        else
            login.socket->refuseWaitingLogin();
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Send Messages
void World::sendMessageToOnlineGms(const std::string& message, WorldSession* sendToSelf /*nullptr*/)
{
    SmsgMessageChat packet(CHAT_MSG_SYSTEM, LANG_UNIVERSAL, 0, message);
    PacketBroadcast::sendFromWorldIf(*this, packet, [sendToSelf](WorldSession& session)
    {
        return &session != sendToSelf && session.CanUseCommand('u');
    });
}

void World::sendMessageToAll(const std::string& message, WorldSession* sendToSelf /*nullptr*/)
{
    SmsgMessageChat packet(CHAT_MSG_SYSTEM, LANG_UNIVERSAL, 0, message);
    PacketBroadcast::sendFromWorld(*this, packet, sendToSelf);

    if (settings.announce.showAnnounceInConsoleOutput)
    {
        sLogger.info("WORLD : SendWorldText {}", message);
    }
}

void World::sendAreaTriggerMessage(const std::string& message, WorldSession* sendToSelf /*nullptr*/)
{
    SmsgAreaTriggerMessage packet(0, message.c_str(), 0);
    PacketBroadcast::sendFromWorld(*this, packet, sendToSelf);
}

void World::sendGlobalMessage(WorldPacket* worldPacket, WorldSession* sendToSelf /*nullptr*/, uint32_t team /*3*/)
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        if (activeSessions->second->GetPlayer() && activeSessions->second->GetPlayer()->IsInWorld()
            && activeSessions->second.get() != sendToSelf && (team == 3 || activeSessions->second->GetPlayer()->GetTeam() == team))
            activeSessions->second->SendPacket(worldPacket);
    }
}

void World::sendZoneMessage(WorldPacket* worldPacket, uint32_t zoneId, WorldSession* sendToSelf /*nullptr*/)
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        if (activeSessions->second->GetPlayer() && activeSessions->second->GetPlayer()->IsInWorld() && activeSessions->second.get() != sendToSelf)
        {
            if (activeSessions->second->GetPlayer()->getZoneId() == zoneId)
                activeSessions->second->SendPacket(worldPacket);
        }
    }
}

void World::sendInstanceMessage(WorldPacket* worldPacket, uint32_t instanceId, WorldSession* sendToSelf /*nullptr*/)
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        if (activeSessions->second->GetPlayer() && activeSessions->second->GetPlayer()->IsInWorld() && activeSessions->second.get() != sendToSelf)
        {
            if (activeSessions->second->GetPlayer()->GetInstanceID() == static_cast<int32_t>(instanceId))
                activeSessions->second->SendPacket(worldPacket);
        }
    }
}

void World::sendZoneUnderAttackMessage(uint32_t areaId, uint8_t teamId)
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        Player* player = activeSessions->second->GetPlayer();
        if (player != nullptr && player->IsInWorld())
        {
            if (player->getTeam() == teamId)
            {
                AscEmu::Packets::SmsgZoneUnderAttack managedPacket(areaId);
                activeSessions->second->sendManagedPacket(managedPacket);
            }
        }
    }
}

void World::sendBroadcastMessageById(uint32_t broadcastId)
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    for (auto activeSessions = mActiveSessionMapStore.begin(); activeSessions != mActiveSessionMapStore.end(); ++activeSessions)
    {
        if (activeSessions->second->GetPlayer() && activeSessions->second->GetPlayer()->IsInWorld())
        {
            const auto text = activeSessions->second->localizedBroadCast(broadcastId);

            SmsgMessageChat packet(CHAT_MSG_SYSTEM, LANG_UNIVERSAL, 0, text);
            activeSessions->second->sendManagedPacket(packet);
        }
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// General Functions
bool World::setInitialWorldSettings()
{
    auto startTime = Util::TimeNow();

    (new IdleMovementFactory())->registerSelf();
    (new RandomMovementFactory())->registerSelf();
    (new WaypointMovementFactory())->registerSelf();

    Player::initVisibleUpdateBits();

    resetCharacterLoginBannState();

    if (!loadDbcDb2Stores())
        return false;

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        auto localeString = Util::getLanguagesStringFromId(m_dbcLocaleId);
        if (m_dbcLocaleId == 0)
            localeString.append("/enUS");
        else if (m_dbcLocaleId == 10)
            localeString.append("/ptPT");

        sLogger.info("World : Using {} DBC locale", localeString);
    }

    sTaxiMgr.initialize();
    sChatHandler.initialize();
    sSpellProcMgr.initialize();

    sWorldPacketLog.initialize();
    sWorldPacketLog.initWorldPacketLog(worldConfig.logger.enableWorldPacketLog);

    sLogger.info("World : Loading SpellInfo data...");
    sSpellMgr.initialize();

    if (worldConfig.terrainCollision.isCollisionEnabled)
    {
        sLogger.info("GameObjectModel : Loading GameObject models...");
        std::string vmapPath = worldConfig.server.dataDir + "vmaps";
        LoadGameObjectModelList(vmapPath);
    }

    // Initialize Vmaps Liquid
    VMAP::VMapManager2* vmmgr2 = VMAP::VMapFactory::createOrGetVMapManager();
    vmmgr2->GetLiquidFlagsPtr = &getLiquidFlags;

    sObjectMgr.initialize();
    sInstanceMgr.loadInstances();
    loadMySQLStores();

    sLogger.info("World : Loading loot data...");
    sLootMgr.initialize();
    sLootMgr.loadLoot();

    if (WoW::isServerContentAtLeast(WoW::Expansion::_Mop))
    {
        sLogger.info("World : Loading battle pet data...");
        sBattlePetMgr.initialize();
    }

    loadMySQLTablesByTask();

    // transport templates are needed before the continents spawn their transports
    sLogger.info("World : Starting Transport System...");
    sTransportHandler.loadTransportTemplates();
    // Loads TransportAnimation.dbc/TransportRotation.dbc into the per-entry animation
    // cache used by legacy (GAMEOBJECT_TYPE_TRANSPORT) transports such as elevators -
    // without this, GameObject::getTransportPeriod() always sees a null AnimationInfo
    // and legacy transports never advance their path progress.
    sTransportHandler.loadTransportAnimationAndRotation();

    sMapMgr.initialize();

    logEntitySize();

    sSpellMgr.loadSpellDataFromDatabase();

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        sSpellMgr.calculateSpellCoefficients();

    sLogger.info("World : Starting Achievement System...");
    Conditions::initializeWorldStateExpressions();
    Conditions::initializePlayerConditions();
    sAchievementTrees.initialize();

    // the characters last played with an older build, after the achievement trees they convert to
    sCharacterBuildUpdater.run();

    sLogger.info("World : Starting Mail System...");
    sMailSystem.StartMailSystem();

    sLogger.info("World : Starting Auction System...");
    sAuctionMgr.initialize();
    sAuctionMgr.loadAuctionHouses();

    sLogger.info("World : Loading LFG rewards...");
    sLfgMgr.initialize();
    sLfgMgr.LoadRewards();


    // the meeting stone queue of 2.x, the 1.x queue by group and area is not implemented
    if (WoW::isServerContent(WoW::Expansion::_TBC))
    {
        sMeetingStoneQueue.initialize();
    }

    sGuildMgr.loadGuildDataFromDB();

    if (WoW::isServerContentAtLeast(WoW::Expansion::_Cata))
    {
        sGuildMgr.loadGuildXpForLevelFromDB();
        sGuildMgr.loadGuildRewardsFromDB();

        sGuildFinderMgr.loadGuildFinderDataFromDB();
    }

    mQueueUpdateTimer = settings.server.queueUpdateInterval;

    sChannelMgr.loadConfigSettings();

    sLogger.info("World : Starting BattlegroundManager...");
    sBattlegroundManager.initialize();

    dw = std::make_unique<DayWatcherThread>();

    broadcastMgr = std::make_unique<BroadcastMgr>();

    sLogger.info("World: init in {} ms", static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));

    return true;
}

void World::resetCharacterLoginBannState()
{
    CharacterDatabase.waitExecute("UPDATE characters SET online = 0 WHERE online = 1");
    CharacterDatabase.waitExecute("UPDATE characters SET banned= 0,banReason='' WHERE banned > 100 AND banned < %u", UNIXTIME);
}

bool World::loadDbcDb2Stores()
{
    sLogger.info("World : Loading DBC files...");
    if (!loadDBCs())
    {
        sLogger.fatal("One or more of the DBC files are missing.", "These are absolutely necessary for the server to function.", "The server will not start without them.", "");
        return false;
    }

    return true;
}

uint8_t World::getDbcLocaleLanguageId() const noexcept
{
    if (getProtocol().isAtLeast(Expansion::_Cata))
    {
        return 0; // Cata and later versions do not use DBC locale language ID
    }

    return m_dbcLocaleId;
}

inline void runParallel(const std::vector<std::function<void()>>& tasks)
{
    if (tasks.empty())
        return;

    std::atomic<bool> had_error{false};
    std::exception_ptr first_exc = nullptr;
    std::mutex exc_mtx;

    std::vector<std::thread> threads;
    threads.reserve(tasks.size());

    for (auto fn : tasks)
    {
        threads.emplace_back([&, fn]{
            try {
                fn();
            } catch (...) {
                had_error = true;
                std::lock_guard<std::mutex> lk(exc_mtx);
                if (!first_exc) first_exc = std::current_exception();
            }
        });
    }
    for (auto &t : threads)
        t.join();

    if (had_error && first_exc)
        std::rethrow_exception(first_exc);
}

void World::loadMySQLStores()
{
    auto startTime = Util::TimeNow();

    sMySQLStore.loadAdditionalTableConfig();
    sMySQLStore.loadItemRandomPropertiesTables();
    sMySQLStore.loadSkillLinesTable();

    // stage 1: the item and creature chains, the waypoints and every table without a store dependency
    runParallel({
        []{
            sMySQLStore.loadItemPagesTable();
            sMySQLStore.loadItemPropertiesTable();
            sMySQLStore.loadItemPropertiesDisplayTable();
            sMySQLStore.loadItemPropertiesSpellsTable();
            sMySQLStore.loadItemPropertiesStatsTable();
        },
        []{
            sMySQLStore.loadCreaturePropertiesMovementTable();
            sMySQLStore.loadCreaturePropertiesTable();
            sMySQLStore.loadCurrencyCreatureOnKillTable();
            sMySQLStore.loadCreatureDifficultyTable();
            sMySQLStore.loadDisplayBoundingBoxesTable();
            sMySQLStore.loadVendorRestrictionsTable();
        },
        []{
            sWaypointMgr->load();
            sWaypointMgr->loadCustomWaypoints();
        },
        []{
            sMySQLStore.loadNpcTextTable();
            sMySQLStore.loadNpcScriptTextTable();
            sMySQLStore.loadGossipMenuOptionTable();
            sMySQLStore.loadGraveyardsTable();
            sMySQLStore.loadTeleportCoordsTable();
            sMySQLStore.loadFishingTable();
            sMySQLStore.loadWorldMapInfoTable();
            sMySQLStore.loadZoneGuardsTable();
            sMySQLStore.loadBattleMastersTable();
            sMySQLStore.loadTotemDisplayIdsTable();
        },
        []{
            sMySQLStore.loadWorldStringsTable();
            sMySQLStore.loadPointsOfInterestTable();
            sMySQLStore.loadItemSetLinkedSetBonusTable();
        },
        []{
            sMySQLStore.loadPlayerCreateInfoTable();
            sMySQLStore.loadPlayerCreateInfoBars();
            sMySQLStore.loadPlayerCreateInfoSkills();
            sMySQLStore.loadPlayerCreateInfoSpellLearn();
            sMySQLStore.loadPlayerCreateInfoSpellCast();
            sMySQLStore.loadPlayerCreateInfoLevelstats();
            sMySQLStore.loadPlayerCreateInfoClassLevelstats();
            sMySQLStore.loadPlayerXpToLevelTable();
        },
        []{
            sMySQLStore.loadSpellOverrideTable();
            sMySQLStore.loadPetLevelAbilitiesTable();
            sMySQLStore.loadBroadcastTable();

            sMySQLStore.loadAreaTriggerTable();
            sMySQLStore.loadWordFilterCharacterNames();
            sMySQLStore.loadWordFilterChat();
        },
        []{
            sMySQLStore.loadLocalesAchievementReward();
            sMySQLStore.loadLocalesCreature();
            sMySQLStore.loadLocalesGameobject();
            sMySQLStore.loadLocalesGossipMenuOption();
            sMySQLStore.loadLocalesItem();
            sMySQLStore.loadLocalesItemPages();
            sMySQLStore.loadLocalesNpcScriptText();
            sMySQLStore.loadLocalesNpcText();
            sMySQLStore.loadLocalesPointsOfInterest();
            sMySQLStore.loadLocalesQuest();
            sMySQLStore.loadLocalesWorldbroadcast();
            sMySQLStore.loadLocalesWorldmapInfo();
            sMySQLStore.loadLocalesWorldStringTable();

            //sMySQLStore.loadDefaultPetSpellsTable();      Zyres 2017/07/16 not used
            sMySQLStore.loadProfessionDiscoveriesTable();
        }
        });

    // stage 2: the tables that look up items or creatures
    runParallel({
        []{
            sMySQLStore.loadGameObjectPropertiesTable();
            sMySQLStore.loadQuestPropertiesTable();
            sMySQLStore.loadGameObjectQuestItemBindingTable();
            sMySQLStore.loadGameObjectQuestPickupBindingTable();
        },
        []{
            sMySQLStore.loadCreatureInitialEquipmentTable();
            sMySQLStore.loadPlayerCreateInfoItems();
            sMySQLStore.loadSpellClickSpellsTable();
            sMySQLStore.loadNpcGossipTextIdTable();
        }
        });

    sMySQLStore.loadTransportDataTable();
    sMySQLStore.loadTransportEntrys();
    sMySQLStore.loadTransportMaps();
    sMySQLStore.loadGossipMenuItemsTable();
    sMySQLStore.loadRecallTable();
    sMySQLStore.loadCreatureAIScriptsTable();
    sMySQLStore.loadSpawnGroupIds();

    sLogger.info("Done. MySQLStore loaded in {} ms.", static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));

    sFormationMgr->loadCreatureFormations();
    sObjectMgr.loadCreatureMovementOverrides();
}

void World::loadMySQLTablesByTask()
{
    auto startTime = Util::TimeNow();

    sAddonMgr.initialize();
    sTicketMgr.initialize();
    sGameEventMgr.initialize();

    runParallel({
        []{
            sObjectMgr.generateLevelUpInfo();
            sObjectMgr.loadCharacters();

            sMySQLStore.loadCreatureSpawns();
            sMySQLStore.loadGameobjectSpawns();
            sMySQLStore.loadGameObjectSpawnsExtraTable();
            sMySQLStore.loadGameObjectSpawnsOverrideTable();
        },
        []{
            sMySQLStore.loadCreatureSplineChains();
        },
        []{
            sObjectMgr.loadInstanceEncounters();
            sObjectMgr.loadCreatureTimedEmotes();
            sObjectMgr.loadVendors();
            sObjectMgr.loadTrainerSpellSets();
            sObjectMgr.loadTrainers();
            sObjectMgr.loadPetSpellCooldowns();
            sObjectMgr.loadCharters();
            sTicketMgr.loadGMTickets();
            sObjectMgr.setHighestGuids();
            sObjectMgr.loadReputationModifiers();
            sObjectMgr.loadGroups();
            sObjectMgr.loadGroupInstances();
            sObjectMgr.loadWorldStateTemplates();

            if (WoW::isServerContentAtLeast(WoW::Expansion::_TBC))
            {
                sObjectMgr.loadArenaTeams();
            }

            if (WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
            {
                sObjectMgr.loadVehicleAccessories();
                sObjectMgr.loadVehicleSeatAddon();
                sObjectMgr.loadAchievementRewards();
            }
        },
        []{
            sLootMgr.loadAndGenerateLoot(0);
            sLootMgr.loadAndGenerateLoot(1);
            sLootMgr.loadAndGenerateLoot(2);
            sLootMgr.loadAndGenerateLoot(3);
            sLootMgr.loadAndGenerateLoot(4);
            sLootMgr.loadAndGenerateLoot(5);
        },
        []{
            sQuestMgr.LoadExtraQuestStuff();
            sObjectMgr.loadEventScripts();
            sWeatherMgr.loadFromDB();
            sAddonMgr.LoadFromDB();
            sGameEventMgr.LoadFromDB();

            if (WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
            {
                sCalendarMgr.loadFromDB();
            }

            sCommandTableStorage.loadOverridePermission();
        }
    });

    // Spawn group members reference creature spawn IDs and therefore must be
    // loaded only after loadCreatureSpawns() has completed.
    sMySQLStore.loadCreatureGroupSpawns();

    sLogger.info("WordFilter : Loading...");

    g_chatFilter = std::make_unique<WordFilter>();

    sLogger.info("Done. Database loaded in {} ms.", static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));
}

void World::logEntitySize()
{
    sLogger.info("World : Object size: {} bytes", sizeof(Object));
    sLogger.info("World : Unit size: {} bytes", sizeof(Unit) + sizeof(AIInterface));
    sLogger.info("World : Creature size: {} bytes", sizeof(Creature) + sizeof(AIInterface));
    sLogger.info("World : Player size: {} bytes", sizeof(Player) + sizeof(ItemInterface) + 50000 + 30000 + 1000 + sizeof(AIInterface));
    sLogger.info("World : GameObject size: {} bytes", sizeof(GameObject));
}

void World::Update(unsigned long timePassed)
{
    sLfgMgr.Update(static_cast<uint32_t>(timePassed));
    mEventableObjectHolder->Update(static_cast<uint32_t>(timePassed));
    sAuctionMgr.update();
    updateWaitingLogins();
    updateQueuedSessions(static_cast<uint32_t>(timePassed));
    sMapMgr.update();
    sInstanceMgr.update();
    sGuildMgr.update(static_cast<uint32_t>(timePassed));
}

void World::saveAllPlayersToDb()
{
    sLogger.info("Saving all players to database...");

    uint32_t count = 0;

    std::lock_guard guard(sObjectMgr.m_playerLock);
    for (const auto playerPair : sObjectMgr.getPlayerStorage())
    {
        Player* player = playerPair.second;
        if (player->getSession())
        {
            const auto startTime = Util::TimeNow();
            player->saveToDB(false);
            sLogger.info("Saved player `{}` (level {}) in {} ms.", player->getName(), player->getLevel(), static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));
            ++count;
        }
    }

    sLogger.info("Saved {} players.", count);
}

void World::playSoundToAllPlayers(uint32_t soundId)
{
    std::lock_guard<std::mutex> guard(mSessionLock);

    for (activeSessionMap::iterator itr = mActiveSessionMapStore.begin(); itr != mActiveSessionMapStore.end(); ++itr)
    {
        WorldSession* worldSession = itr->second.get();
        if ((worldSession->GetPlayer() != nullptr) && worldSession->GetPlayer()->IsInWorld())
        {
            AscEmu::Packets::SmsgPlaySound sendPacket(soundId);
            worldSession->sendManagedPacket(sendPacket);
        }
    }
}

void World::logoutAllPlayers()
{
    sLogger.info("World : Logging out players...");
    for (activeSessionMap::iterator i = mActiveSessionMapStore.begin(); i != mActiveSessionMapStore.end(); ++i)
        (i->second)->LogoutPlayer(true);

    sLogger.info("World : Deleting sessions...");
    for (activeSessionMap::iterator i = mActiveSessionMapStore.begin(); i != mActiveSessionMapStore.end();)
    {
        WorldSession* worldSession = i->second.get();
        ++i;
        deleteSession(worldSession);
    }
}

void World::deleteObject(Object* object)
{
    delete object;
}

//////////////////////////////////////////////////////////////////////////////////////////
// GM Ticket System
bool World::getGmTicketStatus()
{
    return mGmTicketSystemEnabled;
}

void World::toggleGmTicketStatus()
{
    mGmTicketSystemEnabled = !mGmTicketSystemEnabled;
}
