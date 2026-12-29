/*
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 *
 * Adapted from the World Layering of the ArgusCore Project (Maps/LayerManager.cpp),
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

#include "LayerMgr.hpp"

#include "Logging/Logger.hpp"
#include "Management/Group.h"
#include "Management/ObjectMgr.hpp"
#include "Objects/Units/Players/Player.hpp"

#include <algorithm>
#include <cstdlib>
#include <mutex>

LayerMgr& LayerMgr::getInstance()
{
    static LayerMgr mInstance;
    return mInstance;
}

void LayerMgr::configure(bool enabled, uint32_t maxPlayers, uint32_t minPlayers, uint32_t cooldownSecs, uint32_t mergeIntervalSecs, const std::string& mapIds)
{
    std::unique_lock lock(m_lock);

    m_enabled = enabled;
    m_maxPlayersPerLayer = maxPlayers;
    m_minPlayersPerLayer = minPlayers;
    m_changeCooldownSecs = cooldownSecs;
    m_mergeIntervalSecs = mergeIntervalSecs;

    // "0,1,530" - anything that is not a number is skipped
    m_mapIds.clear();
    size_t position = 0;
    while (position < mapIds.size())
    {
        size_t end = mapIds.find_first_of(",; ", position);
        if (end == std::string::npos)
            end = mapIds.size();

        const std::string token = mapIds.substr(position, end - position);
        if (!token.empty())
        {
            char* tail = nullptr;
            const unsigned long value = std::strtoul(token.c_str(), &tail, 10);
            if (tail != token.c_str() && *tail == '\0')
                m_mapIds.insert(static_cast<uint32_t>(value));
            else
                sLogger.failure("LayerMgr : '{}' in Layering MapIds is not a map id, entry skipped", token);
        }

        position = end + 1;
    }

    if (m_enabled)
    {
        sLogger.info("LayerMgr : World Layering enabled - max {} / min {} players per layer, cooldown {}s, merge interval {}s, {}",
            m_maxPlayersPerLayer, m_minPlayersPerLayer, m_changeCooldownSecs, m_mergeIntervalSecs,
            m_mapIds.empty() ? std::string("every continent") : std::to_string(m_mapIds.size()) + " map(s)");
        sLogger.warning("LayerMgr : WORK IN PROGRESS. Layering is not finished: layers need more CPU and memory than one map, and a group invite moves a player to another layer without the cooldown. Do not use it on a live realm.");
    }
}

bool LayerMgr::isLayeredMap(uint32_t mapId) const
{
    if (!m_enabled)
        return false;

    std::shared_lock lock(m_lock);
    return m_mapIds.empty() || m_mapIds.contains(mapId);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Assignment

uint32_t LayerMgr::assignLayer(uint32_t mapId, Player const* player)
{
    if (!player)
        return 0;

    const uint32_t guidLow = player->getGuidLow();

    // Rule 0 - pending migration. Group joins, merges and the layer command stage the target
    // here, it is taken exactly once and overrides every other rule.
    {
        std::unique_lock lock(m_lock);
        if (const auto itr = m_pendingMigrations.find(guidLow); itr != m_pendingMigrations.end())
        {
            const PendingMigration pending = itr->second;
            m_pendingMigrations.erase(itr);

            if (pending.mapId == mapId && isLayerRegisteredNoLock(mapId, pending.layerId))
            {
                sLogger.debugMap("LayerMgr : player {} takes its pending migration to layer {} of map {}", guidLow, pending.layerId, mapId);
                return pending.layerId;
            }
        }
    }

    // Rule 1 - group. A member follows its leader when the leader stands on this map. A
    // leader change never moves anybody, so swapping the leader can not be used to hop.
    if (Group* group = player->getGroup())
    {
        if (CachedCharacterInfo* leaderInfo = group->GetLeader())
        {
            if (leaderInfo->guid != guidLow)
            {
                Player* leader = sObjectMgr.getPlayer(leaderInfo->guid);
                if (leader && leader->IsInWorld() && leader->GetMapId() == mapId)
                {
                    const uint32_t leaderLayer = static_cast<uint32_t>(leader->GetInstanceID());
                    if (isLayerRegistered(mapId, leaderLayer))
                    {
                        sLogger.debugMap("LayerMgr : player {} follows its group leader {} to layer {} of map {}", guidLow, leaderInfo->guid, leaderLayer, mapId);
                        return leaderLayer;
                    }
                }
            }
        }
    }

    // Rule 2 - cooldown. A player that changed its layer a short time ago stays on it, which
    // closes the "group up with somebody on another layer, leave, repeat" hop.
    {
        std::shared_lock lock(m_lock);
        const auto itr = m_playerStates.find(guidLow);
        if (itr != m_playerStates.end() && itr->second.mapId == mapId)
        {
            const time_t elapsed = std::time(nullptr) - itr->second.lastAssigned;
            if (elapsed < static_cast<time_t>(m_changeCooldownSecs) && isLayerRegisteredNoLock(mapId, itr->second.layerId))
                return itr->second.layerId;
        }
    }

    // Rule 3 - population. The least populated layer, a new one when all of them are full.
    {
        std::shared_lock lock(m_lock);
        const auto itr = m_layers.find(mapId);
        if (itr != m_layers.end() && !itr->second.empty())
        {
            uint32_t bestId = itr->second.front().layerId;
            uint32_t bestCount = itr->second.front().playerCount.load();
            bool allFull = true;

            for (const auto& layer : itr->second)
            {
                const uint32_t count = layer.playerCount.load();
                if (count < m_maxPlayersPerLayer)
                    allFull = false;

                if (count < bestCount)
                {
                    bestCount = count;
                    bestId = layer.layerId;
                }
            }

            if (!allFull)
                return bestId;

            sLogger.info("LayerMgr : every layer of map {} holds {} or more players, a new layer is needed", mapId, m_maxPlayersPerLayer);
            return NewLayer;
        }
    }

    // nothing registered for this map: the base layer
    return 0;
}

void LayerMgr::recordPlayerLayer(uint32_t playerGuidLow, uint32_t mapId, uint32_t layerId)
{
    std::unique_lock lock(m_lock);

    auto& state = m_playerStates[playerGuidLow];
    const bool layerChanged = state.mapId != mapId || state.layerId != layerId;

    state.mapId = mapId;
    state.layerId = layerId;

    if (layerChanged)
        state.lastAssigned = std::time(nullptr);
}

void LayerMgr::setPendingMigration(uint32_t playerGuidLow, uint32_t mapId, uint32_t layerId)
{
    std::unique_lock lock(m_lock);
    m_pendingMigrations[playerGuidLow] = PendingMigration{ mapId, layerId };
}

void LayerMgr::forgetPlayer(uint32_t playerGuidLow)
{
    std::unique_lock lock(m_lock);
    m_pendingMigrations.erase(playerGuidLow);

    // the last assignment is kept while its cooldown runs, so a relog does not change the layer
    const auto itr = m_playerStates.find(playerGuidLow);
    if (itr != m_playerStates.end() &&
        std::time(nullptr) - itr->second.lastAssigned >= static_cast<time_t>(m_changeCooldownSecs))
    {
        m_playerStates.erase(itr);
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Lifecycle

void LayerMgr::registerLayer(uint32_t mapId, uint32_t layerId)
{
    std::unique_lock lock(m_lock);

    auto& layers = m_layers[mapId];
    for (const auto& layer : layers)
    {
        if (layer.layerId == layerId)
            return;
    }

    layers.emplace_back(layerId);
    sLogger.debugMap("LayerMgr : registered layer {} of map {}", layerId, mapId);
}

void LayerMgr::unregisterLayer(uint32_t mapId, uint32_t layerId)
{
    std::unique_lock lock(m_lock);

    const auto itr = m_layers.find(mapId);
    if (itr == m_layers.end())
        return;

    std::erase_if(itr->second, [layerId](const LayerData& layer) { return layer.layerId == layerId; });
    sLogger.debugMap("LayerMgr : unregistered layer {} of map {}", layerId, mapId);
}

void LayerMgr::onPlayerEnter(uint32_t mapId, uint32_t layerId)
{
    std::shared_lock lock(m_lock);

    const auto itr = m_layers.find(mapId);
    if (itr == m_layers.end())
        return;

    for (auto& layer : itr->second)
    {
        if (layer.layerId == layerId)
        {
            ++layer.playerCount;
            return;
        }
    }
}

void LayerMgr::onPlayerLeave(uint32_t mapId, uint32_t layerId)
{
    std::shared_lock lock(m_lock);

    const auto itr = m_layers.find(mapId);
    if (itr == m_layers.end())
        return;

    for (auto& layer : itr->second)
    {
        if (layer.layerId == layerId)
        {
            // never below zero, also when two threads leave at once
            uint32_t count = layer.playerCount.load();
            while (count > 0 && !layer.playerCount.compare_exchange_weak(count, count - 1))
            {
            }
            return;
        }
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Queries

bool LayerMgr::isLayerRegisteredNoLock(uint32_t mapId, uint32_t layerId) const
{
    const auto itr = m_layers.find(mapId);
    if (itr == m_layers.end())
        return false;

    return std::ranges::any_of(itr->second, [layerId](const LayerData& layer) { return layer.layerId == layerId; });
}

bool LayerMgr::isLayerRegistered(uint32_t mapId, uint32_t layerId) const
{
    std::shared_lock lock(m_lock);
    return isLayerRegisteredNoLock(mapId, layerId);
}

uint32_t LayerMgr::getPlayerCount(uint32_t mapId, uint32_t layerId) const
{
    std::shared_lock lock(m_lock);

    const auto itr = m_layers.find(mapId);
    if (itr == m_layers.end())
        return 0;

    for (const auto& layer : itr->second)
    {
        if (layer.layerId == layerId)
            return layer.playerCount.load();
    }

    return 0;
}

std::vector<LayerInfo> LayerMgr::getLayers(uint32_t mapId) const
{
    std::shared_lock lock(m_lock);

    std::vector<LayerInfo> result;
    const auto itr = m_layers.find(mapId);
    if (itr == m_layers.end())
        return result;

    result.reserve(itr->second.size());
    for (const auto& layer : itr->second)
        result.push_back(LayerInfo{ layer.layerId, layer.playerCount.load() });

    return result;
}

bool LayerMgr::getNextMergeCandidate(LayerMergeCandidate& out) const
{
    std::shared_lock lock(m_lock);

    for (const auto& [mapId, layers] : m_layers)
    {
        if (layers.size() < 2)
            continue;

        for (const auto& source : layers)
        {
            const uint32_t sourceCount = source.playerCount.load();

            // layer 0 is the permanent base layer: only ever a target. Empty layers are
            // removed by getEmptyLayers, they have nobody to move.
            if (source.layerId == 0 || sourceCount == 0 || sourceCount > m_minPlayersPerLayer)
                continue;

            const LayerData* target = nullptr;
            for (const auto& candidate : layers)
            {
                if (candidate.layerId == source.layerId)
                    continue;

                if (candidate.playerCount.load() + sourceCount > m_maxPlayersPerLayer)
                    continue;

                if (!target || candidate.layerId == 0 ||
                    (target->layerId != 0 && candidate.playerCount.load() < target->playerCount.load()))
                {
                    target = &candidate;
                }
            }

            if (target)
            {
                out.mapId = mapId;
                out.sourceLayerId = source.layerId;
                out.targetLayerId = target->layerId;
                return true;
            }
        }
    }

    return false;
}

std::vector<LayerMergeCandidate> LayerMgr::getEmptyLayers() const
{
    std::shared_lock lock(m_lock);

    // A player that was assigned a moment ago may still be on its way (loading screen), its
    // layer is not counted as empty yet.
    const time_t now = std::time(nullptr);
    const auto isExpected = [&](uint32_t mapId, uint32_t layerId)
    {
        return std::ranges::any_of(m_playerStates, [&](const auto& entry)
        {
            const PlayerLayerState& state = entry.second;
            return state.mapId == mapId && state.layerId == layerId && now - state.lastAssigned < 120;
        });
    };

    std::vector<LayerMergeCandidate> result;
    for (const auto& [mapId, layers] : m_layers)
    {
        for (const auto& layer : layers)
        {
            if (layer.layerId != 0 && layer.playerCount.load() == 0 && !isExpected(mapId, layer.layerId))
                result.push_back(LayerMergeCandidate{ mapId, layer.layerId, 0 });
        }
    }

    return result;
}
