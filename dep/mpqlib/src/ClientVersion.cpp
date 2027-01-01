/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "mpqlib/ClientVersion.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace mpqlib
{
    namespace
    {
        uint32_t gLastDetectedBuild = 0;
        uint32_t gLastDetectedMajor = 0;
        uint32_t gLastDetectedMinor = 0;
        std::string gLastDetectedProduct;

        // "12.1.5.70391" -> 12 / 1, both 0 when the string has no dots
        void parseProductVersion(std::string const& verStr, uint32_t& major, uint32_t& minor)
        {
            major = 0;
            minor = 0;
            size_t const firstDot = verStr.find('.');
            if (firstDot == std::string::npos)
                return;

            std::from_chars(verStr.data(), verStr.data() + firstDot, major);
            size_t const secondDot = verStr.find('.', firstDot + 1);
            size_t const minorEnd = secondDot == std::string::npos ? verStr.size() : secondDot;
            std::from_chars(verStr.data() + firstDot + 1, verStr.data() + minorEnd, minor);
        }

        std::vector<std::string> splitPipe(const std::string& line)
        {
            std::vector<std::string> tokens;
            std::stringstream ss(line);
            std::string item;
            while (std::getline(ss, item, '|'))
                tokens.push_back(item);
            return tokens;
        }

        std::string lowerCase(std::string text)
        {
            std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }

        // the archives of a client, called data in some of them
        std::optional<std::filesystem::path> findDataFolder(std::filesystem::path const& clientRoot)
        {
            std::error_code ec;
            for (auto const& entry : std::filesystem::directory_iterator(clientRoot, ec))
            {
                std::error_code typeError;
                if (lowerCase(entry.path().filename().string()) == "data" && entry.is_directory(typeError))
                    return entry.path();
            }
            return std::nullopt;
        }

        // .build.info lists every product of an installation, also one whose program is not there.
        bool isProductInstalled(std::filesystem::path const& clientRoot, std::string const& product)
        {
            static constexpr std::pair<std::string_view, std::string_view> PRODUCT_FOLDERS[] =
            {
                { "wow", "_retail_" }, { "wowt", "_ptr_" }, { "wow_beta", "_beta_" }, { "wow_classic", "_classic_" },
                { "wow_classic_era", "_classic_era_" }, { "wowf", "_forever_" }
            };

            // before 8.0 the program lies beside .build.info
            std::error_code error;
            bool const hasProductFolders = std::any_of(std::begin(PRODUCT_FOLDERS), std::end(PRODUCT_FOLDERS),
                [&](auto const& entry) { return std::filesystem::is_directory(clientRoot / entry.second, error); });
            if (!hasProductFolders)
                return true;

            auto const it = std::find_if(std::begin(PRODUCT_FOLDERS), std::end(PRODUCT_FOLDERS), [&](auto const& entry) { return entry.first == product; });
            return it == std::end(PRODUCT_FOLDERS) || std::filesystem::is_directory(clientRoot / it->second, error);
        }

        uint32_t scanCascBuildNumber(std::filesystem::path const& clientRoot)
        {
            // a link or a copy of .build.info alone is no client
            if (!findDataFolder(clientRoot))
                return 0;

            std::filesystem::path buildInfoPath = clientRoot / ".build.info";
            std::ifstream file(buildInfoPath);
            if (!file.is_open())
                return 0;

            std::string headerLine;
            if (!std::getline(file, headerLine))
                return 0;

            auto headers = splitPipe(headerLine);
            int versionIndex = -1;
            int productIndex = -1;
            int activeIndex = -1;
            for (size_t i = 0; i < headers.size(); ++i)
            {
                if (headers[i].rfind("Version", 0) == 0)
                    versionIndex = static_cast<int>(i);
                else if (headers[i].rfind("Product", 0) == 0)
                    productIndex = static_cast<int>(i);
                else if (headers[i].rfind("Active", 0) == 0)
                    activeIndex = static_cast<int>(i);
            }

            if (versionIndex == -1)
                return 0;

            // A client root can list several products (retail, PTR, classic);
            // the active one is the installation the launcher last used.
            uint32_t firstBuild = 0;
            uint32_t firstMajor = 0;
            uint32_t firstMinor = 0;
            std::string firstProduct;
            std::string dataLine;
            while (std::getline(file, dataLine))
            {
                if (dataLine.empty())
                    continue;

                auto values = splitPipe(dataLine);
                if (static_cast<size_t>(versionIndex) >= values.size())
                    continue;

                std::string verStr = values[versionIndex];
                size_t lastDot = verStr.find_last_of('.');
                if (lastDot == std::string::npos || lastDot + 1 >= verStr.size())
                    continue;

                std::string buildStr = verStr.substr(lastDot + 1);
                uint32_t build = 0;
                auto [ptr, ec] = std::from_chars(buildStr.data(), buildStr.data() + buildStr.size(), build);
                if (ec != std::errc())
                    continue;

                std::string product = productIndex >= 0 && static_cast<size_t>(productIndex) < values.size() ? values[productIndex] : std::string();
                bool const active = activeIndex >= 0 && static_cast<size_t>(activeIndex) < values.size() && values[activeIndex] == "1" && isProductInstalled(clientRoot, product);
                if (active || firstBuild == 0)
                {
                    firstBuild = build;
                    firstProduct = product;
                    parseProductVersion(verStr, firstMajor, firstMinor);
                }
                if (active)
                    break;
            }

            gLastDetectedProduct = firstProduct;
            gLastDetectedMajor = firstMajor;
            gLastDetectedMinor = firstMinor;
            return firstBuild;
        }

        // the client programs in the folder, wow.exe first, then the renamed ones like Wow-64.exe
        std::vector<std::filesystem::path> findWowPrograms(std::filesystem::path const& clientRoot)
        {
            std::vector<std::filesystem::path> programs;
            std::error_code ec;
            for (auto const& entry : std::filesystem::directory_iterator(clientRoot, ec))
            {
                if (lowerCase(entry.path().extension().string()) == ".exe" && lowerCase(entry.path().stem().string()).starts_with("wow"))
                    programs.push_back(entry.path());
            }

            std::sort(programs.begin(), programs.end(), [](std::filesystem::path const& a, std::filesystem::path const& b)
            {
                std::string const nameA = lowerCase(a.stem().string());
                std::string const nameB = lowerCase(b.stem().string());
                return std::make_pair(nameA != "wow", nameA) < std::make_pair(nameB != "wow", nameB);
            });
            return programs;
        }

        struct ProgramVersion
        {
            uint32_t major = 0;
            uint32_t minor = 0;
            uint32_t patch = 0;
            uint32_t build = 0;
        };

        // The version in the resources of a Windows program, 3.3.5.12340 for example.
        std::optional<ProgramVersion> readProgramVersion(std::filesystem::path const& program)
        {
            std::ifstream file(program, std::ios::binary);
            auto const readAt = [&file](uint64_t position, void* target, size_t size)
            {
                file.seekg(static_cast<std::streamoff>(position));
                return static_cast<bool>(file.read(static_cast<char*>(target), static_cast<std::streamsize>(size)));
            };

            uint32_t peOffset = 0;
            uint16_t sectionCount = 0;
            uint16_t optionalHeaderSize = 0;
            char signature[4];
            if (!readAt(0x3C, &peOffset, sizeof(peOffset)) || !readAt(peOffset, signature, sizeof(signature)) || std::memcmp(signature, "PE\0\0", 4) != 0
                || !readAt(peOffset + 6, &sectionCount, sizeof(sectionCount)) || !readAt(peOffset + 20, &optionalHeaderSize, sizeof(optionalHeaderSize)))
                return std::nullopt;

            for (uint32_t i = 0; i < sectionCount; ++i)
            {
                char section[40];
                if (!readAt(peOffset + 24ull + optionalHeaderSize + i * sizeof(section), section, sizeof(section)))
                    return std::nullopt;
                if (std::memcmp(section, ".rsrc", 6) != 0)
                    continue;

                uint32_t size = 0;
                uint32_t position = 0;
                std::memcpy(&size, section + 16, sizeof(size));
                std::memcpy(&position, section + 20, sizeof(position));

                constexpr uint32_t maxResourceSize = 64 * 1024 * 1024;
                std::string resources(std::min(size, maxResourceSize), '\0');
                if (!readAt(position, resources.data(), resources.size()))
                    return std::nullopt;

                // the fixed file info: its signature, the version of its layout, then the version of the program
                size_t const found = resources.find("\xBD\x04\xEF\xFE");
                uint32_t version[2];
                if (found == std::string::npos || found + 8 + sizeof(version) > resources.size())
                    return std::nullopt;

                std::memcpy(version, resources.data() + found + 8, sizeof(version));
                return ProgramVersion{ version[0] >> 16, version[0] & 0xFFFF, version[1] >> 16, version[1] & 0xFFFF };
            }

            return std::nullopt;
        }

        // Ported from map_extractor's original getBuildNumber() (credited
        // there to mangos) - jumps well past the exe's header/import tables,
        // then scans for one of the known build-number strings baked into
        // the binary. Every AscEmu-supported client build happens to start
        // with a digit unique enough (within this scan window) to key off:
        // 5/6/8 for Vanilla/TBC, 1 for everything WotLK and later.
        uint32_t scanBuildNumber(std::filesystem::path const& wowExePath)
        {
            unsigned char byteSearchBuffer[1];
            unsigned char jumpBytesBuffer[128];

            unsigned char preWOTLKbuildNumber[3];
            unsigned char postTBCbuildNumber[4];

            unsigned char vanillaBuild1[3] = { 0x38, 0x37, 0x35 };      // (5)875
            unsigned char vanillaBuild2[3] = { 0x30, 0x30, 0x35 };      // (6)005
            unsigned char vanillaBuild3[3] = { 0x31, 0x34, 0x31 };      // (6)141
            unsigned char tbcBuild[3] = { 0x36, 0x30, 0x36 };           // (8)606
            unsigned char wotlkBuild[4] = { 0x32, 0x33, 0x34, 0x30 };   // (1)2340
            unsigned char cataBuild[4] = { 0x35, 0x35, 0x39, 0x35 };    // (1)5595
            unsigned char mopBuild[4] = { 0x38, 0x34, 0x31, 0x34 };     // (1)8414

            FILE* wowExeFile = fopen(wowExePath.string().c_str(), "rb");
            if (!wowExeFile)
                return 0;

            for (auto i = 0; i < 3300; ++i)
                fread(jumpBytesBuffer, sizeof(jumpBytesBuffer), 1, wowExeFile);

            uint32_t build = 0;
            while (fread(byteSearchBuffer, 1, 1, wowExeFile))
            {
                if (byteSearchBuffer[0] == 0x35 || byteSearchBuffer[0] == 0x36 || byteSearchBuffer[0] == 0x38)
                {
                    fread(preWOTLKbuildNumber, sizeof(preWOTLKbuildNumber), 1, wowExeFile);

                    if (!memcmp(preWOTLKbuildNumber, vanillaBuild1, sizeof(preWOTLKbuildNumber))) { build = 5875; break; }
                    if (!memcmp(preWOTLKbuildNumber, vanillaBuild2, sizeof(preWOTLKbuildNumber))) { build = 6005; break; }
                    if (!memcmp(preWOTLKbuildNumber, vanillaBuild3, sizeof(preWOTLKbuildNumber))) { build = 6141; break; }
                    if (!memcmp(preWOTLKbuildNumber, tbcBuild, sizeof(preWOTLKbuildNumber))) { build = 8606; break; }
                }

                if (byteSearchBuffer[0] == 0x31)
                {
                    fread(postTBCbuildNumber, sizeof(postTBCbuildNumber), 1, wowExeFile);

                    if (!memcmp(postTBCbuildNumber, wotlkBuild, sizeof(postTBCbuildNumber))) { build = 12340; break; }
                    if (!memcmp(postTBCbuildNumber, cataBuild, sizeof(postTBCbuildNumber))) { build = 15595; break; }
                    if (!memcmp(postTBCbuildNumber, mopBuild, sizeof(postTBCbuildNumber))) { build = 18414; break; }
                }
            }

            fclose(wowExeFile);
            return build;
        }
    }

    uint32_t getDetectedBuildNumber()
    {
        return gLastDetectedBuild;
    }

    std::string const& getDetectedProduct()
    {
        return gLastDetectedProduct;
    }

    uint32_t getDetectedMajorVersion()
    {
        return gLastDetectedMajor;
    }

    uint32_t getDetectedMinorVersion()
    {
        return gLastDetectedMinor;
    }

    std::optional<ClientVersion> clientVersionFromBuild(uint32_t build)
    {
        // a client reports the build of its own patch level, so the reference builds are range thresholds
        if (build == 0)
            return std::nullopt;

        // WoW Forever (1.60.x) is not classified here: its builds (69876 and
        // up) overlap with Midnight's, see clientVersionFromProductVersion().
        if (build < static_cast<uint32_t>(ClientVersion::BurningCrusade))
            return ClientVersion::Vanilla;
        if (build < static_cast<uint32_t>(ClientVersion::WrathOfTheLichKing))
            return ClientVersion::BurningCrusade;
        if (build < static_cast<uint32_t>(ClientVersion::Cataclysm))
            return ClientVersion::WrathOfTheLichKing;
        if (build < static_cast<uint32_t>(ClientVersion::MistsOfPandaria))
            return ClientVersion::Cataclysm;
        if (build < static_cast<uint32_t>(ClientVersion::WarlordsOfDraenor))
            return ClientVersion::MistsOfPandaria;
        if (build < static_cast<uint32_t>(ClientVersion::Legion))
            return ClientVersion::WarlordsOfDraenor;
        if (build < static_cast<uint32_t>(ClientVersion::BattleForAzeroth))
            return ClientVersion::Legion;
        if (build < static_cast<uint32_t>(ClientVersion::Shadowlands))
            return ClientVersion::BattleForAzeroth;
        if (build < static_cast<uint32_t>(ClientVersion::Dragonflight))
            return ClientVersion::Shadowlands;
        if (build < static_cast<uint32_t>(ClientVersion::TheWarWithin))
            return ClientVersion::Dragonflight;
        if (build < static_cast<uint32_t>(ClientVersion::Midnight))
            return ClientVersion::TheWarWithin;

        return ClientVersion::Midnight;
    }

    std::optional<ClientVersion> clientVersionFromProductVersion(uint32_t major, uint32_t minor, uint32_t build)
    {
        switch (major)
        {
            case 1:
                // 1.12.x is the MPQ Vanilla client, 1.60 and up the Forever line
                if (minor >= 60)
                    return ClientVersion::Forever;
                return ClientVersion::Vanilla;
            case 2:  return ClientVersion::BurningCrusade;
            case 3:  return ClientVersion::WrathOfTheLichKing;
            case 4:  return ClientVersion::Cataclysm;
            case 5:  return ClientVersion::MistsOfPandaria;
            case 6:  return ClientVersion::WarlordsOfDraenor;
            case 7:  return ClientVersion::Legion;
            case 8:  return ClientVersion::BattleForAzeroth;
            case 9:  return ClientVersion::Shadowlands;
            case 10: return ClientVersion::Dragonflight;
            case 11: return ClientVersion::TheWarWithin;
            case 12: return ClientVersion::Midnight;
            default: return clientVersionFromBuild(build);
        }
    }

    std::optional<ClientVersion> detectClientVersion(std::filesystem::path const& clientRoot)
    {
        // Check for CASC build first, since it has a .build.info file that can be read without opening Wow.exe.
        // If that fails, fall back to scanning the Wow.exe for known build-number patterns.
        uint32_t build = scanCascBuildNumber(clientRoot);
        if (build > 0)
        {
            gLastDetectedBuild = build;
            return clientVersionFromProductVersion(gLastDetectedMajor, gLastDetectedMinor, build);
        }

        // Fallback: the version of the client program, for the MPQ clients and the CASC ones that lost their .build.info
        if (!findDataFolder(clientRoot))
            return std::nullopt;

        gLastDetectedProduct.clear();
        std::vector<std::filesystem::path> const programs = findWowPrograms(clientRoot);
        for (std::filesystem::path const& program : programs)
        {
            constexpr uint32_t lastKnownMajor = 12;
            auto const version = readProgramVersion(program);
            if (!version || version->major == 0 || version->major > lastKnownMajor || version->build == 0)
                continue;

            gLastDetectedBuild = version->build;
            gLastDetectedMajor = version->major;
            gLastDetectedMinor = version->minor;
            return clientVersionFromProductVersion(version->major, version->minor, version->build);
        }

        // a program without a version, search the known build numbers in it
        if (programs.empty() || lowerCase(programs.front().stem().string()) != "wow")
            return std::nullopt;

        build = scanBuildNumber(programs.front());
        gLastDetectedBuild = build;
        gLastDetectedMajor = 0;
        gLastDetectedMinor = 0;
        return clientVersionFromBuild(build);
    }

    bool hasBuildInfo(std::filesystem::path const& clientRoot)
    {
        std::error_code ec;
        return std::filesystem::exists(clientRoot / ".build.info", ec);
    }

    bool createClientView(std::filesystem::path const& clientRoot, std::filesystem::path const& view, uint32_t build)
    {
        auto const dataFolder = findDataFolder(clientRoot);
        if (!dataFolder)
            return false;

        // The names of the newest configuration files are the keys of the installation.
        std::string buildKey;
        std::string cdnKey;
        std::string version;
        std::filesystem::file_time_type buildTime;
        std::filesystem::file_time_type cdnTime;
        std::string const buildName = "WOW-" + std::to_string(build) + "patch";

        std::error_code ec;
        for (auto const& entry : std::filesystem::recursive_directory_iterator(*dataFolder / "config", ec))
        {
            std::error_code fileError;
            if (!entry.is_regular_file(fileError))
                continue;

            auto const time = entry.last_write_time(fileError);
            std::ifstream file(entry.path());
            std::string line;
            if (!std::getline(file, line))
                continue;

            if (line.starts_with("# CDN Configuration"))
            {
                if (cdnKey.empty() || time > cdnTime)
                {
                    cdnKey = entry.path().filename().string();
                    cdnTime = time;
                }
            }
            else if (line.starts_with("# Build Configuration"))
            {
                while (std::getline(file, line))
                {
                    size_t const name = line.starts_with("build-name") ? line.find(buildName) : std::string::npos;
                    if (name == std::string::npos || (!buildKey.empty() && time <= buildTime))
                        continue;

                    size_t const patch = name + buildName.size();
                    version = line.substr(patch, line.find('_', patch) - patch) + "." + std::to_string(build);
                    buildKey = entry.path().filename().string();
                    buildTime = time;
                }
            }
        }

        if (buildKey.empty() || cdnKey.empty())
        {
            printf("The client has no .build.info and no configuration of build %u in its Data folder\n", build);
            return false;
        }

        std::filesystem::create_directories(view, ec);
        if (!ec)
        {
            // only the link of an earlier run, a real folder with files in it stays and is an error below
            std::filesystem::remove(view / "Data", ec);
            std::filesystem::create_directory_symlink(std::filesystem::absolute(*dataFolder), view / "Data", ec);
        }
        if (ec)
        {
            printf("The link to the Data folder can't be created: %s\n", ec.message().c_str());
            return false;
        }

        std::ofstream file(view / ".build.info", std::ios::trunc);
        file << "Branch!STRING:0|Active!DEC:1|Build Key!HEX:16|CDN Key!HEX:16|Install Key!HEX:16|IM Size!DEC:4|CDN Path!STRING:0|CDN Hosts!STRING:0|"
            "Tags!STRING:0|Armadillo!STRING:0|Last Activated!STRING:0|Version!STRING:0|CDN Servers!STRING:0\n"
            << "eu|1|" << buildKey << '|' << cdnKey << "|||tpr/wow||Windows x86_64 EU? enUS speech?:Windows x86_64 EU? enUS text?|||" << version << "|\n";
        file.flush();
        return file.good();
    }
}
