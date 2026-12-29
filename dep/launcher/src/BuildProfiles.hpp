/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ClientFlavor.hpp"

#include <cstdint>
#include <string>

namespace AscEmu::Launcher
{
    // Forever 1.60.1
    inline constexpr uint32_t ForeverMinBuild = 69893;
    inline constexpr uint32_t ForeverMaxBuild = 72000;

    // Midnight 12.1.7
    inline constexpr uint32_t MidnightMinBuild = 71401;
    inline constexpr uint32_t MidnightMaxBuild = 72000;

    bool isSupportedBuild(ClientFlavor flavor, uint32_t build);
    std::string getBuildLabel(ClientFlavor flavor, uint32_t build);
    std::string getSupportedBuildRange(ClientFlavor flavor);
    // name of the client of a flavor, "Forever" or "Midnight"
    std::string getFlavorName(ClientFlavor flavor);
}
