/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "MapPartitioning.hpp"

#include "Logging/Logger.hpp"

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
#endif
#include <algorithm>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <exception>
#include <thread>
#include <vector>

namespace MapPartitioning
{
    static_assert((PhaseAxis - 1) * static_cast<int>(MinTileGrids) >= 2 * RingGrids,
        "two tiles of one colour have to be at least two rings apart");

    namespace
    {
        thread_local TaskContext* t_currentTask = nullptr;
        thread_local uint32_t t_querySlot = 0;
    }

    TaskContext* currentTask() noexcept
    {
        return t_currentTask;
    }

    uint32_t currentQuerySlot() noexcept
    {
        return t_querySlot;
    }

    TaskScope::TaskScope(TaskContext* context) noexcept : m_previous(t_currentTask)
    {
        t_currentTask = context;
    }

    TaskScope::~TaskScope()
    {
        t_currentTask = m_previous;
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    // WorkerPool

    namespace
    {
        /// Waiting for a moment without giving up the core. The phases of an update follow
        /// each other within microseconds: a worker that goes to sleep in between has to be
        /// woken by the kernel for every phase, and with many workers those wake ups were
        /// what the threads spent their time on.
        inline void relaxCpu() noexcept
        {
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
            _mm_pause();
#else
            std::this_thread::yield();
#endif
        }

        /// about a tenth of a millisecond of relaxCpu()
        constexpr uint32_t PollRounds = 4000;

        struct Batch
        {
            const std::function<void(uint32_t)>* task = nullptr;
            uint32_t count = 0;
            std::atomic<uint32_t> next{ 0 };
            std::atomic<uint32_t> done{ 0 };

            std::mutex mutex;
            std::condition_variable finished;
            std::exception_ptr error;

            /// runs one task of the batch, false when all of them are taken
            bool runOne()
            {
                const uint32_t index = next.fetch_add(1, std::memory_order_acq_rel);
                if (index >= count)
                    return false;

                try
                {
                    (*task)(index);
                }
                catch (...)
                {
                    std::lock_guard<std::mutex> guard(mutex);
                    if (!error)
                        error = std::current_exception();
                }

                if (done.fetch_add(1, std::memory_order_acq_rel) + 1 == count)
                {
                    // the lock keeps the wake up from slipping in between the check and the wait of run()
                    std::lock_guard<std::mutex> guard(mutex);
                    finished.notify_all();
                }

                return true;
            }

            [[nodiscard]] bool isTaken() const noexcept
            {
                return next.load(std::memory_order_acquire) >= count;
            }
        };
    }

    struct WorkerPool::Impl
    {
        std::mutex mutex;
        std::condition_variable wake;
        std::deque<std::shared_ptr<Batch>> batches;
        std::vector<std::thread> threads;
        bool stopping = false;

        /// counts the batches that were queued (changed under the mutex, read without it while polling)
        std::atomic<uint64_t> queued{ 0 };

        void threadMain(uint32_t slot)
        {
            t_querySlot = slot;

            for (;;)
            {
                std::shared_ptr<Batch> batch;
                {
                    std::unique_lock<std::mutex> lock(mutex);

                    bool polled = false;
                    for (;;)
                    {
                        // batches without a free task are done with, as far as this pool is concerned
                        while (!batches.empty() && batches.front()->isTaken())
                            batches.pop_front();

                        if (!batches.empty() || stopping)
                            break;

                        // the next phase usually comes right away: look for it before sleeping
                        if (!polled)
                        {
                            polled = true;
                            const uint64_t seen = queued.load(std::memory_order_relaxed);
                            lock.unlock();
                            for (uint32_t round = 0; round < PollRounds && queued.load(std::memory_order_relaxed) == seen; ++round)
                                relaxCpu();
                            lock.lock();
                            continue;
                        }

                        wake.wait(lock);
                        polled = false;
                    }

                    if (batches.empty())
                        return;

                    batch = batches.front();
                }

                while (batch->runOne())
                {
                }
            }
        }
    };

    WorkerPool::WorkerPool() : m_impl(std::make_unique<Impl>()) {}

    WorkerPool::~WorkerPool()
    {
        stop();
    }

    WorkerPool& WorkerPool::getInstance()
    {
        static WorkerPool mInstance;
        return mInstance;
    }

    void WorkerPool::start(uint32_t threads)
    {
        std::lock_guard<std::mutex> guard(m_impl->mutex);
        if (!m_impl->threads.empty())
            return;

        m_impl->stopping = false;

        threads = std::min(threads, MaxWorkerThreads);
        m_impl->threads.reserve(threads);
        for (uint32_t i = 0; i < threads; ++i)
            m_impl->threads.emplace_back([impl = m_impl.get(), slot = i + 1] { impl->threadMain(slot); });
    }

    void WorkerPool::stop()
    {
        std::vector<std::thread> threads;
        {
            std::lock_guard<std::mutex> guard(m_impl->mutex);
            m_impl->stopping = true;
            threads.swap(m_impl->threads);
        }

        m_impl->wake.notify_all();

        for (auto& thread : threads)
        {
            if (thread.joinable())
                thread.join();
        }
    }

    uint32_t WorkerPool::getThreadCount() const noexcept
    {
        std::lock_guard<std::mutex> guard(m_impl->mutex);
        return static_cast<uint32_t>(m_impl->threads.size());
    }

    void WorkerPool::run(uint32_t count, const std::function<void(uint32_t)>& task)
    {
        if (count == 0 || !task)
            return;

        const auto batch = std::make_shared<Batch>();
        batch->task = &task;
        batch->count = count;

        // one task needs no help
        if (count > 1)
        {
            uint32_t helpers = 0;
            {
                std::lock_guard<std::mutex> guard(m_impl->mutex);
                if (!m_impl->threads.empty())
                {
                    m_impl->batches.push_back(batch);
                    m_impl->queued.fetch_add(1, std::memory_order_relaxed);

                    // the calling thread takes tasks too: one worker less than there are tasks
                    helpers = std::min(count - 1, static_cast<uint32_t>(m_impl->threads.size()));
                }
            }

            // not all of them: every worker that wakes up for nothing costs a trip into the kernel
            for (uint32_t i = 0; i < helpers; ++i)
                m_impl->wake.notify_one();
        }

        // the calling thread works too, so nothing waits for a free worker
        while (batch->runOne())
        {
        }

        // the last tasks of the others usually end within a moment
        for (uint32_t round = 0; round < PollRounds && batch->done.load(std::memory_order_acquire) != batch->count; ++round)
            relaxCpu();

        {
            std::unique_lock<std::mutex> lock(batch->mutex);
            batch->finished.wait(lock, [&batch] { return batch->done.load(std::memory_order_acquire) == batch->count; });
        }

        // every task that was taken has finished: the workers no longer use `task`

        if (batch->error)
            std::rethrow_exception(batch->error);
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    // Config

    std::unordered_set<uint32_t> parseMapIds(const std::string& mapIds)
    {
        std::unordered_set<uint32_t> ids;

        size_t position = 0;
        while (position < mapIds.size())
        {
            size_t end = mapIds.find_first_of(",; ", position);
            if (end == std::string::npos)
                end = mapIds.size();

            std::string token = mapIds.substr(position, end - position);
            position = end + 1;

            if (token.empty())
                continue;

            // "mapId:ColumnsxRows" of the planning stage, the layout has no meaning any more
            if (const size_t colon = token.find(':'); colon != std::string::npos)
                token.erase(colon);

            char* parseEnd = nullptr;
            const unsigned long mapId = std::strtoul(token.c_str(), &parseEnd, 10);
            if (token.empty() || parseEnd == token.c_str() || *parseEnd != '\0' || mapId > 0xFFFFFFFEul)
            {
                sLogger.failure("Partitioning.MapIds: entry `{}` is not a map id, skipped", token);
                continue;
            }

            ids.insert(static_cast<uint32_t>(mapId));
        }

        return ids;
    }

    Config& Config::getInstance()
    {
        static Config mInstance;
        return mInstance;
    }

    void Config::configure(bool enabled, const std::string& mapIds, uint32_t minPopulation, uint32_t tileGrids, uint32_t workerThreads)
    {
        m_mapIds = parseMapIds(mapIds);
        m_enabled = enabled && !m_mapIds.empty();
        m_minPopulation = minPopulation;
        m_tileGrids = static_cast<int>(std::clamp(tileGrids, MinTileGrids, MaxTileGrids));

        if (enabled && m_mapIds.empty())
            sLogger.failure("Partitioning is enabled but Partitioning.MapIds names no map, partitioning stays off");

        if (!m_enabled)
            return;

        if (workerThreads == 0)
        {
            // Three quarters of the cores. The map thread of a partitioned map waits while its
            // tasks run (and takes tasks itself), and the many other map threads are nearly
            // idle: with half of the cores and at most 8 the tasks of two full continents
            // waited for a free worker most of the time.
            const uint32_t cores = std::max(2u, std::thread::hardware_concurrency());
            workerThreads = std::clamp(cores * 3 / 4, 1u, MaxWorkerThreads);
        }

        sPartitionWorkers.start(workerThreads);

        sLogger.info("Map Partitioning : enabled for {} map(s), tiles of {}x{} grids in {} phases, {} worker thread(s), fan-out from {} players on a map, players {}",
            static_cast<uint32_t>(m_mapIds.size()), m_tileGrids, m_tileGrids, PhaseCount, sPartitionWorkers.getThreadCount(), m_minPopulation,
            m_updatePlayers ? "in the tasks" : "on the map thread");
        sLogger.warning("Map Partitioning : EXPERIMENTAL. The creatures of these maps are updated on several threads, this has not run on a live realm yet.");
    }
}
