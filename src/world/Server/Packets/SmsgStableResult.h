/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"

#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgStableResult : public ManagedPacket
    {
    public:
        uint8_t result;

        SmsgStableResult() : SmsgStableResult(0)
        {
        }

        SmsgStableResult(uint8_t result) :
            ManagedPacket(SMSG_STABLE_RESULT, 1),
            result(result)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size; }

        bool internalSerialise(WorldPacket& packet) override
        {
            // the 3.x client has the exotic pet result one value later
            if (m_protocol.expansion == WoW::Expansion::_WotLK && result == 11)
                packet << uint8_t(12);
            else
                packet << result;

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
