/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "PortalConfig.hpp"

#include "Text.hpp"

#include <format>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace AscEmu::Launcher
{
    namespace
    {
        bool isBlank(char value)
        {
            return value == ' ' || value == '\t';
        }

        // steps over one word, the word has to be followed by a blank
        bool takeWord(std::string_view& line, std::string_view word)
        {
            if (line.size() <= word.size() || !equalsIgnoreCase(line.substr(0, word.size()), word) || !isBlank(line[word.size()]))
                return false;

            line.remove_prefix(word.size());
            while (!line.empty() && isBlank(line.front()))
                line.remove_prefix(1);
            return true;
        }

        // SET portal "..." and nothing else on the line
        bool isPortalLine(std::string_view line)
        {
            line = trim(line);
            if (!takeWord(line, "SET") || !takeWord(line, "portal"))
                return false;

            if (line.size() < 2 || line.front() != '"' || line.back() != '"')
                return false;

            return line.substr(1, line.size() - 2).find('"') == std::string_view::npos;
        }
    }

    std::string setPortalLine(std::string_view config, std::string_view portal)
    {
        const std::string portalLine = std::format("SET portal \"{}\"", trim(portal));

        size_t lineStart = 0;
        while (lineStart < config.size())
        {
            size_t lineEnd = config.find('\n', lineStart);
            if (lineEnd == std::string_view::npos)
                lineEnd = config.size();

            // the line break stays as it is
            size_t contentEnd = lineEnd;
            if (contentEnd > lineStart && config[contentEnd - 1] == '\r')
                --contentEnd;

            if (isPortalLine(config.substr(lineStart, contentEnd - lineStart)))
            {
                std::string result(config.substr(0, lineStart));
                result += portalLine;
                result += config.substr(contentEnd);
                return result;
            }

            lineStart = lineEnd + 1;
        }

        std::string result;
        if (const std::string_view kept = trim(config); !kept.empty())
        {
            // leading blanks of the file are not touched
            result.assign(config.substr(0, static_cast<size_t>(kept.data() + kept.size() - config.data())));
            result += "\r\n";
        }
        result += portalLine;
        result += "\r\n";
        return result;
    }

    void writePortal(const std::filesystem::path& gameDirectory, std::string_view portal)
    {
        if (trim(portal).empty())
            throw std::runtime_error("Portal cannot be empty.");

        const std::filesystem::path directory = gameDirectory / L"WTF";
        std::error_code error;
        std::filesystem::create_directories(directory, error);

        const std::filesystem::path configPath = directory / L"Config.wtf";

        std::string config;
        if (std::ifstream input(configPath, std::ios::binary); input)
            config.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());

        const std::string updated = setPortalLine(config, portal);

        std::ofstream output(configPath, std::ios::binary | std::ios::trunc);
        output.write(updated.data(), static_cast<std::streamsize>(updated.size()));
        output.flush();
        if (!output)
            throw std::runtime_error("Could not write WTF\\Config.wtf.");
    }
}
