/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "InvUpdate.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class CmsgSplitItem : public ManagedPacket
    {
    public:
        int8_t destInventorySlot;
        int8_t destSlot;
        int8_t srcInventorySlot;
        int8_t srcSlot;
        int32_t itemCount;

        CmsgSplitItem() : CmsgSplitItem(0, 0, 0, 0, 0)
        {
        }

        CmsgSplitItem(int8_t srcInventorySlot, int8_t srcSlot, int8_t destInventorySlot, int8_t destSlot, uint32_t itemCount) :
            ManagedPacket(CMSG_SPLIT_ITEM, 8),
            destInventorySlot(destInventorySlot),
            destSlot(destSlot),
            srcInventorySlot(srcInventorySlot),
            srcSlot(srcSlot),
            itemCount(itemCount)
        {
        }

        bool deserialise(WorldPacket& packet) override
        {
            if (packet.remaining() < (m_protocol.isClassic() ? 5u : m_minimum_size))
                return false;

            return internalDeserialise(packet);
        }

    protected:
        bool internalDeserialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                skipInvUpdate(packet);
                packet >> srcInventorySlot >> srcSlot >> destInventorySlot >> destSlot >> itemCount;
                return true;
            }

            if (m_protocol.isClassic())
            {
                // the amount is one byte
                uint8_t amount = 0;
                packet >> srcInventorySlot >> srcSlot >> destInventorySlot >> destSlot >> amount;
                itemCount = amount;
                return true;
            }

            if (m_protocol.expansion < WoW::Expansion::_Mop)
            {
                packet >> srcInventorySlot >> srcSlot >> destInventorySlot >> destSlot >> itemCount;
                return true;
            }
            else if (m_protocol.isMop())
            {
                packet >> srcInventorySlot;
                packet >> itemCount;
                packet >> destInventorySlot >> srcSlot >> destSlot;
                return true;
            }

            return false;
        }
    };
}
