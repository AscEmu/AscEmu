/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <imgui.h>

// Colors of the launcher: azure light on a dark ground, bronze accents and ivory lettering.
namespace AscEmu::Launcher::Palette
{
    // color from 0xRRGGBB and an opacity from 0 to 1
    constexpr ImU32 color(unsigned int rgb, float opacity = 1.0f)
    {
        return IM_COL32((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, static_cast<unsigned int>(opacity * 255.0f + 0.5f));
    }

    constexpr unsigned int Background = 0x070D12;
    constexpr unsigned int Panel = 0x0D1820;
    constexpr unsigned int Line = 0x34404A;
    constexpr unsigned int Text = 0xF1E9DC;
    constexpr unsigned int TextDim = 0xA9A49A;
    constexpr unsigned int Accent = 0xD9A462;
    constexpr unsigned int AccentHigh = 0xF3D6A4;
    constexpr unsigned int AccentDeep = 0x8A5A2A;
    constexpr unsigned int OnAccent = 0x1A0F04;

    // light of the grid and its darker tone
    constexpr unsigned int Grid = 0x2AA6D8;
    constexpr unsigned int Deep = 0x125C8C;

    // wordmark from top to bottom
    constexpr unsigned int LogoTop = 0xFFF4DE;
    constexpr unsigned int LogoMiddle = 0xE2C08E;
    constexpr unsigned int LogoBottom = 0x8A5F34;

    constexpr unsigned int Ok = 0x7FCF6A;
    constexpr unsigned int Idle = 0x8A8F98;
    constexpr unsigned int Danger = 0xE5534B;
}
