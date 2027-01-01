/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <bit>
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgSpellDamageShield : public ManagedPacket
    {
    public:
        uint64_t victimGuid;
        uint64_t attackerGuid;
        uint32_t spellId;
        uint32_t damage;
        uint32_t schoolMask;

        SmsgSpellDamageShield() : SmsgSpellDamageShield(0, 0, 0, 0, 0)
        {
        }

        SmsgSpellDamageShield(uint64_t victimGuid, uint64_t attackerGuid, uint32_t spellId, uint32_t damage, uint32_t schoolMask) :
            ManagedPacket(SMSG_SPELLDAMAGESHIELD, 28),
            victimGuid(victimGuid),
            attackerGuid(attackerGuid),
            spellId(spellId),
            damage(damage),
            schoolMask(schoolMask)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size; }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                // attacker (the shielded unit), defender, spell, damage, overkill, school, absorbed, log data
                packet << WoWGuid(victimGuid).toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << WoWGuid(attackerGuid).toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << int32_t(spellId);
                packet << int32_t(damage);
                if (m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
                    packet << int32_t(damage);          // original damage
                packet << int32_t(0);
                packet << int32_t(schoolMask);
                packet << int32_t(0);
                packet.writeBit(false);
                packet.flushBits();
                return true;
            }

            if (m_protocol.isClassic())
            {
                // no spell, and the school is a number
                packet << victimGuid << attackerGuid << damage << uint32_t(schoolMask != 0 ? std::countr_zero(schoolMask) : 0);
                return true;
            }

            packet << victimGuid << attackerGuid << spellId << damage << schoolMask;

            if (m_protocol.expansion >= WoW::Expansion::_Cata)
                packet << uint32_t(0); // resisted damage

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
