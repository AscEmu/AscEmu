/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"

#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgTraitConfigCommitFailed : public ManagedPacket
    {
    public:
        int32_t configId;
        uint8_t reason;

        SmsgTraitConfigCommitFailed(int32_t configId, uint8_t reason) :
            ManagedPacket(SMSG_TRAIT_CONFIG_COMMIT_FAILED, 9),
            configId(configId),
            reason(reason)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size; }

        bool internalSerialise(WorldPacket& packet) override
        {
            // the config, a spell, the reason in four bits
            packet << configId << int32_t(0);
            packet.writeBits(reason, 4);
            packet.flushBits();
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
