/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgLevelupInfo : public ManagedPacket
    {
    public:
        uint32_t level;
        uint32_t hp;
        uint32_t mana;

        uint32_t stat0;
        uint32_t stat1;
        uint32_t stat2;
        uint32_t stat3;
        uint32_t stat4;

        SmsgLevelupInfo() : SmsgLevelupInfo(0, 0, 0, 0, 0, 0, 0, 0)
        {
        }

        SmsgLevelupInfo(uint32_t level, uint32_t hp, uint32_t mana, uint32_t stat0,
            uint32_t stat1, uint32_t stat2, uint32_t stat3, uint32_t stat4) :
            ManagedPacket(SMSG_LEVELUP_INFO, 0),
            level(level),
            hp(hp),
            mana(mana),
            stat0(stat0),
            stat1(stat1),
            stat2(stat2),
            stat3(stat3),
            stat4(stat4)
        {
        }

    protected:
        size_t expectedSize() const override
        {
            return 4 + 4 + 4 + (4 * 6) + (4 * 5);
        }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion <= WoW::Expansion::_Cata)
            {
                packet << level << hp << mana;

                // the other powers, 1.x has five in all
                for (uint8_t i = 0; i < (m_protocol.isClassic() ? 4 : 6); ++i)
                    packet << uint32_t(0);

                packet << stat0 << stat1 << stat2 << stat3 << stat4;

                return true;
            }
            else if (m_protocol.isWoD())
            {
                // level, health, six powers, five stats, combo points
                packet << int32_t(level);
                packet << int32_t(hp);
                packet << int32_t(mana);
                for (uint8_t i = 0; i < 5; ++i)
                    packet << int32_t(0);
                packet << int32_t(stat0) << int32_t(stat1) << int32_t(stat2) << int32_t(stat3) << int32_t(stat4);
                packet << int32_t(0);
                return true;
            }
            else if (m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                // level, health, six powers, four stats, combo points
                packet << int32_t(level);
                packet << int32_t(hp);
                packet << int32_t(mana);
                for (uint8_t i = 0; i < 5; ++i)
                    packet << int32_t(0);
                packet << int32_t(stat0) << int32_t(stat1) << int32_t(stat2) << int32_t(stat3);
                packet << int32_t(0);                   // new talents
                if (m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
                    packet << int32_t(0);               // new pvp talent slots
                return true;
            }
            else if (m_protocol.isMop())
            {
                packet << hp;
                packet << stat0 << stat1 << stat2 << stat3 << stat4;
                packet << bool(false);
                packet << level << mana;

                for (uint8_t i = 0; i < 4; ++i)
                    packet << uint32_t(0);

                return true;
            }
            return false;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
