/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ClientFlavor.hpp"

#include <imgui.h>

namespace AscEmu::Launcher
{
    namespace Palette
    {
        // color from 0xRRGGBB and an opacity from 0 to 1
        constexpr ImU32 color(unsigned int rgb, float opacity = 1.0f)
        {
            return IM_COL32((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, static_cast<unsigned int>(opacity * 255.0f + 0.5f));
        }

        // the service colors are the same for every client
        constexpr unsigned int Ok = 0x7FCF6A;
        constexpr unsigned int Idle = 0x8A8F98;
        constexpr unsigned int Danger = 0xE5534B;
    }

    // the colors of one client look, taken from the matching palette of the website
    struct Theme
    {
        unsigned int background;
        unsigned int panel;
        unsigned int line;
        unsigned int text;
        unsigned int textDim;
        unsigned int accent;
        unsigned int accentHigh;
        unsigned int accentDeep;
        unsigned int onAccent;
        // light of the grid and its darker tone
        unsigned int grid;
        unsigned int deep;
        // wordmark from top to bottom
        unsigned int logoTop;
        unsigned int logoMiddle;
        unsigned int logoBottom;
    };

    const Theme& getTheme(ClientFlavor flavor);
}
