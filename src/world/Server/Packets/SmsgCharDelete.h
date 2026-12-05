/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Server/CharacterErrors.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgCharDelete : public ManagedPacket
    {
    public:
        uint8_t result;

        SmsgCharDelete() : SmsgCharDelete(0)
        {
        }

        SmsgCharDelete(uint8_t result) :
            ManagedPacket(SMSG_CHAR_DELETE, 1),
            result(result)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size; }

        bool internalSerialise(WorldPacket& packet) override
        {
            const uint8_t clientResult = toClientCharacterErrorCode(result, m_protocol);

            // 11.x and later: result as a 32 bit value
            if (m_protocol.isTheWarWithinOrLater())
                packet << uint32_t(clientResult);
            else
                packet << clientResult;

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
