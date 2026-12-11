/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "ClientLocator.hpp"

#include "Paths.hpp"

#include <array>
#include <fstream>
#include <format>
#include <string>
#include <vector>

#include <windows.h>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr std::array<const wchar_t*, 2> BinaryNames = { L"Wow.exe", L"WowB.exe" };

        // the four numbers of a dotted version text, nothing when the text has another shape
        std::optional<std::array<uint32_t, 4>> parseVersionText(std::wstring_view text)
        {
            std::array<uint32_t, 4> parts{};
            size_t count = 0;
            size_t position = 0;

            while (position < text.size() && (text[position] == L' ' || text[position] == L'\t'))
                ++position;

            for (;;)
            {
                if (count == parts.size() || position >= text.size() || text[position] < L'0' || text[position] > L'9')
                    return std::nullopt;

                uint64_t value = 0;
                while (position < text.size() && text[position] >= L'0' && text[position] <= L'9')
                {
                    value = value * 10 + static_cast<uint64_t>(text[position] - L'0');
                    if (value > 0x7FFFFFFFull)
                        return std::nullopt;
                    ++position;
                }
                parts[count++] = static_cast<uint32_t>(value);

                if (position < text.size() && text[position] == L'.')
                {
                    ++position;
                    continue;
                }
                break;
            }

            while (position < text.size() && (text[position] == L' ' || text[position] == L'\t' || text[position] == L'\0'))
                ++position;

            if (position != text.size() || count < 2)
                return std::nullopt;

            return parts;
        }

        std::wstring readFileVersionText(const std::vector<uint8_t>& versionData)
        {
            struct Translation
            {
                WORD language;
                WORD codePage;
            };

            void* translations = nullptr;
            UINT translationsSize = 0;
            if (!VerQueryValueW(versionData.data(), L"\\VarFileInfo\\Translation", &translations, &translationsSize) || translationsSize < sizeof(Translation))
                return {};

            const Translation* translation = static_cast<const Translation*>(translations);
            const std::wstring query = std::format(L"\\StringFileInfo\\{:04x}{:04x}\\FileVersion", translation->language, translation->codePage);

            void* text = nullptr;
            UINT textLength = 0;
            if (!VerQueryValueW(versionData.data(), query.c_str(), &text, &textLength) || textLength == 0)
                return {};

            return std::wstring(static_cast<const wchar_t*>(text), textLength);
        }

        // the product flavor from .flavor.info next to the client, empty when the file is missing
        std::string readFlavorTag(const std::filesystem::path& gameDirectory)
        {
            std::ifstream file(gameDirectory / L".flavor.info");
            std::string line;
            std::string last;
            while (std::getline(file, line))
            {
                while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
                    line.pop_back();
                if (!line.empty())
                    last = line;
            }
            return last;
        }

        // Forever is the "wowf" flavor and major version 1, every other client is treated as Midnight
        ClientFlavor determineFlavor(const std::filesystem::path& gameDirectory, uint32_t majorVersion)
        {
            if (majorVersion == 1)
                return ClientFlavor::Forever;
            if (majorVersion >= 2)
                return ClientFlavor::Midnight;

            // no readable version, fall back to the flavor file
            return readFlavorTag(gameDirectory) == "wowf" ? ClientFlavor::Forever : ClientFlavor::Midnight;
        }
    }

    ClientVersion readClientVersion(const std::filesystem::path& binaryPath)
    {
        DWORD ignored = 0;
        const DWORD size = GetFileVersionInfoSizeW(binaryPath.c_str(), &ignored);
        if (size == 0)
            return {};

        std::vector<uint8_t> versionData(size);
        if (!GetFileVersionInfoW(binaryPath.c_str(), 0, size, versionData.data()))
            return {};

        void* fixedData = nullptr;
        UINT fixedSize = 0;
        if (!VerQueryValueW(versionData.data(), L"\\", &fixedData, &fixedSize) || fixedSize < sizeof(VS_FIXEDFILEINFO))
            return {};

        const VS_FIXEDFILEINFO* fixedInfo = static_cast<const VS_FIXEDFILEINFO*>(fixedData);
        const uint32_t buildPart = HIWORD(fixedInfo->dwFileVersionLS);
        const uint32_t privatePart = LOWORD(fixedInfo->dwFileVersionLS);

        ClientVersion version;
        version.major = HIWORD(fixedInfo->dwFileVersionMS);

        // the text carries the full build, the fixed fields only have 16 bits each
        if (const auto parts = parseVersionText(readFileVersionText(versionData)))
        {
            if (parts->front() > 0)
                version.major = parts->front();

            const uint32_t build = (*parts)[3] > 0 ? (*parts)[3] : privatePart;
            if (build > 60000)
            {
                version.build = build;
                return version;
            }
        }

        // fixed fields with the last digit of the build moved into the fourth one
        if (buildPart >= 6553 && privatePart < 0xFFFF)
            version.build = buildPart * 10 + privatePart;
        else
            version.build = privatePart;

        return version;
    }

    uint32_t readClientBuild(const std::filesystem::path& binaryPath)
    {
        return readClientVersion(binaryPath).build;
    }

    std::optional<ClientInfo> locateClient()
    {
        const std::filesystem::path directory = getLauncherDirectory();
        for (const wchar_t* name : BinaryNames)
        {
            const std::filesystem::path binary = directory / name;

            std::error_code error;
            if (!std::filesystem::is_regular_file(binary, error))
                continue;

            const ClientVersion version = readClientVersion(binary);
            return ClientInfo{ binary, directory, version.build, determineFlavor(directory, version.major) };
        }

        return std::nullopt;
    }
}
