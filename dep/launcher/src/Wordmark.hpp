/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <imgui.h>

#include "Palette.hpp"

namespace AscEmu::Launcher
{
    // width of the AscEmu wordmark for a height
    float getWordmarkWidth(float height);

    // draws the AscEmu wordmark with its glow, position is the upper left corner in pixels
    void drawWordmark(ImDrawList* drawList, const Theme& theme, ImVec2 position, float height);
}
