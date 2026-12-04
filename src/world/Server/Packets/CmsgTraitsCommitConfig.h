/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Objects/Units/Players/PlayerTraits.hpp"

#include <cstdint>
#include <vector>

namespace AscEmu::Packets
{
    class CmsgTraitsCommitConfig : public ManagedPacket
    {
    public:
        int32_t configId = 0;
        uint32_t subTreeCount = 0;
        std::vector<Traits::Entry> entries;

        CmsgTraitsCommitConfig() : ManagedPacket(CMSG_TRAITS_COMMIT_CONFIG, 16)
        {
        }

    protected:
        bool internalSerialise(WorldPacket& /*packet*/) override { return false; }

        bool internalDeserialise(WorldPacket& packet) override
        {
            if (!m_protocol.isForever())
                return false;

            int32_t type = 0;
            uint32_t entryCount = 0;
            packet >> configId >> type >> entryCount >> subTreeCount;
            if (packet.hadReadFailure() || entryCount > 100 || subTreeCount > 10)
                return false;

            // the values of the config type, 1.60 names the combat config 4
            uint32_t typeValues = 0;
            switch (type)
            {
                case 1:
                case 4: typeValues = 3; break;  // specialization, flags, local identifier
                case 2: typeValues = 1; break;  // skill line
                case 3: typeValues = 2; break;  // trait system, variation
                default: return false;
            }
            for (uint32_t i = 0; i < typeValues; ++i)
                packet.read<int32_t>();

            // the changed entries with their new rank, the sub trees and the name behind them are not read
            entries.resize(entryCount);
            for (Traits::Entry& entry : entries)
            {
                packet >> entry.nodeId >> entry.choiceId >> entry.rank >> entry.grantedRanks;
                packet.read<int32_t>();
            }
            return !packet.hadReadFailure();
        }
    };
}
