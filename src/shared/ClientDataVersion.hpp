/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <array>
#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <system_error>

// The one version of everything the tools create from a client: dbc, maps, vmaps and mmaps.
// Raise it with every change of a tool that makes the existing files wrong or worse, up to 999.
// The server does not use maps, vmaps and mmaps of another version.
inline constexpr uint32_t CLIENT_DATA_VERSION = 6;

static_assert(CLIENT_DATA_VERSION <= 999, "the file headers have room for three digits");

namespace ClientData
{
    constexpr char versionDigit(uint32_t divisor)
    {
        return static_cast<char>('0' + CLIENT_DATA_VERSION / divisor % 10);
    }

    // second field of a .map file, behind "MAPS"
    inline constexpr uint32_t MAP_VERSION = std::bit_cast<uint32_t>(std::array<char, 4>{ 'v', versionDigit(100), versionDigit(10), versionDigit(1) });

    // first eight bytes of the files in vmaps
    inline constexpr char VMAP_FILE_MAGIC[] = { 'V', 'M', 'A', 'P', '_', versionDigit(100), versionDigit(10), versionDigit(1), '\0' };

    // first eight bytes of the files in Buildings, the vmaps are made from them
    inline constexpr char VMAP_RAW_MAGIC[] = { 'V', 'M', 'A', 'P', versionDigit(100), versionDigit(10), versionDigit(1), '\0' };

    inline constexpr uint32_t MMAP_MAGIC = 0x4d4d4150; // 'MMAP'

    // The kind and the version, the first eight bytes of every file in maps, vmaps and mmaps.
    using FileStart = std::array<char, 8>;

    inline constexpr FileStart MAP_START = { 'M', 'A', 'P', 'S', 'v', versionDigit(100), versionDigit(10), versionDigit(1) };
    inline constexpr FileStart VMAP_START = { 'V', 'M', 'A', 'P', '_', versionDigit(100), versionDigit(10), versionDigit(1) };
    inline constexpr FileStart MMAP_START = std::bit_cast<FileStart>(std::array<uint32_t, 2>{ MMAP_MAGIC, CLIENT_DATA_VERSION });

    struct MapCount
    {
        size_t total = 0;
        size_t outdated = 0;    // of another version
    };

    // Looks at one file of each map, the server checks every file when it loads it.
    inline MapCount countMaps(std::filesystem::path const& directory, std::string const& extension, FileStart const& expectedStart)
    {
        std::set<std::string> maps;
        MapCount count;

        std::error_code error;
        for (auto const& entry : std::filesystem::directory_iterator(directory, error))
        {
            if (entry.path().extension() != extension || !maps.insert(entry.path().filename().string().substr(0, 4)).second)
                continue;

            FileStart start{};
            std::ifstream file(entry.path(), std::ios::binary);
            if (!file.read(start.data(), start.size()) || start != expectedStart)
                ++count.outdated;
        }

        count.total = maps.size();
        return count;
    }

    // The tables in dbc are the files of the client and have no room for a version, it is in a file beside them.
    inline constexpr char VERSION_FILE[] = "data_version.txt";

    inline bool writeVersionFile(std::filesystem::path const& directory)
    {
        std::ofstream file(directory / VERSION_FILE, std::ios::trunc);
        file << CLIENT_DATA_VERSION << '\n';
        file.flush();
        return file.good();
    }

    // 0 for a folder without a version
    inline uint32_t readVersionFile(std::filesystem::path const& directory)
    {
        uint32_t version = 0;
        std::ifstream file(directory / VERSION_FILE);
        return file >> version ? version : 0;
    }
}
