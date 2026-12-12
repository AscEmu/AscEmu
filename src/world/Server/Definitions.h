/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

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
    uint64_t classic;
    uint64_t tbc; // 2.x and 3.x
    uint64_t cata;
    uint64_t mop; // 5.x+
    uint64_t forever; // 1.60 WoW Forever

    operator uint64_t() const noexcept
    {
        if (WoW::getServerExpansion() == WoW::Expansion::_WoWForever)
            return forever;

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
            return mop;

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            return cata;

        return WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC) ? tbc : classic;
    }
};

namespace RaceBits
{
    [[nodiscard]] constexpr uint64_t of(uint8_t race) noexcept
    {
        return uint64_t(1) << (race - 1);
    }

    inline constexpr uint64_t allianceClassic = of(RACE_HUMAN) | of(RACE_DWARF) | of(RACE_NIGHTELF) | of(RACE_GNOME);
    inline constexpr uint64_t allianceTbc = allianceClassic | of(RACE_DRAENEI);
    inline constexpr uint64_t allianceCata = allianceTbc | of(RACE_WORGEN);
    inline constexpr uint64_t allianceMop = allianceCata | of(RACE_PANDAREN_NEUTRAL) | of(RACE_PANDAREN_ALLIANCE);
    inline constexpr uint64_t allianceForever = allianceClassic | (uint64_t(1) << 32);

    inline constexpr uint64_t playableClassic = allianceClassic | of(RACE_ORC) | of(RACE_UNDEAD) | of(RACE_TAUREN) | of(RACE_TROLL);
    inline constexpr uint64_t playableTbc = playableClassic | of(RACE_BLOODELF) | of(RACE_DRAENEI);
    inline constexpr uint64_t playableCata = playableTbc | of(RACE_GOBLIN) | of(RACE_WORGEN);
    inline constexpr uint64_t playableMop = playableCata | of(RACE_PANDAREN_NEUTRAL) | of(RACE_PANDAREN_ALLIANCE) | of(RACE_PANDAREN_HORDE);
    inline constexpr uint64_t playableForever = playableClassic | (uint64_t(1) << 32) | (uint64_t(1) << 33);
}

inline constexpr RaceMask RACEMASK_ALL_PLAYABLE{RaceBits::playableClassic, RaceBits::playableTbc, RaceBits::playableCata, RaceBits::playableMop, RaceBits::playableForever};
inline constexpr RaceMask RACEMASK_ALLIANCE{RaceBits::allianceClassic, RaceBits::allianceTbc, RaceBits::allianceCata, RaceBits::allianceMop, RaceBits::allianceForever};
