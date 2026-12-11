/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace AscEmu::Launcher
{
    struct PortalAddress
    {
        std::string host;
        uint16_t port = 1119;
    };

    struct BattleNetStatus
    {
        bool online = false;
        std::string text;
    };

    // host and port of a portal text, port 1119 when none is given
    PortalAddress parsePortal(std::string_view portal);

    // reaches the Battle.net service of the portal with a TLS handshake
    BattleNetStatus checkBattleNet(std::string_view portal);
}
