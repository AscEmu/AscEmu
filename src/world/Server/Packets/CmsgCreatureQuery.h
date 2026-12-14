/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>
#include <vector>

namespace AscEmu::Packets
{
    class CmsgCreatureQuery : public ManagedPacket
    {
    public:
        uint32_t entry;
        WoWGuid guid;
        std::vector<uint32_t> entries;

        CmsgCreatureQuery() : CmsgCreatureQuery(0, 0)
        {
        }

        CmsgCreatureQuery(uint32_t entry, uint64_t guid) :
            ManagedPacket(CMSG_CREATURE_QUERY, 4),
            entry(entry),
            guid(guid)
        {
        }

    protected:
        bool internalDeserialise(WorldPacket& packet) override
        {
            entries.clear();

            if (m_protocol.isMidnight())
            {
                // 12.x: several entries in one query
                const uint32_t count = packet.readBits(6);
                packet.resetBitPos();
                if (packet.remaining() < count * sizeof(uint32_t))
                    return false;

                for (uint32_t i = 0; i < count; ++i)
                    entries.push_back(packet.read<uint32_t>());

                entry = entries.empty() ? 0 : entries.front();
                return true;
            }

            if (m_protocol.expansion <= WoW::Expansion::_Cata)
            {
                uint64_t unpacked_guid;
                packet >> entry >> unpacked_guid;
                guid.init(unpacked_guid);
            }
            else // Mop
            {
                packet >> entry;
            }
            entries.push_back(entry);
            return true;
        }
    };
}
