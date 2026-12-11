/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstdint>
#include <string>

namespace AscEmu::Launcher
{
    inline constexpr uint32_t MinSupportedBuild = 69893;
    inline constexpr uint32_t MaxSupportedBuild = 71346;

    bool isSupportedBuild(uint32_t build);
    std::string getBuildLabel(uint32_t build);
    std::string getSupportedBuildRange();
}
