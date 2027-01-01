/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"

namespace AscEmu::Packets
{
    // tells the hunter that the pet has run away
    class SmsgPetBroken : public ManagedPacket
    {
    public:
        SmsgPetBroken() : ManagedPacket(SMSG_PET_BROKEN, 0)
        {
        }

    protected:
        bool internalSerialise(WorldPacket& /*packet*/) override
        {
            return m_protocol.expansion <= WoW::Expansion::_TBC;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
