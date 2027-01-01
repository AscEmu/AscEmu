/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>
#include <ctime>
#include <string>

namespace AscEmu::Packets
{
    class SmsgGuildInfo : public ManagedPacket
    {
    public:
        std::string guildName;
        time_t createDate;
        uint32_t membersCount;
        uint32_t accountsCount;

        SmsgGuildInfo() : SmsgGuildInfo("", 0, 0, 0)
        {
        }

        SmsgGuildInfo(std::string guildName, time_t createDate, uint32_t membersCount, uint32_t accountsCount) :
            ManagedPacket(SMSG_GUILD_INFO, 0),
            guildName(guildName),
            createDate(createDate),
            membersCount(membersCount),
            accountsCount(accountsCount)
        {
        }

    protected:
        size_t expectedSize() const override
        {
            return guildName.size() + 4 + 4 + 4;
        }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion < WoW::Expansion::_Cata)
            {
                packet << guildName;
                if (m_protocol.isClassic())
                {
                    const auto date = byteBufferDetail::toLocalTime(createDate);
                    packet << uint32_t(date.tm_mday) << uint32_t(date.tm_mon + 1) << uint32_t(date.tm_year + 1900);
                }
                else
                {
                    packet.appendPackedTime(createDate);
                }
                packet << membersCount << accountsCount;
                return true;
            }

            return false;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
