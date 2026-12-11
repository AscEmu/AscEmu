/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <span>

#include <imgui.h>

namespace AscEmu::Launcher
{
    // color of a gradient at a position from 0 to 1
    struct GradientStop
    {
        float position;
        unsigned int rgb;
    };

    // recolors what was drawn since firstVertex from top to bottom, the opacity of the vertices stays
    void shadeVertical(ImDrawList* drawList, int firstVertex, float top, float bottom, std::span<const GradientStop> stops);
}
