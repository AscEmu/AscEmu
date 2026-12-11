/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace AscEmu::Launcher
{
    // sets the portal line of WTF/Config.wtf, throws std::runtime_error when that fails
    void writePortal(const std::filesystem::path& gameDirectory, std::string_view portal);

    // config text with the portal line replaced, or appended when there is none
    std::string setPortalLine(std::string_view config, std::string_view portal);
}
