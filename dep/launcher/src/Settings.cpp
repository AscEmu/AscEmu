/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Settings.hpp"

#include "Paths.hpp"
#include "Text.hpp"

#include <fstream>
#include <iterator>

namespace AscEmu::Launcher
{
    namespace
    {
        // reads the JSON subset of launcher.json: one object with string and boolean members
        class JsonReader
        {
        public:
            explicit JsonReader(std::string_view text) : m_text(text)
            {
                // byte order mark
                if (m_text.starts_with("\xEF\xBB\xBF"))
                    m_position = 3;
            }

            bool consume(char expected)
            {
                skipSpace();
                if (m_position >= m_text.size() || m_text[m_position] != expected)
                    return false;

                ++m_position;
                return true;
            }

            bool peek(char expected)
            {
                skipSpace();
                return m_position < m_text.size() && m_text[m_position] == expected;
            }

            bool atEnd()
            {
                skipSpace();
                return m_position >= m_text.size();
            }

            bool readString(std::string& value)
            {
                if (!consume('"'))
                    return false;

                value.clear();
                while (m_position < m_text.size())
                {
                    const char current = m_text[m_position++];
                    if (current == '"')
                        return true;

                    if (current != '\\')
                    {
                        value.push_back(current);
                        continue;
                    }

                    if (m_position >= m_text.size() || !readEscape(value))
                        return false;
                }
                return false;
            }

            bool readBool(bool& value)
            {
                if (readWord("true"))
                {
                    value = true;
                    return true;
                }

                if (readWord("false"))
                {
                    value = false;
                    return true;
                }

                return false;
            }

            // steps over any value, used for members the launcher does not know
            bool skipValue()
            {
                skipSpace();
                if (m_position >= m_text.size())
                    return false;

                const char current = m_text[m_position];
                if (current == '"')
                {
                    std::string ignored;
                    return readString(ignored);
                }

                if (current == '{' || current == '[')
                    return skipContainer(current == '{' ? '}' : ']');

                const size_t start = m_position;
                while (m_position < m_text.size() && m_text[m_position] != ',' && m_text[m_position] != '}' && m_text[m_position] != ']')
                    ++m_position;
                return !trim(m_text.substr(start, m_position - start)).empty();
            }

        private:
            void skipSpace()
            {
                while (m_position < m_text.size() && (m_text[m_position] == ' ' || m_text[m_position] == '\t' || m_text[m_position] == '\r' || m_text[m_position] == '\n'))
                    ++m_position;
            }

            bool readWord(std::string_view word)
            {
                skipSpace();
                if (m_text.substr(m_position, word.size()) != word)
                    return false;

                m_position += word.size();
                return true;
            }

            bool readEscape(std::string& value)
            {
                const char escape = m_text[m_position++];
                switch (escape)
                {
                    case '"':
                    case '\\':
                    case '/':
                        value.push_back(escape);
                        return true;
                    case 'b':
                        value.push_back('\b');
                        return true;
                    case 'f':
                        value.push_back('\f');
                        return true;
                    case 'n':
                        value.push_back('\n');
                        return true;
                    case 'r':
                        value.push_back('\r');
                        return true;
                    case 't':
                        value.push_back('\t');
                        return true;
                    case 'u':
                        return readCodeUnits(value);
                    default:
                        return false;
                }
            }

            bool readCodeUnit(wchar_t& unit)
            {
                if (m_position + 4 > m_text.size())
                    return false;

                unsigned int result = 0;
                for (int index = 0; index < 4; ++index)
                {
                    const char digit = m_text[m_position++];
                    result <<= 4;
                    if (digit >= '0' && digit <= '9')
                        result |= static_cast<unsigned int>(digit - '0');
                    else if (digit >= 'a' && digit <= 'f')
                        result |= static_cast<unsigned int>(digit - 'a' + 10);
                    else if (digit >= 'A' && digit <= 'F')
                        result |= static_cast<unsigned int>(digit - 'A' + 10);
                    else
                        return false;
                }

                unit = static_cast<wchar_t>(result);
                return true;
            }

            // \uXXXX, a surrogate pair takes the second escape as well
            bool readCodeUnits(std::string& value)
            {
                std::wstring units(1, L'\0');
                if (!readCodeUnit(units[0]))
                    return false;

                if (units[0] >= 0xD800 && units[0] <= 0xDBFF && m_text.substr(m_position, 2) == "\\u")
                {
                    m_position += 2;
                    units.push_back(L'\0');
                    if (!readCodeUnit(units[1]))
                        return false;
                }

                value += toUtf8(units);
                return true;
            }

            bool skipContainer(char closing)
            {
                const bool isObject = closing == '}';
                ++m_position;
                if (consume(closing))
                    return true;

                for (;;)
                {
                    if (isObject)
                    {
                        std::string name;
                        if (!readString(name) || !consume(':'))
                            return false;
                    }

                    if (!skipValue())
                        return false;

                    if (consume(closing))
                        return true;
                    if (!consume(','))
                        return false;
                }
            }

            std::string_view m_text;
            size_t m_position = 0;
        };

        std::optional<LauncherSettings> readSettingsFile(const std::filesystem::path& path)
        {
            std::ifstream file(path, std::ios::binary);
            if (!file)
                return std::nullopt;

            const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            return parseSettings(text);
        }
    }

    std::optional<LauncherSettings> parseSettings(std::string_view json)
    {
        JsonReader reader(json);
        LauncherSettings settings;

        if (!reader.consume('{'))
            return std::nullopt;

        if (!reader.consume('}'))
        {
            for (;;)
            {
                std::string name;
                if (!reader.readString(name) || !reader.consume(':'))
                    return std::nullopt;

                bool valid = true;
                if (equalsIgnoreCase(name, "Server"))
                    valid = reader.readString(settings.server);
                else if (equalsIgnoreCase(name, "Portal"))
                    valid = reader.readString(settings.portal);
                else if (equalsIgnoreCase(name, "ClearCacheBeforeLaunch"))
                    valid = reader.readBool(settings.clearCacheBeforeLaunch);
                else if (equalsIgnoreCase(name, "PlayPatchSound"))
                    valid = reader.readBool(settings.playPatchSound);
                else if (equalsIgnoreCase(name, "ServerAddress"))
                    valid = reader.readString(settings.serverAddress);
                else if (equalsIgnoreCase(name, "AutoConfigureHosts"))
                    valid = reader.readBool(settings.autoConfigureHosts);
                else if (equalsIgnoreCase(name, "CaCertificatePath"))
                    valid = reader.readString(settings.caCertificatePath);
                else
                    valid = reader.skipValue();

                if (!valid)
                    return std::nullopt;

                if (reader.consume('}'))
                    break;
                if (!reader.consume(','))
                    return std::nullopt;
            }
        }

        if (!reader.atEnd())
            return std::nullopt;

        return settings;
    }

    namespace
    {
        // JSON string with the few characters launcher.json can carry escaped
        std::string jsonString(const std::string& value)
        {
            std::string out = "\"";
            for (const char character : value)
            {
                switch (character)
                {
                    case '\"': out += "\\\""; break;
                    case '\\': out += "\\\\"; break;
                    case '\n': out += "\\n"; break;
                    case '\r': out += "\\r"; break;
                    case '\t': out += "\\t"; break;
                    default: out.push_back(character); break;
                }
            }
            out.push_back('\"');
            return out;
        }
    }

    bool saveSettings(const LauncherSettings& settings, const std::filesystem::path& path)
    {
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);

        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file)
            return false;

        file << "{\r\n";
        file << "    \"Server\": " << jsonString(settings.server) << ",\r\n";
        file << "    \"Portal\": " << jsonString(settings.portal) << ",\r\n";
        file << "    \"ServerAddress\": " << jsonString(settings.serverAddress) << ",\r\n";
        file << "    \"CaCertificatePath\": " << jsonString(settings.caCertificatePath) << ",\r\n";
        file << "    \"AutoConfigureHosts\": " << (settings.autoConfigureHosts ? "true" : "false") << ",\r\n";
        file << "    \"ClearCacheBeforeLaunch\": " << (settings.clearCacheBeforeLaunch ? "true" : "false") << ",\r\n";
        file << "    \"PlayPatchSound\": " << (settings.playPatchSound ? "true" : "false") << "\r\n";
        file << "}\r\n";
        return file.good();
    }

    std::filesystem::path getSettingsSavePath(const LoadedSettings& loaded)
    {
        if (!loaded.path.empty())
            return loaded.path;
        return getUserDataDirectory() / L"launcher.json";
    }

    LoadedSettings loadSettings()
    {
        const std::filesystem::path candidates[] = { getLauncherDirectory() / L"launcher.json", getUserDataDirectory() / L"launcher.json" };
        for (const std::filesystem::path& path : candidates)
        {
            if (const std::optional<LauncherSettings> settings = readSettingsFile(path))
                return { *settings, path };
        }

        return {};
    }
}
