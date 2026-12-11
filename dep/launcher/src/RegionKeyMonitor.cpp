/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "RegionKeyMonitor.hpp"

#include "Ed25519Point.hpp"
#include "LauncherLog.hpp"

#include <algorithm>
#include <array>
#include <bitset>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <format>
#include <mutex>

#include <windows.h>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr size_t RecordSize = 0x28;
        constexpr size_t RecordWords = RecordSize / sizeof(uint32_t);
        constexpr size_t KeyOffset = 0x04;
        constexpr size_t FlagOffset = 0x24;
        constexpr size_t MinRecordCount = 8;
        constexpr size_t MaxRecordCount = 32;
        // id of the record the server signs for
        constexpr size_t ServerKeyId = 8;
        constexpr size_t MinDistinctKeyBytes = 20;
        constexpr size_t MaxLoggedLookAlikes = 32;
        constexpr size_t MaxRegionSize = 64ull * 1024ull * 1024ull;

        constexpr auto ScanInterval = std::chrono::milliseconds(100);

        // public key of the key the world server signs with
        constexpr std::array<uint8_t, Ed25519KeySize> AscEmuPublicKey =
        {
            0x02, 0x59, 0x6F, 0x0D, 0x0C, 0x06, 0x1A, 0x8B, 0x30, 0x74, 0x59, 0x88, 0xFD, 0x72, 0xC5, 0x9E,
            0x29, 0xEC, 0x36, 0x7F, 0xB0, 0xF3, 0x41, 0xF2, 0x8E, 0x0F, 0x08, 0xD0, 0x37, 0xBA, 0xFC, 0x69
        };

        using KeyView = std::span<const uint8_t, Ed25519KeySize>;

        KeyView keyOfRecord(std::span<const uint8_t> table, size_t index)
        {
            return KeyView(table.subspan(index * RecordSize + KeyOffset, Ed25519KeySize));
        }

        uint32_t idOfRecord(std::span<const uint8_t> table, size_t index)
        {
            uint32_t id = 0;
            std::memcpy(&id, table.data() + index * RecordSize, sizeof(id));
            return id;
        }

        // records with the ids 1..n in a row; the table ends where the next id does not follow
        size_t countRecords(std::span<const uint8_t> table)
        {
            size_t count = 0;
            while (count < MaxRecordCount && (count + 1) * RecordSize <= table.size())
            {
                if (idOfRecord(table, count) != count + 1 || table[count * RecordSize + FlagOffset] > 1)
                    break;
                ++count;
            }
            return count;
        }

        // 32 random looking bytes that decode to a point of the curve
        bool isPublicKey(KeyView key)
        {
            std::bitset<256> seen;
            for (const uint8_t value : key)
                seen.set(value);

            return seen.count() >= MinDistinctKeyBytes && isEd25519Point(key);
        }

        bool isEmpty(KeyView key)
        {
            return std::ranges::all_of(key, [](uint8_t value) { return value == 0; });
        }

        // one letter per record: K public key, 0 empty, - other data
        std::string describeRecords(std::span<const uint8_t> table, size_t count)
        {
            std::string layout(count, '-');
            for (size_t index = 0; index < count; ++index)
            {
                const KeyView key = keyOfRecord(table, index);
                if (isPublicKey(key))
                    layout[index] = 'K';
                else if (isEmpty(key))
                    layout[index] = '0';
            }
            return layout;
        }

        // only keys and empty records, and a key in the record the server signs for
        bool isKeyTable(const std::string& layout)
        {
            return layout.find('-') == std::string::npos && layout[ServerKeyId - 1] == 'K';
        }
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
                writeLog(std::format("Scan took {} ms", scanTime.count()));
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
        size_t writtenKeys = 0;
        for (const MemoryRegion& region : m_memory.getReadableRegions())
        {
            // the table is built on the heap; image and mapped memory only hold look-alikes
            if (!region.isPrivate() || !region.isWritable())
                continue;
            if (region.size < MinRecordCount * RecordSize || region.size > MaxRegionSize)
                continue;

            writtenKeys += patchRegion(region);
        }
        return writtenKeys;
    }

    size_t RegionKeyMonitor::patchRegion(const MemoryRegion& region)
    {
        const size_t wordCount = region.size / sizeof(uint32_t);
        if (m_buffer.size() < wordCount)
            m_buffer.resize(wordCount);

        const std::span<uint8_t> bytes(reinterpret_cast<uint8_t*>(m_buffer.data()), wordCount * sizeof(uint32_t));
        if (!m_memory.read(region.base, bytes))
            return 0;

        size_t writtenKeys = 0;
        const uint32_t* words = m_buffer.data();
        const size_t lastStart = wordCount - MinRecordCount * RecordWords;
        for (size_t index = 0; index <= lastStart; ++index)
        {
            // ids 1 and 2 one record apart, the full check only then
            if (words[index] != 1 || words[index + RecordWords] != 2)
                continue;

            const std::span<const uint8_t> candidate = bytes.subspan(index * sizeof(uint32_t));
            const size_t count = countRecords(candidate);
            if (count < MinRecordCount)
                continue;

            const uintptr_t tableBase = region.base + index * sizeof(uint32_t);
            const std::string layout = describeRecords(candidate, count);
            if (isKeyTable(layout))
                writtenKeys += patchTable(tableBase, count);
            else if (m_lookAlikes.size() < MaxLoggedLookAlikes && m_lookAlikes.insert(tableBase).second)
                writeLog(std::format("Skipped ids 1..{} at 0x{:X}, no key table ({})", count, tableBase, layout));

            index += count * RecordWords - 1;
        }
        return writtenKeys;
    }

    // the table is read again first, the memory may have changed since the scan
    size_t RegionKeyMonitor::patchTable(uintptr_t tableBase, size_t recordCount)
    {
        std::vector<uint8_t> table(recordCount * RecordSize);
        if (!m_memory.read(tableBase, table) || countRecords(table) != recordCount)
            return 0;

        const std::string layout = describeRecords(table, recordCount);
        if (!isKeyTable(layout))
            return 0;

        if (const auto known = m_tables.find(tableBase); known == m_tables.end() || known->second != recordCount)
        {
            m_tables[tableBase] = recordCount;
            writeLog(std::format("Region-key table with ids 1..{} at 0x{:X} ({})", recordCount, tableBase, layout));
        }

        size_t written = 0;
        for (size_t index = 0; index < recordCount; ++index)
        {
            if (std::ranges::equal(keyOfRecord(table, index), AscEmuPublicKey))
                continue;

            if (m_memory.write(tableBase + index * RecordSize + KeyOffset, AscEmuPublicKey))
                ++written;
        }

        if (written > 0)
            writeLog(std::format("Wrote {} of {} keys at 0x{:X}", written, recordCount, tableBase));
        return written;
    }
}
