/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

#include "Management/Group.h"

namespace AscEmu::Packets
{
    class MsgRaidTargetUpdate : public ManagedPacket
    {
    public:
        uint8_t option;
        uint64_t playerGuid;
        uint8_t icon;
        uint64_t guid;
        Group const* group;

        const uint8_t iconCount = 8;

        MsgRaidTargetUpdate() : MsgRaidTargetUpdate(0, 0, 0, 0, nullptr)
        {
        }

        MsgRaidTargetUpdate(uint8_t option, uint64_t playerGuid, uint8_t icon, uint64_t guid, Group const* group) :
            ManagedPacket(MSG_RAID_TARGET_UPDATE, 1),
            option(option),
            playerGuid(playerGuid),
            icon(icon),
            guid(guid),
            group(group)
        {
        }

    protected:
        size_t expectedSize() const override { return 1 + static_cast<size_t>(option == 0 ? 17 : (9 * iconCount)); }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion < WoW::Expansion::_Mop)
            {
                packet << option;
                if (option == 0)
                {
                    if (!m_protocol.isClassic())
                        packet << playerGuid;
                    packet << icon << guid;
                }
                else
                {
                    if (group)
                    {
                        for (uint8_t i = 0; i < iconCount; ++i)
                        {
                            if (group->m_targetIcons[i] == 0)
                                continue;

                            packet << i << group->m_targetIcons[i];
                        }
                    }
                }
                return true;
            }

            return false;
        }

        bool internalDeserialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion < WoW::Expansion::_Mop)
            {
                packet >> icon;
                if (icon != 0xFF)
                    packet >> guid;
                return true;
            }

            return false;
        }
    };
}
