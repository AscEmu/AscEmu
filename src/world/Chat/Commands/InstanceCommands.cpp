/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Chat/ChatDefines.hpp"
#include "Chat/ChatCommandHandler.hpp"
#include "Logging/Logger.hpp"
#include "Management/ObjectMgr.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Map/Management/LayerMgr.hpp"
#include "Map/Management/MapPartitioning.hpp"
#include "Map/Maps/BaseMap.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Map/Maps/InstanceDefines.hpp"
#include "Map/Maps/InstanceMap.hpp"
#include "Map/Maps/InstanceMgr.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Server/WorldSession.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/Packets/SmsgInstanceReset.h"
#include "Storage/MySQLStructures.h"

using namespace AscEmu::Packets;

//.instance create
bool ChatCommandHandler::HandleCreateInstanceCommand(const char* args, WorldSession* m_session)
{
    Player* plr = GetSelectedPlayer(m_session, true, true);
    if (plr == nullptr)
        return true;

    float x, y, z;
    uint32_t mapid;

    if (sscanf(args, "%u %f %f %f", &mapid, &x, &y, &z) != 4)
        return false;

    // Create Map Manager
    WorldMap* mgr = sMapMgr.createInstanceForPlayer(mapid, m_session->GetPlayer());
    if (mgr == nullptr)
    {
        sLogger.failure("call failed for map {}", mapid);
        return false;
    }
    sLogger.info("CreateInstanceGMCommand : GM created instance for map {}", mapid);

    LocationVector vec(x, y, z);
    m_session->GetPlayer()->safeTeleport(mgr, vec);

    return true;
}

//.instance countcreature
bool ChatCommandHandler::HandleCountCreaturesCommand(const char* args, WorldSession* m_session)
{
    Player* plr = m_session->GetPlayer();
    if (plr == nullptr)
        return true;

    uint32_t entry;
    if (sscanf(args, "%u", &entry) != 1)
        return false;

    plr->displayCreatureSetForEntry(entry);

    return true;
}

//.instance exit
bool ChatCommandHandler::HandleExitInstanceCommand(const char* /*args*/, WorldSession* m_session)
{
    blueSystemMessage(m_session, "Attempting to exit from instance...");

    bool result = m_session->GetPlayer()->exitInstance();
    if (!result)
        redSystemMessage(m_session, "Entry points not found.");
    else
        greenSystemMessage(m_session, "Removal successful.");

    return true;
}

//.instance info
bool ChatCommandHandler::HandleGetInstanceInfoCommand(const char* args, WorldSession* m_session)
{
    Player* plr = m_session->GetPlayer();
    if (plr == nullptr)
        return false;

    bool userInput = true;
    uint32_t instanceId = (args ? atoi(args) : 0);
    if (instanceId == 0)
    {
        userInput = false;
        instanceId = plr->GetInstanceID();
        if (instanceId == 0)
            return false;
    }

    InstanceMap* instance = sMapMgr.findInstanceMap(instanceId);
    if (instance == nullptr)
    {
        if (userInput)
        {
            redSystemMessage(m_session, "Instance with id {} not found.", instanceId);
            return true;
        }
        return false;
    }

    InstanceSaved* save = sInstanceMgr.getInstanceSave(instanceId);

    std::stringstream ss;
    ss << "Instance ID: " << MSG_COLOR_CYAN << instance->getInstanceId() << "|r (" << MSG_COLOR_CYAN;
    if (instance->getBaseMap()->getMapInfo() == nullptr)
        ss << instance->getBaseMap()->getMapId();
    else
        ss << instance->getBaseMap()->getMapInfo()->name;
    ss << "|r)\n";
    ss << "Persistent: " << MSG_COLOR_CYAN << (save->canReset() ? "No" : "Yes") << "|r\n";
    if (instance->getBaseMap()->getMapInfo() != nullptr)
    {
        ss << "Type: " << MSG_COLOR_CYAN << GetMapTypeString(static_cast<uint8_t>(instance->getBaseMap()->getMapInfo()->type)) << "|r";

        if (instance->getBaseMap()->getMapInfo()->isMultimodeDungeon())
        {
            ss << " (" << MSG_COLOR_CYAN << GetDifficultyString(instance->getDifficulty()) << "|r)";
        }

        if (instance->getBaseMap()->isRaid())
        {
            ss << " (" << MSG_COLOR_CYAN << GetRaidDifficultyString(instance->getDifficulty()) << "|r)";
        }

        ss << "\n";
    }
    //ss << "Created: " << MSG_COLOR_CYAN << Util::GetDateTimeStringFromTimeStamp(0) << "|r\n";
    if (save->getResetTime() != 0)
        ss << "Expires: " << MSG_COLOR_CYAN << Util::GetDateTimeStringFromTimeStamp((uint32_t)save->getResetTime()) << "|r\n";

    if (instance == nullptr)
    {
        ss << "Status: " << MSG_COLOR_LIGHTRED << "Shut Down|r\n";
    }
    else if (!instance->hasPlayers())
    {
        /*ss << "Status: " << MSG_COLOR_LIGHTRED << "Idle|r";
        if (instance->m_mapMgr->InactiveMoveTime && !instance->m_mapMgr->GetMapInfo()->isNonInstanceMap())
            ss << " (" << MSG_COLOR_CYAN << "Shutdown in " << MSG_COLOR_LIGHTRED << (((long)instance->m_mapMgr->InactiveMoveTime - UNIXTIME) / 60) << MSG_COLOR_CYAN << " minutes|r)";
        ss << "\n";*/
    }
    else
    {
        ss << "Status: " << MSG_COLOR_GREEN << "In use|r (" << MSG_COLOR_GREEN << instance->getPlayerCount() << MSG_COLOR_CYAN << " players inside|r)\n";

    }
    SendMultilineMessage(m_session, ss.str().c_str());

    if (instance != nullptr && instance->getScript() != nullptr)
        plr->displayDataStateList();
    else
        plr->broadcastMessage("NO INSTANCE SCRIPT FOUND NO BOSS DATA AVAILABLE");

    return true;
}

//.instance reset
bool ChatCommandHandler::HandleResetInstanceCommand(const char* args, WorldSession* m_session)
{
    uint32_t instanceId;
    int argc = 1;
    char* playername = nullptr;
    char* guidString = (char*)args;

    // Parse arguments
    char* space = (char*)strchr(args, ' ');
    if (space)
    {
        *space = '\0';
        playername = space + 1;
        argc = 2;
    }

    instanceId = atoi(guidString);
    if (!instanceId)
    {
        redSystemMessage(m_session, "You must specify an instance id.");
        return true;
    }


    Player* plr;

    if (argc == 1)
        plr = GetSelectedPlayer(m_session, true, true);
    else
        plr = sObjectMgr.getPlayer(playername, false);

    if (!plr)
    {
        redSystemMessage(m_session, "Player not found");
        return true;
    }

    InstanceMap* instance = sMapMgr.findInstanceMap(instanceId);
    if (instance == nullptr)
    {
        redSystemMessage(m_session, "There's no instance with id {}.", instanceId);
        return true;
    }

    if (instance && instance->hasPlayers())
    {
        redSystemMessage(m_session, "Failed to reset non-persistent instance with id {}, due to player still inside.", instanceId);
        return true;
    }

    instance->reset(INSTANCE_RESET_GLOBAL);

    // tell player the instance was reset
    SmsgInstanceReset managedPacket(instance->getBaseMap()->getMapId());
    plr->getSession()->sendManagedPacket(managedPacket);

    redSystemMessage(m_session, "Used reset instance command on {}, instance {} is not available.", plr->getName(), instanceId);
    sGMLog.writefromsession(m_session, "Used reset instance command on {}, instance {}.", plr->getName(), instanceId);
    return true;
}

//.instance resetall
bool ChatCommandHandler::HandleResetAllInstancesCommand(const char* args, WorldSession* m_session)
{
    bool is_name_set = false;
    Player* player;

    if (*args)
        is_name_set = true;

    if (is_name_set)
    {
        player = sObjectMgr.getPlayer(args, false);
        if (player == nullptr)
        {
            redSystemMessage(m_session, "Player {} is not online or does not exist!", args);
            return true;
        }
    }
    else
    {
        player = GetSelectedPlayer(m_session, true);
        if (player == nullptr)
            return true;
    }

    systemMessage(m_session, "Trying to reset all instances of player {}...", player->getName());
    player->resetInstances(INSTANCE_RESET_ALL, false);
    systemMessage(m_session, "...done");

    sGMLog.writefromsession(m_session, "Used reset all instances command on {}.", player->getName());
    return true;
}

//.instance shutdown
bool ChatCommandHandler::HandleShutdownInstanceCommand(const char* args, WorldSession* m_session)
{
    uint32_t instanceId = (args ? atoi(args) : 0);
    if (instanceId == 0)
        return false;

    InstanceMap* instance = sMapMgr.findInstanceMap(instanceId);
    if (instance == nullptr)
    {
        redSystemMessage(m_session, "There's no instance with id {}.", instanceId);
        return true;
    }

    if (instance->isUnloadPending())
    {
        redSystemMessage(m_session, "Instance with id {} already shut down.", instanceId);
        return true;
    }

    systemMessage(m_session, "Attempting to shutdown instance with id {}...", instanceId);

    // Remove all Players
    instance->removeAllPlayers();
    instance->setUnloadPending(true);

    systemMessage(m_session, "...done");

    sGMLog.writefromsession(m_session, "Used shutdown instance command on instance {}.", instanceId);
    return true;
}

//.instance showtimers
bool ChatCommandHandler::HandleShowTimersCommand(const char* /*args*/, WorldSession* m_session)
{
    Player* player = m_session->GetPlayer();
    if (player == nullptr)
        return true;

    player->displayTimerList();

    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////
// World Layering

//.layer info
bool ChatCommandHandler::HandleLayerInfoCommand(const char* /*args*/, WorldSession* m_session)
{
    Player* player = m_session->GetPlayer();
    if (player == nullptr || !player->IsInWorld())
        return true;

    const uint32_t mapId = player->GetMapId();

    if (!sLayerMgr.isEnabled())
    {
        systemMessage(m_session, "World Layering is disabled (world.conf, Layering Enabled).");
        return true;
    }

    if (!sLayerMgr.isLayeredMap(mapId) || player->getWorldMap()->getBaseMap()->isInstanceableMap())
    {
        systemMessage(m_session, "Map {} is not layered.", mapId);
        return true;
    }

    const auto layers = sLayerMgr.getLayers(mapId);
    const uint32_t layerId = static_cast<uint32_t>(player->GetInstanceID());

    uint32_t number = 0;
    uint32_t population = 0;
    for (size_t i = 0; i < layers.size(); ++i)
    {
        if (layers[i].layerId == layerId)
        {
            number = static_cast<uint32_t>(i + 1);
            population = layers[i].playerCount;
            break;
        }
    }

    greenSystemMessage(m_session, "Map {}: layer {} of {} (id {}), {} of {} players.", mapId, number, layers.size(), layerId,
        population, sLayerMgr.getMaxPlayersPerLayer());
    return true;
}

//.layer list
bool ChatCommandHandler::HandleLayerListCommand(const char* args, WorldSession* m_session)
{
    Player* player = m_session->GetPlayer();
    if (player == nullptr)
        return true;

    const uint32_t mapId = (args && *args) ? static_cast<uint32_t>(atoi(args)) : player->GetMapId();

    if (!sLayerMgr.isLayeredMap(mapId))
    {
        systemMessage(m_session, "Map {} is not layered{}.", mapId, sLayerMgr.isEnabled() ? "" : " (World Layering is disabled)");
        return true;
    }

    const auto layers = sLayerMgr.getLayers(mapId);
    greenSystemMessage(m_session, "Map {} has {} layer(s), {} to {} players each:", mapId, layers.size(),
        sLayerMgr.getMinPlayersPerLayer(), sLayerMgr.getMaxPlayersPerLayer());

    for (size_t i = 0; i < layers.size(); ++i)
        systemMessage(m_session, "  layer {} (id {}): {} players", i + 1, layers[i].layerId, layers[i].playerCount);

    return true;
}

//.layer join
bool ChatCommandHandler::HandleLayerJoinCommand(const char* args, WorldSession* m_session)
{
    Player* player = m_session->GetPlayer();
    if (player == nullptr || !player->IsInWorld())
        return true;

    const uint32_t number = (args ? static_cast<uint32_t>(atoi(args)) : 0);
    if (number == 0)
        return false;

    const uint32_t mapId = player->GetMapId();
    if (!sLayerMgr.isLayeredMap(mapId) || player->getWorldMap()->getBaseMap()->isInstanceableMap())
    {
        redSystemMessage(m_session, "Map {} is not layered.", mapId);
        return true;
    }

    const auto layers = sLayerMgr.getLayers(mapId);
    if (number > layers.size())
    {
        redSystemMessage(m_session, "Map {} has only {} layer(s).", mapId, layers.size());
        return true;
    }

    const uint32_t layerId = layers[number - 1].layerId;
    if (layerId == static_cast<uint32_t>(player->GetInstanceID()))
    {
        systemMessage(m_session, "You are already on layer {}.", number);
        return true;
    }

    if (!sMapMgr.migratePlayerToLayer(player, layerId))
    {
        redSystemMessage(m_session, "You can not change the layer right now (combat, taxi, transport, vehicle, duel or dead).");
        return true;
    }

    sGMLog.writefromsession(m_session, "Used layer join command, map {} layer {} (id {}).", mapId, number, layerId);
    return true;
}

//.layer create
bool ChatCommandHandler::HandleLayerCreateCommand(const char* /*args*/, WorldSession* m_session)
{
    Player* player = m_session->GetPlayer();
    if (player == nullptr || !player->IsInWorld())
        return true;

    const uint32_t mapId = player->GetMapId();
    if (!sLayerMgr.isLayeredMap(mapId) || player->getWorldMap()->getBaseMap()->isInstanceableMap())
    {
        redSystemMessage(m_session, "Map {} is not layered{}.", mapId, sLayerMgr.isEnabled() ? "" : " (World Layering is disabled)");
        return true;
    }

    const WorldMap* layer = sMapMgr.createLayerForTest(mapId);
    if (layer == nullptr)
    {
        redSystemMessage(m_session, "The layer could not be created.");
        return true;
    }

    const auto layers = sLayerMgr.getLayers(mapId);
    greenSystemMessage(m_session, "Created layer {} (id {}) of map {}. Use .layer join {} - an empty layer is removed by the next merge sweep.",
        layers.size(), layer->getInstanceId(), mapId, layers.size());

    sGMLog.writefromsession(m_session, "Used layer create command, map {} layer id {}.", mapId, layer->getInstanceId());
    return true;
}

//.layer merge
bool ChatCommandHandler::HandleLayerMergeCommand(const char* /*args*/, WorldSession* m_session)
{
    if (!sLayerMgr.isEnabled())
    {
        redSystemMessage(m_session, "World Layering is disabled.");
        return true;
    }

    sMapMgr.runLayerMergeSweep();
    greenSystemMessage(m_session, "Merge sweep done: empty layers are removed, at most one thin layer is being merged. See .layer list.");

    sGMLog.writefromsession(m_session, "Used layer merge command.");
    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Map Partitioning

//.partition status
bool ChatCommandHandler::HandlePartitionStatusCommand(const char* /*args*/, WorldSession* m_session)
{
    Player* player = m_session->GetPlayer();
    if (player == nullptr || !player->IsInWorld())
        return true;

    if (!sMapPartitioning.isEnabled())
    {
        systemMessage(m_session, "Map Partitioning is disabled (world.conf, Partitioning Enabled).");
        return true;
    }

    const WorldMap* map = player->getWorldMap();
    const uint32_t mapId = player->GetMapId();

    if (!map->isPartitioned())
    {
        systemMessage(m_session, "Map {} is not listed in Partitioning MapIds (instances and battlegrounds are never partitioned).", mapId);
        return true;
    }

    const int tileGrids = sMapPartitioning.getTileGrids();
    greenSystemMessage(m_session, "Map {} (instance {}): tiles of {}x{} grids, {} worker threads plus the map thread, {} players on the map.",
        mapId, map->getInstanceId(), tileGrids, tileGrids, sPartitionWorkers.getThreadCount(), map->getPlayerCount());

    const MapPartitioning::FanoutStats& stats = map->getPartitionStats();
    if (stats.updates == 0)
    {
        systemMessage(m_session, "No creature update ran on the workers in the last 5 seconds: fewer than {} players, all creatures on one tile, or the map has a script.",
            sMapPartitioning.getMinPopulation());
        return true;
    }

    const double updates = static_cast<double>(stats.updates);
    const double creatures = static_cast<double>(std::max<uint64_t>(1, stats.creatures));
    systemMessage(m_session, "Last 5 seconds: {} creature updates of {:.0f} creatures on {:.1f} tiles (largest tile {} creatures).",
        stats.updates, static_cast<double>(stats.creatures) / updates, static_cast<double>(stats.tasks) / updates, stats.largestTask);
    systemMessage(m_session, "Updated on the workers: {:.1f}%, left to the map thread: {:.1f}%.",
        100.0 * static_cast<double>(stats.parallel) / creatures, 100.0 * static_cast<double>(stats.serial) / creatures);

    // the run time of all tasks added up is what one thread would have needed for them (a little
    // less, the tasks wait for each other at the lock of the map structure)
    const double wallMs = static_cast<double>(stats.wallMicros) / 1000.0 / updates;
    const double workMs = static_cast<double>(stats.taskMicros + stats.serialMicros) / 1000.0 / updates;
    systemMessage(m_session, "Time per creature update: {:.2f} ms. Work in it: {:.2f} ms ({:.2f} ms of that by the map thread afterwards). Estimated gain: {:.1f}x.",
        wallMs, workMs, static_cast<double>(stats.serialMicros) / 1000.0 / updates, wallMs > 0.0 ? workMs / wallMs : 1.0);
    systemMessage(m_session, "Slowest tile of each colour added up: {:.2f} ms (more worker threads cannot get below this).",
        static_cast<double>(stats.criticalMicros) / 1000.0 / updates);

    if (stats.clippedQueries != 0 || stats.deferredMoves != 0)
    {
        systemMessage(m_session, "Reached outside of their tile: {} range searches were cut short, {} moves were applied by the map thread.",
            stats.clippedQueries, stats.deferredMoves);
    }

    return true;
}
