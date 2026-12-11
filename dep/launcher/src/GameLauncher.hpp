/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ClientLocator.hpp"
#include "RegionKeyMonitor.hpp"
#include "Settings.hpp"

#include <memory>

namespace AscEmu::Launcher
{
    // Writes the portal, starts the client and attaches the region key monitor; throws std::runtime_error when the
    // client cannot be started.
    std::unique_ptr<RegionKeyMonitor> launchGame(const ClientInfo& client, const LauncherSettings& settings, StatusCallback status);
}
