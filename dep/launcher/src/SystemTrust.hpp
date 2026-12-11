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
    // Prepares the machine so the client reaches and trusts the logonserver: the portal host maps to the server address
    // in the hosts file, and the root certificate of the server (read from its TLS handshake, or a configured file) is
    // trusted in the machine root store. Both need elevation, asked once through UAC and only when something is missing.
    void ensureSystemTrust(const std::string& host, std::string serverAddress, uint16_t port, const std::string& caPath,
        const StatusCallback& status, const std::stop_token& stopToken);
}
