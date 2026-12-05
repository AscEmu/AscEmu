/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "AEVersion.hpp"
#include "Objects/Units/Players/PlayerDefines.hpp"
#include "Server/ClientProtocol.hpp"

#include <cstdint>

enum TimeConstants
{
    MINUTE          = 60,
    HOUR            = MINUTE * 60,
    DAY             = HOUR * 24,
    WEEK            = DAY * 7,
    MONTH           = DAY * 30,
    YEAR            = MONTH * 12,
    IN_MILLISECONDS = 1000
};

// race bits per client generation, reads as the mask of the running server version
struct RaceMask
{
    uint32_t classic;
    uint32_t tbc;       // 2.x and 3.x
    uint32_t cata;
    uint32_t mop;       // 5.x+

    operator uint32_t() const noexcept
    {
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
            return mop;

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            return cata;

        return WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC) ? tbc : classic;
    }
};

namespace RaceBits
{
    [[nodiscard]] constexpr uint32_t of(uint8_t race) noexcept
    {
        return uint32_t(1) << (race - 1);
    }

    inline constexpr uint32_t allianceClassic = of(RACE_HUMAN) | of(RACE_DWARF) | of(RACE_NIGHTELF) | of(RACE_GNOME);
    inline constexpr uint32_t allianceTbc = allianceClassic | of(RACE_DRAENEI);
    inline constexpr uint32_t allianceCata = allianceTbc | of(RACE_WORGEN);
    inline constexpr uint32_t allianceMop = allianceCata | of(RACE_PANDAREN_NEUTRAL) | of(RACE_PANDAREN_ALLIANCE);

    inline constexpr uint32_t playableClassic = allianceClassic | of(RACE_ORC) | of(RACE_UNDEAD) | of(RACE_TAUREN) | of(RACE_TROLL);
    inline constexpr uint32_t playableTbc = playableClassic | of(RACE_BLOODELF) | of(RACE_DRAENEI);
    inline constexpr uint32_t playableCata = playableTbc | of(RACE_GOBLIN) | of(RACE_WORGEN);
    inline constexpr uint32_t playableMop = playableCata | of(RACE_PANDAREN_NEUTRAL) | of(RACE_PANDAREN_ALLIANCE) | of(RACE_PANDAREN_HORDE);
}

inline constexpr RaceMask RACEMASK_ALL_PLAYABLE { RaceBits::playableClassic, RaceBits::playableTbc, RaceBits::playableCata, RaceBits::playableMop };
inline constexpr RaceMask RACEMASK_ALLIANCE     { RaceBits::allianceClassic, RaceBits::allianceTbc, RaceBits::allianceCata, RaceBits::allianceMop };
