/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "BuildProfiles.hpp"

#include <format>

namespace AscEmu::Launcher
{
    namespace
    {
        uint32_t getMinBuild(ClientFlavor flavor)
        {
            return flavor == ClientFlavor::Midnight ? MidnightMinBuild : ForeverMinBuild;
        }

        uint32_t getMaxBuild(ClientFlavor flavor)
        {
            return flavor == ClientFlavor::Midnight ? MidnightMaxBuild : ForeverMaxBuild;
        }
    }

    bool isSupportedBuild(ClientFlavor flavor, uint32_t build)
    {
        return build >= getMinBuild(flavor) && build <= getMaxBuild(flavor);
    }

    std::string getFlavorName(ClientFlavor flavor)
    {
        return flavor == ClientFlavor::Midnight ? "Midnight" : "Forever";
    }

    std::string getBuildLabel(ClientFlavor flavor, uint32_t build)
    {
        if (!isSupportedBuild(flavor, build))
            return std::format("Unsupported build {}", build);

        if (flavor == ClientFlavor::Midnight)
            return std::format("Midnight · {}", build);

        return std::format("Forever 1.60.1 · {}", build);
    }

    std::string getSupportedBuildRange(ClientFlavor flavor)
    {
        return std::format("{}–{}", getMinBuild(flavor), getMaxBuild(flavor));
    }
}
