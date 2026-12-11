/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Shading.hpp"

#include <algorithm>
#include <cstddef>

namespace AscEmu::Launcher
{
    namespace
    {
        unsigned int mixChannel(unsigned int from, unsigned int to, float part)
        {
            const float value = static_cast<float>(from & 0xFF) + (static_cast<float>(to & 0xFF) - static_cast<float>(from & 0xFF)) * part;
            return static_cast<unsigned int>(value + 0.5f);
        }

        // color without opacity
        ImU32 getColorAt(std::span<const GradientStop> stops, float position)
        {
            std::size_t upper = 1;
            while (upper + 1 < stops.size() && position > stops[upper].position)
                ++upper;

            const GradientStop& from = stops[upper - 1];
            const GradientStop& to = stops[upper];
            const float length = to.position - from.position;
            const float part = length > 0.0f ? std::clamp((position - from.position) / length, 0.0f, 1.0f) : 0.0f;

            return IM_COL32(mixChannel(from.rgb >> 16, to.rgb >> 16, part), mixChannel(from.rgb >> 8, to.rgb >> 8, part), mixChannel(from.rgb, to.rgb, part), 0);
        }
    }

    void shadeVertical(ImDrawList* drawList, int firstVertex, float top, float bottom, std::span<const GradientStop> stops)
    {
        if (stops.size() < 2 || bottom <= top)
            return;

        for (int index = firstVertex; index < drawList->VtxBuffer.Size; ++index)
        {
            ImDrawVert& vertex = drawList->VtxBuffer[index];
            const float position = std::clamp((vertex.pos.y - top) / (bottom - top), 0.0f, 1.0f);
            vertex.col = (vertex.col & IM_COL32_A_MASK) | getColorAt(stops, position);
        }
    }
}
