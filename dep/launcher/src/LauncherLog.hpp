/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <string_view>

namespace AscEmu::Launcher
{
    // appends one line to launcher.log in the user data folder
    void writeLog(std::string_view text);
}
