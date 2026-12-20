/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Strings.hpp"
#include <cstring>
#include <cstdint>
#include <sstream>

namespace AscEmu::Util::Strings
{
    void toLowerCase(std::string& source)
    {
        // C4244
        //std::transform(str.begin(), str.end(), str.begin(), ::tolower);
        for (std::size_t i = 0; i < source.length(); ++i)
            source[i] = static_cast<char>(::tolower(source[i]));
    }

    void toUpperCase(std::string& source)
    {
        // C4244
        //std::transform(str.begin(), str.end(), str.begin(), ::toupper);
        for (std::size_t i = 0; i < source.length(); ++i)
            source[i] = static_cast<char>(::toupper(source[i]));
    }

    void capitalize(std::string& str)
    {
        if (str.empty())
            return;

        const auto convertCase = [&str](std::size_t& position, bool upper)
        {
            const auto firstByte = static_cast<unsigned char>(str[position]);

            if (firstByte < 0x80)
            {
                str[position] = static_cast<char>(upper
                    ? ::toupper(firstByte)
                    : ::tolower(firstByte));
                ++position;
                return;
            }

            if ((firstByte & 0xE0) == 0xC0 && position + 1 < str.length())
            {
                const auto secondByte = static_cast<unsigned char>(str[position + 1]);
                if ((secondByte & 0xC0) == 0x80)
                {
                    uint32_t codePoint = ((firstByte & 0x1F) << 6) | (secondByte & 0x3F);

                    if (upper)
                    {
                        if (codePoint >= 0x0430 && codePoint <= 0x044F)
                            codePoint -= 0x20;
                        else if (codePoint == 0x0451)
                            codePoint = 0x0401;
                    }
                    else
                    {
                        if (codePoint >= 0x0410 && codePoint <= 0x042F)
                            codePoint += 0x20;
                        else if (codePoint == 0x0401)
                            codePoint = 0x0451;
                    }

                    str[position] = static_cast<char>(0xC0 | (codePoint >> 6));
                    str[position + 1] = static_cast<char>(0x80 | (codePoint & 0x3F));
                }

                position += 2;
                return;
            }

            // Preserve other UTF-8 code points unchanged.
            if ((firstByte & 0xF0) == 0xE0)
                position += 3;
            else if ((firstByte & 0xF8) == 0xF0)
                position += 4;
            else
                ++position;
        };

        std::size_t position = 0;
        convertCase(position, true);

        while (position < str.length())
            convertCase(position, false);
    }

    std::vector<std::string> split(const std::string& source, const std::string& seperator)
    {
        std::vector<std::string> string_vector{};

        //\NOTE: somehow people think it is a good idea to use a separator as last char in a string
        //       just remove it from the string before processing single strings (shitty db saving and loading)
        std::string result = source;
        if (result[result.size()] == seperator[0])
            result = result.substr(0, result.size() - 1);

        std::stringstream string_stream(result);
        std::string isolated_string;

        std::vector<char> seperatorCharacter(seperator.c_str(), seperator.c_str() + seperator.size() + 1);

        while (std::getline(string_stream, isolated_string, seperatorCharacter[0]))
        {
            if (isolated_string.size() != 0)
                string_vector.push_back(isolated_string);
        }

        return string_vector;
    }

    bool contains(std::string const& string, std::string const& source)
    {
        return source.find(string) != std::string::npos;
    }

    bool isEqual(const char* lhs, const char* rhs)
    {
        return !std::strcmp(lhs, rhs);
    }

    bool isEqual(std::string lhs, const char* rhs)
    {
        return !std::strcmp(lhs.c_str(), rhs);
    }
}
