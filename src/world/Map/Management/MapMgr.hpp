/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Platform/SymbolVisibility.hpp"
#include "InstanceNumberGen.hpp"
#include "Utilities/Util.hpp"
#include "Map/Maps/InstanceDefines.hpp"
#include <array>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <list>
#include <vector>

enum PlayerTeam : uint8_t;

namespace InstanceDifficulty
{
    enum Difficulties : uint8_t;
}

class InstanceSaved;
class BattlegroundMap;
class InstanceMap;
class BaseMap;
class WorldMap;
class Player;

class SERVER_DECL MapMgr
{
private:
    MapMgr();
    ~MapMgr();

public:
    MapMgr(MapMgr&&) = delete;
    MapMgr(MapMgr const&) = delete;
    MapMgr& operator=(MapMgr&&) = delete;
    MapMgr& operator=(MapMgr const&) = delete;

    static MapMgr& getInstance();

    // Start for each row in worldmap_info an Instance
    void initialize();
    // Continents are created before the script libraries are loaded - attach their map scripts afterwards
    void loadContinentScripts();
    /// starts the threads of the continents created at server start, once everything they read is loaded
    void startContinentThreads();

    /// load of one running map, for the test bot log
    struct MapLoad
    {
        uint32_t mapId = 0;
        uint32_t instanceId = 0;
        uint32_t players = 0;
        uint32_t updates = 0;
        float avgMs = 0.0f;
        float maxMs = 0.0f;
        std::array<float, 14> stageMs{};    // WorldMap::UpdateStage
    };

    /// every map with its update times since the last call
    std::vector<MapLoad> takeMapLoads();
    void initializeInstanceIds();
    EnterState canPlayerEnter(uint32_t mapid, uint32_t minLevel, Player* player, bool loginCheck = false, uint32_t requestedInstanceId = 0);
    void shutdown();

    /// Ends every map thread and waits for them, the maps stay. Server shutdown: the players
    /// are saved and logged out by the main thread, which must not happen next to a running map.
    void stopMapThreads();
    void removeInstance(uint32_t instanceId);
    void addMapToRemovePool(WorldMap const* map);
    void update();

    // BaseMaps
    void createBaseMap(uint32_t mapId);
    BaseMap* findBaseMap(uint32_t mapId) const;

    // WorldMap
    std::unique_ptr<WorldMap> createWorldMap(uint32_t mapId, uint32_t unloadTime) const;
    WorldMap* findWorldMap(uint32_t mapId) const;

    // InstanceMap
    WorldMap* createInstanceForPlayer(uint32_t mapId, Player* player, uint32_t loginInstanceId = 0);
    InstanceMap* findInstanceMap(uint32_t instanceId) const;
    std::list<InstanceMap*> findInstancedMaps(uint32_t mapId);
    InstanceMap* createInstance(uint32_t mapId, uint32_t InstanceId, InstanceSaved* save, InstanceDifficulty::Difficulties difficulty, PlayerTeam InstanceTeam);
    BattlegroundMap* createBattleground(uint32_t mapId);
    WorldMap* createMap(uint32_t mapId, Player* player, uint32_t instanceId = 0);

    // Multi
    WorldMap* findWorldMap(uint32_t mapId, uint32_t instanceId) const;

    //////////////////////////////////////////////////////////////////////////////////////////
    // World Layering (see LayerMgr.hpp). Without layering a continent has exactly one
    // WorldMap and every function below resolves to it.

    /// the continent map and all of its layers
    std::vector<WorldMap*> findWorldMaps(uint32_t mapId) const;

    /// the layer a player enters a continent on. A requested layer is taken when it exists
    /// (summons, battleground entry points), otherwise LayerMgr decides and a new layer is
    /// created when every existing one is full.
    WorldMap* resolveContinentForPlayer(uint32_t mapId, Player* player, uint32_t requestedLayerId = 0);

    /// moves a player to another layer of the continent it stands on, same position.
    /// Has to be called on the map thread of the player. False when the player can not be
    /// moved right now (combat, taxi, transport, dead, already transferring).
    bool migratePlayerToLayer(Player* player, uint32_t targetLayerId);

    /// Testing (GM commands): a new layer although the existing ones are not full, and a
    /// merge sweep right now instead of at the next interval.
    WorldMap* createLayerForTest(uint32_t mapId) { return createLayer(mapId, true); }
    void runLayerMergeSweep() { processLayerMerges(); }
    bool isBattlegroundLoginValid(uint32_t mapId, uint32_t instanceId, PlayerTeam team);

    // InstanceId Generation
    UniqueNumberPool instanceIdPool;

private:
    typedef std::unordered_map<uint32_t, std::unique_ptr<BaseMap>> BaseMapContainer;
    typedef std::unordered_map<uint32_t, std::unique_ptr<WorldMap>> WorldMapContainer;
    typedef std::unordered_map<uint32_t, std::unique_ptr<WorldMap>> InstancedMapContainer;
    typedef std::list<std::unique_ptr<WorldMap>> MapRemovePool;

    uint32_t lastMapMgrUpdate = Util::getMSTime();

    // World Layering
    WorldMap* createLayer(uint32_t mapId, bool force = false);
    void removeLayer(uint32_t mapId, uint32_t layerId);
    void processLayerMerges();
    uint32_t m_lastLayerMerge = Util::getMSTime();
    uint32_t m_layerCounter = 0;
    mutable std::atomic<bool> m_continentThreadsStarted = false;

    std::mutex m_mapsLock;

    BaseMapContainer m_BaseMaps;
    WorldMapContainer m_WorldMaps;
    InstancedMapContainer m_InstancedMaps;
    MapRemovePool m_pendingRemoveMaps;
};

#define sMapMgr MapMgr::getInstance()
