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

#include <filesystem>

#include "PathCommon.h"
#include "MapBuilder.h"
#include "ToolFolders.hpp"
#include "Utilities/Util.hpp"

namespace fs = std::filesystem;

using namespace MMAP;

bool checkDirectories(bool debugOutput)
{
    if (!ToolFolders::createFolder("mmaps"))
        return false;

    return !debugOutput || ToolFolders::createFolder("meshes");
}

bool hasMapData(fs::path const& folder)
{
    std::vector<std::string> maps;
    std::vector<std::string> trees;
    return getDirContents(maps, (folder / "maps").string(), "*.map") == LISTFILE_OK && !maps.empty()
        && getDirContents(trees, (folder / "vmaps").string(), "*.vmtree") == LISTFILE_OK && !trees.empty();
}

void printUsage(char const* program)
{
    printf("Creates the mmaps from the folders maps and vmaps, tiles that are finished are kept.\n");
    printf("%s [map id] [options]\n", program);
    printf("   -i is the folder with maps and vmaps in it, mmaps is created in the folder of -o or beside them.\n");
    ToolFolders::printOptions();
    printf("   --threads <count>     : how many tiles are built at once, all cores if it is not given\n");
    printf("   --tile <x>,<y>        : only this tile of the map\n");
    printf("   --silent              : do not wait for a key at the end\n");
    printf("   --maxAngle <45-90>, --skipLiquid, --skipContinents, --skipJunkMaps, --skipBattlegrounds,\n");
    printf("   --bigBaseUnit, --debugOutput <true|false>, --offMeshInput <file>, --file <file>\n");
}

bool handleArgs(int argc, char** argv,
               int &mapnum,
               int &tileX,
               int &tileY,
               float &maxAngle,
               bool &skipLiquid,
               bool &skipContinents,
               bool &skipJunkMaps,
               bool &skipBattlegrounds,
               bool &debugOutput,
               bool &silent,
               bool &bigBaseUnit,
               char* &offMeshInputPath,
               char* &file,
               unsigned int& threads)
{
    char* param = NULL;
    for (int i = 1; i < argc; ++i)
    {
        if (ToolFolders::isFolderOption(argv[i]))
        {
            // read by main()
            ++i;
        }
        else if (strcmp(argv[i], "--maxAngle") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            float maxangle = static_cast<float>(atof(param));
            if (maxangle <= 90.f && maxangle >= 45.f)
                maxAngle = maxangle;
            else
                printf("invalid option for '--maxAngle', using default\n");
        }
        else if (strcmp(argv[i], "--threads") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;
            threads = static_cast<unsigned int>(std::max(0, atoi(param)));
        }
        else if (strcmp(argv[i], "--file") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;
            file = param;
        }
        else if (strcmp(argv[i], "--tile") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            char* stileX = strtok(param, ",");
            char* stileY = strtok(NULL, ",");
            int tilex = atoi(stileX);
            int tiley = atoi(stileY);

            if ((tilex > 0 && tilex < 64) || (tilex == 0 && strcmp(stileX, "0") == 0))
                tileX = tilex;
            if ((tiley > 0 && tiley < 64) || (tiley == 0 && strcmp(stileY, "0") == 0))
                tileY = tiley;

            if (tileX < 0 || tileY < 0)
            {
                printf("invalid tile coords.\n");
                return false;
            }
        }
        else if (strcmp(argv[i], "--skipLiquid") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            if (strcmp(param, "true") == 0)
                skipLiquid = true;
            else if (strcmp(param, "false") == 0)
                skipLiquid = false;
            else
                printf("invalid option for '--skipLiquid', using default\n");
        }
        else if (strcmp(argv[i], "--skipContinents") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            if (strcmp(param, "true") == 0)
                skipContinents = true;
            else if (strcmp(param, "false") == 0)
                skipContinents = false;
            else
                printf("invalid option for '--skipContinents', using default\n");
        }
        else if (strcmp(argv[i], "--skipJunkMaps") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            if (strcmp(param, "true") == 0)
                skipJunkMaps = true;
            else if (strcmp(param, "false") == 0)
                skipJunkMaps = false;
            else
                printf("invalid option for '--skipJunkMaps', using default\n");
        }
        else if (strcmp(argv[i], "--skipBattlegrounds") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            if (strcmp(param, "true") == 0)
                skipBattlegrounds = true;
            else if (strcmp(param, "false") == 0)
                skipBattlegrounds = false;
            else
                printf("invalid option for '--skipBattlegrounds', using default\n");
        }
        else if (strcmp(argv[i], "--debugOutput") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            if (strcmp(param, "true") == 0)
                debugOutput = true;
            else if (strcmp(param, "false") == 0)
                debugOutput = false;
            else
                printf("invalid option for '--debugOutput', using default true\n");
        }
        else if (strcmp(argv[i], "--silent") == 0)
        {
            silent = true;
        }
        else if (strcmp(argv[i], "--bigBaseUnit") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            if (strcmp(param, "true") == 0)
                bigBaseUnit = true;
            else if (strcmp(param, "false") == 0)
                bigBaseUnit = false;
            else
                printf("invalid option for '--bigBaseUnit', using default false\n");
        }
        else if (strcmp(argv[i], "--offMeshInput") == 0)
        {
            param = argv[++i];
            if (!param)
                return false;

            offMeshInputPath = param;
        }
        else
        {
            int map = atoi(argv[i]);
            if (map > 0 || (map == 0 && (strcmp(argv[i], "0") == 0)))
                mapnum = map;
            else
            {
                printf("invalid map id\n");
                return false;
            }
        }
    }

    return true;
}

int finish(const char* message, int returnValue)
{
    printf("%s", message);
    getchar(); // Wait for user input
    return returnValue;
}

int main(int argc, char** argv)
{
    unsigned int threads = std::thread::hardware_concurrency();
    int mapnum = -1;
    float maxAngle = -1.0f; // resolved from the detected client version below unless --maxAngle overrides it
    int tileX = -1, tileY = -1;
    bool skipLiquid = false,
         skipContinents = false,
         skipJunkMaps = true,
         skipBattlegrounds = false,
         debugOutput = false,
         silent = false,
         bigBaseUnit = false;
    char* offMeshInputPath = NULL;
    char* file = NULL;

    ToolFolders::Options folders;
    bool const validFolders = ToolFolders::readOptions(argc, argv, folders);
    if (folders.help)
    {
        printUsage(argv[0]);
        return 0;
    }

    bool validParam = validFolders && handleArgs(argc, argv, mapnum,
                                 tileX, tileY, maxAngle,
                                 skipLiquid, skipContinents, skipJunkMaps, skipBattlegrounds,
                                 debugOutput, silent, bigBaseUnit, offMeshInputPath, file, threads);

    if (!validParam)
        return silent ? -1 : finish("You have specified invalid parameters", -1);

    if (mapnum == -1 && debugOutput)
    {
        if (silent)
            return -2;

        printf("You have specifed debug output, but didn't specify a map to generate.\n");
        printf("This will generate debug output for ALL maps.\n");
        printf("Are you sure you want to continue? (y/n) ");
        if (getchar() != 'y')
            return 0;
    }

    // both are relative to the folder the tool was started in
    std::string offMeshInputFile;
    std::string meshFile;
    if (offMeshInputPath)
    {
        offMeshInputFile = fs::absolute(offMeshInputPath).string();
        offMeshInputPath = offMeshInputFile.data();
    }
    if (file)
    {
        meshFile = fs::absolute(file).string();
        file = meshFile.data();
    }

    ToolFolders::printTitle("mmaps_generator");
    auto const input = ToolFolders::findInput(folders, "maps and vmaps", hasMapData);
    if (!input)
    {
        printf("Run map_extractor, vmap_extractor and vmap_assembler first.\n");
        return silent ? -3 : finish("Press ENTER to close...", -3);
    }

    MMAP::dataFolder = *input;

    if (!ToolFolders::enterOutput(folders, *input))
        return silent ? -3 : finish("Press ENTER to close...", -3);

    if (!checkDirectories(debugOutput))
        return silent ? -3 : finish("Press ENTER to close...", -3);

    // Same file (and format) the live server's ".debug offmesh" command
    // appends GM-captured connections to (see MMapManager::
    // addRuntimeOffMeshConnection) - if it's sitting next to maps/vmaps,
    // bake it into this build automatically so those connections become a
    // permanent part of the real tiles instead of only existing as the
    // server's own temporary runtime-injected layer. Only defaults to this
    // when the file actually exists, so builds that never used the feature
    // see no behavior change and no extra noise. --offMeshInput still wins
    // if explicitly given.
    if (!offMeshInputPath)
    {
        static char const* const kDefaultOffMeshPath = "mmaps/offmesh_runtime.txt";
        if (FILE* f = fopen(kDefaultOffMeshPath, "r"))
        {
            fclose(f);
            offMeshInputPath = const_cast<char*>(kDefaultOffMeshPath);
            if (!silent)
                printf("Found %s - baking its off-mesh connections into every tile built (pass --offMeshInput to use a different file instead).\n", kDefaultOffMeshPath);
        }
    }

    auto const detectedVersion = MMAP::detectClientVersion(MMAP::mapsFolder());
    MMAP::MmapTuning const tuning = MMAP::getDefaultMmapTuning(
        detectedVersion.value_or(mpqlib::ClientVersion::WrathOfTheLichKing));
    if (!detectedVersion && !silent)
        printf("Warning: couldn't detect client version from maps/*.map, defaulting to WotLK tuning (maxAngle=%.1f)\n", tuning.maxWalkableAngle);
    if (maxAngle < 0.f)
        maxAngle = tuning.maxWalkableAngle;

    MapBuilder builder(maxAngle, skipLiquid, skipContinents, skipJunkMaps,
                       skipBattlegrounds, debugOutput, bigBaseUnit, offMeshInputPath,
                       tuning.smallWalkableHeight);

    auto startTime = Util::TimeNow();
    if (file)
        builder.buildMeshFromFile(file);
    else if (tileX > -1 && tileY > -1 && mapnum >= 0)
        builder.buildSingleTile(mapnum, tileX, tileY);
    else if (mapnum >= 0)
        builder.buildMap(uint32_t(mapnum));
    else
        builder.buildAllMaps(threads);

    if (!silent)
        printf("Finished. MMAPS were built in %I64d ms!\n", Util::GetTimeDifferenceToNow(startTime));
    return 0;
}
