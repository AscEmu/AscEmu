/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

//\NOTE:    This file is part of an attempt to replace version specific code in files.
//          It defines the client version across all packet handling stages. Do not
//          use or work with this file unless you are able to understand what is
//          happening here ;)

#pragma once

#include "Platform/SymbolVisibility.hpp"

#include <cstdint>
#include <string_view>

namespace WoW::Build {
    // Suffix prevents collision with legacy bareword macros like '#define Classic 5875'

    // Legacy Builds (Final Patch)
    inline constexpr uint32_t CLASSIC_BUILD = 5875; // 1.12.1
    inline constexpr uint32_t TBC_BUILD = 8606; // 2.4.3
    inline constexpr uint32_t WOTLK_BUILD = 12340; // 3.3.5a
    inline constexpr uint32_t CATA_BUILD = 15595; // 4.4.0
    inline constexpr uint32_t MOP_BUILD = 18414; // 5.4.8

    // Mainline / Retail Builds (Final Patch)
    inline constexpr uint32_t WOD_BUILD = 21742; // 6.2.4
    inline constexpr uint32_t LEGION_BUILD = 26972; // 7.3.5
    inline constexpr uint32_t BFA_BUILD = 35662; // 8.3.7
    inline constexpr uint32_t SHADOWLANDS_BUILD = 45745; // 9.2.7
    inline constexpr uint32_t DRAGONFLIGHT_BUILD = 55664; // 10.2.7
    inline constexpr uint32_t TWW_BUILD = 65299; // 11.2.7
    inline constexpr uint32_t MIDNIGHT_BUILD = 70783; // 12.1.5, the build of the world data rows; the client builds 70391, 70529, 70575, 70688 and 70961 share the protocol
    inline constexpr uint32_t MIDNIGHT_FIRST_BUILD = 70391; // the first 12.x client build, the character layouts of 12.x begin with it

    // TODO: Check versions and builds for the following expansions, they are not final and may change in the future
    // Modern Classic Timeline
    inline constexpr uint32_t CLASSIC_ERA_BUILD = 70003;  // 1.15.9
    inline constexpr uint32_t TBC_CLASSIC_BUILD = 44833;  // 2.5.4
    inline constexpr uint32_t WOTLK_CLASSIC_BUILD = 58936;  // 3.4.3
    inline constexpr uint32_t CATA_CLASSIC_BUILD = 59069;  // 4.4.1
    inline constexpr uint32_t MOP_CLASSIC_BUILD = 70579; //  5.5.4

    // WoW Forever (1.60) is a special case, it is a modern client with a legacy major version (1.x) and a build higher than the last MoP build (5.4.8)
    inline constexpr uint32_t FOREVER_BUILD = 70959; // 1.60.1, the build of the world data rows and maps; the client builds 70862, 71037, 71139, 71346, 71542 and 71619 share the protocol
}

namespace WoW {
    enum class Expansion : uint8_t
    {
        _Vanilla = 1,
        _TBC,
        _WotLK,
        _Cata,
        _Mop,
        _WoD,
        _Legion,
        _BfA,
        _Shadowlands,
        _Dragonflight,
        _TheWarWithin,
        _Midnight,

        // Modern classic timeline (own space begin with 50)
        // (1.14.4 Classic Era, 2.5 TBC Classic, 3.4 WotLK Classic, 4.4 Cata Classic, 5.x MoP Classic)
        _Classic_Era = 50,
        _TBC_Classic,
        _WotLK_Classic,
        _Cata_Classic,
        _MoP_Classic,

        // WoW Forever timeline (own space begin with 100)
        _WoWForever = 100,
        Unknown = 255
    };

    constexpr uint32_t getExpansionMaxLevel(Expansion exp) noexcept
    {
        switch (exp)
        {
            case Expansion::_Vanilla:
            case Expansion::_Classic_Era:
            case Expansion::_Shadowlands:
            case Expansion::_WoWForever:
                return 60;
            case Expansion::_TBC:
            case Expansion::_TBC_Classic:
            case Expansion::_Dragonflight:
                return 70;
            case Expansion::_WotLK:
            case Expansion::_WotLK_Classic:
            case Expansion::_TheWarWithin:
                return 80;
            case Expansion::_Cata:
            case Expansion::_Cata_Classic:
                return 85;
            case Expansion::_Mop:
            case Expansion::_MoP_Classic:
            case Expansion::_Midnight:
                return 90;
            case Expansion::_WoD:
                return 100;
            case Expansion::_Legion:
                return 110;
            case Expansion::_BfA:
                return 120;
            default:
                return 60;
        }
    }

    enum class ClientFlavor : uint8_t
    {
        LEGACY,         // Original 1.12, 2.4.3, 3.3.5a, 5.4.8
        MODERN_CLASSIC, // TBC Classic (2.5), WotLK Classic (3.4), WoW Forever (1.60)
        MAINLINE,       // WoD (6.x) to Midnight (12.x) and future expansions
        Unknown         // Unrecognized client flavor
    };

    struct ClientVersion
    {
        uint8_t major{0};
        uint8_t minor{0};
        uint8_t patch{0};
        uint32_t build{0};

        [[nodiscard]] constexpr bool isLegacy() const noexcept
        {
            // Original clients (2004–2014) had low builds
            return build <= Build::MOP_BUILD; // <= 5.4.8 (MoP)
        }

        [[nodiscard]] constexpr bool isModernClassic() const noexcept
        {
            // Modern Client-Core (Build > 20000) but Legacy-Major (Classic, TBC, WotLK, Cata, MoP)
            return !isLegacy() && major <= 5;
        }
    };

    inline Expansion resolveExpansion(const ClientVersion& clientVersion)
    {
        // Legacy Clients (Classic/Vanilla, TBC, WotLK, Cata, MoP)
        if (clientVersion.isLegacy())
        {
            switch (clientVersion.build)
            {
                case Build::CLASSIC_BUILD: return Expansion::_Vanilla;
                case Build::TBC_BUILD:     return Expansion::_TBC;
                case Build::WOTLK_BUILD:   return Expansion::_WotLK;
                case Build::CATA_BUILD:    return Expansion::_Cata;
                case Build::MOP_BUILD:     return Expansion::_Mop;
                default:                   return Expansion::Unknown;
            }
        }

        // Modern Classic Clients (overlapping builds, but Major <= 5)
        if (clientVersion.isModernClassic())
        {
            switch (clientVersion.major)
            {
                case 1: return (clientVersion.minor >= 60) ? Expansion::_WoWForever : Expansion::_Classic_Era;
                case 2: return Expansion::_TBC_Classic;   // 2.5.x
                case 3: return Expansion::_WotLK_Classic; // 3.4.x
                case 4: return Expansion::_Cata_Classic;  // 4.4.x
                case 5: return Expansion::_MoP_Classic;   // 5.x Classic
                default: return Expansion::Unknown;
            }
        }

        // Retail / Mainline (Major >= 6)
        switch (clientVersion.major)
        {
            case 6:  return Expansion::_WoD;
            case 7:  return Expansion::_Legion;
            case 8:  return Expansion::_BfA;
            case 9:  return Expansion::_Shadowlands;
            case 10: return Expansion::_Dragonflight;
            case 11: return Expansion::_TheWarWithin;
            case 12: return Expansion::_Midnight;
            default: return Expansion::Unknown;
        }
    }

    /// Protocol and expansion information for an active client connection
    struct ClientProtocol
    {
        Expansion expansion{Expansion::Unknown};
        uint32_t regionId{0};
        uint32_t battlegroupId{0};
        uint32_t realmId{0};

        [[nodiscard]] Expansion getExpansion() const { return expansion; }

        [[nodiscard]] uint32_t getVirtualRealmAddress() const noexcept
        {
            return ((regionId & 0xFFU) << 24U) | ((battlegroupId & 0xFFU) << 16U) | (realmId & 0xFFFFU);
        }

        // index inside the version tables, the configured expansion when the client version is unknown
        [[nodiscard]] int32_t versionId() const noexcept;

        [[nodiscard]] bool isClassic() const { return expansion == Expansion::_Vanilla; }
        [[nodiscard]] bool isTbc() const { return expansion == Expansion::_TBC; }
        [[nodiscard]] bool isWotlk() const { return expansion == Expansion::_WotLK; }
        [[nodiscard]] bool isCata() const { return expansion == Expansion::_Cata; }
        [[nodiscard]] bool isMop() const { return expansion == Expansion::_Mop; }
        [[nodiscard]] bool isWoD() const { return expansion == Expansion::_WoD; }
        [[nodiscard]] bool isLegion() const { return expansion == Expansion::_Legion; }
        [[nodiscard]] bool isBfA() const { return expansion == Expansion::_BfA; }
        [[nodiscard]] bool isShadowlands() const noexcept { return expansion == Expansion::_Shadowlands; }
        [[nodiscard]] bool isDragonflight() const { return expansion == Expansion::_Dragonflight; }
        [[nodiscard]] bool isTheWarWithin() const { return expansion == Expansion::_TheWarWithin; }
        // the Forever client runs on the 12.x engine and takes the Midnight packet layouts
        [[nodiscard]] bool isMidnight() const { return expansion == Expansion::_Midnight || expansion == Expansion::_WoWForever; }
        [[nodiscard]] bool isForever() const { return expansion == Expansion::_WoWForever; }
        // the 11.2.7 layouts are the baseline of every later client, the branches of 11.x serve 12.x as well
        [[nodiscard]] bool isTheWarWithinOrLater() const
        {
            return expansion != Expansion::Unknown && ((expansion >= Expansion::_TheWarWithin && expansion <= Expansion::_Midnight) || expansion == Expansion::_WoWForever);
        }

        [[nodiscard]] bool isValid() const noexcept
        {
            return expansion != Expansion::Unknown;
        }

        [[nodiscard]] bool isMainlineAtLeast(Expansion exp) const noexcept
        {
            // the Forever client compares like Midnight, it takes the 12.x layouts
            const Expansion layout = expansion == Expansion::_WoWForever ? Expansion::_Midnight : expansion;
            return isValid() && layout >= exp && layout < Expansion::_Classic_Era;
        }

        [[nodiscard]] bool isMainlineAtMost(Expansion exp) const noexcept
        {
            return isValid() && expansion <= exp;
        }

        /// Content expansion is the expansion of the content the client can access
        [[nodiscard]] Expansion getContentExpansion() const noexcept
        {
            switch (expansion)
            {
                case Expansion::_Classic_Era:   return Expansion::_Vanilla;
                case Expansion::_TBC_Classic:   return Expansion::_TBC;
                case Expansion::_WotLK_Classic: return Expansion::_WotLK;
                case Expansion::_Cata_Classic:  return Expansion::_Cata;
                case Expansion::_MoP_Classic:   return Expansion::_Mop;
                default:                        return expansion; // Retail is content == expansion
            }
        }

        bool isContentAtLeast(Expansion exp) const noexcept
        {
            const auto base = getContentExpansion();
            return isValid() && base >= exp && base < Expansion::_Classic_Era;
        }
    };

    /// Global protocol state configured for this server instance
    struct ServerProtocol
    {
        Expansion expansion{Expansion::Unknown};

        [[nodiscard]] Expansion getExpansion() const noexcept { return expansion; }

        [[nodiscard]] constexpr bool isAtLeast(Expansion exp) const noexcept
        {
            if (expansion == Expansion::Unknown || exp == Expansion::Unknown)
            {
                return false;
            }

            return expansion >= exp;
        }
    };

    /// Checks whether the expansion is valid in the enum definition
    [[nodiscard]] constexpr bool isValidExpansion(Expansion const expansion) noexcept
    {
        return expansion != Expansion::Unknown && ((expansion >= Expansion::_Vanilla && expansion <= Expansion::_Midnight) || expansion == Expansion::_WoWForever);
    }

    [[nodiscard]] constexpr bool isModernClassic(Expansion expansion) noexcept
    {
        return expansion >= Expansion::_Classic_Era && expansion <= Expansion::_WoWForever;
    }

    [[nodiscard]] constexpr bool isMainline(Expansion expansion) noexcept
    {
        return expansion >= Expansion::_WoD && expansion <= Expansion::_Midnight;
    }

    [[nodiscard]] constexpr uint32_t getBuildForExpansion(Expansion const expansion) noexcept
    {
        switch (expansion)
        {
            case Expansion::_Vanilla: return Build::CLASSIC_BUILD;
            case Expansion::_TBC:     return Build::TBC_BUILD;
            case Expansion::_WotLK:   return Build::WOTLK_BUILD;
            case Expansion::_Cata:    return Build::CATA_BUILD;
            case Expansion::_Mop:     return Build::MOP_BUILD;
            case Expansion::_WoD:     return Build::WOD_BUILD;
            case Expansion::_Legion:  return Build::LEGION_BUILD;
            case Expansion::_BfA:     return Build::BFA_BUILD;
            case Expansion::_Shadowlands:         return Build::SHADOWLANDS_BUILD;
            case Expansion::_Dragonflight:        return Build::DRAGONFLIGHT_BUILD;
            case Expansion::_TheWarWithin:        return Build::TWW_BUILD;
            case Expansion::_Midnight:            return Build::MIDNIGHT_BUILD;
            case Expansion::_WoWForever:          return Build::FOREVER_BUILD;
            default:                  return 0;
        }
    }

    /// Expansion of the client data (dbc, maps) the server loads for an expansion.
    /// WoD, Legion, BfA, Shadowlands, Dragonflight and The War Within run on the Mop client data until their own data is available,
    /// Midnight and Forever load their own tables (hasOwnClientData) and keep the Mop layouts only for the shared dbc code.
    /// The database rows are filtered with the build of the expansion itself, see getDBDataBuildExpansion().
    [[nodiscard]] constexpr Expansion getDataExpansion(Expansion const expansion) noexcept
    {
        if ((expansion >= Expansion::_WoD && expansion <= Expansion::_Midnight) || expansion == Expansion::_WoWForever)
            return Expansion::_Mop;

        return expansion;
    }

    /// Expansions whose own DB2 tables the server loads (data_<expansion>/dbc) instead of the Mop dbc files.
    [[nodiscard]] constexpr bool hasOwnClientData(Expansion const expansion) noexcept
    {
        return expansion == Expansion::_Midnight || expansion == Expansion::_WoWForever;
    }

    /// The expansion a server is compared as: Forever runs on the 12.x engine and compares like Midnight.
    [[nodiscard]] constexpr Expansion getComparedExpansion(Expansion const expansion) noexcept
    {
        return expansion == Expansion::_WoWForever ? Expansion::_Midnight : expansion;
    }

    /// Build the database rows (properties, spawns, quests, events, ...) are filtered with for an expansion:
    /// every expansion loads the rows of its own build, the tables carry the rows per build.
    [[nodiscard]] constexpr uint32_t getDBDataBuildExpansion(Expansion const expansion) noexcept
    {
        return getBuildForExpansion(expansion);
    }

    [[nodiscard]] constexpr Expansion getExpansionFromBuild(uint32_t const build) noexcept
    {
        switch (build)
        {
            case Build::CLASSIC_BUILD: return Expansion::_Vanilla;
            case Build::TBC_BUILD:     return Expansion::_TBC;
            case Build::WOTLK_BUILD:   return Expansion::_WotLK;
            case Build::CATA_BUILD:    return Expansion::_Cata;
            case Build::MOP_BUILD:     return Expansion::_Mop;
            case Build::WOD_BUILD:     return Expansion::_WoD;
            case Build::LEGION_BUILD:  return Expansion::_Legion;
            case Build::BFA_BUILD:     return Expansion::_BfA;
            case Build::SHADOWLANDS_BUILD: return Expansion::_Shadowlands;
            case Build::DRAGONFLIGHT_BUILD: return Expansion::_Dragonflight;
            case Build::TWW_BUILD: return Expansion::_TheWarWithin;
            case 71401:
            case 71586: return Expansion::_Midnight;
            case 70862:
            case 71037:
            case 71139:
            case 71346:
            case 71542:
            case 71619:
            case Build::FOREVER_BUILD: return Expansion::_WoWForever;
            default:                   return Expansion::Unknown;
        }
    }

    // Runtime Server State
    // Configured via world.conf at startup.
    SERVER_DECL extern Expansion g_serverExpansion;

    [[nodiscard]] inline Expansion getServerExpansion() noexcept { return g_serverExpansion; }
    [[nodiscard]] inline uint32_t getServerBuild() noexcept { return getBuildForExpansion(getServerExpansion()); }

    // Checks for active server expansion
    [[nodiscard]] inline bool isServerExpansion(Expansion const expansion) noexcept
    {
        return getServerExpansion() == expansion;
    }

    [[nodiscard]] inline bool isServerExpansionAtLeast(Expansion const expansion) noexcept
    {
        Expansion const serverExpansion = getComparedExpansion(getServerExpansion());
        if (serverExpansion == Expansion::Unknown || expansion == Expansion::Unknown)
        {
            return false;
        }

        // Prevent false comparisons between modern classic and legacy expansions
        if (isModernClassic(serverExpansion) != isModernClassic(expansion))
            return false;

        return serverExpansion >= expansion;
    }

    [[nodiscard]] inline bool isServerExpansionBetween(Expansion const minExpansion, Expansion const maxExpansion) noexcept
    {
        Expansion const serverExpansion = getComparedExpansion(getServerExpansion());
        if (serverExpansion == Expansion::Unknown || minExpansion == Expansion::Unknown || maxExpansion == Expansion::Unknown)
        {
            return false;
        }

        // Prevent false comparisons between modern classic and legacy expansions
        if (isModernClassic(serverExpansion) != isModernClassic(minExpansion))
            return false;

        return serverExpansion >= minExpansion && serverExpansion <= maxExpansion;
    }

    [[nodiscard]] constexpr Expansion getContentExpansion(Expansion const expansion) noexcept
    {
        switch (expansion)
        {
            case Expansion::_Classic_Era:   return Expansion::_Vanilla;
            case Expansion::_TBC_Classic:   return Expansion::_TBC;
            case Expansion::_WotLK_Classic: return Expansion::_WotLK;
            case Expansion::_Cata_Classic:  return Expansion::_Cata;
            case Expansion::_MoP_Classic:   return Expansion::_Mop;
            case Expansion::_WoWForever:    return Expansion::_Vanilla;
            default:                        return expansion;
        }
    }

    [[nodiscard]] inline bool isServerContent(Expansion const expansion) noexcept
    {
        Expansion const serverExp = getContentExpansion(getServerExpansion());
        Expansion const targetExp = getContentExpansion(expansion);

        if (serverExp == Expansion::Unknown || targetExp == Expansion::Unknown)
            return false;
        if (serverExp >= Expansion::_Classic_Era || targetExp >= Expansion::_Classic_Era)
            return false;

        return serverExp == targetExp;
    }

    [[nodiscard]] inline bool isServerContentAtLeast(Expansion const expansion) noexcept
    {
        Expansion const serverExp = getContentExpansion(getServerExpansion());
        Expansion const targetExp = getContentExpansion(expansion);

        if (serverExp == Expansion::Unknown || targetExp == Expansion::Unknown)
            return false;
        if (serverExp >= Expansion::_Classic_Era || targetExp >= Expansion::_Classic_Era)
            return false;

        return serverExp >= targetExp;
    }

    [[nodiscard]] inline bool isServerContentBefore(Expansion const expansion) noexcept
    {
        Expansion const serverExp = getContentExpansion(getServerExpansion());
        Expansion const targetExp = getContentExpansion(expansion);

        if (serverExp == Expansion::Unknown || targetExp == Expansion::Unknown)
            return false;
        if (serverExp >= Expansion::_Classic_Era || targetExp >= Expansion::_Classic_Era)
            return false;

        return serverExp < targetExp;
    }

    // Inclusive on both bounds (matches existing isServerExpansionBetween usage)
    [[nodiscard]] inline bool isServerContentBetween(Expansion const minExpansion, Expansion const maxExpansion) noexcept
    {
        Expansion const serverExp = getContentExpansion(getServerExpansion());
        Expansion const minExp = getContentExpansion(minExpansion);
        Expansion const maxExp = getContentExpansion(maxExpansion);

        if (serverExp == Expansion::Unknown || minExp == Expansion::Unknown || maxExp == Expansion::Unknown)
            return false;
        if (serverExp >= Expansion::_Classic_Era || minExp >= Expansion::_Classic_Era || maxExp >= Expansion::_Classic_Era)
            return false;

        return serverExp >= minExp && serverExp <= maxExp;
    }

    /// Converts world.conf integer setting (1 = Vanilla ... 12 = Midnight) to enum
    [[nodiscard]] constexpr Expansion expansionFromVersionId(uint32_t const versionId) noexcept
    {
        if ((versionId < static_cast<uint32_t>(Expansion::_Vanilla) || versionId > static_cast<uint32_t>(Expansion::_Midnight)) && versionId != static_cast<uint32_t>(Expansion::_WoWForever))
            return Expansion::Unknown;

        return static_cast<Expansion>(versionId);
    }

    /// Determines if a data table or resource is required for the active server expansion
    [[nodiscard]] inline bool isDataLoadRequired(Expansion const minExpansion, Expansion const maxExpansion = Expansion::_Midnight) noexcept
    {
        return isServerExpansionBetween(minExpansion, maxExpansion);
    }

    /// Expansion whose dbc files and layouts the server loads
    [[nodiscard]] inline Expansion getServerDataExpansion() noexcept { return getDataExpansion(getServerExpansion()); }

    /// Timelines of the world database, the flags of the column timeline_mask.
    enum TimelineMask : uint32_t
    {
        TIMELINE_MAIN    = 1,   // 1.12.1 up to 12.x
        TIMELINE_CLASSIC = 2,   // the classic clients on the modern engine
        TIMELINE_FOREVER = 4    // 1.60
    };

    /// First number of the timeline an expansion belongs to.
    [[nodiscard]] constexpr Expansion getTimelineStart(Expansion const expansion) noexcept
    {
        if (expansion >= Expansion::_WoWForever)
            return Expansion::_WoWForever;

        return expansion >= Expansion::_Classic_Era ? Expansion::_Classic_Era : Expansion::_Vanilla;
    }

    [[nodiscard]] constexpr uint32_t getTimelineMask(Expansion const expansion) noexcept
    {
        switch (getTimelineStart(expansion))
        {
            case Expansion::_WoWForever:  return TIMELINE_FOREVER;
            case Expansion::_Classic_Era: return TIMELINE_CLASSIC;
            default:                      return TIMELINE_MAIN;
        }
    }

    /// Number of an expansion inside its timeline, 1 = the first one; min_expansion and max_expansion count this way.
    [[nodiscard]] constexpr uint32_t getTimelineExpansion(Expansion const expansion) noexcept
    {
        return static_cast<uint32_t>(expansion) - static_cast<uint32_t>(getTimelineStart(expansion)) + 1;
    }

    /// Lowest number of the column expansion a server reads.
    [[nodiscard]] constexpr uint32_t getFirstDataExpansion(Expansion const /*expansion*/) noexcept
    {
        return static_cast<uint32_t>(Expansion::_Vanilla);
    }

    /// Last number of the range a server inherits rows from: a classic or Forever server builds on its main timeline expansion.
    [[nodiscard]] constexpr uint32_t getLastInheritedExpansion(Expansion const expansion) noexcept
    {
        switch (expansion)
        {
            case Expansion::_WoWForever:
            case Expansion::_Classic_Era:   return static_cast<uint32_t>(Expansion::_Vanilla);
            case Expansion::_TBC_Classic:   return static_cast<uint32_t>(Expansion::_TBC);
            case Expansion::_WotLK_Classic: return static_cast<uint32_t>(Expansion::_WotLK);
            case Expansion::_Cata_Classic:  return static_cast<uint32_t>(Expansion::_Cata);
            case Expansion::_MoP_Classic:   return static_cast<uint32_t>(Expansion::_Mop);
            default:                        return static_cast<uint32_t>(expansion);
        }
    }

    // the values of this server for the world database queries
    [[nodiscard]] inline uint32_t getConfigExpansion() noexcept { return static_cast<uint32_t>(getServerExpansion()); }
    [[nodiscard]] inline uint32_t getConfigFirstExpansion() noexcept { return getFirstDataExpansion(getServerExpansion()); }
    [[nodiscard]] inline uint32_t getConfigLastInheritedExpansion() noexcept { return getLastInheritedExpansion(getServerExpansion()); }
    [[nodiscard]] inline uint32_t getConfigTimelineExpansion() noexcept { return getTimelineExpansion(getServerExpansion()); }
    [[nodiscard]] inline uint32_t getConfigTimelineMask() noexcept { return getTimelineMask(getServerExpansion()); }

    /// Returns the array index for opcode/version tables (0 = Vanilla ... 11 = Midnight), or -1 if unsupported
    [[nodiscard]] constexpr int32_t getOpcodeTableIndex(Expansion const expansion) noexcept
    {
        // the Forever client runs on the 12.x engine and takes the Midnight tables until its own are known
        if (expansion == Expansion::_WoWForever)
            return static_cast<int32_t>(Expansion::_Midnight) - static_cast<int32_t>(Expansion::_Vanilla);

        if (expansion == Expansion::Unknown || expansion < Expansion::_Vanilla || expansion > Expansion::_Midnight)
        {
            return -1;
        }

        return static_cast<int32_t>(expansion) - static_cast<int32_t>(Expansion::_Vanilla);
    }

    /// Expansion level as the clients count it, 0 = Vanilla; the other timelines keep their own numbers.
    [[nodiscard]] constexpr uint8_t getClientExpansionLevel(Expansion const expansion) noexcept
    {
        if (expansion >= Expansion::_Vanilla && expansion <= Expansion::_Midnight)
            return static_cast<uint8_t>(static_cast<uint8_t>(expansion) - static_cast<uint8_t>(Expansion::_Vanilla));

        return static_cast<uint8_t>(expansion);
    }

    /// Returns the full name of an expansion (useful for logs and messages)
    [[nodiscard]] constexpr std::string_view getExpansionName(Expansion const expansion) noexcept
    {
        switch (expansion)
        {
            case Expansion::_Vanilla: return "Vanilla";
            case Expansion::_TBC: return "The Burning Crusade";
            case Expansion::_WotLK: return "Wrath of the Lich King";
            case Expansion::_Cata: return "Cataclysm";
            case Expansion::_Mop: return "Mists of Pandaria";
            case Expansion::_WoD: return "Warlords of Draenor";
            case Expansion::_Legion: return "Legion";
            case Expansion::_BfA: return "Battle for Azeroth";
            case Expansion::_Shadowlands: return "Shadowlands";
            case Expansion::_Dragonflight: return "Dragonflight";
            case Expansion::_TheWarWithin: return "The War Within";
            case Expansion::_Midnight: return "Midnight";
            case Expansion::_WoWForever: return "WoW Forever";
            case Expansion::Unknown:
            default: return "Unknown expansion";
        }
    }

    /// Returns the short abbreviation of an expansion (useful for compact logs and tags)
    [[nodiscard]] constexpr std::string_view getShortExpansionName(Expansion const expansion) noexcept
    {
        switch (expansion)
        {
            case Expansion::_Vanilla: return "Vanilla";
            case Expansion::_TBC:     return "TBC";
            case Expansion::_WotLK:   return "WotLK";
            case Expansion::_Cata:    return "Cata";
            case Expansion::_Mop:     return "MoP";
            case Expansion::_WoD:      return "WoD";
            case Expansion::_Legion:   return "Legion";
            case Expansion::_BfA:      return "BfA";
            case Expansion::_Shadowlands:       return "Shadowlands";
            case Expansion::_Dragonflight:      return "Dragonflight";
            case Expansion::_TheWarWithin:      return "TWW";
            case Expansion::_Midnight:          return "Midnight";
            case Expansion::_WoWForever:        return "Forever";
            case Expansion::Unknown:
            default:                  return "Unknown";
        }
    }
}
