/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace AscEmu::Launcher
{
    struct TlsProbeResult
    {
        // the TLS handshake with the server completed
        bool online = false;
        bool timedOut = false;
        std::string error;
        // encoded root of the chain the server presented, only on request
        std::vector<uint8_t> rootCertificate;
        // DNS name (SAN) of the server certificate, only on request
        std::string certHostName;
    };

    // Connects and runs a TLS handshake without validating the certificate of the server.
    TlsProbeResult probeTls(const std::string& address, uint16_t port, const std::string& serverName, bool captureRoot);

    // true when the name has an address, by DNS or the hosts file
    bool resolvesHost(const std::string& host);

    // first numeric address of a name, empty when it does not resolve
    std::string resolveHostAddress(const std::string& host);

    // true for an IPv4 or IPv6 address text
    bool isIpAddress(const std::string& text);
}
