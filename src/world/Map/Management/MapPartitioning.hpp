/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

//\NOTE:    Map Partitioning: the creatures of one continent are updated on several threads.
//
//          The map is cut into tiles of TileGrids x TileGrids grids and the tiles are coloured
//          like a chessboard with PhaseAxis x PhaseAxis colours. All tiles of one colour are
//          one phase, the phases run one after the other and the tiles of a phase run at the
//          same time, each as one task.
//
//          A task updates the creatures that stand on its tile. It may read and change the
//          grids of its tile and RingGrids grids around it, nothing else. Two tiles of the
//          same colour are (PhaseAxis - 1) * TileGrids grids apart, which is at least twice
//          the ring, so two tasks that run at the same time never touch the same grid. That
//          gap is the whole safety argument, it is not a tuning value.
//
//          What does not fit is left to the map thread:
//          - a creature that is tied to something outside the grids of its task (target,
//            threat list, owner, transport, vehicle, possession) is updated after the phases
//          - a spatial query that reaches outside those grids is cut down to them
//          - a move to a position outside those grids is applied by the map thread
//          - everything that changes the structure of the map (adding, removing and moving
//            objects, visibility, spawns) goes through one lock, the StructureGate
//
//          Players, pets, game objects, transports and the sessions are still updated by the
//          map thread alone.

#pragma once

#include "Platform/SymbolVisibility.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>

class Object;

namespace MapPartitioning
{
    /// grids of a map on one axis, the same value as visibility::Terrain::TilesCount
    inline constexpr int GridsPerAxis = 64;

    /// colours on one axis: 2 x 2 colours, so 4 phases
    inline constexpr int PhaseAxis = 2;
    inline constexpr int PhaseCount = PhaseAxis * PhaseAxis;

    /// grids around its tile that a task may read and change
    inline constexpr int RingGrids = 1;

    /// (PhaseAxis - 1) * TileGrids has to be at least 2 * RingGrids
    inline constexpr uint32_t MinTileGrids = 2;
    inline constexpr uint32_t MaxTileGrids = 16;

    inline constexpr uint32_t MaxWorkerThreads = 32;

    /// grids from (minX, minY) to (maxX, maxY), both included
    struct GridRect
    {
        int minX = 0;
        int minY = 0;
        int maxX = -1;
        int maxY = -1;

        [[nodiscard]] constexpr bool contains(int gridX, int gridY) const noexcept
        {
            return gridX >= minX && gridX <= maxX && gridY >= minY && gridY <= maxY;
        }
    };

    struct Tile
    {
        int x = 0;
        int y = 0;

        [[nodiscard]] constexpr bool operator==(const Tile& other) const noexcept { return x == other.x && y == other.y; }
    };

    [[nodiscard]] constexpr Tile tileOf(int gridX, int gridY, int tileGrids) noexcept
    {
        return { gridX / tileGrids, gridY / tileGrids };
    }

    /// 0 to PhaseCount - 1
    [[nodiscard]] constexpr int phaseOf(Tile tile) noexcept
    {
        return (tile.x % PhaseAxis) + (tile.y % PhaseAxis) * PhaseAxis;
    }

    [[nodiscard]] constexpr uint32_t tileKey(Tile tile) noexcept
    {
        return static_cast<uint32_t>(tile.y) * static_cast<uint32_t>(GridsPerAxis) + static_cast<uint32_t>(tile.x);
    }

    /// the grids of the tile
    [[nodiscard]] constexpr GridRect tileRect(Tile tile, int tileGrids) noexcept
    {
        const int last = GridsPerAxis - 1;
        const int maxX = tile.x * tileGrids + tileGrids - 1;
        const int maxY = tile.y * tileGrids + tileGrids - 1;
        return { tile.x * tileGrids, tile.y * tileGrids, maxX < last ? maxX : last, maxY < last ? maxY : last };
    }

    /// the grids the task of the tile may read and change: the tile and the ring around it
    [[nodiscard]] constexpr GridRect allowedRect(Tile tile, int tileGrids) noexcept
    {
        const GridRect inner = tileRect(tile, tileGrids);
        const int last = GridsPerAxis - 1;
        return {
            inner.minX - RingGrids > 0 ? inner.minX - RingGrids : 0,
            inner.minY - RingGrids > 0 ? inner.minY - RingGrids : 0,
            inner.maxX + RingGrids < last ? inner.maxX + RingGrids : last,
            inner.maxY + RingGrids < last ? inner.maxY + RingGrids : last
        };
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    // The task a thread is running

    struct TaskContext
    {
        GridRect allowed{};
        uint32_t clippedQueries = 0;
        uint32_t deferredMoves = 0;

        /// objects that changed their position in this task. The map thread enters the moves
        /// into the spatial index and the visibility after the phases: one lock for every
        /// move would make the tasks wait for each other all the time.
        std::vector<Object*> movedObjects;

        void reset(const GridRect& allowedGrids)
        {
            allowed = allowedGrids;
            clippedQueries = 0;
            deferredMoves = 0;
            movedObjects.clear();
        }

        /// cuts the grids of a spatial query down to the grids of the task
        void clip(int& minGridX, int& maxGridX, int& minGridY, int& maxGridY) noexcept
        {
            bool clipped = false;
            if (minGridX < allowed.minX) { minGridX = allowed.minX; clipped = true; }
            if (maxGridX > allowed.maxX) { maxGridX = allowed.maxX; clipped = true; }
            if (minGridY < allowed.minY) { minGridY = allowed.minY; clipped = true; }
            if (maxGridY > allowed.maxY) { maxGridY = allowed.maxY; clipped = true; }
            if (clipped)
                ++clippedQueries;
        }
    };

    /// the task this thread is running right now, nullptr outside of a task (the normal case)
    SERVER_DECL TaskContext* currentTask() noexcept;

    /// 0 on every thread but the threads of the WorkerPool, those count from 1.
    /// Things that one thread at a time may use (the navmesh query of a map) are kept per slot.
    SERVER_DECL uint32_t currentQuerySlot() noexcept;

    class SERVER_DECL TaskScope
    {
    public:
        explicit TaskScope(TaskContext* context) noexcept;
        ~TaskScope();

        TaskScope(TaskScope const&) = delete;
        TaskScope& operator=(TaskScope const&) = delete;

    private:
        TaskContext* m_previous;
    };

    //////////////////////////////////////////////////////////////////////////////////////////
    // The lock of the map structure

    /// One per map. While the tasks of the map run (active), everything that changes the
    /// structure of the map takes the mutex. Outside of that the map thread is alone and
    /// nothing is locked, which is also the case for every map that is not partitioned.
    struct StructureGate
    {
        std::atomic<bool> active{ false };
        std::recursive_mutex mutex;

        /// time the threads waited for the mutex, for the load numbers
        std::atomic<uint64_t> waitNanos{ 0 };
    };

    class GateGuard
    {
    public:
        explicit GateGuard(StructureGate& gate) : m_gate(gate.active.load(std::memory_order_acquire) ? &gate : nullptr)
        {
            if (m_gate && !m_gate->mutex.try_lock())
            {
                const auto started = std::chrono::steady_clock::now();
                m_gate->mutex.lock();
                m_gate->waitNanos.fetch_add(static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - started).count()), std::memory_order_relaxed);
            }
        }

        ~GateGuard()
        {
            if (m_gate)
                m_gate->mutex.unlock();
        }

        GateGuard(GateGuard const&) = delete;
        GateGuard& operator=(GateGuard const&) = delete;

    private:
        StructureGate* m_gate;
    };

    //////////////////////////////////////////////////////////////////////////////////////////
    // Worker threads, shared by all partitioned maps

    class SERVER_DECL WorkerPool
    {
    private:
        WorkerPool();
        ~WorkerPool();

    public:
        static WorkerPool& getInstance();

        WorkerPool(WorkerPool&&) = delete;
        WorkerPool(WorkerPool const&) = delete;
        WorkerPool& operator=(WorkerPool&&) = delete;
        WorkerPool& operator=(WorkerPool const&) = delete;

        /// starts the threads, a second call does nothing
        void start(uint32_t threads);
        /// waits for the running tasks and ends the threads
        void stop();

        [[nodiscard]] uint32_t getThreadCount() const noexcept;

        /// Calls task(0) to task(count - 1), on the threads of the pool and on the calling
        /// thread, and returns when all of them are done. An exception of a task is thrown
        /// again here (the first one, after the other tasks have finished).
        void run(uint32_t count, const std::function<void(uint32_t)>& task);

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };

    //////////////////////////////////////////////////////////////////////////////////////////
    // Numbers of the partitioned creature update of one map

    struct FanoutStats
    {
        uint32_t updates = 0;           // partitioned creature updates the numbers are summed over
        uint64_t creatures = 0;         // creatures in those updates
        uint64_t parallel = 0;          // ... updated inside a task
        uint64_t serial = 0;            // ... updated by the map thread after the phases
        uint64_t tasks = 0;             // tiles with creatures
        uint32_t largestTask = 0;       // most creatures on one tile
        uint64_t clippedQueries = 0;    // spatial queries cut down to the grids of a task
        uint64_t deferredMoves = 0;     // moves left to the map thread
        uint64_t wallMicros = 0;        // time of the whole creature update
        uint64_t taskMicros = 0;        // run time of all tasks added up (the work that was spread)
        uint64_t criticalMicros = 0;    // per phase the slowest task, added up (the lower limit of the phases)
        uint64_t serialMicros = 0;      // time the map thread needed for its creatures afterwards
    };

    //////////////////////////////////////////////////////////////////////////////////////////
    // Settings of world.conf

    class SERVER_DECL Config
    {
    private:
        Config() = default;
        ~Config() = default;

    public:
        static Config& getInstance();

        Config(Config&&) = delete;
        Config(Config const&) = delete;
        Config& operator=(Config&&) = delete;
        Config& operator=(Config const&) = delete;

        /// reads the settings of world.conf and starts the worker threads, called once before the maps are created
        void configure(bool enabled, const std::string& mapIds, uint32_t minPopulation, uint32_t tileGrids, uint32_t workerThreads);

        [[nodiscard]] bool isEnabled() const noexcept { return m_enabled; }
        [[nodiscard]] bool isPartitionedMap(uint32_t mapId) const { return m_enabled && m_mapIds.contains(mapId); }
        [[nodiscard]] uint32_t getMinPopulation() const noexcept { return m_minPopulation; }
        [[nodiscard]] int getTileGrids() const noexcept { return m_tileGrids; }

        /// players in the tasks too (world.conf Partitioning.UpdatePlayers), set before configure()
        void setUpdatePlayers(bool updatePlayers) noexcept { m_updatePlayers = updatePlayers; }
        [[nodiscard]] bool updatesPlayers() const noexcept { return m_updatePlayers; }

    private:
        bool m_enabled = false;
        bool m_updatePlayers = true;
        uint32_t m_minPopulation = 50;
        int m_tileGrids = static_cast<int>(MinTileGrids);
        std::unordered_set<uint32_t> m_mapIds;
    };

    /// "0,1,530" of world.conf. An entry that is not a number is logged and skipped,
    /// the "mapId:ColumnsxRows" form of the planning stage is still read (the layout is ignored).
    SERVER_DECL std::unordered_set<uint32_t> parseMapIds(const std::string& mapIds);
}

#define sMapPartitioning MapPartitioning::Config::getInstance()
#define sPartitionWorkers MapPartitioning::WorkerPool::getInstance()
