/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"

#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgPreResurrect : public ManagedPacket
    {
    public:
        uint64_t guid;
        
        SmsgPreResurrect() : SmsgPreResurrect(0)
        {
        }

        SmsgPreResurrect(uint64_t guid) :
            ManagedPacket(SMSG_PRE_RESURRECT, 8),
            guid(guid)
        {
        }

    protected:
        size_t expectedSize() const override { return 8; }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion <= WoW::Expansion::_TBC)
                return false;

            if (m_protocol.expansion >= WoW::Expansion::_WoD)
            {
                packet << WoWGuid(guid).toGuid128(m_protocol.realmId, m_receiverMapId);
                return true;
            }

            if (m_protocol.isMop())
            {
                // 5.x: the guid of the player, its bytes masked and in the order of this message
                const WoWGuid playerGuid(guid);
                packet.writeBit(playerGuid[1]);
                packet.writeBit(playerGuid[7]);
                packet.writeBit(playerGuid[5]);
                packet.writeBit(playerGuid[2]);
                packet.writeBit(playerGuid[6]);
                packet.writeBit(playerGuid[0]);
                packet.writeBit(playerGuid[3]);
                packet.writeBit(playerGuid[4]);
                packet.flushBits();
                packet.writeByteSeq(playerGuid[5]);
                packet.writeByteSeq(playerGuid[1]);
                packet.writeByteSeq(playerGuid[7]);
                packet.writeByteSeq(playerGuid[0]);
                packet.writeByteSeq(playerGuid[6]);
                packet.writeByteSeq(playerGuid[4]);
                packet.writeByteSeq(playerGuid[2]);
                packet.writeByteSeq(playerGuid[3]);
                return true;
            }

            packet.appendPackGuid(guid);

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
