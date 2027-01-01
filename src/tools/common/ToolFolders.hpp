/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ClientDataVersion.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

// Where a tool reads and where it writes, the same for all of them:
// -i <folder> and -o <folder> name both, without them the tool searches its input itself.
namespace ToolFolders
{
    namespace fs = std::filesystem;

    struct Options
    {
        fs::path input;
        fs::path output;
        bool help = false;
    };

    inline bool isInputOption(char const* text) { return std::strcmp(text, "-i") == 0 || std::strcmp(text, "--input") == 0; }
    inline bool isOutputOption(char const* text) { return std::strcmp(text, "-o") == 0 || std::strcmp(text, "--output") == 0; }

    // for the parsers of the tools, both options have a value behind them
    inline bool isFolderOption(char const* text) { return isInputOption(text) || isOutputOption(text); }

    // The first lines of every tool: its name and below it one line per fact.
    inline void printTitle(char const* tool)
    {
        printf("%s, data version %u\n", tool, CLIENT_DATA_VERSION);
    }

    inline void printInfo(char const* name, std::string const& value)
    {
        printf("  %-10s %s\n", name, value.c_str());
    }

    // false if a folder is missing behind its option
    inline bool readOptions(int argc, char** argv, Options& options)
    {
        // a log file has the last lines too when the tool crashes or is stopped
        setvbuf(stdout, nullptr, _IOLBF, 4096);

        for (int i = 1; i < argc; ++i)
        {
            if (std::strcmp(argv[i], "-h") == 0 || std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-?") == 0)
            {
                options.help = true;
            }
            else if (isFolderOption(argv[i]))
            {
                if (i + 1 >= argc || argv[i + 1][0] == '\0')
                {
                    printf("A folder is missing behind %s\n", argv[i]);
                    return false;
                }

                (isInputOption(argv[i]) ? options.input : options.output) = argv[i + 1];
                ++i;
            }
        }
        return true;
    }

    inline void printOptions()
    {
        printf("   -i, --input <folder>  : where to read, searched by the tool itself if it is not given\n");
        printf("   -o, --output <folder> : where to write, created if it does not exist\n");
        printf("   -h, --help            : this message\n");
    }

    inline fs::path programFolder()
    {
#ifdef _WIN32
        std::vector<wchar_t> name(32768);
        DWORD const length = GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size()));
        return length > 0 && length < name.size() ? fs::path(name.data()).parent_path() : fs::path();
#else
        std::error_code error;
        fs::path const program = fs::read_symlink("/proc/self/exe", error);
        return error ? fs::path() : program.parent_path();
#endif
    }

    // the folder the tool is started in, the one it lies in and the ones above these two
    inline std::vector<fs::path> searchFolders()
    {
        std::vector<fs::path> folders;
        auto const add = [&folders](fs::path const& folder)
        {
            if (!folder.empty() && std::find(folders.begin(), folders.end(), folder) == folders.end())
                folders.push_back(folder);
        };

        std::error_code error;
        fs::path const current = fs::current_path(error);
        fs::path const program = programFolder();

        add(current);
        add(program);
        add(current.parent_path());
        add(program.parent_path());
        return folders;
    }

    // The first folder isInput() accepts, as absolute path. With -i only that one is looked at.
    template<typename Check>
    std::optional<fs::path> findInput(Options const& options, char const* what, Check const& isInput)
    {
        std::error_code error;
        std::vector<fs::path> const folders = options.input.empty() ? searchFolders()
            : std::vector<fs::path>{ fs::absolute(options.input, error).lexically_normal() };

        for (fs::path const& folder : folders)
        {
            if (fs::is_directory(folder, error) && isInput(folder))
            {
                printInfo("Read from", folder.string());
                return folder;
            }
        }

        printf("No %s found. Looked in:\n", what);
        for (fs::path const& folder : folders)
            printf("   %s\n", folder.string().c_str());
        printf("Give the right folder with -i <folder>.\n");
        return std::nullopt;
    }

    // Creates the output folder and goes into it, every relative path of the tool is below it from then on.
    inline bool enterOutput(Options const& options, fs::path const& defaultFolder)
    {
        std::error_code error;
        fs::path const folder = fs::absolute(options.output.empty() ? defaultFolder : options.output, error).lexically_normal();

        if (!error)
            fs::create_directories(folder, error);
        if (!error)
            fs::current_path(folder, error);

        if (error)
        {
            printf("The output folder %s can't be used: %s\n", folder.string().c_str(), error.message().c_str());
            return false;
        }

        printInfo("Write to", folder.string());
        return true;
    }

    inline bool createFolder(fs::path const& folder)
    {
        std::error_code error;
        fs::create_directories(folder, error);
        if (error)
            printf("The folder %s can't be created: %s\n", folder.string().c_str(), error.message().c_str());
        return !error;
    }
}
