/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "ProcessMemory.hpp"

#include <windows.h>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr uintptr_t FirstUserAddress = 0x10000;
        constexpr uintptr_t LastUserAddress = 0x00007FFFFFFEFFFF;

        bool isReadable(uint32_t protection)
        {
            if ((protection & PAGE_GUARD) != 0)
                return false;

            switch (protection & 0xFF)
            {
                case PAGE_READONLY:
                case PAGE_READWRITE:
                case PAGE_WRITECOPY:
                case PAGE_EXECUTE_READ:
                case PAGE_EXECUTE_READWRITE:
                case PAGE_EXECUTE_WRITECOPY:
                    return true;
                default:
                    return false;
            }
        }
    }

    bool MemoryRegion::isPrivate() const
    {
        return type == MEM_PRIVATE;
    }

    bool MemoryRegion::isWritable() const
    {
        if ((protection & PAGE_GUARD) != 0)
            return false;

        switch (protection & 0xFF)
        {
            case PAGE_READWRITE:
            case PAGE_WRITECOPY:
            case PAGE_EXECUTE_READWRITE:
            case PAGE_EXECUTE_WRITECOPY:
                return true;
            default:
                return false;
        }
    }

    ProcessMemory::ProcessMemory(void* processHandle) : m_processHandle(processHandle)
    {
    }

    bool ProcessMemory::read(uintptr_t address, std::span<uint8_t> buffer) const
    {
        SIZE_T read = 0;
        return ReadProcessMemory(m_processHandle, reinterpret_cast<const void*>(address), buffer.data(), buffer.size(), &read) && read == buffer.size();
    }

    bool ProcessMemory::write(uintptr_t address, std::span<const uint8_t> data) const
    {
        SIZE_T written = 0;
        return WriteProcessMemory(m_processHandle, reinterpret_cast<void*>(address), data.data(), data.size(), &written) && written == data.size();
    }

    std::vector<MemoryRegion> ProcessMemory::getReadableRegions() const
    {
        std::vector<MemoryRegion> regions;

        uintptr_t address = FirstUserAddress;
        while (address < LastUserAddress)
        {
            MEMORY_BASIC_INFORMATION info{};
            if (VirtualQueryEx(m_processHandle, reinterpret_cast<const void*>(address), &info, sizeof(info)) == 0 || info.RegionSize == 0)
                break;

            const uintptr_t base = reinterpret_cast<uintptr_t>(info.BaseAddress);
            if (info.State == MEM_COMMIT && isReadable(info.Protect))
                regions.push_back({ base, info.RegionSize, info.Protect, info.Type });

            address = base + info.RegionSize;
        }

        return regions;
    }
}
