/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "MailPacketHelpers.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class CmsgSendMail : public ManagedPacket
    {
    public:
        std::string receiverName;
        std::string subject;
        std::string body;
        uint32_t stationery{};
        uint8_t itemCount{};

        uint8_t itemSlot{};
        uint64_t itemGuid[12]{};

        WoWGuid gobjGuid;
        uint64_t money{};
        uint64_t cod{};

        CmsgSendMail() : CmsgSendMail(0)
        {
        }

        CmsgSendMail(uint64_t gobjGuid) :
            ManagedPacket(CMSG_SEND_MAIL, 0),
            gobjGuid(gobjGuid)
        {
        }

    protected:
        bool internalDeserialise(WorldPacket& packet) override
        {
            // 6.x and later: mailbox, stationery, money, cod, the text lengths and attachment count, the texts, the attachments
            if (m_protocol.expansion >= WoW::Expansion::_WoD)
            {
                gobjGuid = WoWGuid(MailWire::readGuid(packet));

                int32_t stationeryId;
                int64_t sendMoney;
                int64_t sendCod;
                packet >> stationeryId >> sendMoney >> sendCod;
                stationery = static_cast<uint32_t>(stationeryId);
                money = static_cast<uint64_t>(sendMoney);
                cod = static_cast<uint64_t>(sendCod);

                const uint32_t receiverLength = packet.readBits(9);
                const uint32_t subjectLength = packet.readBits(9);
                const uint32_t bodyLength = packet.readBits(11);
                itemCount = static_cast<uint8_t>(packet.readBits(5));
                packet.resetBitPos();
                if (itemCount > 12)
                    return false;

                receiverName = packet.readString(receiverLength);
                subject = packet.readString(subjectLength);
                body = packet.readString(bodyLength);

                for (uint8_t i = 0; i < itemCount; ++i)
                {
                    packet >> itemSlot;
                    itemGuid[i] = MailWire::readGuid(packet);
                }
                return true;
            }

            if (m_protocol.expansion < WoW::Expansion::_Cata)
            {
                uint64_t rawGobjGuid;
                uint32_t money32;
                uint32_t cod32;
                packet >> rawGobjGuid;
                gobjGuid.init(rawGobjGuid);
                packet >> receiverName;
                packet >> subject;
                packet >> body;
                packet >> stationery;
                packet.readSkip<uint32_t>();
                if (m_protocol.isClassic())
                {
                    // one item or none
                    packet >> itemGuid[0];
                    itemCount = itemGuid[0] != 0 ? 1 : 0;
                }
                else
                {
                    packet >> itemCount;

                    if (itemCount > 12)
                        return false;

                    for (uint8_t i = 0; i < itemCount; ++i)
                    {
                        packet >> itemSlot;
                        packet >> itemGuid[i];
                    }
                }

                packet >> money32;
                packet >> cod32;
                money = money32;
                cod = cod32;

                return true;
            }
            else if (m_protocol.isCata())
            {
                packet.readSkip<uint32_t>();
                packet.readSkip<uint32_t>();

                packet >> cod;
                packet >> money;

                uint32_t bodyLength = packet.readBits(12);
                uint32_t subjectLength = packet.readBits(9);

                itemCount = static_cast<uint8_t>(packet.readBits(5));

                if (itemCount > 12)
                    return false;

                gobjGuid[0] = packet.readBit();

                WoWGuid itemGUIDs[12];

                for (uint8_t i = 0; i < itemCount; ++i)
                {
                    itemGUIDs[i][2] = packet.readBit();
                    itemGUIDs[i][6] = packet.readBit();
                    itemGUIDs[i][3] = packet.readBit();
                    itemGUIDs[i][7] = packet.readBit();
                    itemGUIDs[i][1] = packet.readBit();
                    itemGUIDs[i][0] = packet.readBit();
                    itemGUIDs[i][4] = packet.readBit();
                    itemGUIDs[i][5] = packet.readBit();
                }

                gobjGuid[3] = packet.readBit();
                gobjGuid[4] = packet.readBit();
                uint32_t receiverLength = packet.readBits(7);
                gobjGuid[2] = packet.readBit();
                gobjGuid[6] = packet.readBit();
                gobjGuid[1] = packet.readBit();
                gobjGuid[7] = packet.readBit();
                gobjGuid[5] = packet.readBit();

                packet.readByteSeq(gobjGuid[4]);

                for (uint8_t i = 0; i < itemCount; ++i)
                {
                    packet.readByteSeq(itemGUIDs[i][6]);
                    packet.readByteSeq(itemGUIDs[i][1]);
                    packet.readByteSeq(itemGUIDs[i][7]);
                    packet.readByteSeq(itemGUIDs[i][2]);
                    packet >> itemSlot;
                    packet.readByteSeq(itemGUIDs[i][3]);
                    packet.readByteSeq(itemGUIDs[i][0]);
                    packet.readByteSeq(itemGUIDs[i][4]);
                    packet.readByteSeq(itemGUIDs[i][5]);
                }

                packet.readByteSeq(gobjGuid[7]);
                packet.readByteSeq(gobjGuid[3]);
                packet.readByteSeq(gobjGuid[6]);
                packet.readByteSeq(gobjGuid[5]);

                subject = packet.readString(subjectLength);
                receiverName = packet.readString(receiverLength);

                packet.readByteSeq(gobjGuid[2]);
                packet.readByteSeq(gobjGuid[0]);

                body = packet.readString(bodyLength);

                packet.readByteSeq(gobjGuid[1]);

                return true;
            }
            else if (m_protocol.isMop())
            {
                packet.readSkip<uint32_t>();   // unk1
                packet.readSkip<uint32_t>();   // unk2

                packet >> cod;
                packet >> money;

                gobjGuid[0] = packet.readBit();
                gobjGuid[6] = packet.readBit();
                gobjGuid[4] = packet.readBit();
                gobjGuid[1] = packet.readBit();

                uint32_t bodyLength = packet.readBits(11);

                gobjGuid[3] = packet.readBit();

                uint32_t receiverLength = packet.readBits(9);

                gobjGuid[7] = packet.readBit();
                gobjGuid[5] = packet.readBit();

                itemCount = static_cast<uint8_t>(packet.readBits(5));

                if (itemCount > 12)
                    return false;

                WoWGuid itemGUIDs[12];

                for (uint8_t i = 0; i < itemCount; ++i)
                {
                    itemGUIDs[i][1] = packet.readBit();
                    itemGUIDs[i][7] = packet.readBit();
                    itemGUIDs[i][2] = packet.readBit();
                    itemGUIDs[i][5] = packet.readBit();
                    itemGUIDs[i][0] = packet.readBit();
                    itemGUIDs[i][6] = packet.readBit();
                    itemGUIDs[i][3] = packet.readBit();
                    itemGUIDs[i][4] = packet.readBit();
                }

                uint32_t subjectLength = packet.readBits(9);
                gobjGuid[2] = packet.readBit();

                for (uint8_t i = 0; i < itemCount; ++i)
                {
                    packet.readSkip<uint8_t>();   // item slot in mail, not used
                    packet.readByteSeq(itemGUIDs[i][3]);
                    packet.readByteSeq(itemGUIDs[i][0]);
                    packet.readByteSeq(itemGUIDs[i][2]);
                    packet.readByteSeq(itemGUIDs[i][1]);
                    packet.readByteSeq(itemGUIDs[i][6]);
                    packet.readByteSeq(itemGUIDs[i][5]);
                    packet.readByteSeq(itemGUIDs[i][7]);
                    packet.readByteSeq(itemGUIDs[i][4]);
                }

                packet.readByteSeq(gobjGuid[1]);

                body = packet.readString(bodyLength);

                packet.readByteSeq(gobjGuid[0]);

                subject = packet.readString(subjectLength);

                packet.readByteSeq(gobjGuid[2]);
                packet.readByteSeq(gobjGuid[6]);
                packet.readByteSeq(gobjGuid[5]);
                packet.readByteSeq(gobjGuid[7]);
                packet.readByteSeq(gobjGuid[3]);
                packet.readByteSeq(gobjGuid[4]);

                receiverName = packet.readString(receiverLength);

                for (uint8_t i = 0; i < itemCount; ++i)
                    itemGuid[i] = uint64_t(itemGUIDs[i]);

                return true;
            }

            return false;
        }
    };
}
