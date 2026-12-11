/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "GameLauncher.hpp"

#include "BuildProfiles.hpp"
#include "LauncherLog.hpp"
#include "PortalConfig.hpp"
#include "Text.hpp"

#include <format>
#include <stdexcept>

#include <windows.h>

namespace AscEmu::Launcher
{
    std::unique_ptr<RegionKeyMonitor> launchGame(const ClientInfo& client, const LauncherSettings& settings, StatusCallback status)
    {
        if (!isSupportedBuild(client.flavor, client.build))
            throw std::runtime_error(std::format("Supported {} builds are {}. Detected {}.", getFlavorName(client.flavor), getSupportedBuildRange(client.flavor), client.build));

        writePortal(client.gameDirectory, settings.portal);

        if (settings.clearCacheBeforeLaunch)
        {
            std::error_code error;
            std::filesystem::remove_all(client.gameDirectory / L"Cache", error);
        }

        const std::string binaryName = toUtf8(client.binaryPath.filename().native());

        // the client starts suspended so the monitor is attached before its first instruction runs
        std::wstring commandLine = std::format(L"\"{}\" -config Config.wtf", client.binaryPath.native());
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(client.binaryPath.c_str(), commandLine.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr, client.gameDirectory.c_str(), &startup, &process))
            throw std::runtime_error(std::format("Could not launch {}: {}", binaryName, describeSystemError(GetLastError())));

        writeLog(std::format("Started {} build {}, process {}, portal {}", binaryName, client.build, process.dwProcessId, settings.portal));
        status("Forever launch mode: none (no pre-launch memory patches)");

        auto monitor = std::make_unique<RegionKeyMonitor>(process.hProcess, settings.playPatchSound, std::move(status));
        ResumeThread(process.hThread);
        CloseHandle(process.hThread);
        monitor->start();
        return monitor;
    }
}
