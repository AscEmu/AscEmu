/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace AscEmu::Launcher
{
    inline constexpr size_t Ed25519KeySize = 32;

    // true when the 32 bytes decode to a point of the Ed25519 curve
    bool isEd25519Point(std::span<const uint8_t, Ed25519KeySize> encoded);
}
