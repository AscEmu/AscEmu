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
    class SmsgPetCastFailed : public ManagedPacket
    {
    public:
        uint8_t unk;
        uint32_t spellId;
        uint16_t reason;

        SmsgPetCastFailed() : SmsgPetCastFailed(0, 0)
        {
        }

        SmsgPetCastFailed(uint32_t spellId, uint16_t reason) :
            ManagedPacket(SMSG_PET_CAST_FAILED, 0),
            unk(0),
            spellId(spellId),
            reason(reason)
        {
        }

    protected:
        size_t expectedSize() const override { return static_cast<size_t>(1 + 4 + 1); }

        bool internalSerialise(WorldPacket& packet) override
        {
            // 1.x: spell, 2 for a failed cast, reason
            if (m_protocol.isClassic())
                packet << spellId << uint8_t(2);
            else
                packet << unk << spellId;
            packet << uint8_t(SpellFailureClient::castResultFor(m_protocol, reason));
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
