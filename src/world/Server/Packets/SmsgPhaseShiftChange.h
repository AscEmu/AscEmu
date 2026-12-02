/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgPhaseShiftChange : public ManagedPacket
    {
    public:
        uint32_t phaseId;
        WoWGuid guid;
        uint32_t phaseFlags;
        uint32_t mapId;

        SmsgPhaseShiftChange() : SmsgPhaseShiftChange(0, WoWGuid())
        {
        }

        SmsgPhaseShiftChange(uint32_t phaseId, WoWGuid guid, uint32_t phaseFlags = 0, uint32_t mapId = 0) :
            ManagedPacket(SMSG_PHASE_SHIFT_CHANGE, 4),
            phaseId(phaseId),
            guid(guid),
            phaseFlags(phaseFlags),
            mapId(mapId)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size; }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion <= WoW::Expansion::_TBC)
                return false;

            if (m_protocol.expansion < WoW::Expansion::_Cata)
            {
                packet << phaseId;
            }
            else if (m_protocol.expansion == WoW::Expansion::_Cata)
            {
                packet.writeBit(guid[2]);
                packet.writeBit(guid[3]);
                packet.writeBit(guid[1]);
                packet.writeBit(guid[6]);
                packet.writeBit(guid[4]);
                packet.writeBit(guid[5]);
                packet.writeBit(guid[0]);
                packet.writeBit(guid[7]);

                packet.writeByteSeq(guid[7]);
                packet.writeByteSeq(guid[4]);

                packet << uint32_t(0); // size AreaId swaps

                packet.writeByteSeq(guid[1]);

                packet << uint32_t(phaseFlags); // flags

                packet.writeByteSeq(guid[2]);
                packet.writeByteSeq(guid[6]);

                packet << uint32_t(0); // Inactive terrain swaps (byte size)

                const bool hasPhase = phaseId > 1;
                packet << uint32_t(hasPhase ? 2 : 0); // Phase.dbc ids (byte size)
                if (hasPhase)
                    packet << uint16_t(phaseId);

                packet.writeByteSeq(guid[3]);
                packet.writeByteSeq(guid[0]);

                packet << uint32_t(1); // size visible mapIds
                packet << uint16_t(mapId);

                packet.writeByteSeq(guid[5]);
            }
            else if (m_protocol.expansion == WoW::Expansion::_Mop)
            {
                packet.writeBit(guid[0]);
                packet.writeBit(guid[3]);
                packet.writeBit(guid[1]);
                packet.writeBit(guid[4]);
                packet.writeBit(guid[6]);
                packet.writeBit(guid[2]);
                packet.writeBit(guid[7]);
                packet.writeBit(guid[5]);

                packet.writeByteSeq(guid[4]);
                packet.writeByteSeq(guid[3]);
                packet.writeByteSeq(guid[2]);

                const bool hasPhase = phaseId > 1;

                packet << uint32_t(hasPhase ? 2 : 0); // Phase.dbc ids
                if (hasPhase)
                    packet << uint16_t(phaseId);

                packet.writeByteSeq(guid[0]);
                packet.writeByteSeq(guid[6]);

                packet << uint32_t(0); // Inactive terrain swaps (byte size)

                packet.writeByteSeq(guid[1]);
                packet.writeByteSeq(guid[7]);

                // Visible mapIds (terrain swaps only, byte size = count * 2)
                const bool hasTerrainSwap = (mapId != 0 && hasPhase);
                packet << uint32_t(hasTerrainSwap ? 2 : 0);
                if (hasTerrainSwap)
                    packet << uint16_t(mapId);

                packet << uint32_t(0); // size AreaId swaps

                packet.writeByteSeq(guid[5]);

                packet << uint32_t(hasPhase ? 0 : 8); // flags
            }
            else
            {
                // 6.x and later have no layout here, an empty packet crashes the client
                return false;
            }

            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
