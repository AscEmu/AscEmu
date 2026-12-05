/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Macros/PlayerMacros.hpp"

#include <array>
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgShowTaxiNodes : public ManagedPacket
    {
    public:
        uint64_t guid;
        uint32_t nearestNode;
        std::array<uint8_t, MAX_TAXI_MASK_SIZE> taxiMask;
        uint32_t mapId; // the map of the flight master, part of its 128 bit guid from 6.x on
        uint32_t maskSize; // the mask bytes the client of the build reads, 6.x and later

        // mask entries the packets before 6.x carry
        static constexpr size_t LEGACY_MASK_ENTRIES = 258;
        static_assert(LEGACY_MASK_ENTRIES <= MAX_TAXI_MASK_SIZE);

        SmsgShowTaxiNodes(uint64_t guid, uint32_t nearestNode, std::array<uint8_t, MAX_TAXI_MASK_SIZE> const& taxiMask, uint32_t mapId = 0, uint32_t maskSize = MAX_TAXI_MASK_SIZE) :
            ManagedPacket(SMSG_SHOWTAXINODES, 0),
            guid(guid),
            nearestNode(nearestNode),
            taxiMask(taxiMask),
            mapId(mapId),
            maskSize(maskSize)
        {
        }

    protected:
size_t expectedSize() const override
        {
            return m_protocol.expansion < WoW::Expansion::_Cata ?
                       4 + 8 + 4 + (4 * maskSize) :
                       4 + 8 + 4 + 4 + maskSize;
        }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion >= WoW::Expansion::_WoD)
            {
                // 6.x and later: the window of the flight master and the node masks, two masks from 7.x on
                // (landing and usable nodes), counted in uint64 blocks from 10.x on
                const bool blocks = m_protocol.expansion >= WoW::Expansion::_Dragonflight;
                const bool twoMasks = m_protocol.expansion >= WoW::Expansion::_Legion;
                const uint32_t size = blocks ? ((maskSize + 7) / 8) * 8 : maskSize;

                packet.writeBit(true); // window info
                packet.flushBits();
                packet << uint32_t(blocks ? size / 8 : size);
                if (twoMasks)
                    packet << uint32_t(blocks ? size / 8 : size);

                packet << WoWGuid(guid).toGuid128(m_protocol.realmId, mapId);
                packet << nearestNode;

                for (uint8_t mask = 0; mask < (twoMasks ? 2 : 1); ++mask)
                    for (uint32_t i = 0; i < size; ++i)
                        packet << uint8_t(i < taxiMask.size() ? taxiMask[i] : 0);

                return true;
            }
            else if (m_protocol.isMop())
            {
                const WoWGuid npcGuid(guid);

                packet.writeBit(true); // unk

                packet.writeBit(npcGuid[3]);
                packet.writeBit(npcGuid[0]);
                packet.writeBit(npcGuid[4]);
                packet.writeBit(npcGuid[2]);
                packet.writeBit(npcGuid[1]);
                packet.writeBit(npcGuid[7]);
                packet.writeBit(npcGuid[6]);
                packet.writeBit(npcGuid[5]);

                packet.writeBits(maskSize, 24);
                packet.flushBits();

                packet.writeByteSeq(npcGuid[0]);
                packet.writeByteSeq(npcGuid[3]);

                packet << nearestNode;

                packet.writeByteSeq(npcGuid[5]);
                packet.writeByteSeq(npcGuid[2]);
                packet.writeByteSeq(npcGuid[6]);
                packet.writeByteSeq(npcGuid[1]);
                packet.writeByteSeq(npcGuid[7]);
                packet.writeByteSeq(npcGuid[4]);

                for (size_t i = 0; i < LEGACY_MASK_ENTRIES; ++i)
                    packet << static_cast<uint8_t>(taxiMask[i]);

                return true;
            }

            packet << uint32_t(1) << guid << nearestNode;
            if (m_protocol.isCata())
            {
                packet << uint32_t(maskSize);
            }
            for (size_t i = 0; i < LEGACY_MASK_ENTRIES; ++i)
            {
                if (m_protocol.expansion < WoW::Expansion::_Cata)
                {
                    packet << static_cast<uint32_t>(taxiMask[i]);
                }
                else
                {
                    packet << static_cast<uint8_t>(taxiMask[i]);
                }
            }

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
