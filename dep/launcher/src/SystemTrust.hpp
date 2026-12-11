/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "StatusCallback.hpp"

#include <cstdint>
#include <stop_token>
#include <string>

namespace AscEmu::Launcher
{
    // Portal host, server address and port the launcher derives from the server the user typed.
    struct ResolvedServer
    {
        bool ok = false;
        std::string portalHost;
        std::string serverAddress;
        uint16_t port = 0;
        std::string error;
    };

    // Connects to the typed server (IP or domain), reads the host name from its certificate and the address it maps to,
    // so the launcher can set the portal, the hosts entry and the trust from a single value.
    ResolvedServer resolveServer(const std::string& input);

    // Prepares the machine so the client reaches and trusts the logonserver: the portal host maps to the server address
    // in the hosts file, and the root certificate of the server (read from its TLS handshake, or a configured file) is
    // trusted in the machine root store. Both need elevation, asked once through UAC and only when something is missing.
    void ensureSystemTrust(const std::string& host, std::string serverAddress, uint16_t port, const std::string& caPath,
        const StatusCallback& status, const std::stop_token& stopToken);
}
