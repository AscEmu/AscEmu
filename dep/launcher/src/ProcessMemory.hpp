/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace AscEmu::Launcher
{
    struct MemoryRegion
    {
        uintptr_t base = 0;
        size_t size = 0;
        uint32_t protection = 0;
        uint32_t type = 0;

        // private memory of the process, not an image or a mapped file
        bool isPrivate() const;
        bool isWritable() const;
    };

    // memory of another process, the handle stays with the caller
    class ProcessMemory
    {
    public:
        explicit ProcessMemory(void* processHandle);

        bool read(uintptr_t address, std::span<uint8_t> buffer) const;
        bool write(uintptr_t address, std::span<const uint8_t> data) const;

        // committed regions that can be read
        std::vector<MemoryRegion> getReadableRegions() const;

    private:
        void* m_processHandle;
    };
}
