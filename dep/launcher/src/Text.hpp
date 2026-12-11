/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace AscEmu::Launcher
{
    std::string toUtf8(std::wstring_view text);
    std::wstring toWide(std::string_view text);

    std::string_view trim(std::string_view text);
    bool equalsIgnoreCase(std::string_view left, std::string_view right);
    bool containsIgnoreCase(std::string_view text, std::string_view part);

    // text of a Win32 error code without the trailing line break
    std::string describeSystemError(uint32_t code);
}
