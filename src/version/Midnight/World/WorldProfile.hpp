/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "world/Server/ClientProtocol.hpp"

#include <array>
#include <cstdint>
#include <string_view>

// world connection of Midnight clients (builds 71401 and 71586, 12.1.7)
namespace AscEmu::Version::WorldProfile
{
    struct Midnight
    {
        static constexpr WoW::Expansion Expansion = WoW::Expansion::_Midnight;
        static constexpr std::string_view Name = "Midnight";

        // plain strings closed by a line feed
        static constexpr std::string_view ServerInitializer = "WORLD OF WARCRAFT CONNECTION - SERVER TO CLIENT - V2\n";
        static constexpr std::string_view ClientInitializer = "WORLD OF WARCRAFT CONNECTION - CLIENT TO SERVER - V2\n";

        // size limit of a client packet with the opcode
        static constexpr uint32_t MaxClientPacketSize = 0x10000;

        // the build auth key is baked into the retail client and protected, so no seed is known; the digest is
        // not verified for Midnight, the game account is already authenticated over Battle.net
        static constexpr std::array<std::array<uint8_t, 16>, 0> AuthSeeds{};
    };
}
