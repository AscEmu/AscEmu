/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class MsgInspectHonorStats : public ManagedPacket
    {
    public:
        WoWGuid guid;
        uint8_t honnorCurrency;
        uint32_t kills;
        uint32_t todayContrib;
        uint32_t yesterdayContrib;
        uint32_t lifetimeHonorKills;
        uint8_t classicHighestRank = 0; // 1.x

        MsgInspectHonorStats() : MsgInspectHonorStats(0, 0, 0, 0, 0, 0)
        {
        }

        MsgInspectHonorStats(uint64_t guid, uint8_t honnorCurrency, uint32_t kills, uint32_t todayContrib, uint32_t yesterdayContrib, uint32_t lifetimeHonorKills) :
            ManagedPacket(MSG_INSPECT_HONOR_STATS, 8),
            guid(guid),
            honnorCurrency(honnorCurrency),
            kills(kills),
            todayContrib(todayContrib),
            yesterdayContrib(yesterdayContrib),
            lifetimeHonorKills(lifetimeHonorKills)
        {
        }

    protected:
        size_t expectedSize() const override
        {
            if (m_protocol.isClassic())
                return static_cast<size_t>(8 + 1 + 8 * 2 + 6 * 4 + 1);
            if (m_protocol.expansion < WoW::Expansion::_Cata)
                return static_cast<size_t>(8 + 1 + 4 + 4 + 4 + 4);
            return static_cast<size_t>(8 + 1 + 4 + 4);
        }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isClassic())
            {
                // highest rank, then honorable and dishonorable kills of today, yesterday, last and this week
                packet << guid.getRawGuid() << classicHighestRank;
                packet << uint16_t(kills & 0xFFFF) << uint16_t(0);
                packet << uint16_t(kills >> 16) << uint16_t(0);
                packet << uint16_t(0) << uint16_t(0);
                packet << uint16_t(0) << uint16_t(0);
                // kills of the whole life, honor of yesterday, last and this week, place of last week, progress to the next rank
                packet << lifetimeHonorKills << uint32_t(0);
                packet << yesterdayContrib << uint32_t(0) << uint32_t(0);
                packet << uint32_t(0) << uint8_t(0);
                return true;
            }

            packet << guid << honnorCurrency;
            if (!m_protocol.isClassic())
            {
                packet << kills;
                if (m_protocol.expansion < WoW::Expansion::_Cata)
                {
                    packet << todayContrib;
                    packet << yesterdayContrib;
                }
            }
            packet << lifetimeHonorKills;
            return true;
        }

        bool internalDeserialise(WorldPacket& packet) override
        {
            uint64_t unpackedGuid;
            packet >> unpackedGuid;
            guid.init(unpackedGuid);
            return true;
        }
    };
}
