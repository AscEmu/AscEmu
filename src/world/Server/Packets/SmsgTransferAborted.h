/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"

#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgTransferAborted : public ManagedPacket
    {
    public:
        uint32_t newMapId;
        uint32_t status;
        
        SmsgTransferAborted() : SmsgTransferAborted(0, 0)
        {
        }

        SmsgTransferAborted(uint32_t newMapId, uint32_t status) :
            ManagedPacket(SMSG_TRANSFER_ABORTED, 8),
            newMapId(newMapId),
            status(status)
        {
        }

    protected:
        size_t expectedSize() const override { return 8; }

        bool internalSerialise(WorldPacket& packet) override
        {
            // 1.x: the reason only
            if (m_protocol.isClassic())
                packet << uint8_t(status);
            else
                packet << newMapId << status;

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
