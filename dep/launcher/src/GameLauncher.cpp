/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "GameLauncher.hpp"

#include "BuildProfiles.hpp"
#include "LauncherLog.hpp"
#include "PortalConfig.hpp"
#include "ProcessMemory.hpp"
#include "RegionKeyTable.hpp"
#include "Text.hpp"

#include <format>
#include <stdexcept>

#include <windows.h>

namespace AscEmu::Launcher
{
    namespace
    {
        // logs the region-key tables in the image while the client is suspended, to see whether a static seed exists
        void logImageTables(void* processHandle)
        {
            const ProcessMemory memory(processHandle);
            size_t tables = 0;
            for (const MemoryRegion& region : memory.getReadableRegions())
            {
                // the seed would live in the image, not on the heap the monitor watches
                if (region.isPrivate())
                    continue;

                for (const KeyTableHit& hit : findKeyTables(memory, region))
                {
                    writeLog(std::format("Image table ids 1..{} at 0x{:X} ({}){}", hit.count, hit.base, hit.layout, hit.complete ? " complete" : ""));
                    ++tables;
                }
            }
            writeLog(std::format("Found {} region-key table(s) in the image before resume", tables));
        }
    }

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

        logImageTables(process.hProcess);

        auto monitor = std::make_unique<RegionKeyMonitor>(process.hProcess, settings.playPatchSound, std::move(status));
        ResumeThread(process.hThread);
        CloseHandle(process.hThread);
        monitor->start();
        return monitor;
    }
}
