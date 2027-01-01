/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Ed25519Point.hpp"
#include "ProcessMemory.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace AscEmu::Launcher
{
    inline constexpr size_t RecordSize = 0x28;
    inline constexpr size_t KeyOffset = 0x04;
    inline constexpr size_t MinRecordCount = 8;
    inline constexpr size_t MaxRegionSize = 64ull * 1024ull * 1024ull;

    // public key the world server signs with
    inline constexpr std::array<uint8_t, Ed25519KeySize> AscEmuPublicKey =
    {
        0x02, 0x59, 0x6F, 0x0D, 0x0C, 0x06, 0x1A, 0x8B, 0x30, 0x74, 0x59, 0x88, 0xFD, 0x72, 0xC5, 0x9E,
        0x29, 0xEC, 0x36, 0x7F, 0xB0, 0xF3, 0x41, 0xF2, 0x8E, 0x0F, 0x08, 0xD0, 0x37, 0xBA, 0xFC, 0x69
    };

    // a run of records with the ids 1..n and a 32 byte key each
    struct KeyTableHit
    {
        uintptr_t base = 0;
        size_t count = 0;
        // one letter per record: K key, 0 empty, - other data
        std::string layout;
        // only keys and empty records, and a key in the record the server signs for
        bool complete = false;
    };

    // tables inside bytes already read from base
    std::vector<KeyTableHit> scanTables(std::span<const uint8_t> bytes, uintptr_t base);

    // reads the region and scans it
    std::vector<KeyTableHit> findKeyTables(const ProcessMemory& memory, const MemoryRegion& region);
}
