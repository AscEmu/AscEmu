/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class CmsgBuyItemInSlot : public ManagedPacket
    {
    public:
        WoWGuid srcGuid;
        uint32_t itemId;
        int32_t vendorSlot;
        uint64_t bagGuid;
        int8_t slot;
        uint8_t amount;

        CmsgBuyItemInSlot() : CmsgBuyItemInSlot(0, 0, 0, 0, 0, 0)
        {
        }

        CmsgBuyItemInSlot(uint64_t srcGuid, uint32_t itemId, int32_t vendorSlot, uint64_t bagGuid, int8_t slot, uint8_t amount) :
            ManagedPacket(CMSG_BUY_ITEM_IN_SLOT, 24),
            srcGuid(srcGuid),
            itemId(itemId),
            vendorSlot(vendorSlot),
            bagGuid(bagGuid),
            slot(slot),
            amount(amount)
        {
        }

        bool deserialise(WorldPacket& packet) override
        {
            if (packet.remaining() < (m_protocol.isClassic() ? 22u : m_minimum_size))
                return false;

            return internalDeserialise(packet);
        }

    protected:
        bool internalDeserialise(WorldPacket& packet) override
        {
            uint64_t unpackedGuid;
            packet >> unpackedGuid >> itemId;
            if (!m_protocol.isClassic())
                packet >> vendorSlot;
            packet >> bagGuid >> slot >> amount;
            srcGuid.init(unpackedGuid);
            return true;
        }
    };
}
