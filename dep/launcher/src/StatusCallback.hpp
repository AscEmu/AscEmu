/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <functional>
#include <string>

namespace AscEmu::Launcher
{
    // takes the status line the launcher shows, called from worker threads
    using StatusCallback = std::function<void(const std::string&)>;
}
