/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgLoginVerifyWorld : public ManagedPacket
    {
    public:
        uint32_t mapId;
        LocationVector location;

        SmsgLoginVerifyWorld() : SmsgLoginVerifyWorld(0, { 0.0f, 0.0f, 0.0f, 0.0f })
        {
        }

        SmsgLoginVerifyWorld(uint32_t mapId, const LocationVector& location) :
            ManagedPacket(SMSG_LOGIN_VERIFY_WORLD, 0),
            mapId(mapId),
            location(location)
        {
        }

        explicit SmsgLoginVerifyWorld(const Player* player) :
            ManagedPacket(SMSG_LOGIN_VERIFY_WORLD, 0),
            mapId(player->GetMapId()),
            location({ player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), player->GetOrientation() })
        {
        }

    protected:
        size_t expectedSize() const override
        {
            return 4 + 4 + 4 + 4 + 4;
        }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                packet << mapId << location.x << location.y << location.z << location.o;
                packet << uint32_t(0);                  // reason
                if (m_protocol.isMidnight() && !m_protocol.isForever())
                    packet << uint32_t(0);              // 12.x: server id
            }
            else if (m_protocol.expansion != WoW::Expansion::_Mop)
            {
                packet << mapId << location.x << location.y << location.z << location.o;
            }
            else if (m_protocol.expansion == WoW::Expansion::_Mop)
            {
                packet << location.x << location.o << location.y << mapId << location.z;
            }
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
