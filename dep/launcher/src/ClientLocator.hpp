/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string_view>

namespace AscEmu::Launcher
{
    struct ClientInfo
    {
        std::filesystem::path binaryPath;
        std::filesystem::path gameDirectory;
        uint32_t build = 0;
    };

    inline constexpr std::string_view ExpectedBinaryNames = "Wow.exe or WowB.exe";

    // the client executable next to the launcher
    std::optional<ClientInfo> locateClient();

    // build number of the version resource of an executable, 0 when there is none
    uint32_t readClientBuild(const std::filesystem::path& binaryPath);
}
