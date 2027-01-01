/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "RegionKeyMonitor.hpp"

#include "LauncherLog.hpp"
#include "RegionKeyTable.hpp"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <format>
#include <mutex>
#include <span>
#include <vector>

#include <windows.h>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr size_t MaxLoggedLookAlikes = 32;
        constexpr size_t SoftRegionCap = 32ull * 1024ull * 1024ull;
        constexpr auto ScanInterval = std::chrono::milliseconds(100);
    }

    RegionKeyMonitor::RegionKeyMonitor(void* processHandle, bool playSound, StatusCallback status)
        : m_processHandle(processHandle), m_memory(processHandle), m_playSound(playSound), m_status(std::move(status))
    {
    }

    RegionKeyMonitor::~RegionKeyMonitor()
    {
        if (m_thread.joinable())
        {
            m_thread.request_stop();
            m_thread.join();
        }

        CloseHandle(m_processHandle);
    }

    void RegionKeyMonitor::start()
    {
        m_thread = std::jthread([this](const std::stop_token& stopToken) { run(stopToken); });
    }

    void RegionKeyMonitor::run(const std::stop_token& stopToken)
    {
        report("Attached to the client; waiting for the region-key table...");

        std::mutex waitLock;
        std::condition_variable_any waitSignal;

        while (!stopToken.stop_requested())
        {
            if (!isProcessAlive())
            {
                writeLog("Client process ended");
                return;
            }

            const auto scanStart = std::chrono::steady_clock::now();
            const size_t writtenKeys = patchTables();
            const auto scanTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - scanStart);

            if (writtenKeys > 0 || !m_loggedScanTime)
            {
                writeLog(std::format("Scan took {} ms, {} MB scanned", scanTime.count(), m_lastScanBytes / (1024 * 1024)));
                m_loggedScanTime = true;
            }

            if (writtenKeys > 0)
            {
                report(std::format("Patched {} region public keys ({} table(s) found)", writtenKeys, m_tables.size()));
                if (m_playSound && !m_playedPatchSound)
                {
                    MessageBeep(MB_ICONASTERISK);
                    m_playedPatchSound = true;
                }
            }

            std::unique_lock lock(waitLock);
            waitSignal.wait_for(lock, stopToken, ScanInterval, [] { return false; });
        }
    }

    void RegionKeyMonitor::report(const std::string& text) const
    {
        writeLog(text);
        if (m_status)
            m_status(text);
    }

    bool RegionKeyMonitor::isProcessAlive() const
    {
        return WaitForSingleObject(m_processHandle, 0) == WAIT_TIMEOUT;
    }

    size_t RegionKeyMonitor::patchTables()
    {
        // the arena holding the table has been 12 to 16 MB in every client, so scan the regions closest to that size first to reach it within a few regions
        constexpr size_t LikelyArenaSize = 14ull * 1024 * 1024;
        std::vector<MemoryRegion> regions = m_memory.getReadableRegions();
        std::erase_if(regions, [](const MemoryRegion& r) {
            return !r.isPrivate() || !r.isWritable() || r.size < MinRecordCount * RecordSize || r.size > SoftRegionCap;
        });

        const auto sizeDistance = [](size_t size) { return size > LikelyArenaSize ? size - LikelyArenaSize : LikelyArenaSize - size; };
        std::ranges::sort(regions, [&sizeDistance](const MemoryRegion& a, const MemoryRegion& b) { return sizeDistance(a.size) < sizeDistance(b.size); });

        size_t writtenKeys = 0;
        m_lastScanBytes = 0;
        for (const MemoryRegion& region : regions)
        {
            m_lastScanBytes += region.size;
            writtenKeys += patchRegion(region);
        }
        return writtenKeys;
    }

    size_t RegionKeyMonitor::patchRegion(const MemoryRegion& region)
    {
        if (m_buffer.size() < region.size)
            m_buffer.resize(region.size);

        const std::span<uint8_t> bytes(m_buffer.data(), region.size);
        if (!m_memory.read(region.base, bytes))
            return 0;

        size_t writtenKeys = 0;
        for (const KeyTableHit& hit : scanTables(bytes, region.base))
        {
            if (hit.complete)
            {
                writtenKeys += patchTable(hit.base, hit.count, region.size);
            }
            else if (m_lookAlikes.size() < MaxLoggedLookAlikes && m_lookAlikes.insert(hit.base).second)
            {
                writeLog(std::format("Skipped ids 1..{} at 0x{:X}, no key table ({})", hit.count, hit.base, hit.layout));
            }
        }
        return writtenKeys;
    }

    // the table is read again first, the memory may have changed since the scan
    size_t RegionKeyMonitor::patchTable(uintptr_t tableBase, size_t recordCount, size_t regionSize)
    {
        std::vector<uint8_t> table(recordCount * RecordSize);
        if (!m_memory.read(tableBase, table))
            return 0;

        const std::vector<KeyTableHit> hits = scanTables(table, tableBase);
        if (hits.empty() || hits.front().base != tableBase || hits.front().count != recordCount || !hits.front().complete)
            return 0;

        if (const auto known = m_tables.find(tableBase); known == m_tables.end() || known->second != recordCount)
        {
            m_tables[tableBase] = recordCount;
            writeLog(std::format("Region-key table with ids 1..{} at 0x{:X} ({}), region {} KB, reached after {} MB", recordCount, tableBase, hits.front().layout, regionSize / 1024, m_lastScanBytes / (1024 * 1024)));
        }

        size_t written = 0;
        for (size_t index = 0; index < recordCount; ++index)
        {
            const std::span<const uint8_t> key(table.data() + index * RecordSize + KeyOffset, AscEmuPublicKey.size());
            if (std::ranges::equal(key, AscEmuPublicKey))
                continue;

            if (m_memory.write(tableBase + index * RecordSize + KeyOffset, AscEmuPublicKey))
                ++written;
        }

        if (written > 0)
            writeLog(std::format("Wrote {} of {} keys at 0x{:X}", written, recordCount, tableBase));
        return written;
    }
}
