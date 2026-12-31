/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "FlightPathMovementGenerator.h"
#include "Objects/Units/Creatures/Creature.h"
#include "Logging/Logger.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Movement/Spline/MoveSpline.h"
#include "Movement/Spline/MoveSplineInit.h"
#include "Management/ObjectMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/Units/Creatures/AIInterface.h"
#include "Objects/Units/Players/Player.hpp"
#include "Storage/WDB/WDBStructures.hpp"

uint32_t FlightPathMovementGenerator::getPathAtMapEnd() const
{
    if (_currentNode >= _path.size())
        return static_cast<uint32_t>(_path.size());

    uint32_t curMapId = _path[_currentNode]->mapId;
    for (uint32_t i = _currentNode; i < _path.size(); ++i)
        if (_path[i]->mapId != curMapId)
            return i;

    return static_cast<uint32_t>(_path.size());
}

static bool isNodeIncludedInShortenedPath(WDB::Structures::TaxiPathNodeEntry const* path1, WDB::Structures::TaxiPathNodeEntry const* path2)
{
    return path1->mapId != path2->mapId || std::pow(path1->x - path2->x, 2) + std::pow(path1->y - path2->y, 2) > (40.0f * 40.0f);
}

void FlightPathMovementGenerator::loadPath(Player* player)
{
    _pointsForPathSwitch.clear();
    std::deque<uint32_t> const& taxi = player->getTaxiData()->getPath();
    for (uint32_t src = 0, dst = 1; dst < taxi.size(); src = dst++)
    {
        uint32_t path, cost;
        sTaxiMgr.getTaxiPath(taxi[src], taxi[dst], path, cost);
        if (path > sTaxiPathNodesByPath.size())
            return;

        TaxiPathNodeList const& nodes = sTaxiPathNodesByPath[path];
        if (!nodes.empty())
        {
            WDB::Structures::TaxiPathNodeEntry const* start = nodes[0];
            WDB::Structures::TaxiPathNodeEntry const* end = nodes[nodes.size() - 1];
            bool passedPreviousSegmentProximityCheck = false;
            for (uint32_t i = 0; i < nodes.size(); ++i)
            {
                if (passedPreviousSegmentProximityCheck || !src || _path.empty() || isNodeIncludedInShortenedPath(_path[_path.size() - 1], nodes[i]))
                {
                    if ((!src || (isNodeIncludedInShortenedPath(start, nodes[i]) && i >= 2)) &&
                        (dst == taxi.size() - 1 || (isNodeIncludedInShortenedPath(end, nodes[i]) && i < nodes.size() - 1)))
                    {
                        passedPreviousSegmentProximityCheck = true;
                        _path.push_back(nodes[i]);
                    }
                }
                else
                {
                    _path.pop_back();
                    --_pointsForPathSwitch.back().PathIndex;
                }
            }
        }

        _pointsForPathSwitch.push_back({ uint32_t(_path.size() - 1), int32_t(cost) });
    }
}

void FlightPathMovementGenerator::doInitialize(Player* player)
{
    removeFlag(MOVEMENTGENERATOR_FLAG_INITIALIZATION_PENDING | MOVEMENTGENERATOR_FLAG_DEACTIVATED);
    addFlag(MOVEMENTGENERATOR_FLAG_INITIALIZED);

    doReset(player);
    initEndGridInfo();
}

void FlightPathMovementGenerator::doDeactivate(Player* /*owner*/)
{
    addFlag(MOVEMENTGENERATOR_FLAG_DEACTIVATED);
}

void FlightPathMovementGenerator::doFinalize(Player* player, bool active, bool /*movementInform*/)
{
    addFlag(MOVEMENTGENERATOR_FLAG_FINALIZED);
    if (!active)
        return;

    // remove flag to prevent send object build movement packets for flight state
    player->removeUnitStateFlag(UNIT_STATE_IN_FLIGHT);

    if (!player->getTaxiData()->nodeAfterTeleport)
    {
        player->cleanupAfterTaxiFlight();
    }
    else
    {
        player->dismount();
        player->removeUnitFlags(UNIT_FLAG_LOCK_PLAYER | UNIT_FLAG_MOUNTED_TAXI);
    }

    // A flight that ends because the player was taken to another map (summon, dungeon finder)
    // has no landing point there, and a flight that is over has no current node.
    const bool hasLandingPoint = getCurrentNode() < _path.size() && _path[getCurrentNode()] != nullptr &&
        player->getWorldMap() != nullptr && _path[getCurrentNode()]->mapId == player->GetMapId();

    if (!player->isOnTaxi() && hasLandingPoint)
    {
        // update position and orientation for landing point
        // this prevent cheating with landing point at lags
        player->stopMoving();
        float mapHeight = player->getWorldMap()->getHeight(player->GetPhase(), LocationVector(_path[getCurrentNode()]->x, _path[getCurrentNode()]->y, _path[getCurrentNode()]->z));
        // When the player reaches the last flight point, teleport to destination
        player->safeTeleport(_path[getCurrentNode()]->mapId, 0, LocationVector(_path[getCurrentNode()]->x, _path[getCurrentNode()]->y, mapHeight, player->GetOrientation()));
    }

    // the flag exists from 2.x on
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        player->removePlayerFlags(PLAYER_FLAG_TAXI_TIME_TEST);
}

void FlightPathMovementGenerator::doReset(Player* player)
{
    removeFlag(MOVEMENTGENERATOR_FLAG_DEACTIVATED);

    player->addUnitStateFlag(UNIT_STATE_IN_FLIGHT);
    player->addUnitFlags(UNIT_FLAG_LOCK_PLAYER | UNIT_FLAG_MOUNTED_TAXI);

    MovementMgr::MoveSplineInit init(player);
    for (uint32_t i = getCurrentNode(); i != getPathAtMapEnd(); ++i)
    {
        G3D::Vector3 vertice(_path[i]->x, _path[i]->y, _path[i]->z);
        init.Path().push_back(vertice);
    }
    init.SetFirstPointId(getCurrentNode());
    init.SetFly();
    // from 4.x on the taxi path is smooth and sent uncompressed
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        init.SetSmooth();
        init.SetUncompressed();
        init.SetWalk(true);
    }
    init.SetVelocity(32.0f);
    init.Launch();
}

bool FlightPathMovementGenerator::doUpdate(Player* player, uint32_t /*diff*/)
{
    if (!player)
        return false;

    uint32_t pointId = (uint32_t)player->movespline->currentPathIdx();
    if (pointId > _currentNode)
    {
        bool departureEvent = true;
        do
        {
            doEventIfAny(player, _path[_currentNode], departureEvent);
            while (!_pointsForPathSwitch.empty() && _pointsForPathSwitch.front().PathIndex <= _currentNode)
            {
                _pointsForPathSwitch.pop_front();
                player->getTaxiData()->nextTaxiDestination();
                if (!_pointsForPathSwitch.empty())
                {
                    player->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GOLD_SPENT_FOR_TRAVELLING, _pointsForPathSwitch.front().Cost);
                    player->modCoinage(-_pointsForPathSwitch.front().Cost);
                }
            }

            if (pointId == _currentNode)
                break;

            if (_currentNode == _preloadTargetNode)
                preloadEndGrid();

            _currentNode += (uint32_t)departureEvent;
            departureEvent = !departureEvent;
        } while (true);
    }

    return _currentNode < (_path.size() - 1);
}

void FlightPathMovementGenerator::setCurrentNodeAfterTeleport()
{
    if (_path.empty() || _currentNode >= _path.size())
        return;

    uint32_t map0 = _path[_currentNode]->mapId;
    for (uint32_t i = _currentNode + 1; i < _path.size(); ++i)
    {
        if (_path[i]->mapId != map0)
        {
            _currentNode = i;
            return;
        }
    }
}

void FlightPathMovementGenerator::doEventIfAny(Player* player, WDB::Structures::TaxiPathNodeEntry const* node, bool departure)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (uint32_t eventid = departure ? node->departureEventId : node->arrivalEventId)
    {
        sLogger.debug("FlightPathMovementGenerator:: Taxi {} event {} of node {} of path {} for player {}", departure ? "departure" : "arrival", eventid, node->nodeIndex, node->pathId, player->getName());
    }
}

bool FlightPathMovementGenerator::getResetPos(Player*, float& x, float& y, float& z)
{
    WDB::Structures::TaxiPathNodeEntry const* node = _path[_currentNode];
    x = node->x;
    y = node->y;
    z = node->z;
    return true;
}

void FlightPathMovementGenerator::initEndGridInfo()
{
    //  Storage to preload flightmaster cell at end of flight. For multi-stop flights, this will
    //  be reinitialized for each flightmaster at the end of each spline (or stop) in the flight.

    // Number of nodes in path.
    const auto nodeCount = static_cast<uint32_t>(_path.size());
    // MapId of last node
    const uint32_t endNode = nodeCount - 1;
    _endMapId = _path[endNode]->mapId;
    // Node where Destination Cell gets Loaded
    _preloadTargetNode = nodeCount - 3;
    // EndCell Position
    _endGridX = _path[endNode]->x;
    _endGridY = _path[endNode]->y;
}

void FlightPathMovementGenerator::preloadEndGrid()
{
    // used to preload the final grid where the flightmaster is
    WorldMap* endMap = sMapMgr.findWorldMap(_endMapId);

    // Load the MapCell
    if (endMap)
    {
        sLogger.debug("FlightPathMovementGenerator:: Preloading of Cell({}, {}) for map {} at node index {}/{}", _endGridX, _endGridY, _endMapId, _preloadTargetNode, (uint32_t)(_path.size() - 1));

        auto [gx, gy] = visibility::worldToGrid(LocationVector(_endGridX, _endGridY));
        auto gid = visibility::packGridId(gx, gy);

        // Activate Destination Grid
        endMap->getVisibilitySystem().activateGrid(gid);
    }
}
