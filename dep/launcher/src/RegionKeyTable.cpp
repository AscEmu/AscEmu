/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "RegionKeyTable.hpp"

#include "Ed25519Point.hpp"

#include <algorithm>
#include <bitset>
#include <cstring>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr size_t FlagOffset = 0x24;
        constexpr size_t MaxRecordCount = 32;
        // id of the record the server signs for
        constexpr size_t ServerKeyId = 8;
        constexpr size_t MinDistinctKeyBytes = 20;

        using KeyView = std::span<const uint8_t, Ed25519KeySize>;

        uint32_t readWord(std::span<const uint8_t> bytes, size_t offset)
        {
            uint32_t value = 0;
            std::memcpy(&value, bytes.data() + offset, sizeof(value));
            return value;
        }

        KeyView keyOfRecord(std::span<const uint8_t> table, size_t index)
        {
            return KeyView(table.subspan(index * RecordSize + KeyOffset, Ed25519KeySize));
        }

        // records with the ids 1..n in a row; the table ends where the next id does not follow
        size_t countRecords(std::span<const uint8_t> table)
        {
            size_t count = 0;
            while (count < MaxRecordCount && (count + 1) * RecordSize <= table.size())
            {
                if (readWord(table, count * RecordSize) != count + 1 || table[count * RecordSize + FlagOffset] > 1)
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

    std::vector<KeyTableHit> scanTables(std::span<const uint8_t> bytes, uintptr_t base)
    {
        std::vector<KeyTableHit> hits;
        if (bytes.size() < MinRecordCount * RecordSize)
            return hits;

        const size_t lastOffset = bytes.size() - MinRecordCount * RecordSize;
        for (size_t offset = 0; offset <= lastOffset; offset += sizeof(uint32_t))
        {
            // ids 1 and 2 one record apart, the full check only then
            if (readWord(bytes, offset) != 1 || readWord(bytes, offset + RecordSize) != 2)
                continue;

            const std::span<const uint8_t> candidate = bytes.subspan(offset);
            const size_t count = countRecords(candidate);
            if (count < MinRecordCount)
                continue;

            const std::string layout = describeRecords(candidate, count);
            hits.push_back({ base + offset, count, layout, isKeyTable(layout) });

            offset += (count * RecordSize) - sizeof(uint32_t);
        }
        return hits;
    }

    std::vector<KeyTableHit> findKeyTables(const ProcessMemory& memory, const MemoryRegion& region)
    {
        if (region.size < MinRecordCount * RecordSize || region.size > MaxRegionSize)
            return {};

        std::vector<uint8_t> bytes(region.size);
        if (!memory.read(region.base, bytes))
            return {};

        return scanTables(bytes, region.base);
    }
}
