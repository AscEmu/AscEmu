/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgSpellDelayed : public ManagedPacket
    {
    public:
        WoWGuid casterGuid;
        uint32_t delay;

        SmsgSpellDelayed() : SmsgSpellDelayed(WoWGuid(), 0)
        {
        }

        SmsgSpellDelayed(WoWGuid casterGuid, uint32_t delay) :
            ManagedPacket(SMSG_SPELL_DELAYED, 8 + 4),
            casterGuid(casterGuid),
            delay(delay)
        {
        }

    protected:
        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                packet << casterGuid.toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << int32_t(delay);
                return true;
            }

            if (m_protocol.isClassic())
                packet << casterGuid.getRawGuid() << delay;
            else
                packet << casterGuid << delay;
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
