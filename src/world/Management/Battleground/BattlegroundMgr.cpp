/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Management/Battleground/Battleground.hpp"
#include "Management/Battleground/BattlegroundMgr.hpp"
#include "Management/Arenas.hpp"
#include "Management/ArenaTeam.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Logging/Logger.hpp"
#include "Management/Group.h"
#include "Management/ObjectMgr.hpp"
#include "Map/Maps/BattleGroundMap.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Server/EventMgr.h"
#include "Server/World.h"
#include "Server/WorldSession.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/Packets/SmsgArenaError.h"
#include "Server/Packets/SmsgBattlefieldList.h"
#include "Server/Packets/SmsgBattlefieldStatusFailed.h"
#include "Server/Packets/SmsgGroupJoinedBattleground.h"
#include "Server/Packets/SmsgBattlefieldStatus.h"
#include "Storage/WorldStrings.h"
#include "Utilities/Random.hpp"
#include "Utilities/Util.hpp"

using namespace AscEmu::Packets;

BattlegroundManager& BattlegroundManager::getInstance()
{
    static BattlegroundManager mInstance;
    return mInstance;
}

void BattlegroundManager::initialize()
{
    m_holder = sEventMgr.GetEventHolder(WORLD_INSTANCE);

    sEventMgr.AddEvent(this, &BattlegroundManager::eventQueueUpdate, EVENT_BATTLEGROUND_QUEUE_UPDATE, 15000, 0, 0);

    m_instances.clear();
}

void BattlegroundManager::registerBgFactory(uint32_t map, BattlegroundFactoryMethod method)
{
    const auto bgFactory = m_bgFactories.find(map);
    if (bgFactory != m_bgFactories.end())
        return;

    m_bgFactories[map] = method;
}

void BattlegroundManager::registerArenaFactory(uint32_t map, ArenaFactoryMethod method)
{
    const auto itr = std::find(m_arenaMaps.begin(), m_arenaMaps.end(), map);
    if (itr != m_arenaMaps.end())
        return;

    m_arenaMaps.push_back(map);
    m_arenaFactories.push_back(method);
}

void BattlegroundManager::registerMapForBgType(uint32_t type, uint32_t map)
{
    const auto itr = m_bgMaps.find(type);
    if (itr != m_bgMaps.end())
        return;

    m_bgMaps[type] = map;
}

uint32_t BattlegroundManager::getBattlegroundTypeForMap(uint32_t mapId) const noexcept
{
    for (const auto& [type, map] : m_bgMaps)
        if (map == mapId)
            return type;

    return 0;
}

uint32_t BattlegroundManager::getMapForBattlegroundType(uint32_t bgType) const noexcept
{
    const auto itr = m_bgMaps.find(bgType);
    return itr != m_bgMaps.cend() ? itr->second : 0;
}

// the 1.x client counts the level brackets from the lowest level of the battleground
static uint8_t getClassicLevelBracket(Player const* player, uint32_t battlegroundType)
{
    uint32_t lowestLevel = 10;
    if (battlegroundType == BattlegroundDef::TYPE_ALTERAC_VALLEY)
        lowestLevel = 51;
    else if (battlegroundType == BattlegroundDef::TYPE_ARATHI_BASIN)
        lowestLevel = 20;

    const uint32_t level = player->getLevel();
    return level > lowestLevel ? static_cast<uint8_t>((level - lowestLevel) / 10) : uint8_t(0);
}

void BattlegroundManager::handleBattlegroundListPacket(WoWGuid& wowGuid, WorldSession* session, uint32_t battlegroundType, uint8_t from)
{
    // from Cata on the client requests the list right after login, its standard addons need 5 seconds
    const bool levelGroups = WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata);
    if (levelGroups && session->m_currMsTime - session->m_loginTime < 5 * 1000)
        return;

    if (!isValidBattlegroundType(battlegroundType))
        return;

    SmsgBattlefieldList managedPacket;
    managedPacket.playerGuid = session->GetPlayer()->getGuid();
    managedPacket.guid = wowGuid;
    managedPacket.from = from;
    managedPacket.battlegroundType = battlegroundType;
    managedPacket.mapId = getMapForBattlegroundType(battlegroundType);
    managedPacket.levelBracket = getClassicLevelBracket(session->GetPlayer(), battlegroundType);
    managedPacket.minLevel = 10;
    managedPacket.maxLevel = static_cast<uint8_t>(worldConfig.player.playerLevelCap);

    if (battlegroundType == BattlegroundDef::TYPE_RANDOM)
    {
        managedPacket.hasWonRbgToday = session->GetPlayer()->hasWonRbgToday();
        uint32_t arenaPointsForLosing;

        session->GetPlayer()->fillRandomBattlegroundReward(true, managedPacket.honorPointsForWinning, managedPacket.arenaPointsForWinning);
        session->GetPlayer()->fillRandomBattlegroundReward(false, managedPacket.honorPointsForLosing, arenaPointsForLosing);
    }

    // up to WotLK arenas have no instance list, from Cata on the list is bound to the level group
    if (levelGroups || !Battleground::isTypeArena(battlegroundType))
    {
        std::lock_guard instanceLock(m_instanceLock);
        for (auto itr : m_instances[battlegroundType])
        {
            if (!itr.second->CanPlayerJoin(session->GetPlayer(), battlegroundType) || itr.second->hasEnded())
                continue;

            if (levelGroups && session->GetPlayer()->getLevelGrouping() != itr.second->getLevelGroup())
                continue;

            managedPacket.bgInstanceIds.push_back(itr.first);
        }
    }

    session->sendManagedPacket(managedPacket);
}

void BattlegroundManager::handleBattlegroundJoin(WorldSession* session, uint32_t bgType, uint32_t instanceId, bool asGroup)
{
    Player* plr = session->GetPlayer();
    const uint32_t pguid = plr->getGuidLow();
    const uint32_t lgroup = plr->getLevelGrouping();

    if (bgType == BattlegroundDef::TYPE_RANDOM)
        plr->setIsQueuedForRbg(true);
    else
        plr->setIsQueuedForRbg(false);

    if (!isValidBattlegroundType(bgType))
    {
        // 6.x+ clients pick from their own battleground list, an entry the server has no map for is no cheat
        if (session->getClientProtocol().expansion >= WoW::Expansion::_WoD)
        {
            session->systemMessage("This battleground is not available.");
            return;
        }

        sCheatLog.writefromsession(session, "Attempted to join invalid battleground type: {}.", bgType);
        plr->softDisconnect();
        return;
    }

    if (instanceId)
    {
        // We haven't picked the first instance. This means we've specified an instance to join
        std::lock_guard instanceLock(m_instanceLock);

        const auto itr = m_instances[bgType].find(instanceId);
        if (itr == m_instances[bgType].end())
        {
            session->systemMessage(session->localizedWorldSrv(SS_JOIN_INVALID_INSTANCE));
            return;
        }
    }

    if (asGroup)
    {
        handleBattlegroundGroupJoin(session, bgType, instanceId);
        return;
    }

    // Queue him!
    std::lock_guard queueLock(m_queueLock);
    m_queuedPlayers[bgType][lgroup].push_back(pguid);
    sLogger.info("BattlegroundManager : Player {} is now in battleground queue for instance {}", session->GetPlayer()->getGuidLow(), instanceId + 1);

    plr->setIsQueuedForBg(true);
    plr->setQueuedBgInstanceId(instanceId);
    plr->setBgQueueType(bgType);

    plr->setBGEntryPoint(plr->GetPositionX(), plr->GetPositionY(), plr->GetPositionZ(), plr->GetOrientation(), plr->GetMapId(), plr->GetInstanceID());

    sendBattlefieldStatus(plr, BattlegroundDef::STATUS_INQUEUE, bgType, instanceId, 0, m_bgMaps[bgType], 0);
}

void ErasePlayerFromList(uint32_t guid, std::list<uint32_t>* l)
{
    for (auto itr = l->begin(); itr != l->end(); ++itr)
    {
        if (*itr == guid)
        {
            l->erase(itr);
            return;
        }
    }
}

uint8_t GetBattlegroundCaption(BattlegroundDef::Types bgType)
{
    switch (bgType)
    {
        case BattlegroundDef::TYPE_ALTERAC_VALLEY:
            return 38;
        case BattlegroundDef::TYPE_WARSONG_GULCH:
            return 39;
        case BattlegroundDef::TYPE_ARATHI_BASIN:
            return 40;
        case BattlegroundDef::TYPE_ARENA_2V2:
            return 41;
        case BattlegroundDef::TYPE_ARENA_3V3:
            return 42;
        case BattlegroundDef::TYPE_ARENA_5V5:
            return 43;
        case BattlegroundDef::TYPE_EYE_OF_THE_STORM:
            return 44;
        case BattlegroundDef::TYPE_STRAND_OF_THE_ANCIENT:
            return 34;
        default:
            return 45;
    }
}

void BattlegroundManager::handleGetBattlegroundQueueCommand(WorldSession* session)
{
    std::stringstream ss;

    std::lock_guard queueLock(m_queueLock);

    bool foundSomething = false;

    for (const auto& [_bgType, levelGroups] : m_queuedPlayers)
    {
        for (uint8_t _levelGroup = 0; _levelGroup < BattlegroundDef::MAX_LEVEL_GROUP; ++_levelGroup)
        {
            const auto& playerQueue = levelGroups[_levelGroup];
            if (playerQueue.empty())
                continue;

            foundSomething = true;

            ss << session->localizedWorldSrv(GetBattlegroundCaption(static_cast<BattlegroundDef::Types>(_bgType)));

            ss << " (<" << ((_levelGroup + 1) * 10) << ")";

            ss << ": " << static_cast<uint32_t>(playerQueue.size()) << " players queued";

            if (!Battleground::isTypeArena(_bgType))
            {
                int ally = 0, horde = 0;

                for (const uint32_t playerGuid : playerQueue)
                {
                    Player* plr = sObjectMgr.getPlayer(playerGuid);
                    if (!plr || plr->getLevelGrouping() != _levelGroup)
                        continue;

                    if (plr->isTeamAlliance())
                        ally++;
                    else
                        horde++;
                }

                ss << " (Alliance: " << ally << " Horde: " << horde;

                if (static_cast<int>(playerQueue.size()) > ally + horde)
                    ss << " Unknown: " << static_cast<int>(playerQueue.size()) - ally - horde;

                ss << ")";
            }

            session->systemMessage(ss.str().c_str());
            ss.str("");
            ss.clear();
        }
    }

    for (const auto& [_bgType, groupQueue] : m_queuedGroups)
    {
        if (!Battleground::isTypeArena(_bgType) || groupQueue.empty())
            continue;

        foundSomething = true;

        ss << session->localizedWorldSrv(GetBattlegroundCaption(static_cast<BattlegroundDef::Types>(_bgType))) << " (rated): ";
        ss << static_cast<uint32_t>(groupQueue.size()) << " groups queued";

        session->systemMessage(ss.str().c_str());
        ss.str("");
        ss.clear();
    }

    if (!foundSomething)
        session->systemMessage("There's nobody queued.");
}

void BattlegroundManager::eventQueueUpdate()
{
    this->eventQueueUpdate(false);
}

uint32_t BattlegroundManager::getArenaGroupQInfo(Group* group, uint32_t type, uint32_t* averageRating)
{
    uint32_t count = 0;
    uint32_t rating = 0;

    if (group == nullptr || group->GetLeader() == nullptr)
        return 0;

    Player* leader = sObjectMgr.getPlayer(group->GetLeader()->guid);
    if (leader == nullptr)
        return 0;

    uint8_t arenaSlot = 0;
    switch (type)
    {
        case BattlegroundDef::TYPE_ARENA_2V2:
            arenaSlot = 0;
            break;
        case BattlegroundDef::TYPE_ARENA_3V3:
            arenaSlot = 1;
            break;
        case BattlegroundDef::TYPE_ARENA_5V5:
            arenaSlot = 2;
            break;
        default:
            return 0;
    }

    const auto arenaTeam = leader->getArenaTeam(arenaSlot);
    if (arenaTeam == nullptr)
        return 0;

    for (const auto groupMember : group->GetSubGroup(0)->getGroupMembers())
    {
        if (Player* member = sObjectMgr.getPlayer(groupMember->guid))
        {
            if (arenaTeam == member->getArenaTeam(arenaSlot))
            {
                if (const auto arenaTeamMember = arenaTeam->getMemberByGuid(member->getGuidLow()))
                {
                    rating += arenaTeamMember->PersonalRating;
                    count++;
                }
            }
        }
    }

    *averageRating = count > 0 ? rating / count : 0;

    return arenaTeam->m_id;
}

void BattlegroundManager::addGroupToArena(Battleground* battleground, Group* group, uint32_t team)
{
    if (group == nullptr || group->GetLeader() == nullptr)
        return;

    Player* playerLeader = sObjectMgr.getPlayer(group->GetLeader()->guid);
    if (playerLeader == nullptr)
        return;

    const auto arenaTeam = playerLeader->getArenaTeam(static_cast<uint8_t>(battleground->getType() - BattlegroundDef::TYPE_ARENA_2V2));
    if (arenaTeam == nullptr)
        return;

    for (const auto groupMember : group->GetSubGroup(0)->getGroupMembers())
    {
        playerLeader = sObjectMgr.getPlayer(groupMember->guid);
        if (playerLeader && arenaTeam == playerLeader->getArenaTeam(static_cast<uint8_t>(battleground->getType() - BattlegroundDef::TYPE_ARENA_2V2)))
        {
            if (battleground->hasFreeSlots(team, battleground->getType()))
            {
                battleground->addPlayer(playerLeader, team);
                playerLeader->setTeam(team);
            }
        }
    }
}

int BattlegroundManager::createArenaType(uint32_t type, Group* group1, Group* group2)
{
    const uint32_t maxLevelGroup = Player::getLevelGrouping(worldConfig.player.playerLevelCap);
    const auto arena = dynamic_cast<Arena*>(createInstance(type, maxLevelGroup));

    if (arena == nullptr)
    {
        sLogger.failure("{} ({}): Couldn't create Arena Instance", __FILE__, __LINE__);
        return -1;
    }

    arena->rated_match = true;

    addGroupToArena(arena, group1, TEAM_ALLIANCE);
    addGroupToArena(arena, group2, TEAM_HORDE);

    return 0;
}

void BattlegroundManager::addPlayerToBg(Battleground* battleground, std::deque<uint32_t> *playerVec, uint32_t type, uint32_t levelGroup)
{
    const uint32_t playerGuid = *playerVec->begin();
    playerVec->pop_front();

    if (Player* player = sObjectMgr.getPlayer(playerGuid))
    {
        if (battleground->CanPlayerJoin(player, battleground->getType()))
        {
            battleground->addPlayer(player, player->getTeam());
            ErasePlayerFromList(player->getGuidLow(), &m_queuedPlayers[type][levelGroup]);
        }
        else
        {
            // Put again the player in the queue
            playerVec->push_back(playerGuid);
        }
    }
    else
    {
        ErasePlayerFromList(playerGuid, &m_queuedPlayers[type][levelGroup]);
    }
}

void BattlegroundManager::addPlayerToBgTeam(Battleground* battleground, std::deque<uint32_t> *playerVec, uint32_t type, uint32_t levelGroup, uint32_t team)
{
    if (battleground->hasFreeSlots(team, battleground->getType()))
    {
        const uint32_t playerGuid = *playerVec->begin();
        playerVec->pop_front();

        if (Player* player = sObjectMgr.getPlayer(playerGuid))
        {
            player->setBgTeam(team);
            battleground->addPlayer(player, team);
        }
        ErasePlayerFromList(playerGuid, &m_queuedPlayers[type][levelGroup]);
    }
}

void BattlegroundManager::eventQueueUpdate(bool forceStart)
{
    std::deque<uint32_t> tempPlayerVec[2];

    Player* player;
    Battleground* battleground;

    std::list<uint32_t>::iterator it3, it4;
    std::map<uint32_t, Battleground*>::iterator iitr;

    Arena* arena;

    int32_t team;
    uint32_t playerGuid;
    uint32_t factionMap[MAX_PLAYER_TEAMS];
    uint32_t count;

    std::queue<uint32_t> teams[MAX_PLAYER_TEAMS];

    std::lock_guard queueLock(m_queueLock);
    std::unique_lock instanceLock(m_instanceLock);

    for (auto& [_bgType, levelGroups] : m_queuedPlayers)
    {
        for (uint8_t _levelGroup = 0; _levelGroup < BattlegroundDef::MAX_LEVEL_GROUP; ++_levelGroup)
        {
            auto& queuedPlayers = levelGroups[_levelGroup];
            if (queuedPlayers.empty())
                continue;

            tempPlayerVec[0].clear();
            tempPlayerVec[1].clear();

            // We try to add the players who queued for a specific Bg/Arena instance to
            // the Bg/Arena where they queued to, and add the rest to another list
            for (it3 = queuedPlayers.begin(); it3 != queuedPlayers.end();)
            {
                it4 = it3++;
                playerGuid = *it4;
                player = sObjectMgr.getPlayer(playerGuid);

                // Player has left the game or switched level group since queuing (by leveling for example)
                if (!player || player->getLevelGrouping() != _levelGroup)
                {
                    queuedPlayers.erase(it4);
                    continue;
                }

                // queued to a specific instance id?
                if (player->hasQueuedBgInstanceId())
                {
                    battleground = nullptr;
                    if (const auto instMapIt = m_instances.find(_bgType); instMapIt != m_instances.end())
                    {
                        iitr = instMapIt->second.find(player->getQueuedBgInstanceId());
                        if (iitr != instMapIt->second.end())
                            battleground = iitr->second;
                    }

                    if (battleground == nullptr)
                    {
                        // queue no longer valid, since instance has closed since queuing
                        player->getSession()->systemMessage(fmt::runtime(player->getSession()->localizedWorldSrv(SS_QUEUE_BG_INSTANCE_ID_NO_VALID_DELETED)), player->getQueuedBgInstanceId());
                        player->setIsQueuedForBg(false);
                        player->setBgQueueType(0);
                        player->setQueuedBgInstanceId(0);
                        queuedPlayers.erase(it4);
                        continue;
                    }

                    // can we join the specified Bg instance?
                    if (battleground->CanPlayerJoin(player, battleground->getType()))
                    {
                        battleground->addPlayer(player, player->getTeam());
                        queuedPlayers.erase(it4);
                    }
                }
                else
                {
                    if (Battleground::isTypeArena(_bgType))
                        tempPlayerVec[player->getTeam()].push_back(playerGuid);
                    else if (!player->hasAurasWithId(BattlegroundDef::DESERTER))
                        tempPlayerVec[player->getTeam()].push_back(playerGuid);
                }
            }

            /// Now that we have a list of players who didn't queue for a specific instance
            /// try to add them to a Bg/Arena that is already under way
            std::vector<uint32_t> tryJoinVec;
            if (_bgType == BattlegroundDef::TYPE_RANDOM)
                tryJoinVec = m_avalibleInRandom;
            else
                tryJoinVec.push_back(_bgType);

            for (unsigned int tmpJoinBgType : tryJoinVec)
            {
                const auto instMapIt = m_instances.find(tmpJoinBgType);
                if (instMapIt == m_instances.end())
                    continue;

                for (iitr = instMapIt->second.begin(); iitr != instMapIt->second.end(); ++iitr)
                {
                    if (iitr->second->hasEnded() || iitr->second->getLevelGroup() != _levelGroup)
                        continue;

                    if (Battleground::isTypeArena(_bgType))
                    {
                        arena = dynamic_cast<Arena*>(iitr->second);
                        if (arena->Rated())
                            continue;

                        factionMap[0] = arena->GetTeamFaction(0);
                        factionMap[1] = arena->GetTeamFaction(1);

                        team = arena->GetFreeTeam();
                        while (team >= 0 && !tempPlayerVec[factionMap[team]].empty())
                        {
                            playerGuid = *tempPlayerVec[factionMap[team]].begin();
                            tempPlayerVec[factionMap[team]].pop_front();
                            player = sObjectMgr.getPlayer(playerGuid);
                            if (player)
                            {
                                player->setBgTeam(team);
                                arena->addPlayer(player, team);
                                team = arena->GetFreeTeam();
                            }
                            ErasePlayerFromList(playerGuid, &queuedPlayers);
                        }
                    }
                    else
                    {
                        battleground = iitr->second;
                        int size = static_cast<int>(std::min(tempPlayerVec[0].size(), tempPlayerVec[1].size()));
                        for (int counter = 0; counter < size && battleground->isFull() == false; counter++)
                        {
                            addPlayerToBgTeam(battleground, &tempPlayerVec[0], _bgType, _levelGroup, 0);
                            addPlayerToBgTeam(battleground, &tempPlayerVec[1], _bgType, _levelGroup, 1);
                        }

                        while (!tempPlayerVec[0].empty() && battleground->hasFreeSlots(0, battleground->getType()))
                            addPlayerToBgTeam(battleground, &tempPlayerVec[0], _bgType, _levelGroup, 0);

                        while (!tempPlayerVec[1].empty() && battleground->hasFreeSlots(1, battleground->getType()))
                            addPlayerToBgTeam(battleground, &tempPlayerVec[1], _bgType, _levelGroup, 1);
                    }
                }
            }

            // Now that we added everyone we could to a running Bg/Arena
            // We shall see if we can start a new one!
            if (Battleground::isTypeArena(_bgType))
            {
                // enough players to start a round?
                uint32_t minPlayers = sBattlegroundManager.getMinimumPlayers(_bgType);
                if (!forceStart && tempPlayerVec[0].size() + tempPlayerVec[1].size() < minPlayers * 2)
                    continue;

                if (canCreateInstance(_bgType, _levelGroup))
                {
                    // createInstance() owns m_instanceLock while registering the new instance.
                    // eventQueueUpdate() already holds it, so release it to avoid recursively
                    // locking the same non-recursive mutex.
                    instanceLock.unlock();
                    arena = dynamic_cast<Arena*>(createInstance(_bgType, _levelGroup));
                    instanceLock.lock();

                    if (arena == nullptr)
                    {
                        sLogger.failure("{} ({}): Couldn't create Arena Instance", __FILE__, __LINE__);
                        return;
                    } // No alliance in the queue

                    if (tempPlayerVec[0].empty())
                    {
                        count = getMaximumPlayers(_bgType) * 2;
                        while (count > 0 && !tempPlayerVec[1].empty())
                        {
                            if (teams[0].size() > teams[1].size())
                                teams[1].push(tempPlayerVec[1].front());
                            else
                                teams[0].push(tempPlayerVec[1].front());

                            tempPlayerVec[1].pop_front();
                            count--;
                        }
                    }
                    else // No horde in the queue
                    {
                        if (tempPlayerVec[1].empty())
                        {
                            count = getMaximumPlayers(_bgType) * 2;
                            while (count > 0 && !tempPlayerVec[0].empty())
                            {
                                if (teams[0].size() > teams[1].size())
                                    teams[1].push(tempPlayerVec[0].front());
                                else
                                    teams[0].push(tempPlayerVec[0].front());

                                tempPlayerVec[0].pop_front();
                                count--;
                            }
                        }
                        else // There are both alliance and horde players in the queue
                        {
                            count = getMaximumPlayers(_bgType);
                            while (count > 0 && !tempPlayerVec[0].empty() && !tempPlayerVec[1].empty())
                            {
                                teams[0].push(tempPlayerVec[0].front());
                                teams[1].push(tempPlayerVec[1].front());
                                tempPlayerVec[0].pop_front();
                                tempPlayerVec[1].pop_front();
                                count--;
                            }
                        }
                    }

                    // Now we just need to add the players to the Arena instance
                    while (!teams[0].empty())
                    {
                        for (uint32_t localeTeam = 0; localeTeam < 2; localeTeam++)
                        {
                            playerGuid = teams[localeTeam].front();
                            teams[localeTeam].pop();

                            player = sObjectMgr.getPlayer(playerGuid);
                            if (player == nullptr)
                                continue;

                            player->setBgTeam(localeTeam);
                            arena->addPlayer(player, player->getBgTeam());
                            // remove from the main queue (painful!)
                            ErasePlayerFromList(player->getGuidLow(), &queuedPlayers);
                        }
                    }
                }
            }
            else
            {
                uint32_t bgToStart = _bgType;
                if (_bgType == BattlegroundDef::TYPE_RANDOM)
                {
                    if (!forceStart)
                    {
                        std::vector<uint32_t> bgPossible;
                        for (unsigned int tmpJoinBgType : m_avalibleInRandom)
                        {
                            uint32_t minPlayers = sBattlegroundManager.getMinimumPlayers(tmpJoinBgType);
                            if (tempPlayerVec[0].size() >= minPlayers && tempPlayerVec[1].size() >= minPlayers)
                                bgPossible.push_back(tmpJoinBgType);
                        }

                        if (!bgPossible.empty())
                        {
                            uint32_t num = Util::getRandomUInt(0, static_cast<uint32_t>(bgPossible.size() - 1));
                            bgToStart = bgPossible[num];
                        }
                    }
                    else
                    {
                        uint32_t num = Util::getRandomUInt(0, static_cast<uint32_t>(m_avalibleInRandom.size() - 1));
                        bgToStart = m_avalibleInRandom[num];
                    }
                }

                uint32_t minPlayers = sBattlegroundManager.getMinimumPlayers(bgToStart);
                const bool isNotRandom = (bgToStart != BattlegroundDef::TYPE_RANDOM);
                const bool hasEnoughPlayers = (tempPlayerVec[0].size() >= minPlayers) && (tempPlayerVec[1].size() >= minPlayers);

                if (forceStart || (hasEnoughPlayers && isNotRandom))
                {
                    if (canCreateInstance(bgToStart, _levelGroup))
                    {
                        // createInstance() registers the instance under m_instanceLock.
                        // Do not hold the same mutex while calling it.
                        instanceLock.unlock();
                        battleground = createInstance(bgToStart, _levelGroup);
                        instanceLock.lock();

                        if (battleground == nullptr)
                            return;

                        // push as many as possible in
                        if (forceStart)
                        {
                            for (uint8_t k = 0; k < 2; ++k)
                            {
                                while (!tempPlayerVec[k].empty() && battleground->hasFreeSlots(k, battleground->getType()))
                                    addPlayerToBgTeam(battleground, &tempPlayerVec[k], _bgType, _levelGroup, k);
                            }
                        }
                        else
                        {
                            int size = static_cast<int>(std::min(tempPlayerVec[0].size(), tempPlayerVec[1].size()));
                            for (int counter = 0; counter < size && battleground->isFull() == false; counter++)
                            {
                                addPlayerToBgTeam(battleground, &tempPlayerVec[0], _bgType, _levelGroup, 0);
                                addPlayerToBgTeam(battleground, &tempPlayerVec[1], _bgType, _levelGroup, 1);
                            }
                        }
                    }
                }
            }
        }
    }

    // Handle paired arena team joining
    Group *group1, *group2;
    uint32_t teamids[2] = {0, 0};
    uint32_t avgRating[2] = {0, 0};
    uint32_t n;
    std::list<uint32_t>::iterator itz;
    for (auto& [i, queuedGroups] : m_queuedGroups)
    {
        if (!forceStart && queuedGroups.size() < 2) // got enough to have an arena battle ;P
            continue;

        for (uint32_t j = 0; j < static_cast<uint32_t>(queuedGroups.size()); j++)
        {
            group1 = group2 = nullptr;
            n = Util::getRandomUInt(static_cast<uint32_t>(queuedGroups.size())) - 1;
            for (itz = queuedGroups.begin(); itz != queuedGroups.end() && n > 0; ++itz)
                --n;

            if (itz == queuedGroups.end())
                itz = queuedGroups.begin();

            if (itz == queuedGroups.end())
            {
                sLogger.failure("Internal error at {}:{}", __FILE__, __LINE__);
                return;
            }

            group1 = sObjectMgr.getGroupById(*itz);
            if (group1 == nullptr)
                continue;

            if (forceStart && queuedGroups.size() == 1)
            {
                if (createArenaType(i, group1, nullptr) == -1)
                    return;

                queuedGroups.remove(group1->GetID());
                continue;
            }

            teamids[0] = getArenaGroupQInfo(group1, i, &avgRating[0]);

            std::list<uint32_t> possibleGroups;
            for (itz = queuedGroups.begin(); itz != queuedGroups.end(); ++itz)
            {
                group2 = sObjectMgr.getGroupById(*itz);
                if (group2)
                {
                    teamids[1] = getArenaGroupQInfo(group2, i, &avgRating[1]);
                    uint32_t delta = abs(static_cast<int32_t>(avgRating[0]) - static_cast<int32_t>(avgRating[1]));
                    if (teamids[0] != teamids[1] && delta <= worldConfig.rate.arenaQueueDiff)
                        possibleGroups.push_back(group2->GetID());
                }
            }

            if (!possibleGroups.empty())
            {
                n = Util::getRandomUInt(static_cast<uint32_t>(possibleGroups.size())) - 1;
                for (itz = possibleGroups.begin(); itz != possibleGroups.end() && n > 0; ++itz)
                    --n;

                if (itz == possibleGroups.end())
                    itz = possibleGroups.begin();

                if (itz == possibleGroups.end())
                {
                    sLogger.failure("Internal error at {}:{}", __FILE__, __LINE__);
                    return;
                }

                group2 = sObjectMgr.getGroupById(*itz);
                if (group2)
                {
                    if (createArenaType(i, group1, group2) == -1) return;
                    queuedGroups.remove(group1->GetID());
                    queuedGroups.remove(group2->GetID());
                }
            }
        }
    }
}

void BattlegroundManager::removePlayerFromQueues(Player* player)
{
    if (!player)
        return;

    const uint32_t queueType = player->getBgQueueType();
    if (queueType != 0 && !isValidBattlegroundType(queueType))
    {
        sLogger.failure("BattlegroundManager::removePlayerFromQueues queueType {} is not valid!", queueType);
        return;
    }

    const uint32_t levelGroup = player->getLevelGrouping();
    const uint32_t playerGuid = player->getGuidLow();

    uint32_t groupId = 0;
    if (auto group = player->getGroup())
        groupId = group->GetID();

    {
        std::lock_guard queueLock(m_queueLock);

        sEventMgr.RemoveEvents(player, EVENT_BATTLEGROUND_QUEUE_UPDATE);

        if (queueType != 0 && levelGroup < BattlegroundDef::MAX_LEVEL_GROUP)
        {
            if (const auto queueMapIt = m_queuedPlayers.find(queueType); queueMapIt != m_queuedPlayers.end())
            {
                auto& queue = queueMapIt->second[levelGroup];
                for (auto itr = queue.begin(); itr != queue.end(); ++itr)
                {
                    if (*itr == playerGuid)
                    {
                        sLogger.debug(
                            "Removing player {} from queue instance {} type {}",
                            playerGuid,
                            player->getQueuedBgInstanceId(),
                            queueType);

                        queue.erase(itr);
                        break;
                    }
                }
            }
        }

        player->setIsQueuedForBg(false);
        player->setBgTeam(player->getTeam());
        player->setPendingBattleground(nullptr);
    }

    // Packet/session work does not need the queue mutex.
    sendBattlefieldStatus(player, BattlegroundDef::STATUS_NOFLAGS, 0, 0, 0, 0, 0);

    // removeGroupFromQueues() acquires m_queueLock itself. Calling it while
    // removePlayerFromQueues() owns m_queueLock causes a recursive lock and
    // std::system_error("resource deadlock would occur").
    if (groupId != 0)
    {
        sLogger.debug(
            "Player {} removed whilst in a group. Removing players group {} from queue",
            playerGuid,
            groupId);

        removeGroupFromQueues(groupId);
    }
}

void BattlegroundManager::removeGroupFromQueues(uint32_t groupId)
{
    if (auto group = sObjectMgr.getGroupById(groupId))
    {
        std::lock_guard queueLock(m_queueLock);
        for (uint32_t i = BattlegroundDef::TYPE_ARENA_2V2; i < BattlegroundDef::TYPE_ARENA_5V5 + 1; ++i)
        {
            for (std::list<uint32_t>::iterator itr = m_queuedGroups[i].begin(); itr != m_queuedGroups[i].end();)
            {
                if (*itr == groupId)
                    itr = m_queuedGroups[i].erase(itr);
                else
                    ++itr;
            }
        }

        for (const auto itr : group->GetSubGroup(0)->getGroupMembers())
            if (Player* loggedInPlayer = sObjectMgr.getPlayer(itr->guid))
                sendBattlefieldStatus(loggedInPlayer, BattlegroundDef::STATUS_NOFLAGS, 0, 0, 0, 0, 0);
    }
}

bool BattlegroundManager::canCreateInstance(uint32_t /*type*/, uint32_t /*levelGroup*/)
{
    return true;
}

// Returns the minimum number of players (Only valid for battlegrounds)
uint32_t BattlegroundManager::getMinimumPlayers(uint32_t dbcIndex)
{
    switch (dbcIndex)
    {
        case BattlegroundDef::TYPE_ALTERAC_VALLEY:
            return worldConfig.bg.minPlayerCountAlteracValley;
        case BattlegroundDef::TYPE_WARSONG_GULCH:
            return worldConfig.bg.minPlayerCountWarsongGulch;
        case BattlegroundDef::TYPE_ARATHI_BASIN:
            return worldConfig.bg.minPlayerCountArathiBasin;
        case BattlegroundDef::TYPE_EYE_OF_THE_STORM:
            return worldConfig.bg.minPlayerCountEyeOfTheStorm;
        case BattlegroundDef::TYPE_ARENA_2V2:
            return worldConfig.arena.minPlayerCount2V2;
        case BattlegroundDef::TYPE_ARENA_3V3:
            return worldConfig.arena.minPlayerCount3V3;
        case BattlegroundDef::TYPE_ARENA_5V5:
            return worldConfig.arena.minPlayerCount5V5;
        case BattlegroundDef::TYPE_STRAND_OF_THE_ANCIENT:
            return worldConfig.bg.minPlayerCountStrandOfTheAncients;
        case BattlegroundDef::TYPE_ISLE_OF_CONQUEST:
            return worldConfig.bg.minPlayerCountIsleOfConquest;
        case BattlegroundDef::TYPE_TWIN_PEAKS:
            return worldConfig.bg.minPlayerCountTwinPeaks;
        case BattlegroundDef::TYPE_BATTLE_FOR_GILNEAS_CITY:
            return worldConfig.bg.minPlayerCountBattleForGilneas;
        case BattlegroundDef::TYPE_SILVERSHARD_MINES:
            return worldConfig.bg.minPlayerCountSilvershardMines;
        case BattlegroundDef::TYPE_TEMPLE_OF_KOTMOGU:
            return worldConfig.bg.minPlayerCountTempleOfKotmogu;
        default:
            return 1;
    }
}

// Returns the maximum number of players (Only valid for battlegrounds)
uint32_t BattlegroundManager::getMaximumPlayers(uint32_t dbcIndex)
{
    switch (dbcIndex)
    {
        case BattlegroundDef::TYPE_ALTERAC_VALLEY:
            return worldConfig.bg.maxPlayerCountAlteracValley;
        case BattlegroundDef::TYPE_WARSONG_GULCH:
            return worldConfig.bg.maxPlayerCountWarsongGulch;
        case BattlegroundDef::TYPE_ARATHI_BASIN:
            return worldConfig.bg.maxPlayerCountArathiBasin;
        case BattlegroundDef::TYPE_EYE_OF_THE_STORM:
            return worldConfig.bg.maxPlayerCountEyeOfTheStorm;
        case BattlegroundDef::TYPE_ARENA_2V2:
            return worldConfig.arena.maxPlayerCount2V2;
        case BattlegroundDef::TYPE_ARENA_3V3:
            return worldConfig.arena.maxPlayerCount3V3;
        case BattlegroundDef::TYPE_ARENA_5V5:
            return worldConfig.arena.maxPlayerCount5V5;
        case BattlegroundDef::TYPE_STRAND_OF_THE_ANCIENT:
            return worldConfig.bg.maxPlayerCountStrandOfTheAncients;
        case BattlegroundDef::TYPE_ISLE_OF_CONQUEST:
            return worldConfig.bg.maxPlayerCountIsleOfConquest;
        case BattlegroundDef::TYPE_TWIN_PEAKS:
            return worldConfig.bg.maxPlayerCountTwinPeaks;
        case BattlegroundDef::TYPE_BATTLE_FOR_GILNEAS_CITY:
            return worldConfig.bg.maxPlayerCountBattleForGilneas;
        case BattlegroundDef::TYPE_SILVERSHARD_MINES:
            return worldConfig.bg.maxPlayerCountSilvershardMines;
        case BattlegroundDef::TYPE_TEMPLE_OF_KOTMOGU:
            return worldConfig.bg.maxPlayerCountTempleOfKotmogu;
        default:
            return 1;
    }
}

Battleground* BattlegroundManager::createInstance(uint32_t type, uint32_t levelGroup)
{
    if (!m_bgMaps.contains(type))
    {
        sLogger.failure("BattlegroundManager", "Cannot create battleground with invalid type {}.", type);
        return nullptr;
    }

    if (!m_bgMaps.contains(type))
    {
        if (!Battleground::isTypeArena(type))
        {
            sLogger.failure("BattlegroundManager", "No map Id is registered for Battleground type {}", type);
            return nullptr;
        }
    }

    BattlegroundFactoryMethod cfunc = nullptr;

    if (!Battleground::isTypeArena(type))
        if (m_bgFactories.contains(m_bgMaps[type]))
            cfunc = m_bgFactories[m_bgMaps[type]];

    BattlegroundMap* mgr = nullptr;
    Battleground* bg;
    bool isWeekend = false;
    struct tm tm;
    uint32_t iid;
    time_t t;
    int n;

    if (Battleground::isTypeArena(type))
    {
        // arenas follow a different procedure.
        const auto arenaMapCount = static_cast<uint32_t>(m_arenaMaps.size());
        if (arenaMapCount == 0)
        {
            sLogger.failure("BattlegroundManager", "There are no Arenas registered. Cannot create Arena.");
            return nullptr;
        }

        uint32_t index = Util::getRandomUInt(arenaMapCount - 1);
        uint32_t mapid = m_arenaMaps[index];
        const ArenaFactoryMethod arenaFactory = m_arenaFactories[index];

        mgr = sMapMgr.createBattleground(mapid);
        if (mgr == nullptr)
        {
            sLogger.failure("call failed for map {}, type {}, level group {}", mapid, type, levelGroup);
            return nullptr; // Shouldn't happen
        }

        const uint32_t players_per_side = getMaximumPlayers(type);

        iid = ++m_maxBattlegroundId[type];
        bg = arenaFactory(mgr, iid, levelGroup, type, players_per_side);
        mgr->setBattleground(bg);
        sLogger.info("BattlegroundManager : Created arena battleground type {} for level group {} on map {}.", type, levelGroup, mapid);
        sEventMgr.AddEvent(bg, &Battleground::eventCreate, EVENT_BATTLEGROUND_QUEUE_UPDATE, 1, 1, 0);
        // m_instanceLock is already held by the caller (eventQueueUpdate) - std::mutex is not
        // recursive, so locking it again here deadlocks (crashes the WorldMap thread).
        m_instances[type].insert(std::make_pair(iid, bg));
        
        return bg;
    }

    if (cfunc == nullptr)
    {
        sLogger.failure("Could not find CreateBattlegroundFunc pointer for type {} level group {}", type, levelGroup);
        return nullptr;
    }

    t = time(nullptr);
#ifdef WIN32
    // localtime_s(&tm, &t);
    //zack : some luv for vs2k3 compiler
    tm = *localtime(&t);
#else
    localtime_r(&t, &tm);
#endif

    switch (type)
    {
        case BattlegroundDef::TYPE_WARSONG_GULCH:
            n = 0;
            break;
        case BattlegroundDef::TYPE_ARATHI_BASIN:
            n = 1;
            break;
        case BattlegroundDef::TYPE_EYE_OF_THE_STORM:
            n = 2;
            break;
        case BattlegroundDef::TYPE_STRAND_OF_THE_ANCIENT:
            n = 3;
            break;
        case BattlegroundDef::TYPE_ISLE_OF_CONQUEST:
            n = 4;
            break;
        default:
            n = 0;
            break;
    }
    if (tm.tm_yday / 7 % 4 == n)
    {
        // Set weekend from Thursday night at midnight until Tuesday morning
        isWeekend = tm.tm_wday >= 5 || tm.tm_wday < 2;
    }

    // Create Map Manager
    mgr = sMapMgr.createBattleground(m_bgMaps[type]);
    if (mgr == nullptr)
    {
        sLogger.failure("call failed for map {}, type {}, level group {}", m_bgMaps[type], type, levelGroup);
        return nullptr; // Shouldn't happen
    }

    // Call the create function
    iid = ++m_maxBattlegroundId[type];
    bg = cfunc(mgr, iid, levelGroup, type);
    if (bg == nullptr)
    {
        sLogger.failure("BattlegroundManager", "Battleground factory returned nullptr for type {}, level group {}.",
            type, levelGroup);
        return nullptr;
    }

    bg->SetIsWeekend(isWeekend);
    mgr->setBattleground(bg);

    {
        std::lock_guard instanceLock(m_instanceLock);
        m_instances[type].insert(std::make_pair(iid, bg));
    }

    sLogger.info("BattlegroundManager : Created battleground type {} for level group {}.", type, levelGroup);
    sEventMgr.AddEvent(bg, &Battleground::eventCreate, EVENT_BATTLEGROUND_QUEUE_UPDATE, 1, 1, 0);

    return bg;
}

void BattlegroundManager::deleteBattleground(Battleground* battleground)
{
    uint32_t type = battleground->getType();
    uint32_t levelGroup = battleground->getLevelGroup();

    std::lock_guard queueLock(m_queueLock);
    std::lock_guard instanceLock(m_instanceLock);

    m_instances[type].erase(battleground->getId());

    // erase any queued players
    std::list<uint32_t>::iterator itr = m_queuedPlayers[type][levelGroup].begin();
    for (; itr != m_queuedPlayers[type][levelGroup].end();)
    {
        std::list<uint32_t>::iterator it2 = itr++;

        if (Player* plr = sObjectMgr.getPlayer(*it2))
        {
            if (plr->getQueuedBgInstanceId() == battleground->getId())
            {
                plr->getSession()->systemMessage(fmt::runtime(plr->getSession()->localizedWorldSrv(SS_QUEUE_BG_INSTANCE_ID_NO_VALID_LONGER_EXISTS)), battleground->getId());
                sendBattlefieldStatus(plr, BattlegroundDef::STATUS_NOFLAGS, 0, 0, 0, 0, 0);
                plr->setIsQueuedForBg(false);
                m_queuedPlayers[type][levelGroup].erase(it2);
            }
        }
        else
        {
            m_queuedPlayers[type][levelGroup].erase(it2);
        }
    }

    //sLogger.info("Deleting battleground from queue {}, instance {}", bg->GetType(), bg->GetId());
    delete battleground;
}

void BattlegroundManager::handleBattlegroundGroupJoin(WorldSession* session, uint32_t bgType, uint32_t instanceId)
{
    Player* leader = session->GetPlayer();
    const auto group = leader->getGroup();
    if (group == nullptr || group->GetLeader() != leader->getPlayerInfo())
        return;

    if (group->GetSubGroupCount() != 1)
    {
        session->systemMessage(session->localizedWorldSrv(SS_SORRY_RAID_GROUPS_JOINING_BG_ARE_UNSUPPORTED));
        return;
    }

    // every member has to be able to join, otherwise nobody is queued
    std::vector<Player*> members;
    Player* deserter = nullptr;

    group->Lock();
    for (const auto itx : group->GetSubGroup(0)->getGroupMembers())
    {
        Player* member = sObjectMgr.getPlayer(itx->guid);
        if (member == nullptr)
        {
            session->systemMessage("One or more of your party members are offline.");
            group->Unlock();
            return;
        }

        // interfaction groups queue with their own faction, every member ends up on his own side
        if (member->getTeam() != leader->getTeam() && !worldConfig.player.isInterfactionGroupEnabled)
        {
            session->systemMessage("One or more of your party members are not of your faction.");
            group->Unlock();
            return;
        }

        if (member->getLevelGrouping() != leader->getLevelGrouping())
        {
            session->systemMessage("One or more of your party members are not in your battleground level range.");
            group->Unlock();
            return;
        }

        if (member != leader && (member->isQueuedForBg() || member->getBattleground() != nullptr))
        {
            session->systemMessage(session->localizedWorldSrv(SS_ONE_OR_MORE_OF_PARTY_MEMBERS_ARE_ALREADY_QUEUED_OR_INSIDE_BG));
            group->Unlock();
            return;
        }

        if (deserter == nullptr && member->hasAurasWithId(BattlegroundDef::DESERTER))
            deserter = member;

        members.push_back(member);
    }
    group->Unlock();

    if (deserter != nullptr)
    {
        for (Player* member : members)
            sendGroupJoinedBattleground(member, BattlegroundDef::GROUP_JOIN_STATUS_DESERTERS, bgType, deserter);

        return;
    }

    std::lock_guard queueLock(m_queueLock);
    for (Player* member : members)
    {
        m_queuedPlayers[bgType][member->getLevelGrouping()].push_back(member->getGuidLow());
        sLogger.info("BattlegroundManager : Player {} is now in battleground queue for instance {} (group of {})", member->getGuidLow(), instanceId + 1, leader->getGuidLow());

        member->setIsQueuedForRbg(bgType == BattlegroundDef::TYPE_RANDOM);
        member->setIsQueuedForBg(true);
        member->setQueuedBgInstanceId(instanceId);
        member->setBgQueueType(bgType);

        member->setBGEntryPoint(member->GetPositionX(), member->GetPositionY(), member->GetPositionZ(), member->GetOrientation(), member->GetMapId(), member->GetInstanceID());

        sendBattlefieldStatus(member, BattlegroundDef::STATUS_INQUEUE, bgType, instanceId, 0, m_bgMaps[bgType], 0);
        sendGroupJoinedBattleground(member, static_cast<int32_t>(bgType));
    }
}

void BattlegroundManager::sendGroupJoinedBattleground(Player* player, int32_t status, uint32_t bgType, Player* causer)
{
    uint32_t mapId = 0;
    if (status > 0)
    {
        const auto itr = m_bgMaps.find(static_cast<uint32_t>(status));
        if (itr != m_bgMaps.end())
            mapId = itr->second;
    }

    if (causer == nullptr)
        causer = player;

    // serialised for Classic - WotLK only
    SmsgGroupJoinedBattleground managedPacket(status, mapId, causer->getGuid());
    player->getSession()->sendManagedPacket(managedPacket);

    // serialised for Cata and later only, the client has no message for successful group joins anymore
    if (status < 0)
    {
        SmsgBattlefieldStatusFailed failedPacket(causer->GetNewGUID(), bgType, 0, getJoinResultForGroupJoinStatus(status), 0);
        player->getSession()->sendManagedPacket(failedPacket);
    }
}

uint32_t BattlegroundManager::getJoinResultForGroupJoinStatus(int32_t status)
{
    switch (status)
    {
        case BattlegroundDef::GROUP_JOIN_STATUS_DESERTERS:
            return BattlegroundDef::JOIN_RESULT_DESERTERS;
        case BattlegroundDef::GROUP_JOIN_STATUS_NOT_IN_TEAM:
            return BattlegroundDef::JOIN_RESULT_ARENA_TEAM_PARTY_SIZE;
        case BattlegroundDef::GROUP_JOIN_STATUS_TOO_MANY_QUEUES:
            return BattlegroundDef::JOIN_RESULT_TOO_MANY_QUEUES;
        case BattlegroundDef::GROUP_JOIN_STATUS_CANNOT_QUEUE_FOR_RATED:
            return BattlegroundDef::JOIN_RESULT_CANNOT_QUEUE_FOR_RATED;
        case BattlegroundDef::GROUP_JOIN_STATUS_QUEUED_FOR_RATED:
            return BattlegroundDef::JOIN_RESULT_QUEUED_FOR_RATED;
        case BattlegroundDef::GROUP_JOIN_STATUS_TEAM_LEFT_QUEUE:
            return BattlegroundDef::JOIN_RESULT_TEAM_LEFT_QUEUE;
        case BattlegroundDef::GROUP_JOIN_STATUS_NOT_IN_BATTLEGROUND:
            return BattlegroundDef::JOIN_RESULT_NOT_IN_BATTLEGROUND;
        case BattlegroundDef::GROUP_JOIN_STATUS_XP_GAIN:
            return BattlegroundDef::JOIN_RESULT_XP_GAIN;
        case BattlegroundDef::GROUP_JOIN_STATUS_JOIN_RANGE_INDEX:
            return BattlegroundDef::JOIN_RESULT_RANGE_INDEX;
        case BattlegroundDef::GROUP_JOIN_STATUS_JOIN_TIMED_OUT:
            return BattlegroundDef::JOIN_RESULT_TIMED_OUT;
        case BattlegroundDef::GROUP_JOIN_STATUS_LFG_CANT_USE_BATTLEGROUND:
            return BattlegroundDef::JOIN_RESULT_LFG_CANT_USE_BATTLEGROUND;
        case BattlegroundDef::GROUP_JOIN_STATUS_IN_RANDOM_BG:
            return BattlegroundDef::JOIN_RESULT_IN_RANDOM_BG;
        case BattlegroundDef::GROUP_JOIN_STATUS_IN_NON_RANDOM_BG:
            return BattlegroundDef::JOIN_RESULT_IN_NON_RANDOM_BG;
        // "not eligible" and the generic failure have no dedicated Cata message
        case BattlegroundDef::GROUP_JOIN_STATUS_NOT_ELIGIBLE:
        case BattlegroundDef::GROUP_JOIN_STATUS_JOIN_FAILED:
        case BattlegroundDef::GROUP_JOIN_STATUS_FAIL:
        default:
            return BattlegroundDef::JOIN_RESULT_JOIN_FAILED;
    }
}

void BattlegroundManager::sendBattlefieldStatus(Player* player, BattlegroundDef::Status status, uint32_t type, uint32_t instanceId, uint32_t time, uint32_t mapId, uint8_t ratedMatch)
{
    // the queue ticket of 6.x+ clients carries the join time through every state
    if (player->getBgQueueJoinTime() == 0)
        player->setBgQueueJoinTime(Util::getMSTime());

    SmsgBattlefieldStatus managedPacket(player->GetNewGUID(), status, type, instanceId, time, mapId, ratedMatch, Battleground::isTypeArena(type));
    managedPacket.joinTime = player->getBgQueueJoinTime();
    managedPacket.horde = player->isTeamHorde();
    if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
    {
        managedPacket.mapId = getMapForBattlegroundType(type);
        managedPacket.levelBracket = getClassicLevelBracket(player, type);
    }
    player->getSession()->sendManagedPacket(managedPacket);

    if (status == BattlegroundDef::STATUS_NOFLAGS)
        player->setBgQueueJoinTime(0);
}

void BattlegroundManager::handleArenaJoin(WorldSession* session, uint32_t battlegroundType, uint8_t asGroup, uint8_t ratedMatch)
{
    uint32_t pguid = session->GetPlayer()->getGuidLow();
    uint32_t lgroup = session->GetPlayer()->getLevelGrouping();

    if (asGroup && session->GetPlayer()->getGroup() == nullptr)
        return;

    const auto group = session->GetPlayer()->getGroup();
    if (asGroup)
    {
        if (group->GetSubGroupCount() != 1)
        {
            session->systemMessage(session->localizedWorldSrv(SS_SORRY_RAID_GROUPS_JOINING_BG_ARE_UNSUPPORTED));
            return;
        }
        if (group->GetLeader() != session->GetPlayer()->getPlayerInfo())
        {
            session->systemMessage(session->localizedWorldSrv(SS_MUST_BE_PARTY_LEADER_TO_ADD_GROUP_AN_ARENA));
            return;
        }

        if (!ratedMatch)
        {
            // add all players normally.. bleh ;P
            group->Lock();
            for (const auto itx : group->GetSubGroup(0)->getGroupMembers())
            {
                if (Player* loggedInPlayer = sObjectMgr.getPlayer(itx->guid))
                    if (!loggedInPlayer->isQueuedForBg() && !loggedInPlayer->getBattleground())
                        handleArenaJoin(loggedInPlayer->getSession(), battlegroundType, 0, 0);
            }

            group->Unlock();
            return;
        }

        if (battlegroundType > BattlegroundDef::TYPE_ARENA_5V5)
            return;

        // make sure all players are 70
        uint32_t maxplayers;
        const auto type = static_cast<uint8_t>(battlegroundType - BattlegroundDef::TYPE_ARENA_2V2);
        switch (battlegroundType)
        {
            case BattlegroundDef::TYPE_ARENA_3V3:
                maxplayers = 3;
                break;

            case BattlegroundDef::TYPE_ARENA_5V5:
                maxplayers = 5;
                break;

            case BattlegroundDef::TYPE_ARENA_2V2:
            default:
                maxplayers = 2;
                break;
        }

        Player* loggedInLeader = sObjectMgr.getPlayer(group->GetLeader()->guid);
        if (loggedInLeader && loggedInLeader->getArenaTeam(type) == nullptr)
        {
            SmsgArenaError managedPacket(0, static_cast<uint8_t>(maxplayers));
            session->sendManagedPacket(managedPacket);
            return;
        }

        group->Lock();
        for (const auto itx : group->GetSubGroup(0)->getGroupMembers())
        {
            if (maxplayers == 0)
            {
                session->systemMessage(session->localizedWorldSrv(SS_TOO_MANY_PLAYERS_PARTY_TO_JOIN_OF_ARENA));
                group->Unlock();
                return;
            }

            if (itx->lastLevel < PLAYER_ARENA_MIN_LEVEL)
            {
                session->systemMessage(session->localizedWorldSrv(SS_SORRY_SOME_OF_PARTY_MEMBERS_ARE_NOT_LVL_70));
                group->Unlock();
                return;
            }

            if (Player* loggedInPlayer = sObjectMgr.getPlayer(itx->guid))
            {
                if (loggedInPlayer->getBattleground() || loggedInPlayer->isQueuedForBg())
                {
                    session->systemMessage(session->localizedWorldSrv(
                        SS_ONE_OR_MORE_OF_PARTY_MEMBERS_ARE_ALREADY_QUEUED_OR_INSIDE_BG));
                    group->Unlock();
                    return;
                }

                if (loggedInPlayer->getArenaTeam(type) != loggedInLeader->getArenaTeam(type))
                {
                    session->systemMessage(session->localizedWorldSrv(
                        SS_ONE_OR_MORE_OF_YOUR_PARTY_MEMBERS_ARE_NOT_MEMBERS_OF_YOUR_TEAM));
                    group->Unlock();
                    return;
                }

                --maxplayers;
            }
        }

        for (const auto itx : group->GetSubGroup(0)->getGroupMembers())
        {
            if (Player* loggedInPlayer = sObjectMgr.getPlayer(itx->guid))
            {
                sendBattlefieldStatus(loggedInPlayer, BattlegroundDef::STATUS_INQUEUE, battlegroundType, 0, 0, 0, 1);
                loggedInPlayer->setIsQueuedForBg(true);
                loggedInPlayer->setQueuedBgInstanceId(0);
                loggedInPlayer->setBgQueueType(battlegroundType);
                sendGroupJoinedBattleground(loggedInPlayer, static_cast<int32_t>(BattlegroundDef::BATTLEMASTER_LIST_ALL_ARENAS));

                loggedInPlayer->setBGEntryPoint(loggedInPlayer->GetPositionX(), loggedInPlayer->GetPositionY(), loggedInPlayer->GetPositionZ(),
                    loggedInPlayer->GetOrientation(), loggedInPlayer->GetMapId(), loggedInPlayer->GetInstanceID());
            }
        }

        group->Unlock();

        std::lock_guard queueLock(m_queueLock);
        m_queuedGroups[battlegroundType].push_back(group->GetID());
        sLogger.info("BattlegroundMgr : Group {} is now in battleground queue for arena type {}", group->GetID(), battlegroundType);

        // send the battleground status packet

        return;
    }

    // Queue him!
    std::lock_guard queueLock(m_queueLock);
    m_queuedPlayers[battlegroundType][lgroup].push_back(pguid);

    sLogger.info("BattlegroundMgr : Player {} is now in battleground queue for (Arena {})", session->GetPlayer()->getGuidLow(), battlegroundType);

    // send the battleground status packet
    sendBattlefieldStatus(session->GetPlayer(), BattlegroundDef::STATUS_INQUEUE, battlegroundType, 0, 0, 0, 0);
    session->GetPlayer()->setIsQueuedForBg(true);
    session->GetPlayer()->setQueuedBgInstanceId(0);
    session->GetPlayer()->setBgQueueType(battlegroundType);

    session->GetPlayer()->setBGEntryPoint(session->GetPlayer()->GetPositionX(), session->GetPlayer()->GetPositionY(), session->GetPlayer()->GetPositionZ(), session->GetPlayer()->GetOrientation(),
        session->GetPlayer()->GetMapId(), session->GetPlayer()->GetInstanceID());
}
