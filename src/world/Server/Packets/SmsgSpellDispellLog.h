/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"

#include <cstdint>
#include <list>
#include <utility>

namespace AscEmu::Packets
{
    class SmsgSpellDispellLog : public ManagedPacket
    {
    public:
        uint64_t casterGuid;
        uint64_t targetGuid;
        uint32_t spellId;
        uint8_t unk1;
        uint32_t displellCount;

        std::list<uint32_t> dispellSpells;

        SmsgSpellDispellLog() : SmsgSpellDispellLog(0, 0, 0, {})
        {
        }

        SmsgSpellDispellLog(uint64_t casterGuid, uint64_t targetGuid, uint32_t spellId, std::list<uint32_t> dispellSpells) :
            ManagedPacket(SMSG_SPELLDISPELLOG, 25 + dispellSpells.size() * 5),
            casterGuid(casterGuid),
            targetGuid(targetGuid),
            spellId(spellId),
            unk1(0),
            displellCount(static_cast<uint32_t>(dispellSpells.size())),
            dispellSpells(std::move(dispellSpells))
        {
        }

    protected:
        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                // steal, break, target, caster, spell, then every dispelled spell: harmful, rolled, needed
                packet.writeBit(false);
                packet.writeBit(false);
                packet.flushBits();
                packet << WoWGuid(targetGuid).toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << WoWGuid(casterGuid).toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << spellId;
                packet << displellCount;

                for (const auto dispelledSpellId : dispellSpells)
                {
                    packet << dispelledSpellId;
                    packet.writeBit(false);
                    packet.writeBit(false);
                    packet.writeBit(false);
                    packet.flushBits();
                }

                return true;
            }

            if (m_protocol.isClassic())
            {
                packet << WoWGuid(targetGuid) << WoWGuid(casterGuid) << displellCount;
                for (const auto dispelledSpellId : dispellSpells)
                    packet << dispelledSpellId;
                return true;
            }

            packet << casterGuid << targetGuid << spellId << unk1 << displellCount;

            for (const auto stealedSpellId: dispellSpells)
                packet << stealedSpellId << uint8_t(0); // 0 = dispelled, else cleansed

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
