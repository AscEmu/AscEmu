/*
 * AscEmu Framework based on ArcEmu MMORPG Server
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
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

#define _CRT_SECURE_NO_DEPRECATE

#include "ADTFile.hpp"
#include "WDTFile.hpp"
#include "mpqlib/CascStorage.hpp"
#include "mpqlib/ClientArchiveData.hpp"
#include "mpqlib/ClientDb2Layouts.hpp"
#include "mpqlib/ClientVersion.hpp"
#include "mpqlib/DBCFile.hpp"
#include "mpqlib/Db2File.hpp"
#include "mpqlib/MPQFile.hpp"
#include "wmo.h"
#include "vmapexport.h"
#include "ClientDataVersion.hpp"
#include "ToolFolders.hpp"
#include "Progress.hpp"
#include "ParallelFor.hpp"
#include "OutputFiles.hpp"

#ifdef WIN32
    #include <sys/stat.h>
    #include <direct.h>
    #define mkdir _mkdir
#else
    #include <sys/stat.h>
#endif

#undef min
#undef max

#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <charconv>
#include <cstddef>
#include <optional>
#include <unordered_map>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string_view>
#include <vector>

#define MPQ_BLOCK_SIZE 0x1000

namespace fs = std::filesystem;
using mpqlib::ClientVersion;

// Single implicit archive chain (Classic/TBC/WotLK) covering everything this
// tool reads, or the world-data half of the two-chain split (Cata/Mop) - see
// LocaleMpq below and IsLegacyVmapArchiveLayout().
std::unique_ptr<mpqlib::MpqPatchChain> WorldMpq;
// Only populated for Cata/Mop: locale-specific data (LiquidType.dbc,
// Map.dbc, GameObjectDisplayInfo.dbc) live in a separate archive chain from
// WorldMpq's world/model/WMO binary data on those clients.
std::unique_ptr<mpqlib::MpqPatchChain> LocaleMpq;
// The CASC storage of a 6.x or later client; WorldMpq/LocaleMpq stay empty then.
std::unique_ptr<mpqlib::CascStorage> gCascStorage;

ClientVersion gClientVersion = ClientVersion::WrathOfTheLichKing;

bool IsLegacyVmapArchiveLayout()
{
    return gClientVersion == ClientVersion::Vanilla || gClientVersion == ClientVersion::BurningCrusade
        || gClientVersion == ClientVersion::WrathOfTheLichKing;
}

bool IsPreWotLKModelFormat()
{
    return gClientVersion == ClientVersion::Vanilla || gClientVersion == ClientVersion::BurningCrusade;
}

bool IsCascClient()
{
    return mpqlib::isCascClient(gClientVersion);
}

std::string FileDataIdName(uint32_t fileDataId)
{
    char name[32];
    snprintf(name, sizeof(name), "FILE%08X.xxx", fileDataId);
    return name;
}

std::optional<uint32_t> FileDataIdFromName(std::string_view name)
{
    // FILE + 8 hex digits + .xxx
    if (name.size() != 16 || !name.starts_with("FILE") || !name.ends_with(".xxx"))
        return std::nullopt;

    uint32_t fileDataId = 0;
    auto const [end, ec] = std::from_chars(name.data() + 4, name.data() + 12, fileDataId, 16);
    if (ec != std::errc() || end != name.data() + 12)
        return std::nullopt;
    return fileDataId;
}

std::unique_ptr<MPQFile> OpenWorldFile(std::string const& fileName, bool warnNoExist)
{
    if (!gCascStorage)
    {
        auto file = std::make_unique<MPQFile>(*WorldMpq, fileName.c_str(), false);
        if (warnNoExist && file->isEof())
            Progress::message("Can't open %s!\n", fileName.c_str());
        return file;
    }

    std::optional<std::vector<std::byte>> bytes;
    if (auto const fileDataId = FileDataIdFromName(fileName))
        bytes = gCascStorage->readFile(*fileDataId);
    else
        bytes = gCascStorage->readFile(fileName);

    if (!bytes)
    {
        if (warnNoExist)
            Progress::message("Can't open %s!\n", fileName.c_str());
        return std::make_unique<MPQFile>(std::vector<std::byte>{}, fileName.c_str());
    }

    return std::make_unique<MPQFile>(std::move(*bytes), fileName.c_str());
}

namespace
{
    mpqlib::MpqPatchChain& DbcChain()
    {
        return IsLegacyVmapArchiveLayout() ? *WorldMpq : *LocaleMpq;
    }
}

struct map_id
{
    char name[64];
    uint32_t id;
    uint32_t wdtFileDataId;     // 8.1 and later name the WDT in the map table
};

std::vector<map_id> map_ids;
uint16_t* LiqType = nullptr;
char output_path[128] = ".";
char input_path[1024] = ".";
bool hasTargetBuildParam = false;
bool preciseVectorData = false;

const char* szWorkDirWmo = "./Buildings";
const char* szRawVMAPMagic = ClientData::VMAP_RAW_MAGIC;

// Only meaningful for Cata+: which incremental wow-update patch build to
// extract up to. The base MPQ set, build-number list, and DBC-folder/
// base-set cutoff builds all now live in mpqlib::ClientArchiveData, shared
// with map_extractor and creature_data. This tool gets
// mpqlib::modelAndVmapArchiveList() - it reads model/WMO geometry
// (map_extractor's own list doesn't need Mop's model.MPQ), and this file's
// per-expansion cutoff split was already correct (map_extractor used a
// single Cata-only cutoff pair for both expansions until this consolidation
// adopted this file's values as the canonical ones).
uint32_t CONF_TargetBuild = 0;

std::vector<std::string> const& GetTargetMpqList() { return mpqlib::modelAndVmapArchiveList(gClientVersion); }
std::vector<uint32_t> const& GetTargetBuildList() { return mpqlib::incrementalPatchBuilds(gClientVersion); }
uint32_t GetLastDbcInDataBuild() { return mpqlib::lastDbcInDataBuild(gClientVersion); }
uint32_t GetNewBaseSetBuild() { return mpqlib::newBaseSetBuild(gClientVersion); }

bool FileExists(const char* file)
{
    if (FILE* n = fopen(file, "rb"))
    {
        fclose(n);
        return true;
    }
    return false;
}

void strToLower(char* str)
{
    while (*str)
    {
        *str = static_cast<char>(std::tolower(static_cast<unsigned char>(*str)));
        ++str;
    }
}

void ReadLiquidTypeTableDBC()
{

    // Mop's LiquidType.dbc read intentionally bypasses LocaleMpq (which
    // LoadLocaleMPQFile builds with the full locale+update+Cache patch
    // stack for everything else) in favor of a bare, unpatched misc.MPQ -
    // this is vmap_extractor's own pre-existing quirk (map_extractor's
    // already-unified Mop path reads LiquidType.dbc through its LocaleMpq
    // equivalent instead), preserved exactly rather than "fixed" here.
    std::unique_ptr<mpqlib::MpqPatchChain> mopLocaleOnly;
    mpqlib::MpqPatchChain* chain = &DbcChain();
    if (gClientVersion == ClientVersion::MistsOfPandaria)
    {
        char localMpq[2048];
        snprintf(localMpq, sizeof(localMpq), "%smisc.MPQ", input_path);
        mopLocaleOnly = std::make_unique<mpqlib::MpqPatchChain>(localMpq);
        if (!mopLocaleOnly->isOpen())
            exit(1);
        chain = mopLocaleOnly.get();
    }

    DBCFile dbc(*chain, "DBFilesClient\\LiquidType.dbc");
    if (!dbc.open())
    {
        printf("Fatal error: Invalid LiquidType.dbc file format!\n");
        exit(1);
    }

    size_t liqTypeCount = dbc.getRowCount();
    size_t liqTypeMaxId = dbc.getMaxId();
    LiqType = new uint16_t[liqTypeMaxId + 1];
    memset(LiqType, 0xff, (liqTypeMaxId + 1) * sizeof(uint16_t));

    for (uint32_t x = 0; x < liqTypeCount; ++x)
        LiqType[dbc.getRow(x).getUInt(0)] = static_cast<uint16_t>(dbc.getRow(x).getUInt(3));

    printf("  %-10s %u\n", "Liquids", static_cast<uint32_t>(liqTypeCount));
}

// Minimal single-'*' suffix matcher, replacing StormLib's SFileFindFirstFile/
// SFileFindNextFile - this tool only ever searches for a plain "*.wmo" suffix.
namespace
{
    bool CaseInsensitiveEquals(std::string_view a, std::string_view b)
    {
        if (a.size() != b.size())
            return false;

        return std::equal(a.begin(), a.end(), b.begin(), [](char x, char y)
        {
            return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
        });
    }

    bool MatchesSimplePattern(std::string_view name, std::string_view pattern)
    {
        size_t const star = pattern.find('*');
        if (star == std::string_view::npos)
            return CaseInsensitiveEquals(name, pattern);

        std::string_view const prefix = pattern.substr(0, star);
        std::string_view const suffix = pattern.substr(star + 1);

        if (name.size() < prefix.size() + suffix.size())
            return false;

        return CaseInsensitiveEquals(name.substr(0, prefix.size()), prefix) &&
            CaseInsensitiveEquals(name.substr(name.size() - suffix.size()), suffix);
    }
}

bool ExtractWmo()
{
    bool success = true;

    auto const files = WorldMpq->listFiles();
    Progress progress("Finding buildings", files.size());
    for (std::string const& name : files)
    {
        progress.step();
        if (!MatchesSimplePattern(name, "*.wmo"))
            continue;

        std::string str = name;
        success = ExtractSingleWmo(str);
        if (!success)
            break;
    }

    return success;
}

bool ExtractSingleWmo(std::string& fname)
{
    // Copy files from archive

    char szLocalFile[1024];
    const char* plain_name = getPlainName(fname.c_str());
    sprintf(szLocalFile, "%s/%s", szWorkDirWmo, plain_name);
    // only the file name, as the map object instances (ADTFile, WDTFile) and ExtractSingleModel spell it: on the
    // whole path fixNameCase does not see a file data id name (FILE<id>.xxx) and folds it to File<id>.xxx, which
    // the instances, the game object model list and the assembler then do not find on a case sensitive file system
    char* localName = szLocalFile + strlen(szLocalFile) - strlen(plain_name);
    fixNameCase(localName, strlen(localName));

    if (findOutput(szLocalFile))
        return true;

    int p = 0;
    // Select root wmo files
    char const* rchr = strrchr(plain_name, '_');
    if (rchr != NULL)
    {
        char cpy[4];
        memcpy(cpy, rchr, 4);
        for (int i = 0; i < 4; ++i)
        {
            int m = cpy[i];
            if (isdigit(m))
                p++;
        }
    }

    if (p == 3)
        return true;

    // The ADT tiles run in parallel and share their map objects: one
    // extraction per output file at a time, a second caller finds the file.
    std::lock_guard<std::mutex> lock(LockForModelOutput(szLocalFile));
    if (findOutput(szLocalFile))
        return true;

    bool file_ok = true;
    WMORoot froot(fname);
    if (!froot.open())
    {
        Progress::message("Couldn't open RootWmo!!!\n");
        return true;
    }
    FILE* output = fopen(szLocalFile, "wb");
    if (!output)
    {
        Progress::message("couldn't open %s for writing!\n", szLocalFile);
        return false;
    }
    froot.convertToVMapRootWmo(output);
    int Wmo_nVertices = 0;
    uint32_t groupsWritten = 0;
    if (froot.m_numGroups != 0)
    {
        // 7.x and later list the group files by file data id, before that they follow the root's name
        bool const groupsByFileDataId = !froot.m_groupFileDataIds.empty();
        uint32_t const groupCount = groupsByFileDataId ? static_cast<uint32_t>(froot.m_groupFileDataIds.size()) : froot.m_numGroups;
        for (uint32_t i = 0; i < groupCount; ++i)
        {
            std::string s;
            if (groupsByFileDataId)
                s = FileDataIdName(froot.m_groupFileDataIds[i]);
            else
            {
                char temp[1024];
                strncpy(temp, fname.c_str(), 1024);
                temp[fname.length() - 4] = 0;
                char groupFileName[1024];
                sprintf(groupFileName, "%s_%03u.wmo", temp, i);
                s = groupFileName;
            }

            WMOGroup fgroup(s);
            if (!fgroup.open())
            {
                Progress::message("Could not open all Group file for: %s\n", plain_name);
                file_ok = false;
                break;
            }

            // the CASC clients mark the groups the player never reaches
            if (IsCascClient() && fgroup.shouldSkip(froot))
                continue;

            Wmo_nVertices += fgroup.convertToVMapGroupWmo(output, &froot, preciseVectorData);
            ++groupsWritten;
        }
    }

    fseek(output, 8, SEEK_SET); // store the correct no of vertices
    fwrite(&Wmo_nVertices, sizeof(int), 1, output);
    // and the number of groups actually written
    fwrite(&groupsWritten, sizeof(uint32_t), 1, output);
    fclose(output);

    // Delete the extracted file in the case of an error
    if (!file_ok)
        remove(szLocalFile);
    else
        addOutput(szLocalFile, Wmo_nVertices);
    return true;
}

namespace
{
    // A single discovered ADT tile, ready for the heavy ADTFile::init() work
    // (MPQ decompression, model/wmo extraction, dir_bin writes) to run on
    // any worker thread - discovery itself (WDT.getMap()) stays sequential
    // since it isn't the expensive part and there's no need to make it safe
    // for concurrent use.
    struct AdtTileWorkItem
    {
        uint32_t mapId = 0;
        int x = 0;
        int y = 0;
        WDTFile* map = nullptr;
    };
}

// The map table of a CASC client: directory names and, from 8.1 on, the WDT file data ids.
bool ReadMapTableFromCasc()
{
    auto const layouts = mpqlib::clientDb2LayoutsFor(gClientVersion);
    if (!layouts)
    {
        printf("FATAL ERROR: No map table layout is known for %.*s.\n",
            static_cast<int>(mpqlib::getClientVersionName(gClientVersion).size()), mpqlib::getClientVersionName(gClientVersion).data());
        return false;
    }

    mpqlib::MapTableColumns const& columns = layouts->map;
    std::optional<std::vector<std::byte>> bytes;
    if (columns.table.fileDataId != 0)
        bytes = gCascStorage->readFile(columns.table.fileDataId);
    else
        bytes = gCascStorage->readFile(columns.table.fileName);
    if (!bytes)
    {
        printf("FATAL ERROR: Map table not found in the client.\n");
        return false;
    }

    std::string error;
    auto table = mpqlib::Db2File::load(std::move(*bytes), error);
    if (!table)
    {
        printf("FATAL ERROR: cannot read the map table: %s\n", error.c_str());
        return false;
    }

    if (columns.table.layoutHash != 0 && table->layoutHash() != columns.table.layoutHash)
        printf("Warning: the map table has layout 0x%08X, the column indices were taken from layout 0x%08X\n", table->layoutHash(), columns.table.layoutHash);

    std::unordered_map<uint32_t, size_t> indexById;
    for (uint32_t i = 0; i < table->recordCount(); ++i)
    {
        if (!table->isReadable(i))
            continue;

        auto const record = table->record(i);
        std::string_view const directory = record.getString(columns.directory);
        if (directory.empty() || directory.size() >= sizeof(map_id::name))
            continue;

        map_id map{};
        map.id = record.id();
        memcpy(map.name, directory.data(), directory.size());
        map.name[directory.size()] = '\0';
        if (columns.wdtFileDataId >= 0)
            map.wdtFileDataId = record.getUInt32(static_cast<uint32_t>(columns.wdtFileDataId));

        indexById[map.id] = map_ids.size();
        map_ids.push_back(map);
    }

    // rows that only rename another row's id share its files
    for (mpqlib::Db2File::Copy const& copy : table->copies())
    {
        auto const it = indexById.find(copy.sourceId);
        if (it == indexById.end())
            continue;

        map_id map = map_ids[it->second];
        map.id = copy.newId;
        map_ids.push_back(map);
    }

    return true;
}

void ParsMapFiles()
{
    char fn[512];
    char id[10];

    // all maps first, only then the number of tiles is known
    std::string const dirName = std::string(szWorkDirWmo) + "/dir_bin";
    FILE* const dirFile = fopen(dirName.c_str(), "ab");
    if (!dirFile)
    {
        printf("Can't create %s\n", dirName.c_str());
        return;
    }

    std::vector<std::unique_ptr<WDTFile>> maps;
    std::vector<AdtTileWorkItem> tiles;
    size_t mapsWithoutFiles = 0;
    {
        Progress progress("Reading maps", map_ids.size());
        for (map_id const& map : map_ids)
        {
            sprintf(id, "%04u", map.id);
            sprintf(fn, "World\\Maps\\%s\\%s.wdt", map.name, map.name);
            std::unique_ptr<WDTFile> WDT = map.wdtFileDataId != 0
                ? std::make_unique<WDTFile>(map.wdtFileDataId, std::string(map.name))
                : std::make_unique<WDTFile>(std::string(fn), std::string(map.name));
            std::string mapPlacements;
            if (WDT->init(id, map.id, mapPlacements))
            {
                for (int x = 0; x < 64; ++x)
                    for (int y = 0; y < 64; ++y)
                        if (WDT->hasTile(x, y))
                            tiles.push_back({ map.id, x, y, WDT.get() });
                fwrite(mapPlacements.data(), 1, mapPlacements.size(), dirFile);
                maps.push_back(std::move(WDT));
            }
            else
            {
                ++mapsWithoutFiles;
            }
            progress.step();
        }
    }

    // ships, test maps and maps that were never finished are in the map table only
    printf("  %-10s %zu, %zu more are only a name in this game\n", "Maps", maps.size(), mapsWithoutFiles);

    Progress progress("Buildings and trees", tiles.size());
    // The placements are written in the order of the tiles, so the file is the same in every run.
    std::vector<std::optional<std::string>> placements(tiles.size());
    size_t nextTile = 0;
    std::mutex placementMutex;
    parallelFor(tiles.size(), [&](size_t index)
    {
        AdtTileWorkItem const& item = tiles[index];
        std::string tilePlacements;
        {
            std::unique_ptr<ADTFile> const adt(item.map->getMap(item.x, item.y));
            if (adt)
                adt->init(item.mapId, item.x, item.y, tilePlacements);
        }

        {
            std::lock_guard<std::mutex> const lock(placementMutex);
            placements[index] = std::move(tilePlacements);
            for (; nextTile < placements.size() && placements[nextTile]; ++nextTile)
            {
                fwrite(placements[nextTile]->data(), 1, placements[nextTile]->size(), dirFile);
                placements[nextTile] = std::string();
            }
        }
        progress.step();
    });

    if (fclose(dirFile) != 0)
        Progress::message("The list of placements can't be written, is the drive full?\n");
}

// --- Legacy (Classic/TBC/WotLK) MPQ discovery: fixed per-version archive
// lists plus a disk probe for numbered patch levels ---

namespace
{
    bool scan_patches(char* scanmatch, std::vector<std::string>& pArchiveNames)
    {
        char path[2048];

        for (int i = 1; i <= 99; i++)
        {
            if (i != 1)
                sprintf(path, "%s-%d.MPQ", scanmatch, i);
            else
                sprintf(path, "%s.MPQ", scanmatch);

#ifdef __linux__
            if (FILE* h = fopen64(path, "rb"))
#else
            if (FILE* h = fopen(path, "rb"))
#endif
            {
                fclose(h);
                pArchiveNames.push_back(path);
            }
        }

        return true;
    }

    bool fillLegacyArchiveNameVector(std::vector<std::string>& pArchiveNames)
    {
        printf("\nGame path: %s\n", input_path);

        char path[2048];
        std::string in_path(input_path);

        std::vector<std::string> locales;

        if (gClientVersion != ClientVersion::Vanilla)
        {
            // Was a local, incomplete (12-entry) copy of this locale list -
            // missing ptBR/ptPT/itIT compared to mpqlib::kLocales.
            std::vector<std::string> const searchLocales(mpqlib::kLocales.begin(), mpqlib::kLocales.end());

            for (std::string const& locale : searchLocales)
            {
                std::string localePath = in_path + locale;
                struct stat status;
                if (stat(localePath.c_str(), &status))
                    continue;
                if ((status.st_mode & S_IFDIR) == 0)
                    continue;
                printf("Found locale '%s'\n", locale.c_str());
                locales.push_back(locale);
            }
            printf("\n");

            printf("Adding data files from locale directories.\n");
            for (std::string const& locale : locales)
            {
                if (gClientVersion == ClientVersion::BurningCrusade)
                {
                    pArchiveNames.push_back(in_path + locale + "/patch-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/patch-" + locale + "-2.MPQ");
                    pArchiveNames.push_back(in_path + locale + "/locale-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/speech-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/expansion-locale-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/expansion-speech-" + locale + ".MPQ");
                }
                else // WrathOfTheLichKing
                {
                    pArchiveNames.push_back(in_path + locale + "/patch-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/patch-" + locale + "-2.MPQ");
                    pArchiveNames.push_back(in_path + locale + "/patch-" + locale + "-3.MPQ");
                    pArchiveNames.push_back(in_path + locale + "/locale-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/speech-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/expansion-locale-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/expansion-speech-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/lichking-locale-" + locale + ".MPQ");
                    pArchiveNames.push_back(in_path + locale + "/lichking-speech-" + locale + ".MPQ");
                }
            }
        }

        if (gClientVersion == ClientVersion::Vanilla)
        {
            pArchiveNames.push_back(input_path + std::string("patch.MPQ"));
            pArchiveNames.push_back(input_path + std::string("patch-2.MPQ"));
            pArchiveNames.push_back(input_path + std::string("wmo.MPQ"));
            pArchiveNames.push_back(input_path + std::string("texture.MPQ"));
            pArchiveNames.push_back(input_path + std::string("terrain.MPQ"));
            pArchiveNames.push_back(input_path + std::string("speech.MPQ"));
            pArchiveNames.push_back(input_path + std::string("sound.MPQ"));
            pArchiveNames.push_back(input_path + std::string("model.MPQ"));
            pArchiveNames.push_back(input_path + std::string("misc.MPQ"));
            pArchiveNames.push_back(input_path + std::string("dbc.MPQ"));
            pArchiveNames.push_back(input_path + std::string("base.MPQ"));
        }
        else if (gClientVersion == ClientVersion::BurningCrusade)
        {
            pArchiveNames.push_back(input_path + std::string("patch.MPQ"));
            pArchiveNames.push_back(input_path + std::string("patch-2.MPQ"));
            pArchiveNames.push_back(input_path + std::string("expansion.MPQ"));
            pArchiveNames.push_back(input_path + std::string("common.MPQ"));
        }
        else // WrathOfTheLichKing
        {
            pArchiveNames.push_back(input_path + std::string("patch.MPQ"));
            pArchiveNames.push_back(input_path + std::string("patch-2.MPQ"));
            pArchiveNames.push_back(input_path + std::string("patch-3.MPQ"));
            pArchiveNames.push_back(input_path + std::string("expansion.MPQ"));
            pArchiveNames.push_back(input_path + std::string("lichking.MPQ"));
            pArchiveNames.push_back(input_path + std::string("common.MPQ"));
            pArchiveNames.push_back(input_path + std::string("common-2.MPQ"));
        }

        printf("Scanning patch levels from data directory.\n");
        sprintf(path, "%spatch", input_path);
        if (!scan_patches(path, pArchiveNames))
            return false;

        if (gClientVersion == ClientVersion::Vanilla)
        {
            printf("\n");
        }
        else
        {
            printf("Scanning patch levels from locale directories.\n");
            bool foundOne = false;
            for (std::string const& locale : locales)
            {
                printf("Locale: %s\n", locale.c_str());
                sprintf(path, "%s%s/patch-%s", input_path, locale.c_str(), locale.c_str());
                if (scan_patches(path, pArchiveNames))
                    foundOne = true;
            }

            printf("\n");

            if (!foundOne)
            {
                printf("No locale found\n");
                return false;
            }
        }

        return true;
    }
}

// --- Cata+ MPQ discovery: incremental wow-update patch chains ---

// Note: StormLib's SFileOpenPatchArchive() took a "path prefix" that remaps
// files stored under a locale subfolder inside a shared patch archive so
// they become addressable by their bare name. mpqlib has no equivalent -
// only relevant for archives at/below GetLastDbcInDataBuild(), a build from
// years before Cata/Mop ever shipped, so in practice every archive this
// tool actually opens today never needs it.
bool LoadModernLocaleMPQFile(int locale)
{
    char buff[2048];

    if (gClientVersion != ClientVersion::MistsOfPandaria)
    {
        snprintf(buff, sizeof(buff), "%s%s/locale-%s.MPQ", input_path, mpqlib::kLocales[locale], mpqlib::kLocales[locale]);
        LocaleMpq = std::make_unique<mpqlib::MpqPatchChain>(buff);
        if (!LocaleMpq->isOpen())
        {
            LocaleMpq.reset();
            return false;
        }

        printf("Loading %s locale MPQs\n", mpqlib::kLocales[locale]);
        for (uint32_t patchBuild : GetTargetBuildList())
        {
            if (patchBuild > CONF_TargetBuild)
                break;
            if (CONF_TargetBuild >= GetNewBaseSetBuild() && patchBuild < GetNewBaseSetBuild())
                continue;

            if (patchBuild > GetLastDbcInDataBuild())
                snprintf(buff, sizeof(buff), "%s%s/wow-update-%s-%u.MPQ", input_path, mpqlib::kLocales[locale], mpqlib::kLocales[locale], patchBuild);
            else
                snprintf(buff, sizeof(buff), "%swow-update-%u.MPQ", input_path, patchBuild);

            LocaleMpq->addPatch(buff);
        }

        printf("\n");
        return true;
    }

    snprintf(buff, sizeof(buff), "%smisc.MPQ", input_path);
    LocaleMpq = std::make_unique<mpqlib::MpqPatchChain>(buff);
    if (!LocaleMpq->isOpen())
    {
        LocaleMpq.reset();
        return false;
    }

    snprintf(buff, sizeof(buff), "%s%s/locale-%s.MPQ", input_path, mpqlib::kLocales[locale], mpqlib::kLocales[locale]);
    if (!LocaleMpq->addPatch(buff))
    {
        LocaleMpq.reset();
        return false;
    }

    printf("Loading %s locale MPQs\n", mpqlib::kLocales[locale]);

    for (uint32_t patchBuild : GetTargetBuildList())
    {
        if (patchBuild > CONF_TargetBuild)
            break;
        snprintf(buff, sizeof(buff), "%swow-update-base-%u.MPQ", input_path, patchBuild);
        if (!LocaleMpq->addPatch(buff))
            printf("Not found %s\n", buff);
        else
            printf("Loaded %s\n", buff);
    }

    for (uint32_t patchBuild : GetTargetBuildList())
    {
        if (patchBuild > CONF_TargetBuild)
            break;
        snprintf(buff, sizeof(buff), "%s%s/wow-update-%s-%u.MPQ", input_path, mpqlib::kLocales[locale], mpqlib::kLocales[locale], patchBuild);
        if (LocaleMpq->addPatch(buff))
            printf("Loaded %s\n", buff);
    }

    for (uint32_t patchBuild : GetTargetBuildList())
    {
        if (patchBuild > CONF_TargetBuild)
            break;
        snprintf(buff, sizeof(buff), "%sCache/patch-base-%u.MPQ", input_path, patchBuild);
        if (LocaleMpq->addPatch(buff))
            printf("Loaded %s\n", buff);
    }

    for (uint32_t patchBuild : GetTargetBuildList())
    {
        if (patchBuild > CONF_TargetBuild)
            break;
        snprintf(buff, sizeof(buff), "%sCache/%s/patch-%s-%u.MPQ", input_path, mpqlib::kLocales[locale], mpqlib::kLocales[locale], patchBuild);
        if (LocaleMpq->addPatch(buff))
            printf("Loaded %s\n", buff);
    }

    printf("\n");
    return true;
}

void LoadModernCommonMPQFiles(uint32_t build)
{
    char filename[2048];
    snprintf(filename, sizeof(filename), "%sworld.MPQ", input_path);
    printf("Loading common MPQ files\n");
    WorldMpq = std::make_unique<mpqlib::MpqPatchChain>(filename);
    if (!WorldMpq->isOpen())
    {
        printf("Cannot open archive %s\n", filename);
        WorldMpq.reset();
        return;
    }

    std::vector<std::string> const& mpqList = GetTargetMpqList();
    for (size_t i = 1; i < mpqList.size(); ++i)
    {
        if (build < 15211 && mpqList[i] == "world2.MPQ")   // 4.3.2 and higher MPQ
            continue;

        snprintf(filename, sizeof(filename), "%s%s", input_path, mpqList[i].c_str());
        if (!WorldMpq->addPatch(filename))
            printf("Not found %s\n", filename);
        else
            printf("Loaded %s\n", filename);
    }

    for (uint32_t patchBuild : GetTargetBuildList())
    {
        if (patchBuild > CONF_TargetBuild)
            break;
        if (CONF_TargetBuild >= GetNewBaseSetBuild() && patchBuild < GetNewBaseSetBuild())
            continue;

        if (patchBuild > GetLastDbcInDataBuild())
            snprintf(filename, sizeof(filename), "%swow-update-base-%u.MPQ", input_path, patchBuild);
        else
            snprintf(filename, sizeof(filename), "%swow-update-%u.MPQ", input_path, patchBuild);

        if (!WorldMpq->addPatch(filename))
        {
            printf("Not found %s\n", filename);
            continue;
        }

        printf("Loaded %s\n", filename);
    }

    // Hotfix cache archives can update/add WDT, ADT, WMO and model data just
    // like they update DBC data (LoadModernLocaleMPQFile already loads these
    // for LocaleMpq) - without them, content delivered purely via a cache
    // patch (e.g. late-Mop zones such as HawaiiMainLand/Isle of Thunder) has
    // no WDT to convert at all.
    for (uint32_t patchBuild : GetTargetBuildList())
    {
        if (patchBuild > CONF_TargetBuild)
            break;

        snprintf(filename, sizeof(filename), "%sCache/patch-base-%u.MPQ", input_path, patchBuild);

        if (!WorldMpq->addPatch(filename))
        {
            printf("Not found %s\n", filename);
            continue;
        }

        printf("Loaded %s\n", filename);
    }

    printf("\n");
}

bool processArgv(int argc, char** argv, const char* versionString)
{
    bool result = true;
    preciseVectorData = false;

    for (int i = 1; i < argc; ++i)
    {
        if (strcmp("-s", argv[i]) == 0)
        {
            preciseVectorData = false;
        }
        else if (ToolFolders::isFolderOption(argv[i]) || strcmp("-d", argv[i]) == 0)
        {
            // read by main()
            ++i;
        }
        else if (strcmp("-l", argv[i]) == 0)
        {
            preciseVectorData = true;
        }
        else if (strcmp("-b", argv[i]) == 0)
        {
            if (i + 1 < argc)
            {
                CONF_TargetBuild = atoi(argv[i++ + 1]);
                hasTargetBuildParam = true;
            }
            else
                result = false;
        }
        else
        {
            result = false;
            break;
        }
    }

    if (!result)
    {
        printf("Extract %s.\n", versionString);
        printf("%s [-s][-l][-i <folder>][-o <folder>][-b <build>]\n", argv[0]);
        printf("Writes the folder Buildings, vmap_assembler creates the vmaps from it.\n");
        printf("   -s                    : (default) small size (data size optimization), ~500MB less vmap data.\n");
        printf("   -l                    : large size, ~500MB more vmap data. (might contain more details)\n");
        printf("   -b <build>            : target build (Cata+ only, default %u)\n", CONF_TargetBuild);
        printf("   -d <folder>           : the Data folder of the client, can be used in place of -i\n");
        ToolFolders::printOptions();
    }

    return result;
}

// The spawn list in Buildings is appended to and existing models are kept, so every run starts with an empty folder.
bool prepareWorkFolder()
{
    fs::path const folder = szWorkDirWmo;
    std::error_code error;

    if (fs::exists(folder, error) && !fs::is_empty(folder, error))
    {
        // only a folder this tool has made is removed
        if (!fs::exists(folder / ClientData::VERSION_FILE, error) && !fs::exists(folder / "dir_bin", error))
        {
            printf("The folder Buildings exists and is not from this tool. Move it away or use -o with another folder.\n");
            return false;
        }

        ToolFolders::printInfo("Note", "the Buildings folder of an earlier run is replaced");
        fs::remove_all(folder, error);
        if (error)
        {
            printf("It can't be removed: %s\n", error.message().c_str());
            return false;
        }
    }

    return ToolFolders::createFolder(folder) && ClientData::writeVersionFile(folder);
}

int main(int argc, char** argv)
{
    bool success = true;
    std::string const versionText = "version " + std::to_string(CLIENT_DATA_VERSION);
    const char* versionString = versionText.c_str();

    ToolFolders::Options folders;
    if (!ToolFolders::readOptions(argc, argv, folders))
        return 1;

    CONF_TargetBuild = 15595;
    if (!processArgv(argc, argv, versionString) || folders.help)
        return folders.help ? 0 : 1;

    // -d names the Data folder, the client is the folder above it
    for (int i = 1; i + 1 < argc && folders.input.empty(); ++i)
    {
        if (strcmp("-d", argv[i]) == 0)
        {
            std::error_code error;
            fs::path const dataFolder = fs::absolute(argv[i + 1], error) / "";
            folders.input = dataFolder.lexically_normal().parent_path().parent_path();
        }
    }

    fs::path const startFolder = fs::current_path();
    std::optional<ClientVersion> detected;
    ToolFolders::printTitle("vmap_extractor");
    auto const client = ToolFolders::findInput(folders, "the client", [&detected](fs::path const& folder)
    {
        detected = mpqlib::detectClientVersion(folder);
        return detected.has_value();
    });
    if (!client)
    {
        printf("The client folder is the one with .build.info and Data (WoD and later) or with wow.exe (up to Mop).\n");
        return 1;
    }

    gClientVersion = *detected;
    if (!hasTargetBuildParam && gClientVersion == ClientVersion::MistsOfPandaria)
        CONF_TargetBuild = 18273;

    std::string const dataFolder = (*client / "Data" / "").string();
    if (dataFolder.size() >= sizeof(input_path))
    {
        printf("The path of the client folder is too long.\n");
        return 1;
    }
    strcpy(input_path, dataFolder.c_str());

    if (!ToolFolders::enterOutput(folders, startFolder) || !prepareWorkFolder())
        return 1;

    ToolFolders::printInfo("Game", std::string(mpqlib::getClientVersionName(gClientVersion)) + ", build " + std::to_string(mpqlib::getDetectedBuildNumber()));

    if (IsCascClient())
    {
        // the CASC storage lives in the client root, where the client was detected
        gCascStorage = mpqlib::CascStorage::open(*client, mpqlib::getDetectedProduct(), mpqlib::kCascLocaleNone);
        if (!gCascStorage)
            return 1;

        if (!success || !ReadMapTableFromCasc())
            return 1;

        ParsMapFiles();
        map_ids.clear();
        // Extract models, listed in GameObjectDisplayInfo
        ExtractGameobjectModels();
        gCascStorage.reset();

        printf("Done\n");
        return 0;
    }

    if (IsLegacyVmapArchiveLayout())
    {
        // prepare archive name list. The first archive that successfully
        // opens becomes the chain's base, every one after it is added as a
        // patch - mirrors the old flat ArchiveSet's "just skip archives
        // that don't exist" behavior, since a failed base open tears the
        // chain back down so the next candidate can retry as a fresh base.
        std::vector<std::string> archiveNames;
        fillLegacyArchiveNameVector(archiveNames);
        for (std::string const& archiveName : archiveNames)
        {
            if (!WorldMpq)
            {
                WorldMpq = std::make_unique<mpqlib::MpqPatchChain>(archiveName);
                if (!WorldMpq->isOpen())
                    WorldMpq.reset();
            }
            else
            {
                WorldMpq->addPatch(archiveName);
            }
        }

        if (!WorldMpq)
        {
            printf("FATAL ERROR: None MPQ archive found by path '%s'. Use -i option with the client folder.\n", input_path);
            return 1;
        }
    }
    else
    {
        LoadModernCommonMPQFiles(CONF_TargetBuild);

        for (int i = 0; i < static_cast<int>(mpqlib::kLocales.size()); ++i)
        {
            if (!LoadModernLocaleMPQFile(i))
                continue;

            printf("Detected and using locale: %s\n", mpqlib::kLocales[i]);
            break;
        }

        if (!WorldMpq || !LocaleMpq)
        {
            printf("FATAL ERROR: None MPQ archive found by path '%s'. Use -i option with the client folder.\n", input_path);
            return 1;
        }
    }

    ReadLiquidTypeTableDBC();

    // extract data
    if (success)
        success = ExtractWmo();

    // map.dbc
    if (success)
    {
        DBCFile dbc(DbcChain(), "DBFilesClient\\Map.dbc");
        if (!dbc.open())
        {
            printf("FATAL ERROR: Map.dbc not found in data file.\n");
            return 1;
        }

        size_t map_count = dbc.getRowCount();
        map_ids.resize(map_count);
        for (size_t x = 0; x < map_count; ++x)
        {
            map_ids[x].id = dbc.getRow(x).getUInt(0);

            char const* map_name = dbc.getRow(x).getString(1);
            size_t max_map_name_length = sizeof(map_ids[x].name);
            if (strlen(map_name) >= max_map_name_length)
            {
                printf("FATAL ERROR: Map name too long.\n");
                return 1;
            }

            strncpy(map_ids[x].name, map_name, max_map_name_length);
            map_ids[x].name[max_map_name_length - 1] = '\0';
        }

        ParsMapFiles();
        map_ids.clear();
        // Extract models, listed in GameObjectDisplayInfo.dbc
        ExtractGameobjectModels();
    }

    LocaleMpq.reset();
    WorldMpq.reset();

    printf("\n");
    if (!success)
    {
        printf("ERROR: Extract %s. Work NOT complete.\n   Precise vector data=%d.\nPress any key.\n", versionString, preciseVectorData);
        getchar();
    }

    printf("Done\n");
    delete[] LiqType;
    return 0;
}
