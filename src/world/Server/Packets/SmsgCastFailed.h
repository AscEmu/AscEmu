/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Spell/Definitions/SpellFailure.hpp"
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgCastFailed : public ManagedPacket
    {
    public:
        uint8_t multiCast;
        uint32_t spellId;
        uint16_t errorMsg;

        uint32_t extra1;
        uint32_t extra2;

        // 7.x and later: the caster makes up the cast id
        WoWGuid casterGuid;

        SmsgCastFailed() : SmsgCastFailed(0, 0, 0, 0, 0)
        {
        }

        SmsgCastFailed(uint8_t multiCast, uint32_t spellId, uint16_t errorMsg, uint32_t extra1, uint32_t extra2) :
            ManagedPacket(SMSG_CAST_FAILED, 0),
            multiCast(multiCast),
            spellId(spellId),
            errorMsg(errorMsg),
            extra1(extra1),
            extra2(extra2)
        {
        }

    protected:
        size_t expectedSize() const override { return 1 + 4 + 1 + 4 + 4; }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD())
            {
                // spell, reason, two arguments, cast count
                packet << int32_t(spellId);
                packet << int32_t(SpellFailureClient::castResultFor(m_protocol, errorMsg));
                packet << int32_t(extra1 || extra2 ? extra1 : -1);
                packet << int32_t(extra2 ? extra2 : -1);
                packet << uint8_t(multiCast);
                return true;
            }

            if (m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                // cast guid, spell, visual, reason, two arguments
                packet << WoWGuid128::cast(m_protocol.realmId, m_receiverMapId, spellId, casterGuid.getLowGuid());
                packet << int32_t(spellId);
                packet << uint32_t(0);
                if (m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
                    packet << int32_t(0);           // script visual
                packet << int32_t(SpellFailureClient::castResultFor(m_protocol, errorMsg));
                packet << int32_t(extra1 || extra2 ? extra1 : -1);
                packet << int32_t(extra2 ? extra2 : -1);
                if (m_protocol.isMidnight())
                    packet << WoWGuid128();         // 12.x: the unit that failed the cast
                return true;
            }

            if (m_protocol.expansion == WoW::Expansion::_Mop)
            {
                packet << spellId;
                packet << uint8_t(SpellFailureClient::castResultFor(m_protocol, errorMsg));
                packet << multiCast;
                packet.writeBit(1);
                packet.writeBit(1);
                packet.flushBits();

                packet.writeBits(0, extra2 ? 2 : 1);
                if (extra1 || extra2)
                    packet << extra1;

                if (extra2)
                    packet << extra2;
            }
            else // < Mop
            {
                // 1.x: the spell, 2 for a failure, then the reason
                if (m_protocol.isClassic())
                    packet << spellId << uint8_t(2);
                else
                    packet << multiCast << spellId;
                packet << uint8_t(SpellFailureClient::castResultFor(m_protocol, errorMsg));

                if (extra1 || extra2)
                    packet << extra1;

                if (extra2)
                    packet << extra2;
            }

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
