/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ProcessMemory.hpp"
#include "StatusCallback.hpp"

#include <cstdint>
#include <map>
#include <set>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

namespace AscEmu::Launcher
{
    // Writes the AscEmu public key into the region key table of the client and keeps scanning: the client builds the
    // table on its heap when it connects to the world server and builds a new one for the next connect.
    class RegionKeyMonitor
    {
    public:
        // takes over the process handle
        RegionKeyMonitor(void* processHandle, bool playSound, StatusCallback status);
        ~RegionKeyMonitor();

        RegionKeyMonitor(const RegionKeyMonitor&) = delete;
        RegionKeyMonitor& operator=(const RegionKeyMonitor&) = delete;

        void start();

        // one pass over the memory of the client, number of keys that were replaced
        size_t patchTables();

    private:
        void run(const std::stop_token& stopToken);
        void report(const std::string& text) const;
        bool isProcessAlive() const;

        size_t patchRegion(const MemoryRegion& region);
        size_t patchTable(uintptr_t tableBase, size_t recordCount, size_t regionSize);

        void* m_processHandle;
        ProcessMemory m_memory;
        bool m_playSound;
        StatusCallback m_status;

        // address and record count of the tables found so far
        std::map<uintptr_t, size_t> m_tables;
        std::set<uintptr_t> m_lookAlikes;
        std::vector<uint8_t> m_buffer;
        size_t m_lastScanBytes = 0;
        bool m_playedPatchSound = false;
        bool m_loggedScanTime = false;

        std::jthread m_thread;
    };
}
