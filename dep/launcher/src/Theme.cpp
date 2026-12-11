/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Palette.hpp"

namespace AscEmu::Launcher
{
    namespace
    {
        // azure seal in a bronze frame, ivory lettering
        constexpr Theme ForeverTheme = {
            0x070D12, 0x0D1820, 0x34404A, 0xF1E9DC, 0xA9A49A,
            0xD9A462, 0xF3D6A4, 0x8A5A2A, 0x1A0F04,
            0x2AA6D8, 0x125C8C,
            0xFFF4DE, 0xE2C08E, 0x8A5F34,
        };

        // violet void, icy white lettering, electric blue glow
        constexpr Theme MidnightTheme = {
            0x08071A, 0x100E2A, 0x2C2860, 0xEBE9FF, 0xA29FCF,
            0x8A7BFF, 0xCDC6FF, 0x3D2DAD, 0x0B0726,
            0x608EFF, 0x3D2DAD,
            0xFFFFFF, 0xC9C3FF, 0x4636B8,
        };
    }

    const Theme& getTheme(ClientFlavor flavor)
    {
        return flavor == ClientFlavor::Midnight ? MidnightTheme : ForeverTheme;
    }
}
