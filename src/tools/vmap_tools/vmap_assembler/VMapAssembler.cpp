/*
 * AscEmu Framework based on ArcEmu MMORPG Server
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (C) 2005-2010 MaNGOS <http://getmangos.com/>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "TileAssembler.h"
#include "ToolFolders.hpp"
#include "Progress.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace
{
    void printUsage(char const* program)
    {
        printf("Creates the vmaps from the Buildings folder of vmap_extractor.\n");
        printf("%s [-i <folder>] [-o <folder>]\n", program);
        printf("%s <raw data dir> <vmap dest dir>\n", program);
        printf("   -i is the folder with Buildings in it, vmaps is created in the folder of -o or beside Buildings.\n");
        ToolFolders::printOptions();
    }
}

int main(int argc, char* argv[])
{
    ToolFolders::Options folders;
    bool const validOptions = ToolFolders::readOptions(argc, argv, folders);

    std::vector<std::string> directories;
    for (int i = 1; i < argc; ++i)
    {
        if (ToolFolders::isFolderOption(argv[i]))
            ++i;
        else
            directories.emplace_back(argv[i]);
    }

    if (!validOptions || folders.help || directories.size() > 2)
    {
        printUsage(argv[0]);
        return folders.help ? 0 : 1;
    }

    ToolFolders::printTitle("vmap_assembler");

    std::string src;
    std::string dest = "vmaps";

    if (!directories.empty())
    {
        src = directories[0];
        if (directories.size() > 1)
            dest = directories[1];
    }
    else
    {
        auto const input = ToolFolders::findInput(folders, "the Buildings folder", [](fs::path const& folder)
        {
            std::error_code error;
            return fs::exists(folder / "Buildings" / "dir_bin", error);
        });

        if (!input)
        {
            printf("Run vmap_extractor first.\n");
            return 1;
        }

        src = (*input / "Buildings").string();
        if (!ToolFolders::enterOutput(folders, *input))
            return 1;
    }

    if (!ToolFolders::createFolder(dest))
        return 1;

    VMAP::TileAssembler* ta = new VMAP::TileAssembler(src, dest);

    std::unique_ptr<Progress> progress;
    std::string part;
    ta->setProgressCallback([&progress, &part](const char* name, size_t done, size_t total)
    {
        if (!progress || part != name)
        {
            progress.reset();
            part = name;
            progress = std::make_unique<Progress>(part, total);
        }
        progress->moveTo(done);
    });

    bool const isConverted = ta->convertWorld2();
    progress.reset();

    if (!isConverted)
    {
        std::cout << "FAILED" << std::endl;
        delete ta;
        return 1;
    }

    delete ta;
    std::cout << "Done" << std::endl;
    return 0;
}
