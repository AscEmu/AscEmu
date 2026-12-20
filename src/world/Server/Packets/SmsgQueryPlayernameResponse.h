/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Network/WorldPacket.hpp"
#include "Objects/Units/Players/PlayerDefines.hpp"
#include "Server/Opcodes.hpp"
#include "WoWGuid.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace AscEmu::Packets
{
    class SmsgQueryPlayerNameResponse : public ManagedPacket
    {
    public:
        static constexpr uint8_t MAX_DECLINED_NAME_CASES = 5;

        std::array<std::string, MAX_DECLINED_NAME_CASES> declinedNames;
        std::string player_name;
        WoWGuid guid;

        uint32_t realmId = 0;
        uint32_t accountId = 0;

        uint8_t race = 0;
        uint8_t gender = 0;
        uint8_t class_ = 0;
        uint8_t level = 0;

        bool hasData = true;
        bool hasDeclinedNames = false;

        SmsgQueryPlayerNameResponse() : ManagedPacket(SMSG_QUERY_PLAYER_NAME_RESPONSE, 0)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size; }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isTheWarWithinOrLater())
            {
                // 11.x: as 10.x with a third optional block (house) and the pvp faction of the character
                packet << uint32_t(1);
                packet << uint8_t(hasData ? 0 : 1);
                packet << guid.toGuid128(m_protocol.realmId, 0);
                packet.writeBit(hasData);
                packet.writeBit(false);                 // guild
                packet.writeBit(false);                 // house
                packet.flushBits();
                if (!hasData)
                    return true;

                packet.writeBit(0);                     // deleted
                packet.writeBits(static_cast<uint32_t>(player_name.length()), 6);
                if (m_protocol.isMidnight())
                {
                    packet.writeBits(0, 9);             // surname, not stored
                    packet.writeBits(0, 9);             // second text of 12.x
                }
                for (const auto& declinedName : declinedNames)
                    packet.writeBits(static_cast<uint32_t>(declinedName.length()), 7);
                packet.flushBits();
                for (const auto& declinedName : declinedNames)
                    packet.writeString(declinedName);

                packet << WoWGuid128::global(HighGuid128::WowAccount, accountId);
                packet << WoWGuid128::global(HighGuid128::BNetAccount, accountId);
                packet << guid.toGuid128(m_protocol.realmId, 0);
                packet << (uint64_t(guid.getLowGuid()) | (uint64_t(m_protocol.realmId & 0xFFF) << 48));    // guild club member
                packet << uint32_t(m_protocol.getVirtualRealmAddress());
                packet << race << gender << class_ << level;
                packet << uint8_t(getSideByRace(race) == TEAM_ALLIANCE ? 1 : 0);    // pvp faction
                packet << int32_t(0);                   // timerunning season
                packet.writeString(player_name);
                return true;
            }

            if (m_protocol.isShadowlands() || m_protocol.isDragonflight())
            {
                // a list with one result: result, player, data and unused bits; the data: deleted, names, account guids,
                // realm, the character and the name
                packet << uint32_t(1);
                packet << uint8_t(hasData ? 0 : 1);
                packet << guid.toGuid128(m_protocol.realmId, 0);
                packet.writeBit(hasData);
                packet.writeBit(false);
                packet.flushBits();
                if (!hasData)
                    return true;

                packet.writeBit(0);                     // deleted
                packet.writeBits(static_cast<uint32_t>(player_name.length()), 6);
                for (const auto& declinedName : declinedNames)
                    packet.writeBits(static_cast<uint32_t>(declinedName.length()), 7);
                packet.flushBits();
                for (const auto& declinedName : declinedNames)
                    packet.writeString(declinedName);

                packet << WoWGuid128::global(HighGuid128::WowAccount, accountId);
                packet << WoWGuid128::global(HighGuid128::BNetAccount, accountId);
                packet << guid.toGuid128(m_protocol.realmId, 0);
                packet << (uint64_t(guid.getLowGuid()) | (uint64_t(m_protocol.realmId & 0xFFF) << 48));    // guild club member
                packet << uint32_t(m_protocol.getVirtualRealmAddress());
                packet << race << gender << class_ << level;
                packet << uint8_t(0);
                if (m_protocol.isDragonflight())
                    packet << int32_t(0);               // timerunning season
                packet.writeString(player_name);
                return true;
            }

            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA())
            {
                // result, player; with data: names, account guids, realm and the look of the character
                constexpr uint8_t resultSuccess = 0;
                constexpr uint8_t resultFailure = 1;

                packet << uint8_t(hasData ? resultSuccess : resultFailure);
                packet << guid.toGuid128(m_protocol.realmId, 0);
                if (!hasData)
                    return true;

                packet.writeBit(0);                     // deleted
                packet.writeBits(static_cast<uint32_t>(player_name.length()), 6);
                for (const auto& declinedName : declinedNames)
                    packet.writeBits(static_cast<uint32_t>(declinedName.empty() ? player_name.length() : declinedName.length()), 7);
                packet.flushBits();
                for (const auto& declinedName : declinedNames)
                    packet.writeString(declinedName.empty() ? player_name : declinedName);

                packet << WoWGuid128::global(HighGuid128::WowAccount, accountId);
                packet << WoWGuid128::global(HighGuid128::BNetAccount, accountId);
                packet << guid.toGuid128(m_protocol.realmId, 0);
                if (m_protocol.isBfA())
                    packet << (uint64_t(guid.getLowGuid()) | (uint64_t(m_protocol.realmId & 0xFFF) << 48));    // guild club member
                packet << uint32_t(m_protocol.getVirtualRealmAddress());
                packet << race << gender << class_ << level;
                packet.writeString(player_name);
                return true;
            }

            if (m_protocol.expansion == WoW::Expansion::_Vanilla)
            {
                packet << guid.getRawGuid();
                packet << player_name;
                packet << ""; // Realm name, not used in Classic
                packet << static_cast<uint32_t>(race);
                packet << static_cast<uint32_t>(gender);
                packet << static_cast<uint32_t>(class_);
                return true;
            }
            else if (m_protocol.expansion >= WoW::Expansion::_WotLK && m_protocol.expansion < WoW::Expansion::_Mop)
            {
                packet << guid << uint8_t(0) << player_name << uint8_t(0) << race << gender << class_ << uint8_t(hasDeclinedNames);
                if (hasDeclinedNames)
                {
                    for (const auto& declinedName : declinedNames)
                        packet << declinedName;
                }
            }
            else if (m_protocol.expansion == WoW::Expansion::_Mop)
            {
                WoWGuid guid2 = 0;

                packet.writeBit(guid[3]);
                packet.writeBit(guid[6]);
                packet.writeBit(guid[7]);
                packet.writeBit(guid[2]);
                packet.writeBit(guid[5]);
                packet.writeBit(guid[4]);
                packet.writeBit(guid[0]);
                packet.writeBit(guid[1]);

                packet.writeByteSeq(guid[5]);
                packet.writeByteSeq(guid[4]);
                packet.writeByteSeq(guid[7]);
                packet.writeByteSeq(guid[6]);
                packet.writeByteSeq(guid[1]);
                packet.writeByteSeq(guid[2]);

                packet << static_cast<uint8_t>(!hasData);

                if (hasData)
                {
                    packet << realmId;
                    packet << accountId;
                    packet << class_;
                    packet << race;
                    packet << level;
                    packet << gender;
                }

                packet.writeByteSeq(guid[0]);
                packet.writeByteSeq(guid[3]);

                if (!hasData)
                    return true;

                packet.writeBit(guid2[2]);
                packet.writeBit(guid2[7]);
                packet.writeBit(guid[7]);
                packet.writeBit(guid[2]);
                packet.writeBit(guid[0]);
                packet.writeBit(0); // isDeleted Flag
                packet.writeBit(guid2[4]);
                packet.writeBit(guid[5]);
                packet.writeBit(guid2[1]);
                packet.writeBit(guid2[3]);
                packet.writeBit(guid2[0]);

                for (uint8_t i = 0; i < MAX_DECLINED_NAME_CASES; ++i)
                {
                    size_t len = hasDeclinedNames ? declinedNames[i].size() : 0;
                    packet.writeBits(len, 7);
                }

                packet.writeBit(guid[6]);
                packet.writeBit(guid[3]);
                packet.writeBit(guid2[5]);
                packet.writeBit(guid[1]);
                packet.writeBit(guid[4]);

                packet.writeBits(player_name.size(), 6);

                packet.writeBit(guid2[6]);

                packet.flushBits();

                packet.writeByteSeq(guid[6]);
                packet.writeByteSeq(guid[0]);

                packet.writeString(player_name);

                packet.writeByteSeq(guid2[5]);
                packet.writeByteSeq(guid2[2]);
                packet.writeByteSeq(guid[3]);
                packet.writeByteSeq(guid2[4]);
                packet.writeByteSeq(guid2[3]);
                packet.writeByteSeq(guid[4]);
                packet.writeByteSeq(guid[2]);
                packet.writeByteSeq(guid2[7]);

                if (hasDeclinedNames)
                {
                    for (uint8_t i = 0; i < MAX_DECLINED_NAME_CASES; ++i)
                        packet.writeString(declinedNames[i]);
                }

                packet.writeByteSeq(guid2[6]);
                packet.writeByteSeq(guid[7]);
                packet.writeByteSeq(guid[1]);
                packet.writeByteSeq(guid2[1]);
                packet.writeByteSeq(guid[5]);
                packet.writeByteSeq(guid2[0]);
            }
            else
            {
                // TBC
                packet << guid.getLowGuid() << uint32_t(0) << player_name << uint8_t(0)
                    << uint32_t(race) << uint32_t(gender) << uint32_t(class_) << uint8_t(hasDeclinedNames);
                if (hasDeclinedNames)
                {
                    for (const auto& declinedName : declinedNames)
                        packet << declinedName;
                }
            }

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
