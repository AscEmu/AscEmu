/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "BuildProfiles.hpp"

#include <format>

namespace AscEmu::Launcher
{
    bool isSupportedBuild(uint32_t build)
    {
        return build >= MinSupportedBuild && build <= MaxSupportedBuild;
    }

    std::string getBuildLabel(uint32_t build)
    {
        if (isSupportedBuild(build))
            return std::format("Forever 1.60.1 · {}", build);

        return std::format("Unsupported build {}", build);
    }

    std::string getSupportedBuildRange()
    {
        return std::format("{}–{}", MinSupportedBuild, MaxSupportedBuild);
    }
}
