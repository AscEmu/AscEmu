/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Backdrop.hpp"

#include "Palette.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr float TwoPi = 6.28318530718f;

        // grid in device independent pixels, every fifth line is a major one
        constexpr float CellSize = 22.0f;
        constexpr int MajorEvery = 5;

        constexpr float MinorOpacity = 0.045f;
        constexpr float MajorOpacity = 0.10f;
        constexpr float MinorGlow = 0.38f;
        constexpr float MajorGlow = 0.75f;
        constexpr float MinorBloom = 0.10f;
        constexpr float MajorBloom = 0.20f;
        // no bloom below this glow
        constexpr float BloomThreshold = 0.03f;

        // the drifting light
        constexpr float SpotRadius = 260.0f;
        constexpr float SpotHazeOpacity = 0.10f;
        constexpr float DriftSecondsX = 5.2f;
        constexpr float DriftSecondsY = 4.1f;
        constexpr float BreathSeconds = 7.0f;
        // the time starts over after this many seconds, long before a float gets coarse
        constexpr float TimeWrap = 36000.0f;

        constexpr unsigned int HazeSegments = 48;

        float clampUnit(float value)
        {
            return std::clamp(value, 0.0f, 1.0f);
        }

        // distance from the center in parts of the radii
        float getEllipseDistance(float x, float y, float centerX, float centerY, float radiusX, float radiusY)
        {
            const float distanceX = (x - centerX) / radiusX;
            const float distanceY = (y - centerY) / radiusY;
            return std::sqrt(distanceX * distanceX + distanceY * distanceY);
        }

        // ellipse that fades from its center to nothing at the rim
        void fillHaze(ImDrawList* drawList, ImVec2 center, float radiusX, float radiusY, unsigned int rgb, float opacity)
        {
            const ImVec2 white = ImGui::GetFontTexUvWhitePixel();
            const ImU32 rimColor = Palette::color(rgb, 0.0f);

            drawList->PrimReserve(static_cast<int>(HazeSegments * 3), static_cast<int>(HazeSegments + 1));
            const unsigned int first = drawList->_VtxCurrentIdx;

            drawList->PrimWriteVtx(center, white, Palette::color(rgb, opacity));
            for (unsigned int segment = 0; segment < HazeSegments; ++segment)
            {
                const float angle = TwoPi * static_cast<float>(segment) / static_cast<float>(HazeSegments);
                drawList->PrimWriteVtx(ImVec2(center.x + std::cos(angle) * radiusX, center.y + std::sin(angle) * radiusY), white, rimColor);
            }

            for (unsigned int segment = 0; segment < HazeSegments; ++segment)
            {
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first));
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + 1 + segment));
                drawList->PrimWriteIdx(static_cast<ImDrawIdx>(first + 1 + (segment + 1) % HazeSegments));
            }
        }
    }

    void Backdrop::advance(float seconds)
    {
        m_time = std::fmod(m_time + seconds, TimeWrap);
    }

    ImU32 Backdrop::getLineColor(const Theme& theme, const Node& node, bool major)
    {
        const float opacity = (major ? MajorOpacity : MinorOpacity) * node.dim + (major ? MajorGlow : MinorGlow) * node.glow;
        return Palette::color(theme.grid, clampUnit(opacity));
    }

    ImU32 Backdrop::getBloomColor(const Theme& theme, const Node& node, bool major)
    {
        return Palette::color(theme.grid, clampUnit((major ? MajorBloom : MinorBloom) * node.glow));
    }

    void Backdrop::draw(ImDrawList* drawList, const Theme& theme, ImVec2 origin, ImVec2 size, float scale)
    {
        if (size.x <= 0.0f || size.y <= 0.0f || scale <= 0.0f)
            return;

        // device independent size, the light is placed in it
        const float width = size.x / scale;
        const float height = size.y / scale;

        drawList->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), Palette::color(theme.background));

        // haze from the top and from the lower right corner
        fillHaze(drawList, ImVec2(origin.x + 0.5f * size.x, origin.y - 0.05f * size.y), 0.49f * size.x, 0.28f * size.y, theme.grid, 0.18f);
        fillHaze(drawList, ImVec2(origin.x + size.x, origin.y + size.y), 0.35f * size.x, 0.28f * size.y, theme.deep, 0.10f);

        const float spotX = width * (0.50f + std::sin(m_time / DriftSecondsX) * 0.32f);
        const float spotY = height * (0.30f + std::cos(m_time / DriftSecondsY) * 0.18f);
        const float breath = 0.875f - 0.125f * std::cos(TwoPi * m_time / BreathSeconds);

        fillHaze(drawList, ImVec2(origin.x + spotX * scale, origin.y + spotY * scale), SpotRadius * scale, SpotRadius * scale, theme.grid, SpotHazeOpacity * breath);

        // brightness at every crossing of the grid
        const int columns = static_cast<int>(std::ceil(width / CellSize)) + 1;
        const int rows = static_cast<int>(std::ceil(height / CellSize)) + 1;
        m_nodes.resize(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows));

        const auto nodeAt = [this, columns](int column, int row) -> Node&
        {
            return m_nodes[static_cast<std::size_t>(row) * static_cast<std::size_t>(columns) + static_cast<std::size_t>(column)];
        };

        for (int row = 0; row < rows; ++row)
        {
            for (int column = 0; column < columns; ++column)
            {
                const float x = static_cast<float>(column) * CellSize;
                const float y = static_cast<float>(row) * CellSize;

                // bright around the upper middle, dimmer towards the edges
                const float fade = clampUnit((getEllipseDistance(x, y, 0.5f * width, 0.2f * height, 0.9f * width, 0.7f * height) - 0.3f) / 0.7f);

                // two resting lights and the drifting one
                const float upperLeft = 0.45f * clampUnit(1.0f - getEllipseDistance(x, y, 0.22f * width, 0.08f * height, 0.45f * width, 0.30f * height) / 0.7f);
                const float lowerRight = 0.30f * clampUnit(1.0f - getEllipseDistance(x, y, 0.85f * width, 0.75f * height, 0.40f * width, 0.30f * height) / 0.7f);

                const float spotDistance = getEllipseDistance(x, y, spotX, spotY, SpotRadius, SpotRadius);
                const float spot = spotDistance < 0.45f ? 1.0f - 0.6f * spotDistance / 0.45f : 0.4f * clampUnit((1.0f - spotDistance) / 0.55f);

                Node& node = nodeAt(column, row);
                node.dim = 1.0f - 0.65f * fade;
                node.glow = clampUnit(upperLeft + lowerRight + spot * breath);
            }
        }

        const float thickness = std::max(1.0f, std::floor(scale + 0.5f));
        const auto screenX = [origin, scale](int column) { return std::floor(origin.x + static_cast<float>(column) * CellSize * scale); };
        const auto screenY = [origin, scale](int row) { return std::floor(origin.y + static_cast<float>(row) * CellSize * scale); };

        // horizontal lines, one piece per cell so the light can vary along them
        for (int row = 0; row < rows; ++row)
        {
            const bool major = row % MajorEvery == 0;
            const float top = screenY(row);

            for (int column = 0; column + 1 < columns; ++column)
            {
                const Node& from = nodeAt(column, row);
                const Node& to = nodeAt(column + 1, row);
                const float left = screenX(column);
                const float right = screenX(column + 1);

                if (std::max(from.glow, to.glow) > BloomThreshold)
                {
                    const ImU32 fromBloom = getBloomColor(theme, from, major);
                    const ImU32 toBloom = getBloomColor(theme, to, major);
                    drawList->AddRectFilledMultiColor(ImVec2(left, top - thickness), ImVec2(right, top + 2.0f * thickness), fromBloom, toBloom, toBloom, fromBloom);
                }

                const ImU32 fromColor = getLineColor(theme, from, major);
                const ImU32 toColor = getLineColor(theme, to, major);
                drawList->AddRectFilledMultiColor(ImVec2(left, top), ImVec2(right, top + thickness), fromColor, toColor, toColor, fromColor);
            }
        }

        // vertical lines
        for (int column = 0; column < columns; ++column)
        {
            const bool major = column % MajorEvery == 0;
            const float left = screenX(column);

            for (int row = 0; row + 1 < rows; ++row)
            {
                const Node& from = nodeAt(column, row);
                const Node& to = nodeAt(column, row + 1);
                const float top = screenY(row);
                const float bottom = screenY(row + 1);

                if (std::max(from.glow, to.glow) > BloomThreshold)
                {
                    const ImU32 fromBloom = getBloomColor(theme, from, major);
                    const ImU32 toBloom = getBloomColor(theme, to, major);
                    drawList->AddRectFilledMultiColor(ImVec2(left - thickness, top), ImVec2(left + 2.0f * thickness, bottom), fromBloom, fromBloom, toBloom, toBloom);
                }

                const ImU32 fromColor = getLineColor(theme, from, major);
                const ImU32 toColor = getLineColor(theme, to, major);
                drawList->AddRectFilledMultiColor(ImVec2(left, top), ImVec2(left + thickness, bottom), fromColor, fromColor, toColor, toColor);
            }
        }
    }
}
