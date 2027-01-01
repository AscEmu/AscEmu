/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgInventoryChangeFailure : public ManagedPacket
    {
    public:
        uint8_t error;
        WoWGuid srcGuid;
        WoWGuid destGuid;
        uint32_t extraData;

        bool sendExtraData;

        SmsgInventoryChangeFailure() : SmsgInventoryChangeFailure(0, 0, 0, 0, false)
        {
        }

        SmsgInventoryChangeFailure(uint8_t error, uint64_t srcGuid, uint64_t destGuid, uint32_t extraData, bool sendExtraData) :
            ManagedPacket(SMSG_INVENTORY_CHANGE_FAILURE, 0),
            error(error),
            srcGuid(srcGuid),
            destGuid(destGuid),
            extraData(extraData),
            sendExtraData(sendExtraData)
        {
        }

    protected:

        size_t expectedSize() const override { return 22; }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                // result, both items, bag slot, then the data of the result: the level (1, 87), the containers of a
                // bind confirmation (81) or the limit category (84, 85, 89); 8.x adds a result at 81, the ones above move up;
                // 10.x and 11.x send the result as 32 bit value
                const uint8_t wireError = (m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater()) && error >= 81 ? error + 1 : error;

                if (m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
                    packet << int32_t(wireError);
                else
                    packet << int8_t(wireError);
                packet << srcGuid.toGuid128(m_protocol.realmId, 0);
                packet << destGuid.toGuid128(m_protocol.realmId, 0);
                packet << uint8_t(0);

                switch (error)
                {
                    case 1:
                    case 87:
                    case 84:
                    case 85:
                    case 89:
                        packet << int32_t(sendExtraData ? extraData : 0);
                        break;
                    case 81:
                        packet << WoWGuid128();
                        packet << int32_t(0);
                        packet << WoWGuid128();
                        break;
                    default:
                        break;
                }

                return true;
            }

            if (m_protocol.isMop())
            {
                if (error == 0)
                    return true;

                packet.writeBit(destGuid[4]);
                packet.writeBit(srcGuid[3]);
                packet.writeBit(destGuid[6]);
                packet.writeBit(destGuid[2]);
                packet.writeBit(srcGuid[4]);
                packet.writeBit(destGuid[5]);
                packet.writeBit(srcGuid[1]);
                packet.writeBit(srcGuid[6]);
                packet.writeBit(destGuid[0]);
                packet.writeBit(destGuid[3]);
                packet.writeBit(destGuid[1]);
                packet.writeBit(srcGuid[2]);
                packet.writeBit(srcGuid[0]);
                packet.writeBit(srcGuid[5]);
                packet.writeBit(srcGuid[7]);
                packet.writeBit(destGuid[7]);
                packet.flushBits();

                packet.writeByteSeq(destGuid[0]);
                packet << uint8_t(0);    // bag type subclass
                packet.writeByteSeq(destGuid[6]);
                packet.writeByteSeq(srcGuid[4]);
                packet.writeByteSeq(srcGuid[0]);
                packet.writeByteSeq(srcGuid[7]);
                packet.writeByteSeq(srcGuid[3]);
                packet.writeByteSeq(destGuid[1]);
                packet.writeByteSeq(destGuid[5]);
                packet.writeByteSeq(srcGuid[5]);
                packet.writeByteSeq(destGuid[7]);
                packet.writeByteSeq(destGuid[2]);
                packet.writeByteSeq(srcGuid[1]);
                packet.writeByteSeq(srcGuid[6]);
                packet.writeByteSeq(srcGuid[2]);
                packet.writeByteSeq(destGuid[3]);
                packet.writeByteSeq(destGuid[4]);
                packet << error;

                if (sendExtraData)
                    packet << extraData;

                return true;
            }
            else if (m_protocol.expansion <= WoW::Expansion::_Cata)
            {
                packet << error;
                // 1.x: a required level stands in front of the items, a zero alone ends the packet
                if (m_protocol.isClassic())
                {
                    if (error == 0)
                        return true;
                    if (error == 1)
                        packet << uint32_t(sendExtraData ? extraData : 0);
                }
                packet << srcGuid.getRawGuid() << destGuid.getRawGuid() << uint8_t(0);
                if (sendExtraData && !m_protocol.isClassic())
                    packet << extraData;

                return true;
            }

            return false;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
