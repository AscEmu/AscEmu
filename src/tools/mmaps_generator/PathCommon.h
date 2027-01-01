/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#ifndef _MMAP_COMMON_H
#define _MMAP_COMMON_H

#include <string>
#include <vector>
#include <filesystem>
#include <regex>
#include <iostream>

// NavArea and NavTerrainFlag, the server reads the mesh with the same values
#include "MapDefines.h"

namespace MMAP
{
    // the folder with maps and vmaps in it, the mmaps are written to the current folder
    inline std::filesystem::path dataFolder = ".";

    inline std::string mapsFolder() { return (dataFolder / "maps").string(); }
    inline std::string vmapsFolder() { return (dataFolder / "vmaps").string(); }

    inline bool matchWildcardFilter(const std::string& filter, const std::string& str)
    {
        // Convert the wildcard pattern to a regex pattern
        std::string regexPattern = "^" + std::regex_replace(filter, std::regex(R"(\*)"), ".*") + "$";
        try
        {
            std::regex wildcardRegex(regexPattern);
            return std::regex_match(str, wildcardRegex);
        }
        catch (const std::regex_error& e)
        {
            std::cerr << "Regex error: " << e.what() << std::endl;
            return false;
        }
    }

    enum ListFilesResult
    {
        LISTFILE_DIRECTORY_NOT_FOUND = 0,
        LISTFILE_OK = 1
    };

    inline ListFilesResult getDirContents(std::vector<std::string> &fileList, const std::string& dirpath = ".", const std::string& filter = "*")
    {
        std::filesystem::path dir(dirpath);

        if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir))
            return LISTFILE_DIRECTORY_NOT_FOUND;

        try
        {
            for (const auto& entry : std::filesystem::directory_iterator(dir))
            {
                if (entry.is_regular_file())
                {
                    const std::string filename = entry.path().filename().string();
                    if (matchWildcardFilter(filter, filename))
                        fileList.push_back(filename);
                }
            }
        }
        catch (const std::filesystem::filesystem_error& e)
        {
            std::cerr << "Filesystem error: " << e.what() << std::endl;
            return LISTFILE_DIRECTORY_NOT_FOUND;
        }

        return LISTFILE_OK;
    }
}

#endif
