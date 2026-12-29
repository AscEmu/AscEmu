/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include <algorithm>
#include <unordered_set>
#include <set>

#include "VisibilitySystem.hpp"

#include "Objects/Object.hpp"
#include "Objects/Units/Unit.hpp"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/GameObject.h"
#include "Objects/GameObjectProperties.hpp"
#include "Objects/DynamicObject.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Objects/Units/Creatures/Pet.h"
#include "Objects/Units/Creatures/Corpse.hpp"
#include "Map/Maps/WorldMap.hpp"

//////////////////////////////////////////////////////////////////////////////////////////
/// visibility
//////////////////////////////////////////////////////////////////////////////////////////
namespace visibility
{
    namespace
    {
        bool gridHasPhysicalObjects(const GridChunk& g)
        {
            for (const auto& owners : g.owners)
            {
                if (!owners.empty())
                    return true;
            }
            return false;
        }

        bool gridHasOnlyAutonomousResidents(const GridChunk& g)
        {
            bool hasPhysicalObjects = false;

            for (const auto& owners : g.owners)
            {
                for (ObjectHandle h : owners)
                {
                    hasPhysicalObjects = true;
                    if (!g.autonomousResidents.contains(h))
                        return false;
                }
            }

            return hasPhysicalObjects;
        }

        bool gridHasSubscriptions(const GridChunk& g)
        {
            for (const auto& cellPtr : g.cells)
            {
                if (!cellPtr)
                    continue;

                const auto& cell = *cellPtr;
                if (!cell.viewers.empty() || !cell.activators.empty())
                    return true;
            }

            return false;
        }

        bool gridIsCompletelyEmpty(const GridChunk& g)
        {
            return g.activeCells <= 0
                && !gridHasPhysicalObjects(g)
                && !gridHasSubscriptions(g)
                && g.autonomousResidents.empty();
        }

        void addUnique(std::vector<ObjectHandle>& vec, ObjectHandle h)
        {
            if (std::find(vec.begin(), vec.end(), h) == vec.end())
                vec.push_back(h);
        }

        bool isPublishActive(const PubState& pub) noexcept
        {
            return pub.mode != PublishMode::None;
        }
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// ctor
    //////////////////////////////////////////////////////////////////////////////////////////
    VisibilitySystem::VisibilitySystem(SpatialIndex& spatialIndex, Config cfg)
        : m_config(cfg), m_spatialIndex(spatialIndex)
    {
    }

    void VisibilitySystem::setDefaultSubscriptionRadius(int radiusCells) noexcept
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        const int radius = std::max(1, radiusCells);
        m_config.defaultViewerRadius = radius;
        m_config.defaultActivatorRadius = radius;
    }

    namespace
    {
        // The marks of "this candidate was looked at in this query" belong to the thread that
        // asks: a mark on the object itself would be written by every thread that meets it.
        // One counter and one list per thread serve all maps, a stamp is never given twice.
        thread_local std::uint64_t t_candidateQueryStamp = 0;
        thread_local std::vector<std::uint64_t> t_candidateMarks;

        CellRef cellRefOf(int globalX, int globalY)
        {
            return { packGridId(globalX / Cell::CellsPerTile, globalY / Cell::CellsPerTile),
                     packCellId(globalX % Cell::CellsPerTile, globalY % Cell::CellsPerTile) };
        }

        void addUniqueCell(std::vector<CellRef>& cells, CellRef ref)
        {
            if (std::find(cells.begin(), cells.end(), ref) == cells.end())
                cells.push_back(ref);
        }

        // The cells a ring leaves and the cells it enters when its centre goes one cell
        // further (global cell coordinates, the ring away from the edge of the map).
        void collectStepStrips(int oldX, int oldY, int newX, int newY, int radius, std::vector<CellRef>& left, std::vector<CellRef>& entered)
        {
            const std::size_t stripReserve = static_cast<std::size_t>(4 * radius + 2);
            left.reserve(stripReserve);
            entered.reserve(stripReserve);

            const int dx = newX - oldX;
            const int dy = newY - oldY;

            if (dx != 0)
            {
                const int oldStripX = dx > 0 ? oldX - radius : oldX + radius;
                const int newStripX = dx > 0 ? newX + radius : newX - radius;

                for (int y = oldY - radius; y <= oldY + radius; ++y)
                    addUniqueCell(left, cellRefOf(oldStripX, y));
                for (int y = newY - radius; y <= newY + radius; ++y)
                    addUniqueCell(entered, cellRefOf(newStripX, y));
            }

            if (dy != 0)
            {
                const int oldStripY = dy > 0 ? oldY - radius : oldY + radius;
                const int newStripY = dy > 0 ? newY + radius : newY - radius;

                for (int x = oldX - radius; x <= oldX + radius; ++x)
                    addUniqueCell(left, cellRefOf(x, oldStripY));
                for (int x = newX - radius; x <= newX + radius; ++x)
                    addUniqueCell(entered, cellRefOf(x, newStripY));
            }
        }
    }

    std::uint64_t VisibilitySystem::nextCandidateQueryStamp() const
    {
        return ++t_candidateQueryStamp;
    }

    bool VisibilitySystem::markCandidateOnce(ObjectHandle h, std::uint64_t stamp) const
    {
        const ObjectSlot* slot = nullptr;
        if (!m_spatialIndex.tryGet(h, slot))
            return false;

        if (h.id >= t_candidateMarks.size())
            t_candidateMarks.resize(std::max<std::size_t>(static_cast<std::size_t>(h.id) + 1, t_candidateMarks.size() * 2), 0);

        std::uint64_t& mark = t_candidateMarks[h.id];
        if (mark == stamp)
            return false;

        mark = stamp;
        return true;
    }

    void VisibilitySystem::forgetVisibleObjectsOf(std::uint64_t viewerRaw, std::vector<std::uint64_t>& objects)
    {
        if (!m_visibleNow.take(viewerRaw, objects))
            return;

        for (const std::uint64_t objectRaw : objects)
            m_seenBy.erase(objectRaw, viewerRaw);
    }

    void VisibilitySystem::hideObjectFromKnownViewers(const WoWGuid& objectGuid)
    {
        const uint64_t objectRaw = objectGuid.getRawGuid();
        if (!objectRaw)
            return;

        std::vector<std::uint64_t> viewers;
        m_seenBy.copyTo(objectRaw, viewers);

        for (const std::uint64_t viewerRaw : viewers)
            emitHiddenOnce(WoWGuid(viewerRaw), objectGuid);
    }

    bool VisibilitySystem::isWithinInterestReach(const ObjectSlot& viewer, const ObjectSlot& obj, int objGid, int objLcid) const
    {
        if (!viewer.sub.active || !viewer.sub.viewer)
            return false;

        const int d = cellChebDistGlobal(viewer.sub.gid, viewer.sub.lcx, viewer.sub.lcy, objGid, objLcid);

        /// Normal subscription ring.
        if (d <= viewer.sub.radius)
            return true;

        if (!isPublishActive(obj.pub))
            return false;

        if (obj.pub.playersOnly && !isPlayerBackedViewer(&viewer))
            return false;

        if (obj.pub.mode == PublishMode::GridWide)
            return d <= m_config.gridWidePublishCells;

        /// CellRadius is treated as a total announce radius, not as an additive
        /// extension over the viewer ring. This keeps rules such as player->player
        /// 4 cells deterministic regardless of the configured default viewer ring.
        if (obj.pub.mode == PublishMode::CellRadius)
            return obj.pub.extraCells > 0 && d <= std::max(viewer.sub.radius, obj.pub.extraCells);

        return false;
    }

    /// Check whether publish-range alone keeps an object visible to a viewer.
    bool VisibilitySystem::isPublishedVisibleFor(const ObjectSlot* obj, const ObjectSlot* viewer, int objGid, int objLcid) const
    {
        if (!obj || !viewer)
            return false;

        const int d = cellChebDistGlobal(viewer->sub.gid, viewer->sub.lcx, viewer->sub.lcy, objGid, objLcid);
        if (d <= viewer->sub.radius)
            return false;

        return isWithinInterestReach(*viewer, *obj, objGid, objLcid);
    }

    /// Hide all objects in given cells for a viewer unless publish keeps them visible
    void VisibilitySystem::hideObjectsInCellsForViewer(ObjectHandle viewerH, const std::vector<CellRef>& cells)
    {
        const ObjectSlot* viewer = nullptr;

        if (!m_spatialIndex.tryGet(viewerH, viewer) || !viewer->sub.active || !viewer->sub.viewer)
            return;

        const auto stamp = nextCandidateQueryStamp();

        for (auto [gid, lcid] : cells)
        {
            const GridChunk* gp = m_spatialIndex.tryGetGrid(gid);
            if (!gp)
                continue;
            const CellChunk* cp = m_spatialIndex.tryGetCell(*gp, lcid);
            if (!cp)
                continue;
            for (size_t ci = 0; ci < static_cast<size_t>(Container::Count); ++ci)
            {
                for (auto oh : cp->byContainer[ci])
                {
                    if (!markCandidateOnce(oh, stamp))
                        continue;

                    const ObjectSlot* obj = nullptr;
                    if (!m_spatialIndex.tryGet(oh, obj))
                        continue;

                    const int objL = SpatialIndex::packCellFromPos(obj->pos);
                    const int objG = SpatialIndex::packGridFromPos(obj->pos);

                    if (isPublishedVisibleFor(obj, viewer, objG, objL))
                        continue;

                    emitHiddenOnce(viewer->meta.guid, obj->meta.guid);
                }
            }
        }
    }

    Unit* VisibilitySystem::resolveVisibilityRuleUnit(const ObjectSlot* viewer) const
    {
        if (!viewer || !viewer->native)
            return nullptr;

        auto* viewpoint = static_cast<Object*>(viewer->native);

        if (Unit* unit = viewpoint->ToUnit())
        {
            if (unit->m_playerControler && unit->m_playerControler->IsInWorld())
                return unit->m_playerControler;
            return unit;
        }

        if (auto* dyn = dynamic_cast<DynamicObject*>(viewpoint))
        {
            if (dyn->getDynamicType() != DYNAMIC_OBJECT_FARSIGHT_FOCUS)
                return nullptr;

            const WoWGuid casterGuid(dyn->getCasterGuid());
            const ObjectHandle casterH = m_spatialIndex.handleByGuid(casterGuid);
            const ObjectSlot* caster = nullptr;
            if (!casterH.id || !m_spatialIndex.tryGet(casterH, caster) || !caster || !caster->native)
                return nullptr;

            return static_cast<Object*>(caster->native)->ToUnit();
        }

        return nullptr;
    }

    bool VisibilitySystem::isPlayerBackedViewer(const ObjectSlot* viewer) const
    {
        Unit* ruleUnit = resolveVisibilityRuleUnit(viewer);
        return ruleUnit && ruleUnit->isPlayer();
    }

    float VisibilitySystem::getPublishedVisibilityDistanceSq(const ObjectSlot& obj) const noexcept
    {
        int rangeCells = 0;

        switch (obj.pub.mode)
        {
            case PublishMode::CellRadius:
                rangeCells = obj.pub.extraCells;
                break;
            case PublishMode::GridWide:
                rangeCells = m_config.gridWidePublishCells;
                break;
            case PublishMode::None:
            default:
                return 0.0f;
        }

        if (rangeCells <= 0)
            return 0.0f;

        const float distance = Cell::Size * static_cast<float>(rangeCells);
        return distance * distance;
    }

    bool VisibilitySystem::isVisibleToViewer(const ObjectSlot* obj, const ObjectSlot* viewer, int objGid, int objLcid) const
    {
        if (!obj || !viewer || !viewer->native || !obj->native)
            return false;

        if (!isWithinInterestReach(*viewer, *obj, objGid, objLcid))
            return false;

        Unit* ruleUnit = resolveVisibilityRuleUnit(viewer);
        auto* viewpoint = static_cast<Object*>(viewer->native);
        auto* object = static_cast<Object*>(obj->native);
        const float publishedVisibilityDistanceSq = getPublishedVisibilityDistanceSq(*obj);
        return ruleUnit ? ruleUnit->canSeeFrom(object, viewpoint, publishedVisibilityDistanceSq) : false;
    }

    bool VisibilitySystem::shouldRefreshViewerInterest(const ObjectSlot& viewer, const SpatialMoveResult& move) const
    {
        if (move.cellChanged)
            return true;

        if (!viewer.sub.lastInterestRefreshValid)
            return true;

        const float dx = move.newPos.x - viewer.sub.lastInterestRefreshPos.x;
        const float dy = move.newPos.y - viewer.sub.lastInterestRefreshPos.y;
        const float threshold = std::max(0.0f, m_config.viewerInterestRefreshDistance);
        return (dx * dx + dy * dy) >= (threshold * threshold);
    }

    void VisibilitySystem::markViewerInterestRefreshed(ObjectSlot& viewer, const LocationVector& pos)
    {
        viewer.sub.lastInterestRefreshPos = pos;
        viewer.sub.lastInterestRefreshValid = true;
    }

    void VisibilitySystem::refreshViewerInterest(ObjectHandle viewerH, ObjectSlot& viewer)
    {
        if (!viewer.sub.viewer)
            return;

        proximitySweepViewer(viewerH);
        emitPublishedForViewer(viewerH, /*isSubscribe*/true);
        markViewerInterestRefreshed(viewer, viewer.pos);
    }

    bool VisibilitySystem::shouldRefreshMovedObjectInterest(const ObjectSlot& object, const SpatialMoveResult& move) const
    {
        if (move.cellChanged)
            return true;

        if (!object.lastObjectInterestRefreshValid)
            return true;

        const float dx = move.newPos.x - object.lastObjectInterestRefreshPos.x;
        const float dy = move.newPos.y - object.lastObjectInterestRefreshPos.y;
        const float threshold = std::max(0.0f, m_config.movedObjectInterestRefreshDistance);
        return (dx * dx + dy * dy) >= (threshold * threshold);
    }

    void VisibilitySystem::markMovedObjectInterestRefreshed(ObjectSlot& object, const LocationVector& pos)
    {
        object.lastObjectInterestRefreshPos = pos;
        object.lastObjectInterestRefreshValid = true;
    }

    void VisibilitySystem::refreshMovedObjectInterest(ObjectHandle objectH, ObjectSlot& object)
    {
        std::vector<ObjectHandle> viewers;
        viewers.reserve(256);
        collectCandidateViewersForObject(objectH, viewers);

        for (auto viewerH : viewers)
            updateVisibilityPair(viewerH, objectH);

        markMovedObjectInterestRefreshed(object, object.pos);
    }

    void VisibilitySystem::updateVisibilityPair(ObjectHandle viewerH, ObjectHandle objH)
    {
        if (MapPartitioning::currentTask() != nullptr)
            m_taskPairChecks.fetch_add(1, std::memory_order_relaxed);
        else
            ++m_performanceCounters.pairChecks;
        const ObjectSlot* viewer = nullptr;
        const ObjectSlot* obj = nullptr;
        if (!m_spatialIndex.tryGet(viewerH, viewer) || !m_spatialIndex.tryGet(objH, obj))
            return;

        if (!viewer->sub.active || !viewer->sub.viewer)
            return;

        const int objGid = SpatialIndex::packGridFromPos(obj->pos);
        const int objLcid = SpatialIndex::packCellFromPos(obj->pos);
        if (isVisibleToViewer(obj, viewer, objGid, objLcid))
            emitVisibleOnce(viewer->meta.guid, obj->meta.guid);
        else
            emitHiddenOnce(viewer->meta.guid, obj->meta.guid);
    }

    void VisibilitySystem::collectCandidateViewersForObject(ObjectHandle objH, std::vector<ObjectHandle>& out) const
    {
        out.clear();

        const ObjectSlot* obj = nullptr;
        if (!m_spatialIndex.tryGet(objH, obj))
            return;

        const int objGid = SpatialIndex::packGridFromPos(obj->pos);
        const int objLcid = SpatialIndex::packCellFromPos(obj->pos);
        auto [objLcx, objLcy] = unpackCellId2(objLcid);

        const auto stamp = nextCandidateQueryStamp();

        auto addViewer = [&](ObjectHandle vh)
        {
            if (!markCandidateOnce(vh, stamp))
                return;

            const ObjectSlot* viewer = nullptr;
            if (!m_spatialIndex.tryGet(vh, viewer))
                return;

            if (!viewer->sub.active || !viewer->sub.viewer)
                return;

            if (isWithinInterestReach(*viewer, *obj, objGid, objLcid))
                out.push_back(vh);
        };

        int candidateRadius = 0;
        if (isPublishActive(obj->pub))
        {
            if (obj->pub.mode == PublishMode::GridWide)
                candidateRadius = std::max(candidateRadius, m_config.gridWidePublishCells);
            else if (obj->pub.mode == PublishMode::CellRadius)
                candidateRadius = std::max(candidateRadius, obj->pub.extraCells);
        }

        /// Normal objects only need the object's current cell because viewer rings
        /// are materialized as cell viewers. Published objects need a wider
        /// candidate scan so stationary publishers can announce to later viewers.
        if (candidateRadius <= 0)
        {
            if (const GridChunk* gp = m_spatialIndex.tryGetGrid(objGid))
            {
                if (const CellChunk* cp = m_spatialIndex.tryGetCell(*gp, objLcid))
                {
                    for (auto vh : cp->viewers)
                        addViewer(vh);
                }
            }
            return;
        }

        m_spatialIndex.forEachRingCell(objGid, objLcx, objLcy, candidateRadius, [&](int gid, int lcid)
        {
            const GridChunk* gp = m_spatialIndex.tryGetGrid(gid);
            if (!gp)
                return;
            const CellChunk* cp = m_spatialIndex.tryGetCell(*gp, lcid);
            if (!cp)
                return;
            for (auto vh : cp->viewers)
                addViewer(vh);
        });
    }

    bool VisibilitySystem::isPlayerSpatialPublisher(const ObjectSlot& obj) const
    {
        return obj.meta.container == Container::Players &&
            obj.pub.mode == PublishMode::CellRadius &&
            obj.pub.playersOnly &&
            obj.pub.extraCells > 0;
    }

    bool VisibilitySystem::isBucketedPublisher(const ObjectSlot& obj) const
    {
        if (!isPublishActive(obj.pub))
            return false;

        /// Player->Player publishing is resolved through the SpatialIndex around
        /// the viewer/object. Keeping every player in a global publisher list would
        /// make viewer refreshes scale with total map population.
        return !isPlayerSpatialPublisher(obj);
    }

    void VisibilitySystem::addPublishBucket(ObjectHandle who, const ObjectSlot& obj)
    {
        if (!isBucketedPublisher(obj))
            return;

        std::unique_lock<std::shared_mutex> bucketGuard(m_publishBucketMutex);

        if (obj.pub.mode == PublishMode::GridWide)
        {
            addUnique(m_gridWidePublishers, who);
            return;
        }

        if (obj.pub.mode == PublishMode::CellRadius)
            addUnique(m_cellRadiusPublishers, who);
    }

    void VisibilitySystem::removePublishBucket(ObjectHandle who)
    {
        auto removeFrom = [&](std::vector<ObjectHandle>& v, const char* name)
        {
            const auto before = std::count(v.begin(), v.end(), who);
            if (before > 1)
                sLogger.warning("vis sanity: duplicate handle in {} publish bucket id={} gen={} count={}", name, who.id, who.gen, before);

            v.erase(std::remove(v.begin(), v.end(), who), v.end());

            if (std::find(v.begin(), v.end(), who) != v.end())
                sLogger.warning("vis sanity: handle remained in {} publish bucket after removal id={} gen={}", name, who.id, who.gen);
        };

        std::unique_lock<std::shared_mutex> bucketGuard(m_publishBucketMutex);

        removeFrom(m_gridWidePublishers, "gridWide");
        removeFrom(m_cellRadiusPublishers, "cellRadius");
    }

    bool VisibilitySystem::isInPublishBucket(ObjectHandle who) const
    {
        return std::find(m_gridWidePublishers.begin(), m_gridWidePublishers.end(), who) != m_gridWidePublishers.end()
            || std::find(m_cellRadiusPublishers.begin(), m_cellRadiusPublishers.end(), who) != m_cellRadiusPublishers.end();
    }

    bool VisibilitySystem::hasCellSubscription(ObjectHandle who) const
    {
        for (const auto& [gid, grid] : m_spatialIndex.gridPointersSnapshot())
        {
            if (!grid)
                continue;

            const auto& g = *grid;
            for (const auto& cellPtr : g.cells)
            {
                if (!cellPtr)
                    continue;

                const auto& cell = *cellPtr;
                if (std::find(cell.viewers.begin(), cell.viewers.end(), who) != cell.viewers.end())
                    return true;
                if (std::find(cell.activators.begin(), cell.activators.end(), who) != cell.activators.end())
                    return true;
            }
        }
        return false;
    }

    void VisibilitySystem::collectPlayerPublishersAroundCell(int gid, int lcx, int lcy, int radiusCells,
        std::vector<ObjectHandle>& out, std::uint64_t stamp) const
    {
        if (radiusCells <= 0)
            return;

        m_spatialIndex.forEachRingCell(gid, lcx, lcy, radiusCells, [&](int cgid, int clcid)
        {
            const GridChunk* gp = m_spatialIndex.tryGetGrid(cgid);
            if (!gp)
                return;

            const CellChunk* cp = m_spatialIndex.tryGetCell(*gp, clcid);
            if (!cp)
                return;
            const auto& players = cp->byContainer[static_cast<std::size_t>(Container::Players)];
            for (auto oh : players)
            {
                if (markCandidateOnce(oh, stamp))
                    out.push_back(oh);
            }
        });
    }

    void VisibilitySystem::reconcilePublishedCandidateForViewerMove(ObjectHandle viewerH, const ObjectSlot& viewer, ObjectHandle objH,
        int oldGid, int oldLcid, int newGid, int newLcid)
    {
        const ObjectSlot* obj = nullptr;
        if (!m_spatialIndex.tryGet(objH, obj))
            return;
        if (!isPublishActive(obj->pub))
            return;
        if (obj->pub.playersOnly && !isPlayerBackedViewer(&viewer))
            return;

        auto [oldLcx, oldLcy] = unpackCellId2(oldLcid);
        auto [newLcx, newLcy] = unpackCellId2(newLcid);

        const int objG = SpatialIndex::packGridFromPos(obj->pos);
        const int objL = SpatialIndex::packCellFromPos(obj->pos);

        const int oldD = cellChebDistGlobal(oldGid, oldLcx, oldLcy, objG, objL);
        const int newD = cellChebDistGlobal(newGid, newLcx, newLcy, objG, objL);

        const bool oldRing = oldD <= viewer.sub.radius;
        const bool newRing = newD <= viewer.sub.radius;
        /// isWithinInterestReach uses the viewer's current subscription position.
        /// For the old side, reproduce the same reach rule with the old distance.
        bool oldPublished = false;
        if (!oldRing)
        {
            if (obj->pub.mode == PublishMode::GridWide)
                oldPublished = oldD <= m_config.gridWidePublishCells;
            else if (obj->pub.mode == PublishMode::CellRadius)
                oldPublished = obj->pub.extraCells > 0 && oldD <= std::max(viewer.sub.radius, obj->pub.extraCells);
        }

        bool newPublished = false;
        if (!newRing)
        {
            if (obj->pub.mode == PublishMode::GridWide)
                newPublished = newD <= m_config.gridWidePublishCells;
            else if (obj->pub.mode == PublishMode::CellRadius)
                newPublished = obj->pub.extraCells > 0 && newD <= std::max(viewer.sub.radius, obj->pub.extraCells);
        }

        if (!oldPublished && newPublished)
        {
            updateVisibilityPair(viewerH, objH);
            return;
        }

        if (oldPublished && !newPublished && !newRing)
        {
            emitHiddenOnce(viewer.meta.guid, obj->meta.guid);
            return;
        }
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Visible tracking helpers
    //////////////////////////////////////////////////////////////////////////////////////////
    // The two tables below have locks of their own (GuidSetTable), so reading them needs no
    // structure gate: every packet that goes to the players around an object asks here.
    void VisibilitySystem::collectViewersOf(const WoWGuid& object, std::vector<WoWGuid>& out) const
    {
        thread_local std::vector<std::uint64_t> s_raws;
        s_raws.clear();
        m_seenBy.copyTo(object.getRawGuid(), s_raws);

        out.reserve(out.size() + s_raws.size());
        for (const std::uint64_t vraw : s_raws)
            out.emplace_back(WoWGuid(vraw));
    }

    void VisibilitySystem::collectVisibleObjectsForViewer(const WoWGuid& viewer, std::vector<WoWGuid>& out) const
    {
        thread_local std::vector<std::uint64_t> s_raws;
        s_raws.clear();
        m_visibleNow.copyTo(viewer.getRawGuid(), s_raws);

        out.reserve(out.size() + s_raws.size());
        for (const std::uint64_t oraw : s_raws)
            out.emplace_back(WoWGuid(oraw));
    }

    void VisibilitySystem::clearVisibleObjectsForViewer(const WoWGuid& viewer, std::vector<WoWGuid>& out)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        std::vector<std::uint64_t> objects;
        forgetVisibleObjectsOf(viewer.getRawGuid(), objects);

        out.reserve(out.size() + objects.size());
        for (const std::uint64_t raw : objects)
            out.emplace_back(WoWGuid(raw));
    }

    void VisibilitySystem::resetViewerForRelocation(ObjectHandle who, std::vector<WoWGuid>& out)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s) || !s)
            return;

        const WoWGuid viewerGuid = s->meta.guid;

        /// First remove the tracked visible-pair state. The caller sends the
        /// actual OutOfRange packet immediately from the returned GUID list.
        clearVisibleObjectsForViewer(viewerGuid, out);

        if (!s->sub.active)
            return;

        const int gid = s->sub.gid;
        const int lcx = s->sub.lcx;
        const int lcy = s->sub.lcy;
        const int radius = s->sub.radius;

        /// Remove stale subscriptions synchronously before applying the new role state.
        /// here: Release Spirit / same-map teleport changes position immediately,
        /// so leaving the old viewer ring in cells until later can recreate stale
        /// creatures from the death location.
        if (s->sub.viewer)
            unsubscribeRing(who, gid, lcx, lcy, radius, /*asPlayer*/true);

        if (s->sub.activator)
            unsubscribeRing(who, gid, lcx, lcy, radius, /*asPlayer*/false);

        s->sub = {};
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Metrics
    //////////////////////////////////////////////////////////////////////////////////////////
    VisSnapshot VisibilitySystem::snapshot() const
    {
        const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        VisSnapshot s;
        s.grids = m_spatialIndex.gridCount();
        s.poolLive = m_spatialIndex.liveCount();
        s.guidIndex = m_spatialIndex.guidCount();
        s.gridWidePublishers = m_gridWidePublishers.size();
        s.cellRadiusPublishers = m_cellRadiusPublishers.size();

        for (auto const& [gid, grid] : m_spatialIndex.gridPointersSnapshot())
        {
            if (!grid)
                continue;

            const auto& g = *grid;
            s.cells += static_cast<std::size_t>(std::count_if(g.cells.begin(), g.cells.end(), [](const auto& cell) { return static_cast<bool>(cell); }));

            const int active = g.activeCells;
            if (active > 0 || isGridPinned(gid))
                ++s.activeGrids;

            if (active > 0)
                s.activeCells += static_cast<size_t>(active);

            for (size_t i = 0; i < s.owners.size(); ++i)
            {
                s.owners[i] += g.owners[i].size();
                for (auto h : g.owners[i])
                {
                    const ObjectSlot* slot = nullptr;
                    if (!m_spatialIndex.tryGet(h, slot))
                        continue;

                    s.nearCacheGuidsCapacity += slot->nearCache.guids.capacity();
                    s.nearCacheStampsCapacity += slot->nearCache.stamps.capacity();
                    s.nearCacheCachedGuids += slot->nearCache.guids.size();
                }
            }

            for (auto const& cellPtr : g.cells)
            {
                if (!cellPtr)
                    continue;

                const auto& cell = *cellPtr;
                s.cellViewers += cell.viewers.size();
                s.cellActivators += cell.activators.size();
            }
        }

        {
            m_visibleNow.count(s.visibleViewers, s.visiblePairs);
            m_seenBy.count(s.seenObjects, s.seenPairs);
        }

        return s;
    }

    void VisibilitySystem::logMemoryDiagnostics(const char* reason) const
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        const auto s = snapshot();
        const auto idx = [](Container c) { return static_cast<std::size_t>(c); };

        sLogger.warning(
            "vismem: reason={} grids={} activeGrids={} cells={} activeCells={} poolLive={} guidIndex={} "
            "owners[coro={},cre={},dyn={},go={},plr={},trans={},pet={},unk={}] "
            "cellViewers={} cellActivators={} visibleViewers={} visiblePairs={} seenObjects={} seenPairs={} "
            "publishers[gridWide={},cellRadius={}] nearCache[cachedGuids={},guidCap={},stampCap={}]",
            reason ? reason : "",
            s.grids,
            s.activeGrids,
            s.cells,
            s.activeCells,
            s.poolLive,
            s.guidIndex,
            s.owners[idx(Container::Corpses)],
            s.owners[idx(Container::Creatures)],
            s.owners[idx(Container::DynamicObjects)],
            s.owners[idx(Container::GameObjects)],
            s.owners[idx(Container::Players)],
            s.owners[idx(Container::Transporter)],
            s.owners[idx(Container::Pets)],
            s.owners[idx(Container::Unknown)],
            s.cellViewers,
            s.cellActivators,
            s.visibleViewers,
            s.visiblePairs,
            s.seenObjects,
            s.seenPairs,
            s.gridWidePublishers,
            s.cellRadiusPublishers,
            s.nearCacheCachedGuids,
            s.nearCacheGuidsCapacity,
            s.nearCacheStampsCapacity);
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Spatial lifecycle event entry points
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::onObjectAdded(ObjectHandle h)
    {
        const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        const ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(h, s))
            return;

        notifySpawn(h);
    }

    void VisibilitySystem::onObjectRemoving(ObjectHandle h)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(h, s))
            return;

        hideObjectFromKnownViewers(s->meta.guid);

        if (s->interest.autonomous)
            setAutonomousResidency(h, false);

        if (s->sub.active)
        {
            const auto cells = m_spatialIndex.buildRingCells(s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius);

            if (s->sub.viewer)
            {
                hideObjectsInCellsForViewer(h, cells);
                emitPublishedForViewer(h, /*isSubscribe*/false);
                unsubscribeRing(h, s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius, /*asPlayer*/true);

                std::vector<std::uint64_t> objects;
                forgetVisibleObjectsOf(s->meta.guid.getRawGuid(), objects);
            }

            if (s->sub.activator)
                unsubscribeRing(h, s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius, /*asPlayer*/false);

            if (hasCellSubscription(h))
                sLogger.warning("vis sanity: handle still subscribed after unsubscribeRing during remove guid={} id={} gen={}", s->meta.guid.getRawGuid(), h.id, h.gen);

            s->sub = {};
        }

        notifyDespawn(h);
        removePublishBucket(h);

        if (isInPublishBucket(h))
            sLogger.warning("vis sanity: handle still in publish bucket after onObjectRemoving guid={} id={} gen={}", s->meta.guid.getRawGuid(), h.id, h.gen);
    }

    bool VisibilitySystem::tryEnterMoveInTask(ObjectHandle h, const LocationVector& newPos, const TaskCells& cells)
    {
        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(h, s))
            return false;

        // the same cell: nothing of the structure of the map changes. The next cell of the
        // same grid: see tryEnterCellStepInTask().
        const int gid = SpatialIndex::packGridFromPos(newPos);
        const int lcid = SpatialIndex::packCellFromPos(newPos);
        if (SpatialIndex::packGridFromPos(s->pos) != gid)
            return false;

        if (SpatialIndex::packCellFromPos(s->pos) != lcid)
            return tryEnterCellStepInTask(h, *s, newPos, cells);

        SpatialMoveResult move;
        move.handle = h;
        move.valid = true;
        move.moved = true;
        move.oldPos = s->pos;
        move.newPos = newPos;

        const bool refreshObject = shouldRefreshMovedObjectInterest(*s, move);
        const bool refreshViewer = s->sub.active && s->sub.viewer && shouldRefreshViewerInterest(*s, move);

        // below the distances that make onObjectMoved() look at the visibility again: only
        // what SpatialIndex::moveObject() does for a move inside a cell
        if (!refreshObject && !refreshViewer)
        {
            s->pos = newPos;
            s->nearCache.invalidate();
            return true;
        }

        // The look at the visibility. First everything is checked, without a change: every
        // object the two refreshes read or write has to stand in the cells of this task. Then
        // no other task works on them, and the map thread waits for the tasks.
        const auto [gridX, gridY] = unpackGridId(gid);
        const auto [localX, localY] = unpackCellId2(lcid);
        const int cellX = gridX * Cell::CellsPerTile + localX;
        const int cellY = gridY * Cell::CellsPerTile + localY;

        thread_local std::vector<ObjectHandle> s_viewers;
        thread_local std::vector<ObjectHandle> s_publishers;
        s_viewers.clear();
        s_publishers.clear();

        if (refreshViewer)
        {
            // only a unit that looks with its own eyes, from the cell it stands on
            auto* viewpoint = static_cast<Object*>(s->native);
            Unit* ownUnit = viewpoint != nullptr ? viewpoint->ToUnit() : nullptr;
            if (ownUnit == nullptr || resolveVisibilityRuleUnit(s) != ownUnit)
                return false;

            if (s->sub.gid != gid || s->sub.lcx != localX || s->sub.lcy != localY)
                return false;

            // the ring it sweeps, and the players that are announced to a player further out
            const int reach = std::max(s->sub.radius, ownUnit->isPlayer() ? m_config.playerPublishCells : 0);
            if (!cells.containsRing(cellX, cellY, reach))
                return false;

            // The publishers of the two lists stand anywhere on the map. One that is out of
            // reach is left out: for it nothing changes while neither of the two leaves its
            // cell. One in reach has to stand in the cells of this task.
            {
                std::shared_lock<std::shared_mutex> bucketGuard(m_publishBucketMutex);
                s_publishers.insert(s_publishers.end(), m_gridWidePublishers.begin(), m_gridWidePublishers.end());
                s_publishers.insert(s_publishers.end(), m_cellRadiusPublishers.begin(), m_cellRadiusPublishers.end());
            }

            std::size_t kept = 0;
            for (const ObjectHandle publisherH : s_publishers)
            {
                const ObjectSlot* publisher = nullptr;
                if (!m_spatialIndex.tryGet(publisherH, publisher))
                    continue;

                const int publisherGid = SpatialIndex::packGridFromPos(publisher->pos);
                const int publisherLcid = SpatialIndex::packCellFromPos(publisher->pos);
                if (!isWithinInterestReach(*s, *publisher, publisherGid, publisherLcid))
                    continue;

                const auto [publisherGridX, publisherGridY] = unpackGridId(publisherGid);
                const auto [publisherLocalX, publisherLocalY] = unpackCellId2(publisherLcid);
                if (!cells.containsRing(publisherGridX * Cell::CellsPerTile + publisherLocalX, publisherGridY * Cell::CellsPerTile + publisherLocalY, 0))
                    return false;

                s_publishers[kept++] = publisherH;
            }
            s_publishers.resize(kept);
        }

        if (refreshObject)
        {
            // who may see the object: read from its cell, or from the ring it is announced in
            int announceCells = 0;
            if (isPublishActive(s->pub))
            {
                if (s->pub.mode == PublishMode::GridWide)
                    announceCells = m_config.gridWidePublishCells;
                else if (s->pub.mode == PublishMode::CellRadius)
                    announceCells = s->pub.extraCells;
            }

            if (!cells.containsRing(cellX, cellY, std::max(0, announceCells)))
                return false;

            collectCandidateViewersForObject(h, s_viewers);

            for (const ObjectHandle viewerH : s_viewers)
            {
                const ObjectSlot* viewer = nullptr;
                if (!m_spatialIndex.tryGet(viewerH, viewer))
                    continue;

                // the viewer stands in the cells of this task, and looks with its own eyes
                const auto [viewerGridX, viewerGridY] = unpackGridId(viewer->sub.gid);
                if (!cells.containsRing(viewerGridX * Cell::CellsPerTile + viewer->sub.lcx, viewerGridY * Cell::CellsPerTile + viewer->sub.lcy, 0))
                    return false;

                auto* viewpoint = static_cast<Object*>(viewer->native);
                Unit* ownUnit = viewpoint != nullptr ? viewpoint->ToUnit() : nullptr;
                if (ownUnit == nullptr || resolveVisibilityRuleUnit(viewer) != ownUnit)
                    return false;
            }
        }

        // Now the move, in the order of SpatialIndex::moveObject() and onObjectMoved().
        s->pos = newPos;
        s->nearCache.invalidate();

        if (refreshViewer)
        {
            sweepViewerRing(h);
            emitPublishedForViewer(h, /*isSubscribe*/true, &s_publishers);
            markViewerInterestRefreshed(*s, s->pos);
        }

        if (refreshObject)
        {
            // (the sweep above asked for candidates too, it used other lists)
            for (const ObjectHandle viewerH : s_viewers)
                updateVisibilityPair(viewerH, h);

            markMovedObjectInterestRefreshed(*s, s->pos);
        }

        return true;
    }

    bool VisibilitySystem::tryEnterCellStepInTask(ObjectHandle h, ObjectSlot& s, const LocationVector& newPos, const TaskCells& cells)
    {
        constexpr int cellsPerGrid = Cell::CellsPerTile;
        constexpr int totalCellsPerAxis = Terrain::TilesCount * cellsPerGrid;

        const int gid = SpatialIndex::packGridFromPos(newPos);
        const int oldLcid = SpatialIndex::packCellFromPos(s.pos);
        const int newLcid = SpatialIndex::packCellFromPos(newPos);
        const auto [gridX, gridY] = unpackGridId(gid);
        const auto [oldLocalX, oldLocalY] = unpackCellId2(oldLcid);
        const auto [newLocalX, newLocalY] = unpackCellId2(newLcid);
        const int oldX = gridX * cellsPerGrid + oldLocalX;
        const int oldY = gridY * cellsPerGrid + oldLocalY;
        const int newX = gridX * cellsPerGrid + newLocalX;
        const int newY = gridY * cellsPerGrid + newLocalY;

        // one cell further, not a jump
        if (std::abs(newX - oldX) > 1 || std::abs(newY - oldY) > 1)
            return false;

        const auto globalCell = [](int cellGid, int localX, int localY)
        {
            const auto [cellGridX, cellGridY] = unpackGridId(cellGid);
            return std::pair{ cellGridX * Cell::CellsPerTile + localX, cellGridY * Cell::CellsPerTile + localY };
        };

        // a viewer the task may look at: it stands in the cells of the task, with its own eyes
        const auto isOwnViewerInCells = [&](const ObjectSlot& viewer)
        {
            const auto [viewerX, viewerY] = globalCell(viewer.sub.gid, viewer.sub.lcx, viewer.sub.lcy);
            if (!cells.containsRing(viewerX, viewerY, 0))
                return false;

            auto* viewpoint = static_cast<Object*>(viewer.native);
            Unit* ownUnit = viewpoint != nullptr ? viewpoint->ToUnit() : nullptr;
            return ownUnit != nullptr && resolveVisibilityRuleUnit(&viewer) == ownUnit;
        };

        thread_local std::vector<CellRef> s_left;
        thread_local std::vector<CellRef> s_entered;
        thread_local std::vector<ObjectHandle> s_viewers;
        thread_local std::vector<ObjectHandle> s_publishers;
        s_left.clear();
        s_entered.clear();
        s_viewers.clear();
        s_publishers.clear();

        // First everything is checked, without a change (as in tryEnterMoveInTask()).

        // 1. The ring of cells the object itself is entered in, as viewer or as activator.
        if (s.sub.active)
        {
            if (s.sub.gid != gid || s.sub.lcx != oldLocalX || s.sub.lcy != oldLocalY)
                return false;

            const int radius = s.sub.radius;
            int reach = radius;

            if (s.sub.viewer)
            {
                if (!isOwnViewerInCells(s))
                    return false;

                if (static_cast<Object*>(s.native)->isPlayer())
                    reach = std::max(reach, m_config.playerPublishCells);
            }

            if (!cells.containsRing(oldX, oldY, reach) || !cells.containsRing(newX, newY, reach))
                return false;

            if (oldX - radius < 0 || oldX + radius >= totalCellsPerAxis || oldY - radius < 0 || oldY + radius >= totalCellsPerAxis ||
                newX - radius < 0 || newX + radius >= totalCellsPerAxis || newY - radius < 0 || newY + radius >= totalCellsPerAxis)
                return false;

            collectStepStrips(oldX, oldY, newX, newY, radius, s_left, s_entered);

            // A grid that is not there yet, or one that wakes up with this step, loads
            // terrain and spawns: that is for the map thread.
            for (const auto& [cellGid, cellLcid] : s_entered)
            {
                const GridChunk* grid = m_spatialIndex.tryGetGrid(cellGid);
                if (grid == nullptr || (s.sub.activator && grid->activeCells <= 0))
                    return false;
            }

            if (s.sub.viewer)
            {
                // The publishers of the two lists stand anywhere on the map. One that is out
                // of reach before and after the step is left out, one in reach has to stand in
                // the cells of this task.
                {
                    std::shared_lock<std::shared_mutex> bucketGuard(m_publishBucketMutex);
                    s_publishers.insert(s_publishers.end(), m_gridWidePublishers.begin(), m_gridWidePublishers.end());
                    s_publishers.insert(s_publishers.end(), m_cellRadiusPublishers.begin(), m_cellRadiusPublishers.end());
                }

                std::size_t kept = 0;
                for (const ObjectHandle publisherH : s_publishers)
                {
                    const ObjectSlot* publisher = nullptr;
                    if (!m_spatialIndex.tryGet(publisherH, publisher))
                        continue;

                    int publisherReach = radius;
                    if (publisher->pub.mode == PublishMode::GridWide)
                        publisherReach = std::max(publisherReach, m_config.gridWidePublishCells);
                    else if (publisher->pub.mode == PublishMode::CellRadius)
                        publisherReach = std::max(publisherReach, publisher->pub.extraCells);

                    const int publisherGid = SpatialIndex::packGridFromPos(publisher->pos);
                    const auto [publisherLocalX, publisherLocalY] = unpackCellId2(SpatialIndex::packCellFromPos(publisher->pos));
                    const auto [publisherX, publisherY] = globalCell(publisherGid, publisherLocalX, publisherLocalY);

                    const int oldDistance = std::max(std::abs(publisherX - oldX), std::abs(publisherY - oldY));
                    const int newDistance = std::max(std::abs(publisherX - newX), std::abs(publisherY - newY));
                    if (std::min(oldDistance, newDistance) > publisherReach)
                        continue;

                    if (!cells.containsRing(publisherX, publisherY, 0))
                        return false;

                    s_publishers[kept++] = publisherH;
                }
                s_publishers.resize(kept);
            }
        }

        // 2. Who looks at the object: the viewers of the cell it leaves, and the viewers of
        // the cells it is announced in from its new cell.
        int announceCells = 0;
        if (isPublishActive(s.pub))
        {
            if (s.pub.mode == PublishMode::GridWide)
                announceCells = m_config.gridWidePublishCells;
            else if (s.pub.mode == PublishMode::CellRadius)
                announceCells = std::max(0, s.pub.extraCells);

            // the players of the grids around are asked when a publisher changes its cell
            const int gridsAround = (announceCells + cellsPerGrid - 1) / cellsPerGrid;
            if (!cells.containsRing(gridX * cellsPerGrid, gridY * cellsPerGrid, gridsAround * cellsPerGrid) ||
                !cells.containsRing(gridX * cellsPerGrid + cellsPerGrid - 1, gridY * cellsPerGrid + cellsPerGrid - 1, gridsAround * cellsPerGrid))
                return false;
        }

        if (!cells.containsRing(oldX, oldY, 0) || !cells.containsRing(newX, newY, announceCells))
            return false;

        {
            const auto stamp = nextCandidateQueryStamp();
            bool allInCells = true;

            const auto checkCellViewers = [&](int cellGid, int cellLcid)
            {
                if (!allInCells)
                    return;

                const GridChunk* grid = m_spatialIndex.tryGetGrid(cellGid);
                if (grid == nullptr)
                    return;

                const CellChunk* cell = m_spatialIndex.tryGetCell(*grid, cellLcid);
                if (cell == nullptr)
                    return;

                for (const ObjectHandle viewerH : cell->viewers)
                {
                    if (viewerH == h || !markCandidateOnce(viewerH, stamp))
                        continue;

                    const ObjectSlot* viewer = nullptr;
                    if (!m_spatialIndex.tryGet(viewerH, viewer))
                        continue;

                    if (!isOwnViewerInCells(*viewer))
                    {
                        allInCells = false;
                        return;
                    }
                }
            };

            checkCellViewers(gid, oldLcid);
            m_spatialIndex.forEachRingCell(gid, newLocalX, newLocalY, announceCells, checkCellViewers);

            if (!allInCells)
                return false;
        }

        // Now the move, in the order of SpatialIndex::moveObject() and onObjectMoved().
        m_spatialIndex.moveToCellOfGridInTask(h, s, newPos, gid, oldLcid, newLcid);

        if (s.sub.active)
        {
            // new cells first, then the old ones (see onObjectMoved())
            for (const auto& [cellGid, cellLcid] : s_entered)
            {
                if (s.sub.activator)
                    cellSubscribe(h, cellGid, cellLcid, false);
                if (s.sub.viewer)
                    cellSubscribe(h, cellGid, cellLcid, true);
            }

            for (const auto& [cellGid, cellLcid] : s_left)
            {
                if (s.sub.viewer)
                    cellUnsubscribe(h, cellGid, cellLcid, true);
                if (s.sub.activator)
                    cellUnsubscribe(h, cellGid, cellLcid, false);
            }

            s.sub.lcx = newLocalX;
            s.sub.lcy = newLocalY;

            if (s.sub.viewer)
            {
                hideObjectsInCellsForViewer(h, s_left);

                sweepViewerRing(h);
                emitPublishedForViewer(h, /*isSubscribe*/true, &s_publishers);
                markViewerInterestRefreshed(s, s.pos);

                reconcilePublishedForViewerMove(h, gid, oldLcid, gid, newLcid, &s_publishers);
            }
        }

        notifyCrossCellMove(h, gid, oldLcid, gid, newLcid);
        emitPublishedForPublisherMove(h, gid, oldLcid, gid, newLcid);

        collectCandidateViewersForObject(h, s_viewers);
        for (const ObjectHandle viewerH : s_viewers)
            updateVisibilityPair(viewerH, h);

        markMovedObjectInterestRefreshed(s, s.pos);
        return true;
    }

    void VisibilitySystem::onObjectMoved(ObjectHandle h, const SpatialMoveResult& move)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        if (!move.valid)
            return;

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(h, s))
            return;

        if (move.gridChanged && s->interest.autonomous)
            moveAutonomousResidency(h, move.oldGrid, move.newGrid);

        if (s->sub.active)
        {
            if (move.cellChanged)
            {
                auto [lcx, lcy] = worldToLocal(move.newPos);

                std::vector<CellRef> toUnsub;
                std::vector<CellRef> toSub;

                const int radius = s->sub.radius;
                constexpr int cellsPerGrid = Cell::CellsPerTile;
                constexpr int totalCellsPerAxis = Terrain::TilesCount * cellsPerGrid;

                auto [oldGx, oldGy] = unpackGridId(s->sub.gid);
                auto [newGx, newGy] = unpackGridId(move.newGrid);
                const int oldCenterX = oldGx * cellsPerGrid + s->sub.lcx;
                const int oldCenterY = oldGy * cellsPerGrid + s->sub.lcy;
                const int newCenterX = newGx * cellsPerGrid + lcx;
                const int newCenterY = newGy * cellsPerGrid + lcy;
                const int dx = newCenterX - oldCenterX;
                const int dy = newCenterY - oldCenterY;

                const bool singleCellStep =
                    std::abs(dx) <= 1 && std::abs(dy) <= 1 && (dx != 0 || dy != 0);
                const bool awayFromMapEdge =
                    oldCenterX - radius >= 0 && oldCenterX + radius < totalCellsPerAxis &&
                    oldCenterY - radius >= 0 && oldCenterY + radius < totalCellsPerAxis &&
                    newCenterX - radius >= 0 && newCenterX + radius < totalCellsPerAxis &&
                    newCenterY - radius >= 0 && newCenterY + radius < totalCellsPerAxis;

                if (singleCellStep && awayFromMapEdge)
                {
                    collectStepStrips(oldCenterX, oldCenterY, newCenterX, newCenterY, radius, toUnsub, toSub);
                }
                else
                {
                    /// Teleports, multi-cell moves and map-edge transitions use the
                    /// general path so the existing clamping semantics stay intact.
                    const auto oldCells = m_spatialIndex.buildRingCells(
                        s->sub.gid, s->sub.lcx, s->sub.lcy, radius);
                    const auto newCells = m_spatialIndex.buildRingCells(
                        move.newGrid, lcx, lcy, radius);

                    toUnsub.reserve(oldCells.size());
                    toSub.reserve(newCells.size());

                    std::set_difference(oldCells.begin(), oldCells.end(),
                        newCells.begin(), newCells.end(),
                        std::back_inserter(toUnsub));
                    std::set_difference(newCells.begin(), newCells.end(),
                        oldCells.begin(), oldCells.end(),
                        std::back_inserter(toSub));
                }

                /// Add new cells before removing old ones so activators cannot
                /// temporarily drop activeCells to zero while crossing a border.
                for (auto [gid, lcid] : toSub)
                {
                    if (s->sub.activator)
                    {
                        cellSubscribe(h, gid, lcid, false);
                    }
                    if (s->sub.viewer)
                    {
                        cellSubscribe(h, gid, lcid, true);
                    }
                }

                for (auto [gid, lcid] : toUnsub)
                {
                    if (s->sub.viewer)
                    {
                        cellUnsubscribe(h, gid, lcid, true);
                    }
                    if (s->sub.activator)
                    {
                        cellUnsubscribe(h, gid, lcid, false);
                    }
                }

                const int oldG = s->sub.gid;
                const int oldLcx = s->sub.lcx;
                const int oldLcy = s->sub.lcy;
                s->sub.gid = move.newGrid;
                s->sub.lcx = lcx;
                s->sub.lcy = lcy;

                if (s->sub.viewer)
                    hideObjectsInCellsForViewer(h, toUnsub);

                if (s->sub.viewer && shouldRefreshViewerInterest(*s, move))
                    refreshViewerInterest(h, *s);

                if (s->sub.viewer)
                    reconcilePublishedForViewerMove(h, oldG, packCellId(oldLcx, oldLcy), move.newGrid, packCellId(lcx, lcy));
            }
            else if (s->sub.viewer && shouldRefreshViewerInterest(*s, move))
            {
                refreshViewerInterest(h, *s);
            }
        }

        if (move.gridChanged)
        {
            for (auto& f : m_eventHub.onGridChanged)
                f(m_spatialIndex.meta(h).guid, move.oldGrid, move.newGrid);
        }

        if (move.cellChanged)
        {
            notifyCrossCellMove(h, move.oldGrid, move.oldCell, move.newGrid, move.newCell);
            emitPublishedForPublisherMove(h, move.oldGrid, move.oldCell, move.newGrid, move.newCell);
        }

        if (shouldRefreshMovedObjectInterest(*s, move))
            refreshMovedObjectInterest(h, *s);
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Subscriptions (public API)
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::subscribeViewer(ObjectHandle who, int radiusCells)
    {
        const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s))
            return;

        const int gid = SpatialIndex::packGridFromPos(s->pos);
        auto [lcx, lcy] = worldToLocal(s->pos);

        const bool addViewer = s->sub.active && !s->sub.viewer;

        if (!s->sub.active)
        {
            s->sub = { radiusCells, true, false, true, gid, lcx, lcy };
            const auto cells = m_spatialIndex.buildRingCells(gid, lcx, lcy, radiusCells);

            for (auto [ngid, nlcid] : cells)
                cellSubscribe(who, ngid, nlcid, /*asPlayer*/true);

            if (!m_spatialIndex.tryGet(who, s))
                return;

            refreshViewerInterest(who, *s);
            return;
        }

        if (radiusCells > s->sub.radius)
        {
            const int oldGid = s->sub.gid;
            const int oldLcx = s->sub.lcx;
            const int oldLcy = s->sub.lcy;
            const int oldRadius = s->sub.radius;
            const bool wasActivator = s->sub.activator;

            const auto oldCells = m_spatialIndex.buildRingCells(oldGid, oldLcx, oldLcy, oldRadius);
            const auto newCells = m_spatialIndex.buildRingCells(oldGid, oldLcx, oldLcy, radiusCells);

            std::vector<CellRef> toAdd;
            std::set_difference(newCells.begin(), newCells.end(),
                oldCells.begin(), oldCells.end(),
                std::back_inserter(toAdd));

            for (auto [ngid, nlcid] : toAdd)
            {
                if (wasActivator)
                    cellSubscribe(who, ngid, nlcid, /*asPlayer*/false);
                cellSubscribe(who, ngid, nlcid, /*asPlayer*/true);
            }

            if (!m_spatialIndex.tryGet(who, s))
                return;

            s->sub.radius = radiusCells;
        }

        if (addViewer)
        {
            if (!m_spatialIndex.tryGet(who, s))
                return;

            const int subGid = s->sub.gid;
            const int subLcx = s->sub.lcx;
            const int subLcy = s->sub.lcy;
            const int subRadius = s->sub.radius;
            const auto cells = m_spatialIndex.buildRingCells(subGid, subLcx, subLcy, subRadius);

            for (auto [ngid, nlcid] : cells)
                cellSubscribe(who, ngid, nlcid, /*asPlayer*/true);

            if (!m_spatialIndex.tryGet(who, s))
                return;

            s->sub.viewer = true;
        }

        if (!m_spatialIndex.tryGet(who, s))
            return;

        if (s->sub.viewer)
            refreshViewerInterest(who, *s);
    }

    void VisibilitySystem::subscribeActivator(ObjectHandle who, int radiusCells)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s))
            return;

        const int gid = SpatialIndex::packGridFromPos(s->pos);
        auto [lcx, lcy] = worldToLocal(s->pos);

        const bool addActivator = s->sub.active && !s->sub.activator;

        if (!s->sub.active)
        {
            s->sub = { radiusCells, false, true, true, gid, lcx, lcy };
            const auto cells = m_spatialIndex.buildRingCells(gid, lcx, lcy, radiusCells);

            for (auto [ngid, nlcid] : cells)
                cellSubscribe(who, ngid, nlcid, /*asPlayer*/false);
            return;
        }

        if (radiusCells > s->sub.radius)
        {
            const int oldGid = s->sub.gid;
            const int oldLcx = s->sub.lcx;
            const int oldLcy = s->sub.lcy;
            const int oldRadius = s->sub.radius;
            const bool wasViewer = s->sub.viewer;

            const auto oldCells = m_spatialIndex.buildRingCells(oldGid, oldLcx, oldLcy, oldRadius);
            const auto newCells = m_spatialIndex.buildRingCells(oldGid, oldLcx, oldLcy, radiusCells);

            std::vector<CellRef> toAdd;
            std::set_difference(newCells.begin(), newCells.end(),
                oldCells.begin(), oldCells.end(),
                std::back_inserter(toAdd));

            for (auto [ngid, nlcid] : toAdd)
            {
                cellSubscribe(who, ngid, nlcid, /*asPlayer*/false);
                if (wasViewer)
                    cellSubscribe(who, ngid, nlcid, /*asPlayer*/true);
            }

            if (!m_spatialIndex.tryGet(who, s))
                return;

            s->sub.radius = radiusCells;
        }

        if (addActivator)
        {
            if (!m_spatialIndex.tryGet(who, s))
                return;

            const int subGid = s->sub.gid;
            const int subLcx = s->sub.lcx;
            const int subLcy = s->sub.lcy;
            const int subRadius = s->sub.radius;
            const auto cells = m_spatialIndex.buildRingCells(subGid, subLcx, subLcy, subRadius);

            for (auto [ngid, nlcid] : cells)
                cellSubscribe(who, ngid, nlcid, /*asPlayer*/false);

            if (!m_spatialIndex.tryGet(who, s))
                return;

            s->sub.activator = true;
        }
    }

    void VisibilitySystem::unsubscribe(ObjectHandle who)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s) || !s->sub.active)
            return;

        const auto cells = m_spatialIndex.buildRingCells(s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius);
        if (s->sub.viewer)
        {
            hideObjectsInCellsForViewer(who, cells);
            emitPublishedForViewer(who, /*isSubscribe*/false);
            unsubscribeRing(who, s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius, /*asPlayer*/true);
        }

        if (s->sub.activator)
            unsubscribeRing(who, s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius, /*asPlayer*/false);

        s->sub.lastInterestRefreshValid = false;
        s->sub = {};
    }

    void VisibilitySystem::setViewerRole(ObjectHandle who, bool enabled, int radiusCells)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        if (enabled)
        {
            subscribeViewer(who, radiusCells);
            return;
        }

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s) || !s->sub.active || !s->sub.viewer)
            return;

        const auto cells = m_spatialIndex.buildRingCells(s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius);
        hideObjectsInCellsForViewer(who, cells);
        emitPublishedForViewer(who, /*isSubscribe*/false);
        unsubscribeRing(who, s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius, /*asPlayer*/true);
        s->sub.viewer = false;
        s->sub.lastInterestRefreshValid = false;

        if (!s->sub.activator)
            s->sub = {};
    }

    void VisibilitySystem::setActivatorRole(ObjectHandle who, bool enabled, int radiusCells)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        if (enabled)
        {
            subscribeActivator(who, radiusCells);
            return;
        }

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s) || !s->sub.active || !s->sub.activator)
            return;

        unsubscribeRing(who, s->sub.gid, s->sub.lcx, s->sub.lcy, s->sub.radius, /*asPlayer*/false);
        s->sub.activator = false;

        if (!s->sub.viewer)
        {
            s->sub.lastInterestRefreshValid = false;
            s->sub = {};
        }
    }

    void VisibilitySystem::ensureGridMaterialized(int gid)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        if (gid < 0 || gid >= Terrain::TilesCount * Terrain::TilesCount)
            return;

        m_spatialIndex.getOrCreateGrid(gid);
    }

    void VisibilitySystem::setAutonomousResidency(ObjectHandle who, bool enabled)
    {
        ObjectSlot* slot = nullptr;
        if (!m_spatialIndex.tryGet(who, slot))
            return;

        const int gid = SpatialIndex::packGridFromPos(slot->pos);
        GridChunk& grid = m_spatialIndex.getOrCreateGrid(gid);

        if (enabled)
        {
            // Residency alone must not start an unload cycle: a newly materialized
            // autonomous-only grid has never loaded its normal spawn content. If the
            // grid was active before, the normal activator unsubscribe path already
            // owns the idle/unload timer.
            grid.autonomousResidents.insert(who);
        }
        else
        {
            grid.autonomousResidents.erase(who);

            if (grid.activeCells <= 0 && !gridHasSubscriptions(grid) && gridHasPhysicalObjects(grid) &&
                grid.idleSince.time_since_epoch().count() == 0)
            {
                grid.idleSince = std::chrono::steady_clock::now();
            }
        }
    }

    void VisibilitySystem::moveAutonomousResidency(ObjectHandle who, int oldGid, int newGid)
    {
        if (oldGid == newGid)
            return;

        // The SpatialIndex has already materialized and moved the object to newGid.
        // Register the destination first so the object is never temporarily without
        // a resident grid while crossing a grid boundary.
        GridChunk& newGrid = m_spatialIndex.getOrCreateGrid(newGid);
        newGrid.autonomousResidents.insert(who);

        if (GridChunk* oldGrid = m_spatialIndex.tryGetGrid(oldGid))
            oldGrid->autonomousResidents.erase(who);
    }

    void VisibilitySystem::activateGrid(int gid)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        auto& g = m_spatialIndex.getOrCreateGrid(gid);
        if (g.activeCells > 0 || isGridPinned(gid))
            return;

        const int anyCell = packCellId(0, 0);
        ObjectHandle ghost{ 0u, 0u };
        cellSubscribe(ghost, gid, anyCell, /*asPlayer*/false);
        cellUnsubscribe(ghost, gid, anyCell, /*asPlayer*/false);
    }

    void VisibilitySystem::pinGrid(int gid)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        if (gid < 0 || gid >= Terrain::TilesCount * Terrain::TilesCount)
            return;

        auto& refs = m_pinnedGridRefs[static_cast<std::size_t>(gid)];
        if (refs++ != 0)
            return;

        auto& g = m_spatialIndex.getOrCreateGrid(gid);
        g.idleSince = {};

        if (g.activeCells <= 0)
        {
            for (auto& cbEv : m_eventHub.onGridActivated)
                cbEv(gid);
        }
    }

    void VisibilitySystem::unpinGrid(int gid)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        if (gid < 0 || gid >= Terrain::TilesCount * Terrain::TilesCount)
            return;

        auto& refs = m_pinnedGridRefs[static_cast<std::size_t>(gid)];
        if (refs == 0)
            return;

        if (--refs != 0)
            return;

        auto* gp = m_spatialIndex.tryGetGrid(gid);
        if (!gp)
            return;

        auto& g = *const_cast<GridChunk*>(gp);
        if (g.activeCells <= 0 && !gridHasSubscriptions(g))
        {
            g.idleSince = std::chrono::steady_clock::now();
            for (auto& cbEv : m_eventHub.onGridDeactivated)
                cbEv(gid);
        }
    }

    bool VisibilitySystem::isGridPinned(int gid) const
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        if (gid < 0 || gid >= Terrain::TilesCount * Terrain::TilesCount)
            return false;

        return m_pinnedGridRefs[static_cast<std::size_t>(gid)] != 0;
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Interest profiles
    //////////////////////////////////////////////////////////////////////////////////////////
    InterestProfile VisibilitySystem::buildInterestProfile(Object* obj) const
    {
        const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        InterestProfile profile;

        profile.viewerSubscribeCells = m_config.defaultViewerRadius;
        profile.activatorSubscribeCells = m_config.defaultActivatorRadius;

        if (!obj)
            return profile;

        // Autonomous residency is orthogonal to viewer/activator roles. Seed it before
        // the role-specific early returns so temporary states such as possession do not
        // accidentally clear an autonomous spawn's base lifecycle policy.
        if (!obj->isPlayer())
        {
            if (obj->isTransporter() || obj->GetTransport())
            {
                profile.autonomous = true;
            }
            else if (Creature* creature = obj->ToCreature())
            {
                if (WorldMap* map = creature->getWorldMap())
                    profile.autonomous = map->getSpawnManager().isAutonomousSpawn(creature->getGuid());
            }
        }

        if (obj->isPlayer())
        {
            profile.viewer = true;
            profile.activator = true;
            profile.publishMode = PublishMode::CellRadius;
            profile.publishCells = m_config.playerPublishCells;
            profile.publishPlayersOnly = true;
            return profile;
        }

        /// A player-controlled creature/pet is a real remote viewpoint. Keep this
        /// in the canonical interest profile instead of relying only on a temporary
        /// setViewerRole()/setActivatorRole() override; any later visibility refresh
        /// must preserve the remote viewer while possession/Eyes of the Beast is active.
        if (Unit* unit = obj->ToUnit(); unit && unit->m_playerControler)
        {
            profile.viewer = true;
            profile.activator = true;
            return profile;
        }

        if (obj->isTransporter())
        {
            profile.autonomous = true;
            profile.publishMode = PublishMode::GridWide;
            profile.publishCells = 0;
            profile.publishPlayersOnly = true;
            return profile;
        }

        if (obj->isGameObject())
        {
            GameObject* gameObject = obj->ToGameObject();
            const uint32_t overrides = gameObject->GetOverrides();
            GameObjectProperties const* properties = gameObject->GetGameObjectProperties();

            // The legacy MAPWIDE override is intentionally bounded to the visibility
            // system's grid-wide publish range instead of broadcasting across the map.
            if ((overrides & GAMEOBJECT_MAPWIDE) ||
                (properties && properties->isInfiniteGameObject()))
            {
                profile.publishMode = PublishMode::GridWide;
                profile.publishCells = 0;
                profile.publishPlayersOnly = true;
                return profile;
            }

            if ((overrides & GAMEOBJECT_AREAWIDE) ||
                (properties && properties->isLargeGameObject()))
            {
                profile.publishMode = PublishMode::CellRadius;
                profile.publishCells = std::max(m_config.largeGameObjectPublishCells,
                    m_config.defaultViewerRadius + 1);
                profile.publishPlayersOnly = true;
                return profile;
            }

            if (gameObject->getGoType() == GAMEOBJECT_TYPE_TRANSPORT ||
                gameObject->getGoType() == GAMEOBJECT_TYPE_MO_TRANSPORT ||
                gameObject->getGoType() == GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING)
            {
                profile.publishMode = PublishMode::GridWide;
                profile.publishCells = 0;
                profile.publishPlayersOnly = true;
                return profile;
            }
        }

        if (auto* dyn = dynamic_cast<DynamicObject*>(obj))
        {
            if (dyn->getDynamicType() == DYNAMIC_OBJECT_FARSIGHT_FOCUS)
            {
                profile.viewer = true;
                profile.activator = true;
                return profile;
            }
        }

        if (obj->isCorpse())
        {
            profile.activator = true;
            return profile;
        }

        return profile;
    }

    void VisibilitySystem::applyInterestProfile(ObjectHandle who, const InterestProfile& profile)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s))
            return;

        InterestProfile next = profile;
        next.viewerSubscribeCells = std::max(0, next.viewerSubscribeCells);
        next.activatorSubscribeCells = std::max(0, next.activatorSubscribeCells);
        next.publishCells = std::max(0, next.publishCells);

        if (next.publishMode == PublishMode::CellRadius && next.publishCells <= 0)
            next.publishMode = PublishMode::None;

        const auto sameProfile = [](const InterestProfile& a, const InterestProfile& b)
        {
            return a.viewer == b.viewer &&
                a.activator == b.activator &&
                a.autonomous == b.autonomous &&
                a.viewerSubscribeCells == b.viewerSubscribeCells &&
                a.activatorSubscribeCells == b.activatorSubscribeCells &&
                a.publishMode == b.publishMode &&
                a.publishCells == b.publishCells &&
                a.publishPlayersOnly == b.publishPlayersOnly;
        };

        const bool expectedPublishActive =
            next.publishMode == PublishMode::GridWide ||
            (next.publishMode == PublishMode::CellRadius && next.publishCells > 0);

        const int currentGrid = SpatialIndex::packGridFromPos(s->pos);
        const GridChunk* currentGridPtr = m_spatialIndex.tryGetGrid(currentGrid);
        const bool autonomousResident = currentGridPtr && currentGridPtr->autonomousResidents.contains(who);

        const bool runtimeMatches =
            s->sub.viewer == next.viewer &&
            s->sub.activator == next.activator &&
            autonomousResident == next.autonomous &&
            (!next.viewer || s->sub.radius == next.viewerSubscribeCells || next.activator) &&
            (!next.activator || s->sub.radius == next.activatorSubscribeCells || next.viewer) &&
            isPublishActive(s->pub) == expectedPublishActive &&
            (!expectedPublishActive ||
                (s->pub.mode == next.publishMode &&
                 s->pub.extraCells == next.publishCells &&
                 s->pub.playersOnly == next.publishPlayersOnly));

        if (sameProfile(s->interest, next) && runtimeMatches)
            return;

        /// Rebuild changed profiles so old roles cannot stay active.
        if (isPublishActive(s->pub))
            unpublish(who);

        if (s->sub.active)
            unsubscribe(who);

        /// Reacquire the slot after changing its runtime state.
        if (!m_spatialIndex.tryGet(who, s))
            return;

        setAutonomousResidency(who, next.autonomous);
        if (!m_spatialIndex.tryGet(who, s))
            return;

        s->interest = next;

        if (next.viewer)
            subscribeViewer(who, next.viewerSubscribeCells);

        if (next.activator)
            subscribeActivator(who, next.activatorSubscribeCells);

        if (expectedPublishActive)
            publish(who, next.publishCells, next.publishPlayersOnly);

        /// The calls above may activate grids and synchronously spawn/despawn objects.
        /// Never keep using an ObjectSlot pointer across those re-entrant operations.
        if (!m_spatialIndex.tryGet(who, s))
            return;

        const WoWGuid guid = s->meta.guid;
        for (auto& cb : m_eventHub.onInterestProfileChanged)
            cb(guid, next);
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Publishing (public API)
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::publish(ObjectHandle who, int extraCells, bool playersOnly)
    {
        const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s))
            return;

        const bool wasActive = isPublishActive(s->pub);
        s->pub.extraCells = std::max(0, extraCells);
        s->pub.playersOnly = playersOnly;
        s->pub.mode = s->interest.publishMode != PublishMode::None ? s->interest.publishMode : PublishMode::CellRadius;

        if (s->pub.mode == PublishMode::CellRadius && s->pub.extraCells <= 0)
            s->pub.mode = PublishMode::None;

        if (!wasActive && isPublishActive(s->pub))
        {
            addPublishBucket(who, *s);
            notifyPublished(who, /*isSpawn*/true);
        }
        else if (wasActive && isPublishActive(s->pub))
        {
            removePublishBucket(who);
            addPublishBucket(who, *s);
        }
        else if (wasActive)
        {
            removePublishBucket(who);
        }
    }

    void VisibilitySystem::unpublish(ObjectHandle who)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* s = nullptr;
        if (!m_spatialIndex.tryGet(who, s))
            return;

        if (isPublishActive(s->pub))
        {
            notifyPublished(who, /*isSpawn*/false);
            removePublishBucket(who);
        }
        s->pub = {};
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Tick
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::tick(std::chrono::milliseconds /*dt*/)
    {
        const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        /// Idle/unload grids after extended inactivity.
        /// This scan is O(gridCount), so run it periodically instead of every map tick.
        auto now = std::chrono::steady_clock::now();
        if (m_lastGridUnloadScan.time_since_epoch().count() == 0 ||
            now - m_lastGridUnloadScan >= std::chrono::seconds(1))
        {
            m_lastGridUnloadScan = now;

            for (auto const& [gid, grid] : m_spatialIndex.gridPointersSnapshot())
            {
                if (!grid)
                    continue;

                auto& g = *grid;

                if (gridIsCompletelyEmpty(g))
                {
                    /// Keep sparse GridChunk nodes alive so cached grid pointers stay stable
                    /// for the lifetime of this WorldMap. There are at most
                    /// Terrain::TilesCount^2 grid chunks.
                    g.idleSince = {};
                    continue;
                }

                if (g.activeCells <= 0 &&
                    !isGridPinned(gid) &&
                    !gridHasSubscriptions(g) &&
                    g.idleSince.time_since_epoch().count() != 0 &&
                    now - g.idleSince >= m_config.cellUnloadDelay)
                {
                    const auto idleFor = now - g.idleSince;

                    /// A grid must never be unloaded while a viewer/activator still has
                    /// a subscription into it. Physical objects alone do not keep it
                    /// active and are removed by the map/spawn unload callback below.
                    for (auto& cb : m_eventHub.onGridUnload)
                        cb(gid);

                    if (g.activeCells > 0 ||
                        gridHasSubscriptions(g))
                    {
                        /// A callback or command reactivated/re-subscribed the grid.
                        /// Do not let the unload invalidate objects still referenced by
                        /// the visibility ring.
                        g.idleSince = {};
                    }
                    else if (!gridHasPhysicalObjects(g) || gridHasOnlyAutonomousResidents(g))
                    {
                        /// The normal grid content is fully unloaded. Autonomous residents
                        /// are allowed to remain attached and keep the structural grid alive
                        /// without making the grid active or causing repeated unload passes.
                        g.idleSince = {};
                        sLogger.debugMapCell("vis: UNLOAD grid={} activeCells=0 residentOnly={} idleFor={}ms",
                            gid,
                            gridHasPhysicalObjects(g) ? 1 : 0,
                            std::chrono::duration_cast<std::chrono::milliseconds>(idleFor).count());
                    }
                    else
                    {
                        /// Unload callback ran but some physical objects still remain.
                        /// Retry after the delay instead of spamming unload callbacks.
                        g.idleSince = now;
                        sLogger.warning("vis: UNLOAD incomplete grid={} activeCells=0 owners=1 idleFor={}ms",
                            gid,
                            std::chrono::duration_cast<std::chrono::milliseconds>(idleFor).count());
                    }
                }
            }
        }
    }



    //////////////////////////////////////////////////////////////////////////////////////////
    /// Subscription helpers (internal)
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::subscribeRing(ObjectHandle who, int baseGid, int lcx, int lcy, int r, bool asPlayer)
    {
        m_spatialIndex.forEachRingCell(baseGid, lcx, lcy, r, [&](int gid, int lcid)
        {
            cellSubscribe(who, gid, lcid, asPlayer);
        });
    }

    void VisibilitySystem::unsubscribeRing(ObjectHandle who, int baseGid, int lcx, int lcy, int r, bool asPlayer)
    {
        m_spatialIndex.forEachRingCell(baseGid, lcx, lcy, r, [&](int gid, int lcid)
        {
            cellUnsubscribe(who, gid, lcid, asPlayer);
        });

        if (asPlayer)
        {
            const ObjectSlot* s = nullptr;
            if (m_spatialIndex.tryGet(who, s) && s)
            {
                std::vector<std::uint64_t> objects;
                forgetVisibleObjectsOf(s->meta.guid.getRawGuid(), objects);
            }
        }
    }

    void VisibilitySystem::cellSubscribe(ObjectHandle who, int gid, int lcid, bool asPlayer)
    {
        auto& g = m_spatialIndex.getOrCreateGrid(gid);
        auto& cb = m_spatialIndex.getOrCreateCell(g, lcid);

        bool activatorsWasEmpty = false;
        bool added = false;
        bool activatorAdded = false;

        {
            auto& list = asPlayer ? cb.viewers : cb.activators;

            if (!asPlayer)
                activatorsWasEmpty = cb.activators.empty();

            const auto oldSize = list.size();
            addUnique(list, who);
            added = list.size() != oldSize;
            activatorAdded = !asPlayer && added;
        }

        if (added && MapPartitioning::currentTask() == nullptr)
            ++m_performanceCounters.ringSubscribes;

        if (activatorAdded && activatorsWasEmpty)
        {
            const int before = g.activeCells++;
            if (before == 0)
            {
                g.idleSince = {};

                if (!isGridPinned(gid))
                {
                    for (auto& cbEv : m_eventHub.onGridActivated)
                        cbEv(gid);
                }
            }
        }
    }

    void VisibilitySystem::cellUnsubscribe(ObjectHandle who, int gid, int lcid, bool asPlayer)
    {
        auto* gp = m_spatialIndex.tryGetGrid(gid);
        if (!gp)
            return;
        auto* cp = m_spatialIndex.tryGetCell(*gp, lcid);
        if (!cp)
            return;

        auto& g = *const_cast<GridChunk*>(gp);
        auto& cb = *const_cast<CellChunk*>(cp);

        bool activatorsWasNonEmpty = false;
        bool removed = false;
        bool activatorsNowEmpty = false;

        {
            auto& list = asPlayer ? cb.viewers : cb.activators;

            if (!asPlayer)
                activatorsWasNonEmpty = !cb.activators.empty();

            const auto oldSize = list.size();
            list.erase(std::remove(list.begin(), list.end(), who), list.end());
            removed = list.size() != oldSize;

            if (!asPlayer)
                activatorsNowEmpty = cb.activators.empty();
        }

        if (removed && MapPartitioning::currentTask() == nullptr)
            ++m_performanceCounters.ringUnsubscribes;

        if (!asPlayer && removed && activatorsWasNonEmpty && activatorsNowEmpty)
        {
            const int after = --g.activeCells;
            if (after <= 0)
            {
                if (after < 0)
                {
                    sLogger.warning("vis: activeCells underflow on grid {}, resetting to 0", gid);
                    g.activeCells = 0;
                }

                if (isGridPinned(gid))
                {
                    g.idleSince = {};
                }
                else
                {
                    /// Physical spawned objects stay until the delayed grid unload
                    /// callback removes them.
                    g.idleSince = std::chrono::steady_clock::now();
                    for (auto& cbEv : m_eventHub.onGridDeactivated)
                        cbEv(gid);
                }
            }
        }
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Publishing implementation
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::emitPublishedForViewer(ObjectHandle viewerH, bool isSubscribe, const std::vector<ObjectHandle>* bucketed)
    {
        const ObjectSlot* viewer = nullptr;
        if (!m_spatialIndex.tryGet(viewerH, viewer))
            return;
        if (!viewer->sub.active || !viewer->sub.viewer)
            return;

        const bool viewerIsPlayer = isPlayerBackedViewer(viewer);

        auto processCandidate = [&](ObjectHandle objH)
        {
            const ObjectSlot* obj = nullptr;
            if (!m_spatialIndex.tryGet(objH, obj))
                return;
            if (!isPublishActive(obj->pub))
                return;
            if (obj->pub.playersOnly && !viewerIsPlayer)
                return;

            const int objG = SpatialIndex::packGridFromPos(obj->pos);
            const int objL = SpatialIndex::packCellFromPos(obj->pos);
            const int dist = cellChebDistGlobal(viewer->sub.gid, viewer->sub.lcx, viewer->sub.lcy, objG, objL);
            if (dist <= viewer->sub.radius)
                return; // normal ring handles this pair

            if (isSubscribe)
                updateVisibilityPair(viewerH, objH);
            else
                emitHiddenOnce(viewer->meta.guid, obj->meta.guid);
        };

        const auto stamp = nextCandidateQueryStamp();

        auto processOnce = [&](ObjectHandle objH)
        {
            if (!markCandidateOnce(objH, stamp))
                return;
            processCandidate(objH);
        };

        /// Player publishers are queried locally instead of from a global list.
        if (viewerIsPlayer)
        {
            std::vector<ObjectHandle> players;
            players.reserve(128);
            const int playerPublishCells = m_config.playerPublishCells;
            collectPlayerPublishersAroundCell(viewer->sub.gid, viewer->sub.lcx, viewer->sub.lcy,
                playerPublishCells, players, stamp);
            for (auto objH : players)
                processCandidate(objH);
        }

        /// Rare custom publishers are kept in small buckets.
        if (bucketed != nullptr)
        {
            for (auto objH : *bucketed)
                processOnce(objH);
            return;
        }

        for (auto objH : m_gridWidePublishers)
            processOnce(objH);

        for (auto objH : m_cellRadiusPublishers)
            processOnce(objH);
    }

    void VisibilitySystem::emitPublishedForPublisherMove(ObjectHandle pubH, int oldGid, int oldLcid, int newGid, int newLcid)
    {
        const ObjectSlot* obj = nullptr;
        if (!m_spatialIndex.tryGet(pubH, obj))
            return;
        if (!isPublishActive(obj->pub))
            return;

        const bool playersOnly = obj->pub.playersOnly;

        const int C = Cell::CellsPerTile;
        const int publishCells = (obj->pub.mode == PublishMode::GridWide)
            ? m_config.gridWidePublishCells
            : obj->pub.extraCells;
        const int gridsRadius = (publishCells + C - 1) / C;

        auto collectViewersAround = [&](int baseGid, std::uint64_t stamp, std::vector<ObjectHandle>& out)
            {
                auto [bgx, bgy] = unpackGridId(baseGid);
                for (int dgy = -gridsRadius; dgy <= gridsRadius; ++dgy)
                {
                    for (int dgx = -gridsRadius; dgx <= gridsRadius; ++dgx)
                    {
                        const int gx = std::clamp(bgx + dgx, 0, Terrain::TilesCount - 1);
                        const int gy = std::clamp(bgy + dgy, 0, Terrain::TilesCount - 1);
                        const int gid = packGridId(gx, gy);

                        const GridChunk* gp = m_spatialIndex.tryGetGrid(gid);
                        if (!gp)
                            continue;
                        for (auto vh : gp->owners[static_cast<std::size_t>(Container::Players)])
                            if (markCandidateOnce(vh, stamp))
                                out.push_back(vh);
                    }
                }
            };

        const auto stamp = nextCandidateQueryStamp();
        std::vector<ObjectHandle> viewers;
        viewers.reserve(256);
        collectViewersAround(oldGid, stamp, viewers);
        collectViewersAround(newGid, stamp, viewers);

        for (auto vh : viewers)
        {
            const ObjectSlot* viewer = nullptr;
            if (!m_spatialIndex.tryGet(vh, viewer))
                continue;
            if (!viewer->sub.active || !viewer->sub.viewer)
                continue;
            if (playersOnly && !isPlayerBackedViewer(viewer))
                continue;

            const auto inRing = [&](int d) { return d <= viewer->sub.radius; };
            const auto inPub = [&](int d)
            {
                if (inRing(d))
                    return false;

                if (obj->pub.mode == PublishMode::GridWide)
                    return d <= m_config.gridWidePublishCells;

                return obj->pub.extraCells > 0 && d <= std::max(viewer->sub.radius, obj->pub.extraCells);
            };

            const int oldDist = cellChebDistGlobal(viewer->sub.gid, viewer->sub.lcx, viewer->sub.lcy, oldGid, oldLcid);
            const int newDist = cellChebDistGlobal(viewer->sub.gid, viewer->sub.lcx, viewer->sub.lcy, newGid, newLcid);

            const bool oldPub = inPub(oldDist);
            const bool newPub = inPub(newDist);
            const bool newRing = inRing(newDist);
            const bool oldRing = inRing(oldDist);

            if (!oldPub && !oldRing && newPub)
            {
                emitVisibleOnce(viewer->meta.guid, obj->meta.guid);
                continue;
            }
            if (oldPub && !newPub && !newRing)
            {
                emitHiddenOnce(viewer->meta.guid, obj->meta.guid);
                continue;
            }
        }
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Notifications (spawn/despawn/move/publish)
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::notifySpawn(ObjectHandle h)
    {
        std::vector<ObjectHandle> viewers;
        collectCandidateViewersForObject(h, viewers);

        for (auto viewerH : viewers)
            updateVisibilityPair(viewerH, h);
    }

    void VisibilitySystem::notifyDespawn(ObjectHandle h)
    {
        const ObjectSlot* obj = nullptr;
        if (!m_spatialIndex.tryGet(h, obj))
            return;

        std::vector<ObjectHandle> viewers;
        collectCandidateViewersForObject(h, viewers);

        for (auto viewerH : viewers)
        {
            const ObjectSlot* viewer = nullptr;
            if (!m_spatialIndex.tryGet(viewerH, viewer))
                continue;

            emitHiddenOnce(viewer->meta.guid, obj->meta.guid);
        }
    }

    void VisibilitySystem::notifyPublished(ObjectHandle objH, bool isSpawn)
    {
        const ObjectSlot* obj = nullptr;
        if (!m_spatialIndex.tryGet(objH, obj))
            return;
        if (!isPublishActive(obj->pub))
            return;

        std::vector<ObjectHandle> viewers;
        collectCandidateViewersForObject(objH, viewers);

        for (auto viewerH : viewers)
        {
            if (isSpawn)
            {
                updateVisibilityPair(viewerH, objH);
            }
            else
            {
                const ObjectSlot* viewer = nullptr;
                if (!m_spatialIndex.tryGet(viewerH, viewer))
                    continue;
                emitHiddenOnce(viewer->meta.guid, obj->meta.guid);
            }
        }
    }

    void VisibilitySystem::notifyCrossCellMove(ObjectHandle objH, int oldGid, int oldLcid, int newGid, int newLcid)
    {
        if (oldGid == newGid && oldLcid == newLcid)
            return;

        const ObjectSlot* obj = nullptr;
        if (!m_spatialIndex.tryGet(objH, obj))
            return;

        const auto stamp = nextCandidateQueryStamp();

        auto processCellViewers = [&](int gid, int lcid)
        {
            const GridChunk* grid = m_spatialIndex.tryGetGrid(gid);
            if (!grid)
                return;

            const CellChunk* cell = m_spatialIndex.tryGetCell(*grid, lcid);
            if (!cell)
                return;
            for (const auto viewerH : cell->viewers)
            {
                if (!markCandidateOnce(viewerH, stamp))
                    continue;

                const ObjectSlot* viewer = nullptr;
                if (!m_spatialIndex.tryGet(viewerH, viewer) || !viewer->native || !viewer->sub.active || !viewer->sub.viewer)
                    continue;

                updateVisibilityPair(viewerH, objH);
            }
        };

        processCellViewers(oldGid, oldLcid);
        processCellViewers(newGid, newLcid);
    }

    void VisibilitySystem::reconcilePublishedForViewerMove(ObjectHandle viewerH,
        int oldGid, int oldLcid, int newGid, int newLcid, const std::vector<ObjectHandle>* bucketed)
    {
        const ObjectSlot* viewer = nullptr;
        if (!m_spatialIndex.tryGet(viewerH, viewer) || !viewer->sub.active || !viewer->sub.viewer)
            return;

        const bool viewerIsPlayer = isPlayerBackedViewer(viewer);
        const auto stamp = nextCandidateQueryStamp();

        auto processOnce = [&](ObjectHandle objH)
        {
            if (!markCandidateOnce(objH, stamp))
                return;
            reconcilePublishedCandidateForViewerMove(viewerH, *viewer, objH, oldGid, oldLcid, newGid, newLcid);
        };

        if (viewerIsPlayer)
        {
            auto [oldLcx, oldLcy] = unpackCellId2(oldLcid);
            auto [newLcx, newLcy] = unpackCellId2(newLcid);
            const int playerPublishCells = m_config.playerPublishCells;

            std::vector<ObjectHandle> players;
            players.reserve(128);
            collectPlayerPublishersAroundCell(oldGid, oldLcx, oldLcy, playerPublishCells, players, stamp);
            collectPlayerPublishersAroundCell(newGid, newLcx, newLcy, playerPublishCells, players, stamp);

            for (auto objH : players)
                reconcilePublishedCandidateForViewerMove(viewerH, *viewer, objH, oldGid, oldLcid, newGid, newLcid);
        }

        if (bucketed != nullptr)
        {
            for (auto objH : *bucketed)
                processOnce(objH);
            return;
        }

        for (auto objH : m_gridWidePublishers)
            processOnce(objH);

        for (auto objH : m_cellRadiusPublishers)
            processOnce(objH);
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Emit visible/hidden (deduped)
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::emitVisibleOnce(const WoWGuid& viewer, const WoWGuid& object)
    {
        const uint64_t vraw = viewer.getRawGuid();
        const uint64_t oraw = object.getRawGuid();

        // the table of the viewer decides, the reverse table follows it
        const bool shouldEmit = m_visibleNow.insert(vraw, oraw);
        if (shouldEmit)
            m_seenBy.insert(oraw, vraw);

        if (shouldEmit)
        {
            for (auto& f : m_eventHub.onVisible)
                f(viewer, object);
        }
    }

    void VisibilitySystem::emitHiddenOnce(const WoWGuid& viewer, const WoWGuid& object)
    {
        const uint64_t vraw = viewer.getRawGuid();
        const uint64_t oraw = object.getRawGuid();

        const bool shouldEmit = m_visibleNow.erase(vraw, oraw);
        if (shouldEmit)
            m_seenBy.erase(oraw, vraw);

        if (shouldEmit)
        {
            for (auto& f : m_eventHub.onHidden)
                f(viewer, object);
        }
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    /// Proximity sweeps
    //////////////////////////////////////////////////////////////////////////////////////////
    void VisibilitySystem::proximitySweepViewer(ObjectHandle viewerH)
    {
        const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        sweepViewerRing(viewerH);
    }

    void VisibilitySystem::sweepViewerRing(ObjectHandle viewerH)
    {
        const ObjectSlot* vs = nullptr;
        if (!m_spatialIndex.tryGet(viewerH, vs))
            return;
        if (!vs->sub.active || !vs->sub.viewer)
            return;

        const int baseGid = vs->sub.gid;
        const int lcx = vs->sub.lcx;
        const int lcy = vs->sub.lcy;
        const int R = vs->sub.radius;

        Unit* viewerUnit = resolveVisibilityRuleUnit(vs);
        auto* viewpoint = static_cast<Object*>(vs->native);
        if (!viewerUnit || !viewpoint)
            return;

        const auto stamp = nextCandidateQueryStamp();

        m_spatialIndex.forEachRingCell(baseGid, lcx, lcy, R, [&](int gid, int lcid)
        {
            const GridChunk* gp = m_spatialIndex.tryGetGrid(gid); if (!gp) return;
            const CellChunk* cp = m_spatialIndex.tryGetCell(*gp, lcid); if (!cp) return;
            for (std::size_t ci = 0; ci < static_cast<std::size_t>(Container::Count); ++ci)
            {
                for (auto oh : cp->byContainer[ci])
                {
                    if (!markCandidateOnce(oh, stamp))
                        continue;

                    const ObjectSlot* os = nullptr;
                    if (!m_spatialIndex.tryGet(oh, os) || !os->native)
                        continue;

                    auto* obj = static_cast<Object*>(os->native);
                    const float publishedVisibilityDistanceSq = getPublishedVisibilityDistanceSq(*os);
                    const bool visibleNow = viewerUnit->canSeeFrom(obj, viewpoint, publishedVisibilityDistanceSq);

                    if (visibleNow)
            {
                emitVisibleOnce(vs->meta.guid, os->meta.guid);
            }
                    else            emitHiddenOnce(vs->meta.guid, os->meta.guid);
                }
            }
        });
    }

    void VisibilitySystem::proximityAffectViewersForObject(ObjectHandle objH)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        std::vector<ObjectHandle> viewers;
        collectCandidateViewersForObject(objH, viewers);

        for (auto vh : viewers)
            updateVisibilityPair(vh, objH);
    }

    void VisibilitySystem::refreshObjectVisibility(ObjectHandle objH)
    {
    const MapPartitioning::GateGuard structureGuard(*m_structureGate);

        ObjectSlot* slot = nullptr;
        if (!m_spatialIndex.tryGet(objH, slot) || !slot->native)
            return;

        /// Refresh viewers that may be affected by this object.
        proximityAffectViewersForObject(objH);

        /// If the object is a viewer, refresh what it can see as well.
        if (slot->sub.active && slot->sub.viewer)
        {
            proximitySweepViewer(objH);
            emitPublishedForViewer(objH, /*isSubscribe*/true);
        }
    }


} /// namespace visibility
