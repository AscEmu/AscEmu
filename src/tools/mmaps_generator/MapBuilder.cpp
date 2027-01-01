/*
 * AscEmu Framework based on ArcEmu MMORPG Server
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (C) 2005-2010 MaNGOS <http://getmangos.com/>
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

#include "PathCommon.h"
#include "MapBuilder.h"
#include "MapTree.h"

#include "DetourNavMeshBuilder.h"
#include "DetourNavMesh.h"
#include "IntermediateValues.h"
#include "RecastAlloc.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <execution>
#include <limits.h>
#include <numeric>
#include <tuple>


// Mirrors map_extractor's map_fileheader layout (System.cpp) closely enough
// to read just the leading buildMagic field - the full struct isn't needed
// here since only these first three uint32_t fields matter for detection.
struct MapFileHeaderPrefix
{
    uint32_t mapMagic;
    uint32_t versionMagic;
    uint32_t buildMagic;
};

namespace MMAP
{
    std::optional<mpqlib::ClientVersion> detectClientVersion(const std::string& mapsDir)
    {
        std::vector<std::string> files;
        if (getDirContents(files, mapsDir, "*.map") != LISTFILE_OK || files.empty())
        {
            printf("detectClientVersion: no *.map files found in '%s'\n", mapsDir.c_str());
            return std::nullopt;
        }

        std::string const path = mapsDir + "/" + files.front();
        FILE* file = fopen(path.c_str(), "rb");
        if (!file)
        {
            printf("detectClientVersion: couldn't open '%s'\n", path.c_str());
            return std::nullopt;
        }

        MapFileHeaderPrefix header{};
        bool const readOk = fread(&header, sizeof(header), 1, file) == 1;
        fclose(file);

        if (!readOk)
        {
            printf("detectClientVersion: couldn't read header from '%s'\n", path.c_str());
            return std::nullopt;
        }

        auto const version = mpqlib::clientVersionFromBuild(header.buildMagic);
        if (!version)
            printf("detectClientVersion: '%s' has mapMagic=0x%08X versionMagic=0x%08X buildMagic=%u (unrecognized build)\n",
                path.c_str(), header.mapMagic, header.versionMagic, header.buildMagic);

        return version;
    }

    MmapTuning getDefaultMmapTuning(mpqlib::ClientVersion version)
    {
        switch (version)
        {
            case mpqlib::ClientVersion::Cataclysm:
            case mpqlib::ClientVersion::MistsOfPandaria:
            case mpqlib::ClientVersion::WarlordsOfDraenor:
            case mpqlib::ClientVersion::Legion:
            case mpqlib::ClientVersion::BattleForAzeroth:
            case mpqlib::ClientVersion::Shadowlands:
            case mpqlib::ClientVersion::Dragonflight:
            case mpqlib::ClientVersion::TheWarWithin:
            case mpqlib::ClientVersion::Midnight:
                return { 70.0f, 4 };
            default:
                return { 70.0f, 2 };
        }
    }

    namespace
    {
        // RAII acquire/release for MapBuilder::_computeSlots - std::counting_semaphore
        // has no built-in lock_guard-style wrapper, and buildMoveMapTile()'s
        // per-sub-tile lambda (see below) has several early-return failure
        // paths that all need the permit released exactly once.
        class SemaphoreGuard
        {
        public:
            explicit SemaphoreGuard(std::counting_semaphore<>& sem) : m_sem(sem) { m_sem.acquire(); }
            ~SemaphoreGuard() { m_sem.release(); }
            SemaphoreGuard(SemaphoreGuard const&) = delete;
            SemaphoreGuard& operator=(SemaphoreGuard const&) = delete;
        private:
            std::counting_semaphore<>& m_sem;
        };

        // Up to this angle a slope is normal ground. A steeper one, up to the maximum walkable
        // angle, stays in the mesh as steep ground: a creature uses it in combat and on its way
        // home, but does not wander onto it (a tree trunk, a cliff).
        constexpr float MAX_NORMAL_SLOPE_ANGLE = 55.0f;

        // The highest step a creature walks up, in yards.
        constexpr float MAX_STEP_HEIGHT = 1.07f;

        // Something that can not be walked on, but is not higher than this above walkable ground,
        // does not block (in yards).
        constexpr float MAX_IGNORED_HEIGHT = 0.53f;

        // Something that stands this much above the ground on both sides within the distance is an
        // obstacle, a fence for example (in yards).
        constexpr float MIN_OBSTACLE_HEIGHT = 0.8f;
        constexpr float MAX_OBSTACLE_DISTANCE = 1.07f;

        // A small patch of one kind of ground that is higher than this keeps its kind (in yards).
        constexpr float MAX_PATCH_RISE = 1.6f;

        void markSteepTriangles(const float* verts, const int* tris, int triCount, unsigned char* areas)
        {
            const float minNormalY = std::cos(MAX_NORMAL_SLOPE_ANGLE / 180.0f * RC_PI);

            for (int i = 0; i < triCount; ++i)
            {
                const float* v0 = &verts[tris[i * 3] * 3];
                const float* v1 = &verts[tris[i * 3 + 1] * 3];
                const float* v2 = &verts[tris[i * 3 + 2] * 3];

                float edge0[3];
                float edge1[3];
                float normal[3];
                rcVsub(edge0, v1, v0);
                rcVsub(edge1, v2, v0);
                rcVcross(normal, edge0, edge1);
                rcVnormalize(normal);

                if (normal[1] <= minNormalY)
                    areas[i] = NAV_AREA_GROUND_STEEP;
            }
        }

        // The span that is reached from a span after some cells in one direction, -1 if there is none.
        int getSpanInDirection(const rcCompactHeightfield& field, int x, int y, int span, int direction, int cells)
        {
            for (int i = 0; i < cells; ++i)
            {
                const int connection = rcGetCon(field.spans[span], direction);
                if (connection == RC_NOT_CONNECTED)
                    return -1;

                x += rcGetDirOffsetX(direction);
                y += rcGetDirOffsetY(direction);
                span = static_cast<int>(field.cells[x + y * field.width].index) + connection;
            }

            return span;
        }

        // Turns every span of normal ground into steep ground for which isSteep is true. The result
        // of one span does not depend on the order, the areas change after all spans are checked.
        template<typename Check>
        void convertToSteepGround(rcCompactHeightfield& field, const Check& isSteep)
        {
            std::vector<int> steepSpans;

            for (int y = 0; y < field.height; ++y)
            {
                for (int x = 0; x < field.width; ++x)
                {
                    const rcCompactCell& cell = field.cells[x + y * field.width];
                    const int end = static_cast<int>(cell.index + cell.count);
                    for (int span = static_cast<int>(cell.index); span < end; ++span)
                    {
                        if (field.areas[span] == NAV_AREA_GROUND && isSteep(x, y, span))
                            steepSpans.push_back(span);
                    }
                }
            }

            for (const int span : steepSpans)
                field.areas[span] = NAV_AREA_GROUND_STEEP;
        }

        // Blocks everything thin that stands above the ground on both sides, a fence for example.
        // Its top is close enough to the ground to step on it, so the mesh would run through it.
        // A stair, a curb or a platform is higher than the ground on one side only.
        void blockThinObstacles(rcCompactHeightfield& field, int maxDistance, int minHeight)
        {
            std::vector<int> obstacles;

            for (int y = 0; y < field.height; ++y)
            {
                for (int x = 0; x < field.width; ++x)
                {
                    const rcCompactCell& cell = field.cells[x + y * field.width];
                    for (int span = static_cast<int>(cell.index); span < static_cast<int>(cell.index + cell.count); ++span)
                    {
                        if (field.areas[span] == RC_NULL_AREA)
                            continue;

                        const auto standsAbove = [&](int direction)
                        {
                            for (int distance = 1; distance <= maxDistance; ++distance)
                            {
                                const int other = getSpanInDirection(field, x, y, span, direction, distance);
                                if (other < 0)
                                    return false;

                                if (field.spans[span].y - field.spans[other].y >= minHeight)
                                    return true;
                            }

                            return false;
                        };

                        if ((standsAbove(0) && standsAbove(2)) || (standsAbove(1) && standsAbove(3)))
                            obstacles.push_back(span);
                    }
                }
            }

            for (const int span : obstacles)
                field.areas[span] = RC_NULL_AREA;
        }

        // Finds the steep ground the single triangles do not show (many small ones, ground that
        // was merged with the foot of a trunk). The ground has to rise on one side and to fall on
        // the other side of a span, so a stair or a curb is not steep.
        void markSteepSpans(rcCompactHeightfield& field, int cells)
        {
            const float minRise = std::tan(MAX_NORMAL_SLOPE_ANGLE / 180.0f * RC_PI) * static_cast<float>(cells) * field.cs / field.ch;

            convertToSteepGround(field, [&](int x, int y, int span)
            {
                const float height = field.spans[span].y;
                float rise[2] = { 0.0f, 0.0f };

                for (int axis = 0; axis < 2; ++axis)
                {
                    const int before = getSpanInDirection(field, x, y, span, axis, cells);
                    const int after = getSpanInDirection(field, x, y, span, axis + 2, cells);
                    if (before < 0 || after < 0)
                        continue;

                    const float toBefore = height - field.spans[before].y;
                    const float toAfter = field.spans[after].y - height;
                    if (toBefore * toAfter > 0.0f)
                        rise[axis] = std::min(std::fabs(toBefore), std::fabs(toAfter));
                }

                return std::sqrt(rise[0] * rise[0] + rise[1] * rise[1]) >= minRise;
            });
        }

        // Normal ground keeps the same distance to steep ground as to a wall. Without it the
        // simplified edge of a polygon is pulled up the slope.
        void growSteepGround(rcCompactHeightfield& field, int cells)
        {
            for (int i = 0; i < cells; ++i)
            {
                convertToSteepGround(field, [&](int x, int y, int span)
                {
                    for (int direction = 0; direction < 4; ++direction)
                    {
                        const int neighbour = getSpanInDirection(field, x, y, span, direction, 1);
                        if (neighbour >= 0 && field.areas[neighbour] == NAV_AREA_GROUND_STEEP)
                            return true;
                    }

                    return false;
                });
            }
        }

        // A patch that is smaller than the smallest region is left out of the mesh and leaves a
        // hole, for example in the middle of a ramp. Such a patch of one kind of ground takes the
        // kind of the ground around it. A patch at the edge of the field goes on in the next one.
        // A patch that is higher than maxRise (in cells) stays what it is: the foot of a tree trunk
        // is a small patch too, and the hole it leaves is right.
        void mergeSmallPatches(rcCompactHeightfield& field, NavArea from, NavArea to, int minSpans, int maxRise)
        {
            std::vector<bool> visited(field.spanCount, false);

            struct Position
            {
                int x;
                int y;
                int span;
            };
            std::vector<Position> patch;

            for (int startY = 0; startY < field.height; ++startY)
            {
                for (int startX = 0; startX < field.width; ++startX)
                {
                    const rcCompactCell& cell = field.cells[startX + startY * field.width];
                    const int end = static_cast<int>(cell.index + cell.count);
                    for (int start = static_cast<int>(cell.index); start < end; ++start)
                    {
                        if (field.areas[start] != from || visited[start])
                            continue;

                        bool touchesOther = false;
                        bool touchesEdge = false;
                        int lowest = field.spans[start].y;
                        int highest = lowest;
                        visited[start] = true;
                        patch.assign(1, { startX, startY, start });

                        for (size_t i = 0; i < patch.size(); ++i)
                        {
                            const Position current = patch[i];
                            if (current.x == 0 || current.y == 0 || current.x == field.width - 1 || current.y == field.height - 1)
                                touchesEdge = true;

                            lowest = std::min<int>(lowest, field.spans[current.span].y);
                            highest = std::max<int>(highest, field.spans[current.span].y);

                            for (int direction = 0; direction < 4; ++direction)
                            {
                                const int neighbour = getSpanInDirection(field, current.x, current.y, current.span, direction, 1);
                                if (neighbour < 0)
                                    continue;

                                if (field.areas[neighbour] == to)
                                    touchesOther = true;

                                if (field.areas[neighbour] != from || visited[neighbour])
                                    continue;

                                visited[neighbour] = true;
                                patch.push_back({ current.x + rcGetDirOffsetX(direction), current.y + rcGetDirOffsetY(direction), neighbour });
                            }
                        }

                        if (!touchesOther || touchesEdge || static_cast<int>(patch.size()) >= minSpans || highest - lowest > maxRise)
                            continue;

                        for (const Position& position : patch)
                            field.areas[position.span] = static_cast<unsigned char>(to);
                    }
                }
            }
        }
    }

    MapBuilder::MapBuilder(float maxWalkableAngle, bool skipLiquid,
        bool skipContinents, bool skipJunkMaps, bool skipBattlegrounds,
        bool debugOutput, bool bigBaseUnit, const char* offMeshFilePath,
        int smallWalkableHeight) :
        m_terrainBuilder     (NULL),
        m_debugOutput        (debugOutput),
        m_offMeshFilePath    (offMeshFilePath),
        m_skipContinents     (skipContinents),
        m_skipJunkMaps       (skipJunkMaps),
        m_skipBattlegrounds  (skipBattlegrounds),
        m_maxWalkableAngle   (maxWalkableAngle),
        m_bigBaseUnit        (bigBaseUnit),
        m_smallWalkableHeight(smallWalkableHeight),
        m_rcContext          (NULL),
        _cancelationToken    (false)
    {
        m_terrainBuilder = new TerrainBuilder(skipLiquid);

        m_rcContext = new rcContext(false);

        // Default sizing for the debug-only buildMap()/buildSingleTile()
        // paths, which never call buildAllMaps() (and so never re-size this
        // to a --threads value) but still want full inner parallelism.
        unsigned int hwThreads = std::thread::hardware_concurrency();
        _computeSlots.emplace(hwThreads > 0 ? hwThreads : 1);

        discoverTiles();
    }

    /**************************************************************************/
    MapBuilder::~MapBuilder()
    {
        for (TileList::iterator it = m_tiles.begin(); it != m_tiles.end(); ++it)
        {
            (*it).m_tiles->clear();
            delete (*it).m_tiles;
        }

        delete m_terrainBuilder;
        delete m_rcContext;
    }

    /**************************************************************************/
    void MapBuilder::discoverTiles()
    {
        // Both folders are listed once; a retail client has tens of thousands of
        // tiles, one listing per map would take hours. The file names are
        // <map>_<y>_<x>.map and <map>_<y>_<x>.vmtile, the tile id packs them in the
        // order the terrain loading expects (x/y for the maps, y/x for the vmaps).
        std::vector<std::string> mapFiles;
        std::vector<std::string> vmapTiles;
        std::vector<std::string> vmapTrees;
        getDirContents(mapFiles, mapsFolder());
        getDirContents(vmapTiles, vmapsFolder(), "*.vmtile");
        getDirContents(vmapTrees, vmapsFolder(), "*.vmtree");

        auto const mapIdOf = [](std::string const& file) { return uint32_t(atoi(file.substr(0, 4).c_str())); };
        auto const tilePart = [](std::string const& file, size_t offset) { return uint32_t(atoi(file.substr(offset, 2).c_str())); };

        for (std::vector<std::string> const* names : { &mapFiles, &vmapTrees })
            for (std::string const& file : *names)
                getTileList(mapIdOf(file));
        printf("  %-10s %zu\n", "Maps", m_tiles.size());

        uint32_t count = 0;
        for (std::string const& file : vmapTiles)
        {
            uint32_t const tileY = tilePart(file, 5);
            uint32_t const tileX = tilePart(file, 8);
            if (getTileList(mapIdOf(file))->insert(StaticMapTree::packTileID(tileY, tileX)).second)
                count++;
        }

        for (std::string const& file : mapFiles)
        {
            uint32_t const tileY = tilePart(file, 5);
            uint32_t const tileX = tilePart(file, 8);
            if (getTileList(mapIdOf(file))->insert(StaticMapTree::packTileID(tileX, tileY)).second)
                count++;
        }
        printf("  %-10s %u\n", "Tiles", count);
    }

    /**************************************************************************/
    std::set<uint32_t>* MapBuilder::getTileList(uint32_t mapID)
    {
        TileList::iterator itr = std::find(m_tiles.begin(), m_tiles.end(), mapID);
        if (itr != m_tiles.end())
            return (*itr).m_tiles;

        std::set<uint32_t>* tiles = new std::set<uint32_t>();
        m_tiles.emplace_back(MapTiles(mapID, tiles));
        return tiles;
    }

    /**************************************************************************/

    void MapBuilder::WorkerThread()
    {
        while (1)
        {
            TileWorkItem item;

            _queue.WaitAndPop(item);

            if (_cancelationToken)
                return;

            buildTile(item.mapId, item.tileX, item.tileY, _navMeshes.at(item.mapId));
            _progress->step();
        }
    }

    void MapBuilder::buildAllMaps(unsigned int threads)
    {
        printf("  %-10s %u\n", "Threads", threads);

        // Match the inner per-sub-tile semaphore to this run's own thread
        // cap (an explicit --threads 0 means "don't parallelize at all",
        // which should hold for the inner loop too, not just the outer
        // queue).
        _computeSlots.emplace(threads > 0 ? threads : 1);

        m_tiles.sort([](MapTiles a, MapTiles b)
        {
            return a.m_tiles->size() > b.m_tiles->size();
        });

        // Set up every map's navmesh and queue its tiles individually
        // (rather than queuing one whole map per work item) before any
        // worker thread starts, so a handful of large continents don't end
        // up monopolizing one thread each while other threads run dry.
        std::vector<TileWorkItem> workItems;
        size_t finishedTiles = 0;
        for (TileList::iterator it = m_tiles.begin(); it != m_tiles.end(); ++it)
        {
            uint32_t mapId = it->m_mapId;
            if (shouldSkipMap(mapId))
                continue;

            std::set<uint32_t>* tiles = nullptr;
            dtNavMesh* navMesh = prepareMapForBuild(mapId, tiles);
            if (!navMesh)
                continue;

            _navMeshes[mapId] = navMesh;

            for (uint32_t tileId : *tiles)
            {
                uint32_t tileX, tileY;
                StaticMapTree::unpackTileID(tileId, tileX, tileY);

                if (shouldSkipTile(mapId, tileX, tileY))
                    ++finishedTiles;
                else
                    workItems.push_back(TileWorkItem{ mapId, tileX, tileY });
            }
        }

        if (finishedTiles != 0)
            printf("  %-10s %zu tiles of an earlier run\n", "Finished", finishedTiles);

        _progress = std::make_unique<Progress>("Walking maps", workItems.size());
        for (TileWorkItem const& item : workItems)
        {
            if (threads > 0)
            {
                _queue.Push(item);
            }
            else
            {
                buildTile(item.mapId, item.tileX, item.tileY, _navMeshes.at(item.mapId));
                _progress->step();
            }
        }

        if (threads > 0)
        {
            for (unsigned int i = 0; i < threads; ++i)
            {
                _workerThreads.push_back(std::thread(&MapBuilder::WorkerThread, this));
            }

            while (!_queue.Empty())
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            }

            _cancelationToken = true;

            _queue.Cancel();

            for (auto& thread : _workerThreads)
            {
                thread.join();
            }
        }

        _progress.reset();
        if (_emptyTiles != 0)
            printf("  %-10s %zu tiles have no ground to walk on, mostly open sea\n", "Note", _emptyTiles.load());

        for (auto& [mapId, navMesh] : _navMeshes)
            dtFreeNavMesh(navMesh);
        _navMeshes.clear();
    }

    /**************************************************************************/
    void MapBuilder::getGridBounds(uint32_t mapID, uint32_t &minX, uint32_t &minY, uint32_t &maxX, uint32_t &maxY) const
    {
        maxX = 0;
        maxY = 0;
        minX = std::numeric_limits<uint32_t>::max();
        minY = std::numeric_limits<uint32_t>::max();

        float bmin[3] = { 0, 0, 0 };
        float bmax[3] = { 0, 0, 0 };
        float lmin[3] = { 0, 0, 0 };
        float lmax[3] = { 0, 0, 0 };
        MeshData meshData;

        // make sure we process maps which don't have tiles
        // initialize the static tree, which loads WDT models
        if (!m_terrainBuilder->loadVMap(mapID, 64, 64, meshData))
            return;

        // get the coord bounds of the model data
        if (meshData.solidVerts.size() + meshData.liquidVerts.size() == 0)
            return;

        // get the coord bounds of the model data
        if (meshData.solidVerts.size() && meshData.liquidVerts.size())
        {
            rcCalcBounds(meshData.solidVerts.getCArray(), meshData.solidVerts.size() / 3, bmin, bmax);
            rcCalcBounds(meshData.liquidVerts.getCArray(), meshData.liquidVerts.size() / 3, lmin, lmax);
            rcVmin(bmin, lmin);
            rcVmax(bmax, lmax);
        }
        else if (meshData.solidVerts.size())
            rcCalcBounds(meshData.solidVerts.getCArray(), meshData.solidVerts.size() / 3, bmin, bmax);
        else
            rcCalcBounds(meshData.liquidVerts.getCArray(), meshData.liquidVerts.size() / 3, lmin, lmax);

        // convert coord bounds to grid bounds
        maxX = static_cast<uint32_t>(32 - bmin[0] / GRID_SIZE);
        maxY = static_cast<uint32_t>(32 - bmin[2] / GRID_SIZE);
        minX = static_cast<uint32_t>(32 - bmax[0] / GRID_SIZE);
        minY = static_cast<uint32_t>(32 - bmax[2] / GRID_SIZE);
    }

    void MapBuilder::buildMeshFromFile(char* name)
    {
        FILE* file = fopen(name, "rb");
        if (!file)
            return;

        printf("Building mesh from file\n");
        int tileX, tileY, mapId;
        if (fread(&mapId, sizeof(int), 1, file) != 1)
        {
            fclose(file);
            return;
        }
        if (fread(&tileX, sizeof(int), 1, file) != 1)
        {
            fclose(file);
            return;
        }
        if (fread(&tileY, sizeof(int), 1, file) != 1)
        {
            fclose(file);
            return;
        }

        dtNavMesh* navMesh = NULL;
        buildNavMesh(mapId, navMesh);
        if (!navMesh)
        {
            printf("Failed creating navmesh!\n");
            fclose(file);
            return;
        }

        uint32_t verticesCount, indicesCount;
        if (fread(&verticesCount, sizeof(uint32_t), 1, file) != 1)
        {
            fclose(file);
            return;
        }

        if (fread(&indicesCount, sizeof(uint32_t), 1, file) != 1)
        {
            fclose(file);
            return;
        }

        float* verts = new float[verticesCount];
        int* inds = new int[indicesCount];

        if (fread(verts, sizeof(float), verticesCount, file) != verticesCount)
        {
            fclose(file);
            delete[] verts;
            delete[] inds;
            return;
        }

        if (fread(inds, sizeof(int), indicesCount, file) != indicesCount)
        {
            fclose(file);
            delete[] verts;
            delete[] inds;
            return;
        }

        MeshData data;

        for (uint32_t i = 0; i < verticesCount; ++i)
            data.solidVerts.append(verts[i]);
        delete[] verts;

        for (uint32_t i = 0; i < indicesCount; ++i)
            data.solidTris.append(inds[i]);
        delete[] inds;

        TerrainBuilder::cleanVertices(data.solidVerts, data.solidTris);
        // get bounds of current tile
        float bmin[3], bmax[3];
        getTileBounds(tileX, tileY, data.solidVerts.getCArray(), data.solidVerts.size() / 3, bmin, bmax);

        // build navmesh tile
        buildMoveMapTile(mapId, tileX, tileY, data, bmin, bmax, navMesh);
        fclose(file);
    }

    /**************************************************************************/
    void MapBuilder::buildSingleTile(uint32_t mapID, uint32_t tileX, uint32_t tileY)
    {
        // a map without terrain has no tile list, its bounds come from the models
        std::set<uint32_t>* tiles = nullptr;
        dtNavMesh* navMesh = prepareMapForBuild(mapID, tiles);
        if (!navMesh)
        {
            printf("Failed creating navmesh!\n");
            return;
        }

        buildTile(mapID, tileX, tileY, navMesh);
        dtFreeNavMesh(navMesh);
    }

    /**************************************************************************/
    dtNavMesh* MapBuilder::prepareMapForBuild(uint32_t mapID, std::set<uint32_t>*& tilesOut)
    {
        std::set<uint32_t>* tiles = getTileList(mapID);

        // make sure we process maps which don't have tiles
        if (!tiles->size())
        {
            // convert coord bounds to grid bounds
            uint32_t minX, minY, maxX, maxY;
            getGridBounds(mapID, minX, minY, maxX, maxY);

            // add all tiles within bounds to tile list.
            for (uint32_t i = minX; i <= maxX; ++i)
                for (uint32_t j = minY; j <= maxY; ++j)
                    tiles->insert(StaticMapTree::packTileID(i, j));
        }

        tilesOut = tiles;

        if (tiles->empty())
            return nullptr;

        dtNavMesh* navMesh = NULL;
        buildNavMesh(mapID, navMesh);
        if (!navMesh)
            printf("[Map %04i] Failed creating navmesh!\n", mapID);

        return navMesh;
    }

    void MapBuilder::buildMap(uint32_t mapID)
    {
#ifndef __APPLE__
        //printf("[Thread %u] Building map %04u:\n", uint32_t(ACE_Thread::self()), mapID);
#endif

        std::set<uint32_t>* tiles = nullptr;
        dtNavMesh* navMesh = prepareMapForBuild(mapID, tiles);

        if (!navMesh)
        {
            // prepareMapForBuild() already printed the failure reason when
            // there were tiles to build but navmesh creation itself failed;
            // an empty tile list is not an error, just nothing to do.
            if (!tiles->empty())
                return;
        }
        else
        {
            // now start building mmtiles for each tile
            printf("[Map %04i] We have %u tiles.\n", mapID, (unsigned int)tiles->size());
            for (std::set<uint32_t>::iterator it = tiles->begin(); it != tiles->end(); ++it)
            {
                uint32_t tileX, tileY;

                // unpack tile coords
                StaticMapTree::unpackTileID((*it), tileX, tileY);

                if (shouldSkipTile(mapID, tileX, tileY))
                    continue;

                buildTile(mapID, tileX, tileY, navMesh);
            }

            dtFreeNavMesh(navMesh);
        }

        printf("[Map %04u] Complete!\n", mapID);
    }

    /**************************************************************************/
    void MapBuilder::buildTile(uint32_t mapID, uint32_t tileX, uint32_t tileY, dtNavMesh* navMesh)
    {
        // a file of an earlier run must not stay when there is nothing to build here
        char fileName[255];
        snprintf(fileName, sizeof(fileName), "mmaps/%04u%02u%02u.mmtile", mapID, tileY, tileX);
        std::remove(fileName);

        //printf("[Map %04i] Building tile [%02u,%02u]\n", mapID, tileX, tileY);

        MeshData meshData;

        // get heightmap data
        m_terrainBuilder->loadMap(mapID, tileX, tileY, meshData);

        // get model data
        m_terrainBuilder->loadVMap(mapID, tileY, tileX, meshData);

        // if there is no data, give up now
        if (!meshData.solidVerts.size() && !meshData.liquidVerts.size())
            return;

        // remove unused vertices
        TerrainBuilder::cleanVertices(meshData.solidVerts, meshData.solidTris);
        TerrainBuilder::cleanVertices(meshData.liquidVerts, meshData.liquidTris);

        // gather all mesh data for final data check, and bounds calculation
        G3D::Array<float> allVerts;
        allVerts.append(meshData.liquidVerts);
        allVerts.append(meshData.solidVerts);

        if (!allVerts.size())
            return;

        // get bounds of current tile
        float bmin[3], bmax[3];
        getTileBounds(tileX, tileY, allVerts.getCArray(), allVerts.size() / 3, bmin, bmax);

        m_terrainBuilder->loadOffMeshConnections(mapID, tileX, tileY, meshData, m_offMeshFilePath);

        // build navmesh tile
        buildMoveMapTile(mapID, tileX, tileY, meshData, bmin, bmax, navMesh);
    }

    /**************************************************************************/
    void MapBuilder::buildNavMesh(uint32_t mapID, dtNavMesh* &navMesh)
    {
        std::set<uint32_t>* tiles = getTileList(mapID);

        // old code for non-statically assigned bitmask sizes:
        ///*** calculate number of bits needed to store tiles & polys ***/
        //int tileBits = dtIlog2(dtNextPow2(tiles->size()));
        //if (tileBits < 1) tileBits = 1;                                     // need at least one bit!
        //int polyBits = sizeof(dtPolyRef)*8 - SALT_MIN_BITS - tileBits;

        int polyBits = DT_POLY_BITS;

        // A handful of spare tile slots beyond what this map's real terrain
        // needs, reserved so the live server can inject small, extra
        // "off-mesh connection only" tiles (see MMapManager's runtime
        // off-mesh support) as additional layers at an already-used (x,y)
        // grid position, without needing to rebuild this .mmap file first.
        // DT_TILE_BITS (21) gives ~2M addressable tile slots regardless of
        // maxTiles, so this reserve never risks exhausting that budget even
        // for the smallest instance maps.
        constexpr int kRuntimeOffMeshTileReserve = 64;
        int maxTiles = static_cast<int>(tiles->size()) + kRuntimeOffMeshTileReserve;
        int maxPolysPerTile = 1 << polyBits;

        /***          calculate bounds of map         ***/

        uint32_t tileXMin = 64, tileYMin = 64, tileXMax = 0, tileYMax = 0, tileX, tileY;
        for (std::set<uint32_t>::iterator it = tiles->begin(); it != tiles->end(); ++it)
        {
            StaticMapTree::unpackTileID(*it, tileX, tileY);

            if (tileX > tileXMax)
                tileXMax = tileX;
            else if (tileX < tileXMin)
                tileXMin = tileX;

            if (tileY > tileYMax)
                tileYMax = tileY;
            else if (tileY < tileYMin)
                tileYMin = tileY;
        }

        // use Max because '32 - tileX' is negative for values over 32
        float bmin[3], bmax[3];
        getTileBounds(tileXMax, tileYMax, NULL, 0, bmin, bmax);

        /***       now create the navmesh       ***/

        // navmesh creation params
        dtNavMeshParams navMeshParams;
        memset(&navMeshParams, 0, sizeof(dtNavMeshParams));
        navMeshParams.tileWidth = GRID_SIZE;
        navMeshParams.tileHeight = GRID_SIZE;
        rcVcopy(navMeshParams.orig, bmin);
        navMeshParams.maxTiles = maxTiles;
        navMeshParams.maxPolys = maxPolysPerTile;

        navMesh = dtAllocNavMesh();
        if (!navMesh->init(&navMeshParams))
        {
            printf("[Map %04u] Failed creating navmesh!\n", mapID);
            return;
        }

        char fileName[255];
        sprintf(fileName, "mmaps/%04u.mmap", mapID);

        FILE* file = fopen(fileName, "wb");
        if (!file)
        {
            dtFreeNavMesh(navMesh);
            char message[255];
            sprintf(message, "[Map %04u] Failed to open %s for writing!\n", mapID, fileName);
            perror(message);
            return;
        }

        // now that we know navMesh params are valid, we can write them to file
        MmapMapHeader header;
        fwrite(&header, sizeof(MmapMapHeader), 1, file);
        fwrite(&navMeshParams, sizeof(dtNavMeshParams), 1, file);
        fclose(file);
    }

    namespace
    {
        // Two neighbouring sub-tiles are built on their own. Recast only joins them where the
        // corners on both sides of the seam are the same, and the simplified borders of the two
        // sides can end a cell apart or have a corner the other side does not have. This gives
        // both sides the same corners.
        class SeamJoiner
        {
        public:
            SeamJoiner(int subTileSize, int maxStep) : m_size(subTileSize), m_maxStep(maxStep) {}

            // axis 0: second lies behind first in x, axis 2: in z
            void join(rcPolyMesh& first, rcPolyMesh& second, int axis) const
            {
                moveCorners(first, second, axis);
                addCorners(first, m_size, second, 0, axis);
                addCorners(second, 0, first, m_size, axis);
            }

        private:
            // the corners of a mesh on the seam, sorted by their position along it
            std::vector<int> findCorners(const rcPolyMesh& mesh, int axis, int line) const
            {
                const int along = 2 - axis;
                std::vector<int> corners;
                for (int i = 0; i < mesh.nverts; ++i)
                    if (mesh.verts[i * 3 + axis] == line)
                        corners.push_back(i);

                std::sort(corners.begin(), corners.end(), [&](int a, int b)
                {
                    const unsigned short* left = &mesh.verts[a * 3];
                    const unsigned short* right = &mesh.verts[b * 3];
                    return std::tie(left[along], left[1], a) < std::tie(right[along], right[1], b);
                });
                return corners;
            }

            bool isSameLevel(const unsigned short* a, const unsigned short* b) const
            {
                return std::abs(static_cast<int>(a[1]) - static_cast<int>(b[1])) <= m_maxStep;
            }

            // Corners of the second mesh that lie next to one of the first take its place.
            void moveCorners(const rcPolyMesh& first, rcPolyMesh& second, int axis) const
            {
                constexpr int maxDistance = 2;
                const int along = 2 - axis;
                const std::vector<int> targets = findCorners(first, axis, m_size);
                const std::vector<int> corners = findCorners(second, axis, 0);
                std::vector<bool> isTargetUsed(targets.size(), false);
                std::vector<bool> isDone(corners.size(), false);

                // the closest ones first, a corner at the same place keeps its partner
                for (int distance = 0; distance <= maxDistance; ++distance)
                {
                    for (size_t c = 0; c < corners.size(); ++c)
                    {
                        unsigned short* corner = &second.verts[corners[c] * 3];
                        for (size_t t = 0; t < targets.size() && !isDone[c]; ++t)
                        {
                            const unsigned short* target = &first.verts[targets[t] * 3];
                            if (isTargetUsed[t] || !isSameLevel(corner, target) || std::abs(corner[along] - target[along]) != distance)
                                continue;

                            if (distance != 0 && !canMove(second, corners, corners[c], target[along], along))
                                continue;

                            corner[along] = target[along];
                            corner[1] = target[1];
                            isTargetUsed[t] = true;
                            isDone[c] = true;
                        }
                    }
                }
            }

            // The ends of a seam belong to four sub-tiles, and a corner does not pass another one.
            bool canMove(const rcPolyMesh& mesh, const std::vector<int>& corners, int corner, int position, int along) const
            {
                const unsigned short* vertex = &mesh.verts[corner * 3];
                if (vertex[along] == 0 || vertex[along] == m_size)
                    return false;

                const int lowest = std::min<int>(vertex[along], position);
                const int highest = std::max<int>(vertex[along], position);
                return std::none_of(corners.begin(), corners.end(), [&](int other)
                {
                    const unsigned short* place = &mesh.verts[other * 3];
                    return other != corner && place[along] >= lowest && place[along] <= highest && isSameLevel(place, vertex);
                });
            }

            // A corner that lies inside an edge of the other mesh becomes a corner there too.
            void addCorners(const rcPolyMesh& from, int fromLine, rcPolyMesh& to, int toLine, int axis) const
            {
                const int along = 2 - axis;
                std::vector<unsigned short> added;

                for (const int corner : findCorners(from, axis, fromLine))
                {
                    const unsigned short* vertex = &from.verts[corner * 3];
                    const auto getVertex = [&](int index) -> const unsigned short*
                    {
                        return index < to.nverts ? &to.verts[index * 3] : &added[(index - to.nverts) * 3];
                    };

                    for (int i = 0; i < to.npolys; ++i)
                    {
                        unsigned short* poly = &to.polys[i * to.nvp * 2];
                        int count = 0;
                        while (count < to.nvp && poly[count] != RC_MESH_NULL_IDX)
                            ++count;

                        if (count == to.nvp)
                            continue;

                        const auto isInside = [&](int edge)
                        {
                            const unsigned short* a = getVertex(poly[edge]);
                            const unsigned short* b = getVertex(poly[(edge + 1) % count]);
                            if (a[axis] != toLine || b[axis] != toLine)
                                return false;

                            const int low = std::min(a[along], b[along]);
                            const int high = std::max(a[along], b[along]);
                            if (vertex[along] <= low || vertex[along] >= high)
                                return false;

                            const float part = static_cast<float>(vertex[along] - a[along]) / static_cast<float>(b[along] - a[along]);
                            const float height = a[1] + (b[1] - a[1]) * part;
                            return std::fabs(height - vertex[1]) <= static_cast<float>(m_maxStep);
                        };

                        int edge = 0;
                        while (edge < count && !isInside(edge))
                            ++edge;

                        if (edge == count)
                            continue;

                        // the second half of a polygon holds the neighbour of every edge
                        unsigned short* neighbours = poly + to.nvp;
                        for (int j = count; j > edge + 1; --j)
                        {
                            poly[j] = poly[j - 1];
                            neighbours[j] = neighbours[j - 1];
                        }
                        poly[edge + 1] = static_cast<unsigned short>(to.nverts + added.size() / 3);
                        neighbours[edge + 1] = neighbours[edge];

                        unsigned short place[3];
                        place[axis] = static_cast<unsigned short>(toLine);
                        place[1] = vertex[1];
                        place[along] = vertex[along];
                        added.insert(added.end(), place, place + 3);
                        break;
                    }
                }

                if (added.empty())
                    return;

                const size_t oldSize = static_cast<size_t>(to.nverts) * 3;
                unsigned short* verts = static_cast<unsigned short*>(rcAlloc(sizeof(unsigned short) * (oldSize + added.size()), RC_ALLOC_PERM));
                std::copy_n(to.verts, oldSize, verts);
                std::copy(added.begin(), added.end(), verts + oldSize);
                rcFree(to.verts);
                to.verts = verts;
                to.nverts += static_cast<int>(added.size() / 3);
            }

            int m_size;
            int m_maxStep;
        };

        // The triangles of a map tile, sorted into its sub-tiles. A map tile has hundreds of
        // sub-tiles, and most triangles touch only one of them.
        class SubTileTriangles
        {
        public:
            SubTileTriangles(const float* verts, const int* tris, const unsigned char* areas, int triCount, const rcConfig& config, int subTilesPerSide)
                : m_tris(tris), m_areas(areas), m_start(subTilesPerSide * subTilesPerSide + 1, 0)
            {
                struct Range { int minX, maxX, minY, maxY; };
                std::vector<Range> ranges(triCount);
                for (int i = 0; i < triCount; ++i)
                {
                    const float* v0 = &verts[tris[i * 3] * 3];
                    const float* v1 = &verts[tris[i * 3 + 1] * 3];
                    const float* v2 = &verts[tris[i * 3 + 2] * 3];

                    const auto subTile = [&config](float position, float origin, int border)
                    {
                        // one cell more than the border: the rasterizer decides what is really inside
                        const float cell = (position - origin) / config.cs + static_cast<float>(border);
                        return static_cast<int>(std::floor(std::clamp(cell / static_cast<float>(config.tileSize), -10000.0f, 10000.0f)));
                    };

                    const int border = config.borderSize + 1;
                    Range& range = ranges[i];
                    range.minX = std::max(0, subTile(std::min({ v0[0], v1[0], v2[0] }), config.bmin[0], -border));
                    range.maxX = std::min(subTilesPerSide - 1, subTile(std::max({ v0[0], v1[0], v2[0] }), config.bmin[0], border));
                    range.minY = std::max(0, subTile(std::min({ v0[2], v1[2], v2[2] }), config.bmin[2], -border));
                    range.maxY = std::min(subTilesPerSide - 1, subTile(std::max({ v0[2], v1[2], v2[2] }), config.bmin[2], border));

                    for (int y = range.minY; y <= range.maxY; ++y)
                        for (int x = range.minX; x <= range.maxX; ++x)
                            ++m_start[x + y * subTilesPerSide + 1];
                }

                std::partial_sum(m_start.begin(), m_start.end(), m_start.begin());

                // in the order of the triangles, the result depends on it
                m_indices.resize(m_start.back());
                std::vector<size_t> next(m_start.begin(), m_start.end() - 1);
                for (int i = 0; i < triCount; ++i)
                    for (int y = ranges[i].minY; y <= ranges[i].maxY; ++y)
                        for (int x = ranges[i].minX; x <= ranges[i].maxX; ++x)
                            m_indices[next[x + y * subTilesPerSide]++] = i;
            }

            void rasterize(rcContext* context, const float* verts, int vertCount, int subTile, rcHeightfield& field, int mergeHeight) const
            {
                const size_t count = m_start[subTile + 1] - m_start[subTile];
                std::vector<int> tris(count * 3);
                std::vector<unsigned char> areas(count);
                for (size_t i = 0; i < count; ++i)
                {
                    const int triangle = m_indices[m_start[subTile] + i];
                    std::copy_n(&m_tris[triangle * 3], 3, &tris[i * 3]);
                    areas[i] = m_areas[triangle];
                }

                rcRasterizeTriangles(context, verts, vertCount, tris.data(), areas.data(), static_cast<int>(count), field, mergeHeight);
            }

        private:
            const int* m_tris;
            const unsigned char* m_areas;
            std::vector<size_t> m_start;    // first index of every sub-tile
            std::vector<int> m_indices;
        };
    }

    /**************************************************************************/
    void MapBuilder::buildMoveMapTile(uint32_t mapID, uint32_t tileX, uint32_t tileY,
        MeshData &meshData, float bmin[3], float bmax[3],
        dtNavMesh* navMesh)
    {
        // console output
        char tileString[255];
        sprintf(tileString, "[Map %04u] [%02i,%02i]: ", mapID, tileX, tileY);
        //printf("%s Building movemap tiles...\n", tileString);

        IntermediateValues iv;

        float* tVerts = meshData.solidVerts.getCArray();
        int tVertCount = meshData.solidVerts.size() / 3;
        int* tTris = meshData.solidTris.getCArray();
        int tTriCount = meshData.solidTris.size() / 3;

        float* lVerts = meshData.liquidVerts.getCArray();
        int lVertCount = meshData.liquidVerts.size() / 3;
        int* lTris = meshData.liquidTris.getCArray();
        int lTriCount = meshData.liquidTris.size() / 3;
        uint8_t* lTriFlags = meshData.liquidType.getCArray();

        // these are WORLD UNIT based metrics
        // this are basic unit dimentions
        // value have to divide GRID_SIZE(533.3333f) ( aka: 0.5333, 0.2666, 0.3333, 0.1333, etc )
        const static float BASE_UNIT_DIM = m_bigBaseUnit ? 0.5333333f : 0.2666666f;

        // All are in UNIT metrics!
        const static int VERTEX_PER_MAP = int(GRID_SIZE/BASE_UNIT_DIM + 0.5f);
        const static int VERTEX_PER_TILE = m_bigBaseUnit ? 40 : 80; // must divide VERTEX_PER_MAP
        const static int TILES_PER_MAP = VERTEX_PER_MAP/VERTEX_PER_TILE;

        rcConfig config;
        memset(&config, 0, sizeof(rcConfig));

        rcVcopy(config.bmin, bmin);
        rcVcopy(config.bmax, bmax);

        config.maxVertsPerPoly = DT_VERTS_PER_POLYGON;
        config.cs = BASE_UNIT_DIM;
        // Half of the cell size: heights are rounded up to full cells, larger ones lift the whole
        // mesh above the ground. A span holds only a limited number of them.
        config.ch = BASE_UNIT_DIM * 0.5f;
        if (bmax[1] - bmin[1] > config.ch * RC_SPAN_MAX_HEIGHT)
            config.ch = BASE_UNIT_DIM;

        const auto toHeightCells = [&config](float yards) { return static_cast<int>(yards / config.ch + 0.5f); };

        config.walkableSlopeAngle = m_maxWalkableAngle;
        config.tileSize = VERTEX_PER_TILE;
        config.walkableRadius = m_bigBaseUnit ? 1 : 2;
        // A sub-tile has to see everything that changes the ground at its edge, or its neighbour comes
        // to another result there: an obstacle is found from a distance, then the ground around it is
        // taken away.
        const int obstacleCells = static_cast<int>(MAX_OBSTACLE_DISTANCE / config.cs + 0.5f);
        config.borderSize = config.walkableRadius + obstacleCells + 3;
        // ~6 world units regardless of base unit size (was VERTEX_PER_TILE+1,
        // i.e. deliberately larger than any real edge so this never fired at
        // all) - Recast only inserts extra vertices along a contour edge
        // longer than this, so a long/steep ramp edge previously got none,
        // leaving getSteerTarget()'s path-smoothing funnel nothing to steer
        // through except the edge's two endpoints - it "sees" the far end
        // directly and cuts a straight line across the slope instead of
        // following it. A denser vertex chain along long edges gives it
        // intermediate points to follow the actual terrain shape instead.
        config.maxEdgeLen = static_cast<int>(6.0f / config.cs);
        // walkableHeight/walkableClimb used to be 3|6 and 4|8 (world units
        // ~1.6 and ~2.13) - climb bigger than height. That climb value was a
        // deliberate workaround to let npcs walk over fences (see the WMO
        // MOPY material-flag fix in vmap_extractor/wmo.cpp/.h), but Recast
        // requires walkableClimb < walkableHeight for its region/connectivity
        // logic to treat vertically stacked walkable surfaces as separate -
        // violating it let the open floor beneath an elevated surface (e.g. a
        // ramp) get merged into the same region as the surface above it,
        // producing navmesh points stuck at the lower floor's height the
        // entire way up a ramp. Now that the MOPY fix gives fences real
        // collision geometry, the fence-hopping climb value isn't needed
        // anymore, so both constants move to realistic values (walkableHeight
        // ~2.13 world units, close to the actual player capsule height) with
        // climb strictly below height.
        config.walkableHeight = toHeightCells(BASE_UNIT_DIM * (m_bigBaseUnit ? m_smallWalkableHeight : 8));
        config.walkableClimb = toHeightCells(MAX_STEP_HEIGHT);
        const int ignoredHeight = toHeightCells(MAX_IGNORED_HEIGHT);
        config.minRegionArea = rcSqr(60);
        config.mergeRegionArea = rcSqr(50);
        config.maxSimplificationError = 1.8f;
        // Was cs*64 (~17 world units between height samples), then cs*16 - finer
        // detail-mesh sampling (inaccurate Z from Detour on slopes).
        // Unlike maxEdgeLen above, this only affects the height-detail mesh
        // used by getPolyHeight()/getClosestPointOnPoly(), not the polygon
        // graph itself - more accurate height without adding any A* nodes
        // or changing navmesh connectivity, just extra generation time and
        // .mmtile size for the extra detail vertices.
        config.detailSampleDist = config.cs * 8;
        config.detailSampleMaxError = config.ch;

        // this sets the dimensions of the heightfield - should maybe happen before border padding
        rcCalcGridSize(config.bmin, config.bmax, config.cs, &config.width, &config.height);

        // allocate subregions : tiles
        Tile* tiles = new Tile[TILES_PER_MAP * TILES_PER_MAP];

        // Each sub-tile below writes into its own fixed slot (indexed by
        // its own x+y*TILES_PER_MAP, matching tiles[]) rather than
        // compacting into pmmerge/dmmerge as it goes - the compaction pass
        // further down runs afterward, sequentially, in the same y-major
        // scan order the original single-threaded loop used, so
        // rcMergePolyMeshes()/rcMergePolyMeshDetails() see identical input
        // ordering no matter which sub-tile task happens to finish first.
        std::vector<rcPolyMesh*> pmeshSlots(TILES_PER_MAP * TILES_PER_MAP, nullptr);
        std::vector<rcPolyMeshDetail*> dmeshSlots(TILES_PER_MAP * TILES_PER_MAP, nullptr);

        std::vector<int> subTileIndices(TILES_PER_MAP * TILES_PER_MAP);
        std::iota(subTileIndices.begin(), subTileIndices.end(), 0);

        std::vector<char> isBuilt(TILES_PER_MAP * TILES_PER_MAP, 0);

        // mark all walkable triangles
        std::vector<unsigned char> triFlags(tTriCount, NAV_AREA_GROUND);
        markSteepTriangles(tVerts, tTris, tTriCount, triFlags.data());
        rcClearUnwalkableTriangles(m_rcContext, config.walkableSlopeAngle, tVerts, tVertCount, tTris, tTriCount, triFlags.data());

        const SubTileTriangles solidTriangles(tVerts, tTris, triFlags.data(), tTriCount, config, TILES_PER_MAP);
        const SubTileTriangles liquidTriangles(lVerts, lTris, lTriFlags, lTriCount, config, TILES_PER_MAP);

        // build all sub-tiles - see _computeSlots's declaration in
        // MapBuilder.h for why this can safely run alongside
        // buildAllMaps()'s outer worker-thread pool without oversubscribing.
        std::for_each(std::execution::par, subTileIndices.begin(), subTileIndices.end(), [&](int idx)
        {
            int x = idx % TILES_PER_MAP;
            int y = idx / TILES_PER_MAP;

            SemaphoreGuard computeSlot(*_computeSlots);

            Tile& tile = tiles[idx];

            // Per-sub-tile config, computed fresh from the shared, never-
            // mutated `config` above - the original single-threaded loop
            // reused one shared tileCfg instance across iterations, which
            // would be a data race if run concurrently.
            rcConfig tileCfg = config;
            tileCfg.width = config.tileSize + config.borderSize*2;
            tileCfg.height = config.tileSize + config.borderSize*2;

            // Calculate the per tile bounding box.
            tileCfg.bmin[0] = config.bmin[0] + float(x*config.tileSize - config.borderSize)*config.cs;
            tileCfg.bmin[2] = config.bmin[2] + float(y*config.tileSize - config.borderSize)*config.cs;
            tileCfg.bmax[0] = config.bmin[0] + float((x+1)*config.tileSize + config.borderSize)*config.cs;
            tileCfg.bmax[2] = config.bmin[2] + float((y+1)*config.tileSize + config.borderSize)*config.cs;

            // build heightfield
            tile.solid = rcAllocHeightfield();
            if (!tile.solid || !rcCreateHeightfield(m_rcContext, *tile.solid, tileCfg.width, tileCfg.height, tileCfg.bmin, tileCfg.bmax, tileCfg.cs, tileCfg.ch))
            {
                Progress::message("%s Failed building heightfield!\n", tileString);
                return;
            }

            solidTriangles.rasterize(m_rcContext, tVerts, tVertCount, idx, *tile.solid, ignoredHeight);

            rcFilterLowHangingWalkableObstacles(m_rcContext, ignoredHeight, *tile.solid);
            rcFilterLedgeSpans(m_rcContext, tileCfg.walkableHeight, tileCfg.walkableClimb, *tile.solid);
            rcFilterWalkableLowHeightSpans(m_rcContext, tileCfg.walkableHeight, *tile.solid);

            liquidTriangles.rasterize(m_rcContext, lVerts, lVertCount, idx, *tile.solid, config.walkableClimb);

            // compact heightfield spans
            tile.chf = rcAllocCompactHeightfield();
            if (!tile.chf || !rcBuildCompactHeightfield(m_rcContext, tileCfg.walkableHeight, tileCfg.walkableClimb, *tile.solid, *tile.chf))
            {
                Progress::message("%s Failed compacting heightfield!\n", tileString);
                return;
            }

            // before the erosion, so a creature keeps its distance to an obstacle
            blockThinObstacles(*tile.chf, obstacleCells, toHeightCells(MIN_OBSTACLE_HEIGHT));

            // build polymesh intermediates
            if (!rcErodeWalkableArea(m_rcContext, config.walkableRadius, *tile.chf))
            {
                Progress::message("%s Failed eroding area!\n", tileString);
                return;
            }

            // after the erosion, so the patches have the size the regions are built from
            markSteepSpans(*tile.chf, config.walkableRadius);
            growSteepGround(*tile.chf, config.walkableRadius);
            mergeSmallPatches(*tile.chf, NAV_AREA_GROUND_STEEP, NAV_AREA_GROUND, tileCfg.minRegionArea, toHeightCells(MAX_PATCH_RISE));
            mergeSmallPatches(*tile.chf, NAV_AREA_GROUND, NAV_AREA_GROUND_STEEP, tileCfg.minRegionArea, toHeightCells(MAX_PATCH_RISE));

            if (!rcBuildDistanceField(m_rcContext, *tile.chf))
            {
                Progress::message("%s Failed building distance field!\n", tileString);
                return;
            }

            if (!rcBuildRegions(m_rcContext, *tile.chf, tileCfg.borderSize, tileCfg.minRegionArea, tileCfg.mergeRegionArea))
            {
                Progress::message("%s Failed building regions!\n", tileString);
                return;
            }

            tile.cset = rcAllocContourSet();
            if (!tile.cset || !rcBuildContours(m_rcContext, *tile.chf, tileCfg.maxSimplificationError, tileCfg.maxEdgeLen, *tile.cset))
            {
                Progress::message("%s Failed building contours!\n", tileString);
                return;
            }

            // build polymesh
            tile.pmesh = rcAllocPolyMesh();
            if (!tile.pmesh || !rcBuildPolyMesh(m_rcContext, *tile.cset, tileCfg.maxVertsPerPoly, *tile.pmesh))
            {
                Progress::message("%s Failed building polymesh!\n", tileString);
                return;
            }

            rcFreeHeightField(tile.solid);
            tile.solid = NULL;
            rcFreeContourSet(tile.cset);
            tile.cset = NULL;
            isBuilt[idx] = 1;
        });

        // first all seams in one direction, then the other: a corner of four sub-tiles ends up
        // the same in all of them
        const SeamJoiner seamJoiner(config.tileSize, config.walkableClimb);
        for (const int axis : { 0, 2 })
        {
            const int next = axis == 0 ? 1 : TILES_PER_MAP;
            for (int idx = 0; idx < TILES_PER_MAP * TILES_PER_MAP; ++idx)
            {
                const int position = axis == 0 ? idx % TILES_PER_MAP : idx / TILES_PER_MAP;
                if (position + 1 < TILES_PER_MAP && isBuilt[idx] && isBuilt[idx + next])
                    seamJoiner.join(*tiles[idx].pmesh, *tiles[idx + next].pmesh, axis);
            }
        }

        std::for_each(std::execution::par, subTileIndices.begin(), subTileIndices.end(), [&](int idx)
        {
            if (!isBuilt[idx])
                return;

            SemaphoreGuard computeSlot(*_computeSlots);
            Tile& tile = tiles[idx];

            tile.dmesh = rcAllocPolyMeshDetail();
            if (!tile.dmesh || !rcBuildPolyMeshDetail(m_rcContext, *tile.pmesh, *tile.chf, config.detailSampleDist, config.detailSampleMaxError, *tile.dmesh))
            {
                Progress::message("%s Failed building polymesh detail!\n", tileString);
                return;
            }

            // Recast puts the detail mesh one height cell above the surface
            for (int v = 0; v < tile.dmesh->nverts; ++v)
                tile.dmesh->verts[v * 3 + 1] -= config.ch;

            // free those up
            // we may want to keep them in the future for debug
            // but right now, we don't have the code to merge them
            rcFreeCompactHeightfield(tile.chf);
            tile.chf = NULL;

            pmeshSlots[idx] = tile.pmesh;
            dmeshSlots[idx] = tile.dmesh;
        });

        // merge per tile poly and detail meshes - compacted here in the
        // same order the sub-tiles were originally built in sequentially.
        rcPolyMesh** pmmerge = new rcPolyMesh*[TILES_PER_MAP * TILES_PER_MAP];
        rcPolyMeshDetail** dmmerge = new rcPolyMeshDetail*[TILES_PER_MAP * TILES_PER_MAP];
        int nmerge = 0;
        for (int idx = 0; idx < TILES_PER_MAP * TILES_PER_MAP; ++idx)
        {
            if (pmeshSlots[idx])
            {
                pmmerge[nmerge] = pmeshSlots[idx];
                dmmerge[nmerge] = dmeshSlots[idx];
                nmerge++;
            }
        }

        iv.polyMesh = rcAllocPolyMesh();
        if (!iv.polyMesh)
        {
            Progress::message("%s alloc iv.polyMesh FAILED!\n", tileString);
            delete[] pmmerge;
            delete[] dmmerge;
            delete[] tiles;
            return;
        }
        rcMergePolyMeshes(m_rcContext, pmmerge, nmerge, *iv.polyMesh);

        iv.polyMeshDetail = rcAllocPolyMeshDetail();
        if (!iv.polyMeshDetail)
        {
            Progress::message("%s alloc m_dmesh FAILED!\n", tileString);
            delete[] pmmerge;
            delete[] dmmerge;
            delete[] tiles;
            return;
        }
        rcMergePolyMeshDetails(m_rcContext, dmmerge, nmerge, *iv.polyMeshDetail);

        // free things up
        delete[] pmmerge;
        delete[] dmmerge;
        delete[] tiles;

        // set polygons as walkable, the flag of a polygon follows from its area (see NavTerrainFlag)
        // TODO: special flags for DYNAMIC polygons, ie surfaces that can be turned on and off
        for (int i = 0; i < iv.polyMesh->npolys; ++i)
        {
            const uint8_t area = iv.polyMesh->areas[i] & NAV_AREA_ALL_MASK;
            if (area >= NAV_AREA_MIN_VALUE && area <= NAV_AREA_MAX_VALUE)
                iv.polyMesh->flags[i] = static_cast<unsigned short>(1 << (NAV_AREA_MAX_VALUE - area));
        }

        // setup mesh parameters
        dtNavMeshCreateParams params;
        memset(&params, 0, sizeof(params));
        params.verts = iv.polyMesh->verts;
        params.vertCount = iv.polyMesh->nverts;
        params.polys = iv.polyMesh->polys;
        params.polyAreas = iv.polyMesh->areas;
        params.polyFlags = iv.polyMesh->flags;
        params.polyCount = iv.polyMesh->npolys;
        params.nvp = iv.polyMesh->nvp;
        params.detailMeshes = iv.polyMeshDetail->meshes;
        params.detailVerts = iv.polyMeshDetail->verts;
        params.detailVertsCount = iv.polyMeshDetail->nverts;
        params.detailTris = iv.polyMeshDetail->tris;
        params.detailTriCount = iv.polyMeshDetail->ntris;

        params.offMeshConVerts = meshData.offMeshConnections.getCArray();
        params.offMeshConCount = meshData.offMeshConnections.size()/6;
        params.offMeshConRad = meshData.offMeshConnectionRads.getCArray();
        params.offMeshConDir = meshData.offMeshConnectionDirs.getCArray();
        params.offMeshConAreas = meshData.offMeshConnectionsAreas.getCArray();
        params.offMeshConFlags = meshData.offMeshConnectionsFlags.getCArray();

        params.walkableHeight = config.ch*config.walkableHeight;    // agent height
        params.walkableRadius = BASE_UNIT_DIM*config.walkableRadius;    // agent radius
        params.walkableClimb = config.ch*config.walkableClimb;      // keep less that walkableHeight (aka agent height)!
        params.tileX = static_cast<int>((((bmin[0] + bmax[0]) / 2) - navMesh->getParams()->orig[0]) / GRID_SIZE);
        params.tileY = static_cast<int>((((bmin[2] + bmax[2]) / 2) - navMesh->getParams()->orig[2]) / GRID_SIZE);
        rcVcopy(params.bmin, bmin);
        rcVcopy(params.bmax, bmax);
        params.cs = config.cs;
        params.ch = config.ch;
        params.tileLayer = 0;
        params.buildBvTree = true;

        // will hold final navmesh
        unsigned char* navData = NULL;
        int navDataSize = 0;

        do
        {
            // these values are checked within dtCreateNavMeshData - handle them here
            // so we have a clear error message
            if (params.nvp > DT_VERTS_PER_POLYGON)
            {
                Progress::message("%s Invalid verts-per-polygon value! \n", tileString);
                break;
            }
            if (params.vertCount >= 0xffff)
            {
                Progress::message("%s Too many vertices! \n", tileString);
                break;
            }
            if (!params.vertCount || !params.verts)
            {
                // occurs mostly when adjacent tiles have models
                // loaded but those models don't span into this tile

                // message is an annoyance
                //printf("%sNo vertices to build tile!\n", tileString);
                break;
            }
            if (!params.polyCount || !params.polys ||
                TILES_PER_MAP*TILES_PER_MAP == params.polyCount)
            {
                // we have flat tiles with no actual geometry - don't build those, its useless
                // keep in mind that we do output those into debug info
                // drop tiles with only exact count - some tiles may have geometry while having less tiles
                // nothing to walk on, mostly open sea
                ++_emptyTiles;
                break;
            }
            if (!params.detailMeshes || !params.detailVerts || !params.detailTris)
            {
                Progress::message("%s No detail mesh to build tile!\n", tileString);
                break;
            }

            //printf("%s Building navmesh tile...\n", tileString);
            if (!dtCreateNavMeshData(&params, &navData, &navDataSize))
            {
                Progress::message("%s Failed building navmesh tile!\n", tileString);
                break;
            }

            // buildAllMaps() runs many worker threads against tiles that
            // belong to the same map (and therefore share one dtNavMesh*) -
            // addTile()/removeTile() mutate that navmesh's internal tile
            // pool and aren't safe to call concurrently on the same
            // instance, so serialize just this registration+write+removal
            // sequence. The expensive rasterization/contour work above
            // already finished by this point and stays fully parallel.
            std::lock_guard<std::mutex> tileRegistrationLock(_tileRegistrationMutex);

            dtTileRef tileRef = 0;
            //printf("%s Adding tile to navmesh...\n", tileString);
            // DT_TILE_FREE_DATA tells detour to unallocate memory when the tile
            // is removed via removeTile()
            dtStatus dtResult = navMesh->addTile(navData, navDataSize, DT_TILE_FREE_DATA, 0, &tileRef);
            if (!tileRef || dtResult != DT_SUCCESS)
            {
                Progress::message("%s Failed adding tile to navmesh!\n", tileString);
                break;
            }

            // file output
            char fileName[255];
            sprintf(fileName, "mmaps/%04u%02i%02i.mmtile", mapID, tileY, tileX);
            FILE* file = fopen(fileName, "wb");
            if (!file)
            {
                char message[1024];
                sprintf(message, "[Map %04u] Failed to open %s for writing!\n", mapID, fileName);
                perror(message);
                navMesh->removeTile(tileRef, NULL, NULL);
                break;
            }

            //printf("%s Writing to file...\n", tileString);

            // write header
            MmapTileHeader header;
            header.usesLiquids = m_terrainBuilder->usesLiquids() ? 1 : 0;
            header.size = uint32_t(navDataSize);
            fwrite(&header, sizeof(MmapTileHeader), 1, file);

            // write data
            fwrite(navData, sizeof(unsigned char), navDataSize, file);
            fclose(file);

            // now that tile is written to disk, we can unload it
            navMesh->removeTile(tileRef, NULL, NULL);
        }
        while (0);

        if (m_debugOutput)
        {
            // restore padding so that the debug visualization is correct
            for (int i = 0; i < iv.polyMesh->nverts; ++i)
            {
                unsigned short* v = &iv.polyMesh->verts[i*3];
                v[0] += (unsigned short)config.borderSize;
                v[2] += (unsigned short)config.borderSize;
            }

            iv.generateObjFile(mapID, tileX, tileY, meshData);
            iv.writeIV(mapID, tileX, tileY);
        }
    }

    /**************************************************************************/
    void MapBuilder::getTileBounds(uint32_t tileX, uint32_t tileY, float* verts, int vertCount, float* bmin, float* bmax)
    {
        // this is for elevation
        if (verts && vertCount)
            rcCalcBounds(verts, vertCount, bmin, bmax);
        else
        {
            bmin[1] = FLT_MIN;
            bmax[1] = FLT_MAX;
        }

        // this is for width and depth
        bmax[0] = (32 - int(tileX)) * GRID_SIZE;
        bmax[2] = (32 - int(tileY)) * GRID_SIZE;
        bmin[0] = bmax[0] - GRID_SIZE;
        bmin[2] = bmax[2] - GRID_SIZE;
    }

    /**************************************************************************/
    bool MapBuilder::shouldSkipMap(uint32_t mapID)
    {
        if (m_skipContinents)
            switch (mapID)
            {
                case 0:
                case 1:
                case 530:
                case 571:
                case 870:
                case 1116:
                    return true;
                default:
                    break;
            }

        if (m_skipJunkMaps)
            switch (mapID)
            {
                case 13:    // test.wdt
                case 25:    // ScottTest.wdt
                case 29:    // Test.wdt
                case 42:    // Colin.wdt
                case 169:   // EmeraldDream.wdt (unused, and very large)
                case 451:   // development.wdt
                case 573:   // ExteriorTest.wdt
                case 597:   // CraigTest.wdt
                case 605:   // development_nonweighted.wdt
                case 606:   // QA_DVD.wdt
                case 651:   // ElevatorSpawnTest.wdt
                case 1060:  // LevelDesignLand-DevOnly.wdt
                case 1181:  // PattyMackTestGarrisonBldgMap.wdt
                case 1264:  // Propland-DevOnly.wdt
                case 1270:  // devland3.wdt
                case 1427:  // PattyMackTestGarrisonBldgMap2.wdt
                    return true;
                default:
                    if (isTransportMap(mapID))
                        return true;
                    break;
            }

        if (m_skipBattlegrounds)
            switch (mapID)
            {
                case 30:    // Alterac Valley
                case 37:    // ?
                case 489:   // Warsong Gulch
                case 529:   // Arathi Basin
                case 566:   // Eye of the Storm
                case 607:   // Strand of the Ancients
                case 628:   // Isle of Conquest
                case 726:   // Twin Peaks
                case 727:   // Silvershard Mines
                case 761:   // The Battle for Gilneas
                case 968:   // Rated Eye of the Storm
                case 998:   // Temple of Kotmogu
                case 1010:  // CTF3
                case 1105:  // Deepwind Gorge
                case 1280:  // Southshore vs. Tarren Mill
                    return true;
                default:
                    break;
            }

        return false;
    }

    /**************************************************************************/
    bool MapBuilder::isTransportMap(uint32_t mapID)
    {
        switch (mapID)
        {
            // transport maps
            case 582:
            case 584:
            case 586:
            case 587:
            case 588:
            case 589:
            case 590:
            case 591:
            case 592:
            case 593:
            case 594:
            case 596:
            case 610:
            case 612:
            case 613:
            case 614:
            case 620:
            case 621:
            case 622:
            case 623:
            case 641:
            case 642:
            case 647:
            case 662:
            case 672:
            case 673:
            case 674:
            case 712:
            case 713:
            case 718:
            case 738:
            case 739:
            case 740:
            case 741:
            case 742:
            case 743:
            case 747:
            case 748:
            case 749:
            case 750:
            case 762:
            case 763:
            case 765:
            case 766:
            case 767:
            case 1113:
            case 1132:
            case 1133:
            case 1172:
            case 1173:
            case 1192:
            case 1231:
                return true;
            default:
                return false;
        }
    }

    /**************************************************************************/
    bool MapBuilder::shouldSkipTile(uint32_t mapID, uint32_t tileX, uint32_t tileY)
    {
        char fileName[255];
        sprintf(fileName, "mmaps/%04u%02i%02i.mmtile", mapID, tileY, tileX);
        FILE* file = fopen(fileName, "rb");
        if (!file)
            return false;

        MmapTileHeader header;
        int count = static_cast<int>(fread(&header, sizeof(MmapTileHeader), 1, file));
        fseek(file, 0, SEEK_END);
        const long fileSize = ftell(file);
        fclose(file);
        if (count != 1)
            return false;

        // a tile the generator was stopped at while it wrote it is not complete
        if (fileSize < 0 || static_cast<size_t>(fileSize) != sizeof(MmapTileHeader) + header.size)
            return false;

        if (header.mmapMagic != MMAP_MAGIC || header.dtVersion != uint32_t(DT_NAVMESH_VERSION))
            return false;

        if (header.mmapVersion != MMAP_VERSION)
            return false;

        return true;
    }
}
