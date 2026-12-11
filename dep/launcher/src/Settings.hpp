/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace AscEmu::Launcher
{
    struct LauncherSettings
    {
        // the logon server the user typed (IP or domain); when set the launcher derives the portal, hosts entry and trust from it
        std::string server;
        std::string portal = "bnet.ascemu.local:1119";
        bool clearCacheBeforeLaunch = true;
        bool playPatchSound = true;
        std::string serverAddress = "127.0.0.1";
        bool autoConfigureHosts = true;
        std::string caCertificatePath;
    };

    struct LoadedSettings
    {
        LauncherSettings settings;
        // empty when no settings file was found
        std::filesystem::path path;
    };

    // launcher.json next to the launcher wins over the one in the user data folder
    LoadedSettings loadSettings();

    // settings of a launcher.json text, nothing when the text is not valid
    std::optional<LauncherSettings> parseSettings(std::string_view json);

    // writes the settings as launcher.json, true on success
    bool saveSettings(const LauncherSettings& settings, const std::filesystem::path& path);

    // the launcher.json the launcher writes to: the file it was loaded from, otherwise the user data folder
    std::filesystem::path getSettingsSavePath(const LoadedSettings& loaded);
}
