/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class CmsgGossipSelectOption : public ManagedPacket
    {
    public:
        WoWGuid guid;
        uint32_t gossip_id;
        uint32_t option;
        std::string input;

        CmsgGossipSelectOption() : CmsgGossipSelectOption(0, 0, 0, "")
        {
        }

        CmsgGossipSelectOption(uint64_t guid, uint32_t gossip_id, uint32_t option, std::string input) :
            ManagedPacket(CMSG_GOSSIP_SELECT_OPTION, 0),
            guid(guid),
            gossip_id(gossip_id),
            option(option),
            input(input)
        {
        }

    protected:
        bool internalDeserialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                // unit, gossip, option, then the code the player typed
                WoWGuid128 unit;
                packet >> unit >> gossip_id >> option;
                guid = WoWGuid::fromGuid128(unit);

                // 12.x: the option ids of the server went out negative
                if (m_protocol.isMidnight() && static_cast<int32_t>(option) < 0)
                    option = static_cast<uint32_t>(-static_cast<int32_t>(option) - 1);

                packet.resetBitPos();
                const uint32_t inputLength = packet.readBits(8);
                if (inputLength > 0)
                    input = packet.readString(inputLength);

                return true;
            }

            if (m_protocol.expansion <= WoW::Expansion::_Cata)
            {
                uint64_t unpackedGuid;
                packet >> unpackedGuid;
                if (!m_protocol.isClassic())
                    packet >> gossip_id;
                packet >> option;
                guid.init(unpackedGuid);

                if (packet.rpos() != packet.wpos())
                    packet >> input;
            }
            else // Mop
            {
                uint32_t inputLength = 0;
                packet >> option;
                packet >> gossip_id;

                guid[3] = packet.readBit();
                guid[0] = packet.readBit();
                guid[1] = packet.readBit();
                guid[4] = packet.readBit();
                guid[7] = packet.readBit();
                guid[5] = packet.readBit();
                guid[6] = packet.readBit();

                inputLength = packet.readBits(8);

                guid[2] = packet.readBit();

                packet.readByteSeq(guid[7]);
                packet.readByteSeq(guid[3]);
                packet.readByteSeq(guid[4]);
                packet.readByteSeq(guid[6]);
                packet.readByteSeq(guid[0]);
                packet.readByteSeq(guid[5]);

                if (inputLength > 0)
                    input = packet.readString(inputLength);

                packet.readByteSeq(guid[2]);
                packet.readByteSeq(guid[1]);
            }
            return true;
        }
    };
}
