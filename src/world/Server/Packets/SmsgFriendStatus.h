/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Objects/Units/Players/PlayerDefines.hpp"

#include <cstdint>
#include <string>

//\todo send friend note based on status.
namespace AscEmu::Packets
{
    class SmsgFriendStatus : public ManagedPacket
    {
    public:
        uint8_t status;
        uint64_t guid;
        std::string note;
        uint8_t online;
        uint32_t areaId;
        uint32_t level;
        uint32_t _class;

        SmsgFriendStatus() : SmsgFriendStatus(0, 0, "", 0, 0, 0, 0)
        {
        }

        SmsgFriendStatus(uint8_t status, uint64_t guid = 0, std::string note = "", uint8_t online = 0, uint32_t areaId = 0,
            uint32_t level = 0, uint32_t _class = 0) :
            ManagedPacket(SMSG_FRIEND_STATUS, 22 + note.size() + 1),
            status(status),
            guid(guid),
            note(note),
            online(online),
            areaId(areaId),
            level(level),
            _class(_class)
        {
        }

    protected:
        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isTheWarWithinOrLater())
            {
                // 11.x: as 10.x, the class as one byte and without the mobile bit
                packet << status;
                packet << WoWGuid(guid).toGuid128(m_protocol.realmId, 0);
                packet << WoWGuid128();
                packet << uint32_t(m_protocol.getVirtualRealmAddress());
                packet << online;
                packet << areaId;
                packet << level;
                packet << int8_t(_class);
                packet.writeBits(static_cast<uint32_t>(note.length()), 10);
                packet.flushBits();
                packet.writeString(note);
                return true;
            }

            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight())
            {
                // result, player, its account, realm, status, area, level, class, note
                packet << status;
                packet << WoWGuid(guid).toGuid128(m_protocol.realmId, 0);
                packet << WoWGuid128();
                packet << uint32_t(m_protocol.getVirtualRealmAddress());
                packet << online;
                packet << areaId;
                packet << level;
                packet << _class;
                packet.writeBits(static_cast<uint32_t>(note.length()), 10);
                if (m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight())
                    packet.writeBit(false);             // mobile
                packet.flushBits();
                packet.writeString(note);
                return true;
            }

            packet << status;
            packet << guid;

            // 1.x has no notes
            if (!m_protocol.isClassic() && (status == FRIEND_ADDED_OFFLINE || status == FRIEND_ADDED_ONLINE))
                packet << note;

            if (status == FRIEND_ONLINE || status == FRIEND_ADDED_ONLINE)
                packet << online << areaId << level << _class;
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
