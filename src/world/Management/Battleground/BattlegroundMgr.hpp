/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "BattlegroundDefines.hpp"
#include "Server/EventableObject.h"
#include <deque>
#include <vector>
#include <map>
#include <mutex>

class WorldSession;
class WorldPacket;
class Battleground;
class BattlegroundMap;
class Player;
class Group;
class Corpse;
class Arena;
class WoWGuid;

typedef Battleground* (*BattlegroundFactoryMethod)(BattlegroundMap* mgr, uint32_t iid, uint32_t group, uint32_t type);
typedef Battleground* (*ArenaFactoryMethod)(BattlegroundMap* mgr, uint32_t iid, uint32_t group, uint32_t type, uint32_t players_per_side);

class SERVER_DECL BattlegroundManager : public EventableObject
{
    BattlegroundManager() = default;
    ~BattlegroundManager() = default;

public:
    static BattlegroundManager& getInstance();
    void initialize();

    BattlegroundManager(BattlegroundManager&&) = delete;
    BattlegroundManager(BattlegroundManager const&) = delete;
    BattlegroundManager& operator=(BattlegroundManager&&) = delete;
    BattlegroundManager& operator=(BattlegroundManager const&) = delete;

    void registerBgFactory(uint32_t map, BattlegroundFactoryMethod method);
    void registerArenaFactory(uint32_t map, ArenaFactoryMethod method);
    void registerMapForBgType(uint32_t type, uint32_t map);

    void handleBattlegroundListPacket(WoWGuid& wowGuid, WorldSession* session, uint32_t battlegroundType, uint8_t from = 0);
    void handleArenaJoin(WorldSession* session, uint32_t battlegroundType, uint8_t asGroup, uint8_t ratedMatch);
    void handleGetBattlegroundQueueCommand(WorldSession* session);
    void handleBattlegroundJoin(WorldSession* session, uint32_t bgType, uint32_t instanceId, bool asGroup);
    void handleBattlegroundGroupJoin(WorldSession* session, uint32_t bgType, uint32_t instanceId);
    void sendGroupJoinedBattleground(Player* player, int32_t status, uint32_t bgType = 0, Player* causer = nullptr);
    static uint32_t getJoinResultForGroupJoinStatus(int32_t status);

    void sendBattlefieldStatus(Player* player, BattlegroundDef::Status status, uint32_t type, uint32_t instanceId, uint32_t time, uint32_t mapId, uint8_t ratedMatch);

    void eventQueueUpdate();
    void eventQueueUpdate(bool forceStart);

    void removePlayerFromQueues(Player* player);
    void removeGroupFromQueues(uint32_t  group);

    Battleground* createInstance(uint32_t type, uint32_t levelGroup);

    bool canCreateInstance(uint32_t type, uint32_t levelGroup);

    void deleteBattleground(Battleground* battleground);

    uint32_t getArenaGroupQInfo(Group* group, uint32_t type, uint32_t* averageRating);

    int createArenaType(uint32_t type, Group* group1, Group* group2);

    void addPlayerToBgTeam(Battleground* battleground, std::deque<uint32_t>* playerVec, uint32_t type, uint32_t levelGroup, uint32_t team);

    void addPlayerToBg(Battleground* battleground, std::deque<uint32_t>* playerVec, uint32_t type, uint32_t levelGroup);

    void addGroupToArena(Battleground* battleground, Group* group, uint32_t team);

    uint32_t getMinimumPlayers(uint32_t dbcIndex);

    uint32_t getMaximumPlayers(uint32_t dbcIndex);

    // the 1.x client names a battleground by its map, 0 when there is no such map or type
    [[nodiscard]] uint32_t getBattlegroundTypeForMap(uint32_t mapId) const noexcept;
    [[nodiscard]] uint32_t getMapForBattlegroundType(uint32_t bgType) const noexcept;

    [[nodiscard]] bool isValidBattlegroundType(uint32_t bgType) const noexcept
    {
        return bgType != 0 && (m_bgMaps.contains(bgType) || bgType == BattlegroundDef::TYPE_RANDOM);
    }

private:
    std::unordered_map<uint32_t, std::map<uint32_t, Battleground*>> m_instances;
    std::mutex m_instanceLock;

    std::unordered_map<uint32_t, uint32_t> m_maxBattlegroundId;

    std::unordered_map<uint32_t, std::array<std::list<uint32_t>, BattlegroundDef::MAX_LEVEL_GROUP>> m_queuedPlayers;

    std::unordered_map<uint32_t, std::list<uint32_t>> m_queuedGroups;

    std::mutex m_queueLock;

    std::map<uint32_t, BattlegroundFactoryMethod> m_bgFactories;

    std::vector<ArenaFactoryMethod> m_arenaFactories;

    std::map<uint32_t, uint32_t> m_bgMaps;

    std::vector<uint32_t> m_arenaMaps;

    // All battlegrounds that are available for random BG queue
    std::vector<uint32_t> m_avalibleInRandom = { BattlegroundDef::TYPE_ALTERAC_VALLEY, BattlegroundDef::TYPE_WARSONG_GULCH,
        BattlegroundDef::TYPE_ARATHI_BASIN, BattlegroundDef::TYPE_EYE_OF_THE_STORM, BattlegroundDef::TYPE_STRAND_OF_THE_ANCIENT,
        BattlegroundDef::TYPE_ISLE_OF_CONQUEST, BattlegroundDef::TYPE_TWIN_PEAKS, BattlegroundDef::TYPE_BATTLE_FOR_GILNEAS_CITY };
};

#define sBattlegroundManager BattlegroundManager::getInstance()
