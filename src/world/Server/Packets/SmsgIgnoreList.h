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
    // 1.x: the ignored players have their own message, later versions send them with the friends
    class SmsgIgnoreList : public ManagedPacket
    {
    public:
        std::vector<uint64_t> guids;

        SmsgIgnoreList() : ManagedPacket(SMSG_IGNORE_LIST, 1)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size + guids.size() * sizeof(uint64_t); }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (!m_protocol.isClassic())
                return false;

            packet << uint8_t(guids.size());
            for (const uint64_t guid : guids)
                packet << guid;

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
