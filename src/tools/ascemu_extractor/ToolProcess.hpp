/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace AscEmuExtractor
{
    // Path of another tool, all of them lie in the folder of this program. Empty if it is not there.
    std::filesystem::path findTool(std::string const& name);

    // Runs a tool and waits for it. It gets no input, so it can't stop at a question or wait for a key.
    // Its percentage stays visible, everything else it writes goes to the end of the log file.
    bool runTool(std::string const& name, std::vector<std::string> const& arguments, std::filesystem::path const& log);

    // How many tiles the mmaps_generator can build at once without filling the memory of this computer.
    uint32_t chooseThreadCount();
}
