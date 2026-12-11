/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <vector>

#include <imgui.h>

#include "Palette.hpp"

namespace AscEmu::Launcher
{
    // Glowing grid behind the interface with a light that drifts across it.
    class Backdrop
    {
    public:
        // moves the light on by the seconds since the last frame
        void advance(float seconds);

        // fills the area, scale is the DPI factor of the window
        void draw(ImDrawList* drawList, const Theme& theme, ImVec2 origin, ImVec2 size, float scale);

    private:
        // brightness of the grid at one crossing
        struct Node
        {
            float dim = 0.0f;
            float glow = 0.0f;
        };

        static ImU32 getLineColor(const Theme& theme, const Node& node, bool major);
        static ImU32 getBloomColor(const Theme& theme, const Node& node, bool major);

        float m_time = 0.0f;
        std::vector<Node> m_nodes;
    };
}
