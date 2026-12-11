/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Paths.hpp"

#include <string>
#include <system_error>

#include <windows.h>
#include <shlobj.h>

namespace AscEmu::Launcher
{
    std::filesystem::path getLauncherDirectory()
    {
        std::wstring path(MAX_PATH, L'\0');
        for (;;)
        {
            const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
            if (length < path.size())
            {
                path.resize(length);
                break;
            }
            path.resize(path.size() * 2);
        }
        return std::filesystem::path(path).parent_path();
    }

    std::filesystem::path getUserDataDirectory()
    {
        std::filesystem::path directory;

        wchar_t* localAppData = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData)))
            directory = localAppData;
        CoTaskMemFree(localAppData);

        if (directory.empty())
            directory = std::filesystem::temp_directory_path();

        directory /= L"AscEmu";
        directory /= L"Launcher";

        std::error_code error;
        std::filesystem::create_directories(directory, error);
        return directory;
    }
}
