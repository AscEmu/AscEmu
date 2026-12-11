/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <filesystem>

namespace AscEmu::Launcher
{
    // folder of the launcher executable, the client is expected next to it
    std::filesystem::path getLauncherDirectory();

    // %LOCALAPPDATA%\AscEmu\Launcher, created when it is missing
    std::filesystem::path getUserDataDirectory();
}
