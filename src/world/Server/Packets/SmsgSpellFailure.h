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
    class SmsgSpellFailure : public ManagedPacket
    {
    public:
        WoWGuid casterGuid;
        uint8_t castNumber;
        uint32_t spellId;
        uint16_t result;

        SmsgSpellFailure() : SmsgSpellFailure(WoWGuid(), 0, 0, 0)
        {
        }

        SmsgSpellFailure(WoWGuid casterGuid, uint8_t castNumber, uint32_t spellId, uint16_t result) :
            ManagedPacket(SMSG_SPELL_FAILURE, 8 + 4),
            casterGuid(casterGuid),
            castNumber(castNumber),
            spellId(spellId),
            result(result)
        {
        }

    protected:
        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD())
            {
                // caster, cast count, spell, visual, reason
                packet << casterGuid.toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << uint8_t(castNumber);
                packet << int32_t(spellId);
                packet << uint32_t(0);
                packet << uint16_t(SpellFailureClient::castResultFor(m_protocol, result));
                return true;
            }

            if (m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                // caster, cast guid, spell, visual, reason
                packet << casterGuid.toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << WoWGuid128::cast(m_protocol.realmId, m_receiverMapId, spellId, casterGuid.getLowGuid());
                packet << uint32_t(spellId);
                packet << uint32_t(0);
                if (m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
                    packet << int32_t(0);           // script visual
                packet << uint16_t(SpellFailureClient::castResultFor(m_protocol, result));
                if (m_protocol.isMidnight())
                    packet << WoWGuid128();         // 12.x: the unit that failed the cast
                return true;
            }

            if (m_protocol.expansion == WoW::Expansion::_Mop)
            {
                WoWGuid guid = casterGuid.getRawGuid();
                packet.writeBit(guid[7]);
                packet.writeBit(guid[3]);
                packet.writeBit(guid[6]);
                packet.writeBit(guid[2]);
                packet.writeBit(guid[1]);
                packet.writeBit(guid[5]);
                packet.writeBit(guid[0]);
                packet.writeBit(guid[4]);

                packet.writeByteSeq(guid[2]);
                packet.writeByteSeq(guid[6]);
                packet.writeByteSeq(guid[7]);
                packet.writeByteSeq(guid[0]);
                packet.writeByteSeq(guid[3]);
                packet.writeByteSeq(guid[1]);

                packet << castNumber;
                packet << spellId;
                packet << uint8_t(SpellFailureClient::castResultFor(m_protocol, result));

                packet.writeByteSeq(guid[4]);
                packet.writeByteSeq(guid[5]);
            }
            else // < Mop
            {
                if (m_protocol.isClassic())
                    packet << casterGuid.getRawGuid();
                else
                    packet << casterGuid;
                if (m_protocol.expansion > WoW::Expansion::_TBC)
                    packet << castNumber;

                packet << spellId;
                packet << uint8_t(SpellFailureClient::castResultFor(m_protocol, result));
            }

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
