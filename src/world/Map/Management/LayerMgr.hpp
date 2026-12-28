/*
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 *
 * Adapted from the World Layering of the ArgusCore Project (Maps/LayerManager.h),
 * which is released under the GNU General Public License version 2 or later.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

//\NOTE:    World Layering. A busy continent is split into several independent WorldMap
//          instances ("layers") of the same map id. Players on different layers are fully
//          isolated: own spawns, own visibility, own combat, own map thread.
//
//          - Layer 0 is the continent map the server always had (instance id 0). It is never
//            removed. Every further layer is a WorldMap with its own instance id, the layer id
//            IS that instance id.
//          - A layer is assigned when a player enters the map (login, map change) or joins a
//            group, never on a leader change.
//          - A per player cooldown keeps a player on its layer, so layers can not be cycled.
//          - Dungeons, raids, battlegrounds and arenas are not layered.
//
//          This class only keeps the books (which layers exist, how many players they hold,
//          where a player was put). It never touches a map or a player: MapMgr creates and
//          removes the maps and moves the players.

#pragma once

#include "Platform/SymbolVisibility.hpp"

#include <atomic>
#include <cstdint>
#include <ctime>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Player;

/// a source layer that should be folded into a target layer of the same map
struct LayerMergeCandidate
{
    uint32_t mapId = 0;
    uint32_t sourceLayerId = 0;
    uint32_t targetLayerId = 0;
};

/// one layer of a map, as shown by the layer commands
struct LayerInfo
{
    uint32_t layerId = 0;
    uint32_t playerCount = 0;
};

class SERVER_DECL LayerMgr
{
private:
    LayerMgr() = default;
    ~LayerMgr() = default;

public:
    static LayerMgr& getInstance();

    LayerMgr(LayerMgr&&) = delete;
    LayerMgr(LayerMgr const&) = delete;
    LayerMgr& operator=(LayerMgr&&) = delete;
    LayerMgr& operator=(LayerMgr const&) = delete;

    /// AssignLayer result: every existing layer is full, MapMgr has to create a new one
    static constexpr uint32_t NewLayer = 0xFFFFFFFFu;

    /// reads the thresholds and the map list from world.conf
    void configure(bool enabled, uint32_t maxPlayers, uint32_t minPlayers, uint32_t cooldownSecs, uint32_t mergeIntervalSecs, const std::string& mapIds);

    [[nodiscard]] bool isEnabled() const noexcept { return m_enabled; }

    /// true when layering is on and this map takes part in it
    [[nodiscard]] bool isLayeredMap(uint32_t mapId) const;

    //////////////////////////////////////////////////////////////////////////////////////////
    // Assignment

    /// the layer a player should be put on when it enters mapId, in this order:
    ///   0. pending migration (group join, merge, command) - overrides everything
    ///   1. group - follow the leader when it stands on this map
    ///   2. cooldown - stay on the last layer when it was assigned a short time ago
    ///   3. population - the least populated layer, NewLayer when all of them are full
    [[nodiscard]] uint32_t assignLayer(uint32_t mapId, Player const* player);

    /// remembers where a player was put, the cooldown starts when the layer changed
    void recordPlayerLayer(uint32_t playerGuidLow, uint32_t mapId, uint32_t layerId);

    /// stages a layer that the next assignLayer of this player returns exactly once
    void setPendingMigration(uint32_t playerGuidLow, uint32_t mapId, uint32_t layerId);

    /// forgets a player (logout)
    void forgetPlayer(uint32_t playerGuidLow);

    //////////////////////////////////////////////////////////////////////////////////////////
    // Lifecycle, called by MapMgr and WorldMap

    void registerLayer(uint32_t mapId, uint32_t layerId);
    void unregisterLayer(uint32_t mapId, uint32_t layerId);
    void onPlayerEnter(uint32_t mapId, uint32_t layerId);
    void onPlayerLeave(uint32_t mapId, uint32_t layerId);

    //////////////////////////////////////////////////////////////////////////////////////////
    // Queries

    [[nodiscard]] bool isLayerRegistered(uint32_t mapId, uint32_t layerId) const;
    [[nodiscard]] uint32_t getPlayerCount(uint32_t mapId, uint32_t layerId) const;
    [[nodiscard]] std::vector<LayerInfo> getLayers(uint32_t mapId) const;

    /// at most one layer whose population dropped to the minimum and that fits into another
    /// layer of its map. Layer 0 is never a source and is the preferred target.
    [[nodiscard]] bool getNextMergeCandidate(LayerMergeCandidate& out) const;

    /// empty layers (not layer 0) that hold no player, MapMgr removes them
    [[nodiscard]] std::vector<LayerMergeCandidate> getEmptyLayers() const;

    [[nodiscard]] uint32_t getMaxPlayersPerLayer() const noexcept { return m_maxPlayersPerLayer; }
    [[nodiscard]] uint32_t getMinPlayersPerLayer() const noexcept { return m_minPlayersPerLayer; }
    [[nodiscard]] uint32_t getChangeCooldownSecs() const noexcept { return m_changeCooldownSecs; }
    [[nodiscard]] uint32_t getMergeIntervalSecs() const noexcept { return m_mergeIntervalSecs; }

private:
    struct PlayerLayerState
    {
        uint32_t mapId = 0;
        uint32_t layerId = 0;
        time_t lastAssigned = 0;
    };

    struct PendingMigration
    {
        uint32_t mapId = 0;
        uint32_t layerId = 0;
    };

    struct LayerData
    {
        explicit LayerData(uint32_t id) : layerId(id) {}

        // movable for the vector, the counter itself is atomic
        LayerData(LayerData const&) = delete;
        LayerData& operator=(LayerData const&) = delete;
        LayerData(LayerData&& other) noexcept : layerId(other.layerId), playerCount(other.playerCount.load()) {}
        LayerData& operator=(LayerData&& other) noexcept
        {
            layerId = other.layerId;
            playerCount.store(other.playerCount.load());
            return *this;
        }

        uint32_t layerId;
        std::atomic<uint32_t> playerCount{ 0 };
    };

    [[nodiscard]] bool isLayerRegisteredNoLock(uint32_t mapId, uint32_t layerId) const;

    /// mapId -> layers of that map, in the order they were created
    std::unordered_map<uint32_t, std::vector<LayerData>> m_layers;

    /// player guid -> last assignment
    std::unordered_map<uint32_t, PlayerLayerState> m_playerStates;

    /// player guid -> layer to move to, consumed by assignLayer
    std::unordered_map<uint32_t, PendingMigration> m_pendingMigrations;

    /// maps that take part, empty = every continent
    std::unordered_set<uint32_t> m_mapIds;

    mutable std::shared_mutex m_lock;

    bool m_enabled = false;
    uint32_t m_maxPlayersPerLayer = 400;
    uint32_t m_minPlayersPerLayer = 80;
    uint32_t m_changeCooldownSecs = 1800;
    uint32_t m_mergeIntervalSecs = 300;
};

#define sLayerMgr LayerMgr::getInstance()
