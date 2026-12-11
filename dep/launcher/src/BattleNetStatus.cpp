/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "BattleNetStatus.hpp"

#include "Text.hpp"
#include "TlsProbe.hpp"

#include <charconv>
#include <format>

namespace AscEmu::Launcher
{
    PortalAddress parsePortal(std::string_view portal)
    {
        const std::string_view value = trim(portal);

        const size_t split = value.rfind(':');
        if (split != std::string_view::npos && split > 0)
        {
            const std::string_view portText = value.substr(split + 1);

            uint16_t port = 0;
            const auto [end, error] = std::from_chars(portText.data(), portText.data() + portText.size(), port);
            if (error == std::errc() && end == portText.data() + portText.size())
                return { std::string(value.substr(0, split)), port };
        }

        return { std::string(value), 1119 };
    }

    BattleNetStatus checkBattleNet(std::string_view portal)
    {
        const PortalAddress address = parsePortal(portal);
        const TlsProbeResult probe = probeTls(address.host, address.port, address.host, false);

        if (probe.online)
            return { true, std::format("{}:{} online", address.host, address.port) };

        if (probe.timedOut)
            return { false, std::format("{} timeout", trim(portal)) };

        return { false, std::format("{} offline ({})", trim(portal), probe.error) };
    }
}
