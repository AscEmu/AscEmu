/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "LauncherLog.hpp"

#include "Paths.hpp"

#include <filesystem>
#include <format>
#include <fstream>
#include <mutex>
#include <string>

#include <windows.h>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr uintmax_t MaximumLogSize = 1024 * 1024;

        std::mutex gLogLock;
        std::filesystem::path gLogPath;
        bool gLogOpened = false;

        std::string timestamp()
        {
            SYSTEMTIME now{};
            GetLocalTime(&now);
            return std::format("{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:03}", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
        }

        void appendLine(std::string_view text)
        {
            std::ofstream file(gLogPath, std::ios::binary | std::ios::app);
            file << timestamp() << ' ' << text << "\r\n";
        }
    }

    void writeLog(std::string_view text)
    {
        const std::scoped_lock lock(gLogLock);

        if (!gLogOpened)
        {
            gLogPath = getUserDataDirectory() / L"launcher.log";

            // the log starts anew once it passes one megabyte
            std::error_code error;
            if (std::filesystem::file_size(gLogPath, error) > MaximumLogSize && !error)
                std::filesystem::remove(gLogPath, error);

            appendLine("---- launcher started");
            gLogOpened = true;
        }

        appendLine(text);
    }
}
