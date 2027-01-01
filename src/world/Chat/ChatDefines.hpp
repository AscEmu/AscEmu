/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <cstdint>

enum ChatMsg : uint8_t
{
    CHAT_MSG_ADDON                      = 0xFF, // -1
    CHAT_MSG_SYSTEM                     = 0,    // 28, CHAT_MSG_SYSTEM = 0x00
    CHAT_MSG_SAY                        = 1,
    CHAT_MSG_PARTY                      = 2,
    CHAT_MSG_RAID                       = 3,
    CHAT_MSG_GUILD                      = 4,
    CHAT_MSG_OFFICER                    = 5,
    CHAT_MSG_YELL                       = 6,
    CHAT_MSG_WHISPER                    = 7,
    CHAT_MSG_WHISPER_MOB                = 8,    // CHAT_MSG_WHISPER_INFORM
    CHAT_MSG_WHISPER_INFORM             = 9,    // CHAT_MSG_REPLY
    CHAT_MSG_EMOTE                      = 10,
    CHAT_MSG_TEXT_EMOTE                 = 11,
    CHAT_MSG_MONSTER_SAY                = 12,
    CHAT_MSG_MONSTER_PARTY              = 13,
    CHAT_MSG_MONSTER_YELL               = 14,
    CHAT_MSG_MONSTER_WHISPER            = 15,
    CHAT_MSG_MONSTER_EMOTE              = 16,
    CHAT_MSG_CHANNEL                    = 17,
    CHAT_MSG_CHANNEL_JOIN               = 18,
    CHAT_MSG_CHANNEL_LEAVE              = 19,
    CHAT_MSG_CHANNEL_LIST               = 20,
    CHAT_MSG_CHANNEL_NOTICE             = 21,
    CHAT_MSG_CHANNEL_NOTICE_USER        = 22,
    CHAT_MSG_AFK                        = 23,
    CHAT_MSG_DND                        = 24,
    CHAT_MSG_IGNORED                    = 25,
    CHAT_MSG_SKILL                      = 26,
    CHAT_MSG_LOOT                       = 27,
    CHAT_MSG_MONEY                      = 28,
    CHAT_MSG_OPENING                    = 29,
    CHAT_MSG_TRADESKILLS                = 30,
    CHAT_MSG_PET_INFO                   = 31,
    CHAT_MSG_COMBAT_MISC_INFO           = 32,
    CHAT_MSG_COMBAT_XP_GAIN             = 33,
    CHAT_MSG_COMBAT_HONOR_GAIN          = 34,
    CHAT_MSG_COMBAT_FACTION_CHANGE      = 35,
    CHAT_MSG_BG_EVENT_NEUTRAL           = 36,
    CHAT_MSG_BG_EVENT_ALLIANCE          = 37,
    CHAT_MSG_BG_EVENT_HORDE             = 38,
    CHAT_MSG_RAID_LEADER                = 39,
    CHAT_MSG_RAID_WARNING               = 40,
    CHAT_MSG_RAID_WARNING_WIDESCREEN    = 41,
    CHAT_MSG_RAID_BOSS_EMOTE            = 42,
    CHAT_MSG_FILTERED                   = 43,
    CHAT_MSG_BATTLEGROUND               = 44,
    CHAT_MSG_BATTLEGROUND_LEADER        = 45,
    CHAT_MSG_RESTRICTED                 = 46,
    CHAT_MSG_ACHIEVEMENT                = 48,
    CHAT_MSG_GUILD_ACHIEVEMENT          = 49,
    CHAT_MSG_PARTY_LEADER               = 51
};

enum Languages : int32_t
{
    LANG_ADDON              = -1,
    LANG_UNIVERSAL          = 0x000,
    LANG_ORCISH             = 0x001,
    LANG_DARNASSIAN         = 0x002,
    LANG_TAURAHE            = 0x003,
    LANG_DWARVISH           = 0x006,
    LANG_COMMON             = 0x007,
    LANG_DEMONIC            = 0x008,
    LANG_TITAN              = 0x009,
    LANG_THELASSIAN         = 0x00A,
    LANG_DRACONIC           = 0x00B,
    LANG_KALIMAG            = 0x00C,
    LANG_GNOMISH            = 0x00D,
    LANG_TROLL              = 0x00E,
    LANG_GUTTERSPEAK        = 0x021,
    LANG_DRAENEI            = 0x023,
    LANG_ZOMBIE             = 0x024,
    LANG_GNOMISH_BINARY     = 0x025,
    LANG_GOBLIN_BINARY      = 0x026,
    LANG_WORGEN             = 0x027,
    LANG_GOBLIN             = 0x028,
    LANG_PANDAREN_NEUTRAL   = 0x02A,
    LANG_PANDAREN_ALLIANCE  = 0x02B,
    LANG_PANDAREN_HORDE     = 0x02C,
    LANG_RIKKITUN           = 0x0A8,
    NUM_LANGUAGES           = 0x0A9
};

struct LanguageSkillSpell
{
    Languages languageId;
    uint32_t skillId;
    uint32_t spellId;
};

#define MSG_COLOR_LIGHTRED          "|cffff6060"
#define MSG_COLOR_LIGHTBLUE         "|cff00ccff"
#define MSG_COLOR_TORQUISEBLUE      "|cff00C78C"
#define MSG_COLOR_SPRINGGREEN       "|cff00FF7F"
#define MSG_COLOR_GREENYELLOW       "|cffADFF2F"
#define MSG_COLOR_BLUE              "|cff0000ff"
#define MSG_COLOR_PURPLE            "|cffDA70D6"
#define MSG_COLOR_GREEN             "|cff00ff00"
#define MSG_COLOR_RED               "|cffff0000"
#define MSG_COLOR_GOLD              "|cffffcc00"
#define MSG_COLOR_GOLD2             "|cffFFC125"
#define MSG_COLOR_GREY              "|cff888888"
#define MSG_COLOR_WHITE             "|cffffffff"
#define MSG_COLOR_SUBWHITE          "|cffbbbbbb"
#define MSG_COLOR_MAGENTA           "|cffff00ff"
#define MSG_COLOR_YELLOW            "|cffffff00"
#define MSG_COLOR_ORANGEY           "|cffFF4500"
#define MSG_COLOR_CHOCOLATE         "|cffCD661D"
#define MSG_COLOR_CYAN              "|cff00ffff"
#define MSG_COLOR_IVORY             "|cff8B8B83"
#define MSG_COLOR_LIGHTYELLOW       "|cffFFFFE0"
#define MSG_COLOR_SEXGREEN          "|cff71C671"
#define MSG_COLOR_SEXTEAL           "|cff388E8E"
#define MSG_COLOR_SEXPINK           "|cffC67171"
#define MSG_COLOR_SEXBLUE           "|cff00E5EE"
#define MSG_COLOR_SEXHOTPINK        "|cffFF6EB4"

struct ClassicChatTypeMapping
{
    uint32_t classicWireType;
    uint32_t internalChatType;
};

static constexpr std::array<ClassicChatTypeMapping, 30> classicChatMap = { {
    { 0,  CHAT_MSG_SAY },
    { 1,  CHAT_MSG_PARTY },
    { 2,  CHAT_MSG_RAID },
    { 3,  CHAT_MSG_GUILD },
    { 4,  CHAT_MSG_OFFICER },
    { 5,  CHAT_MSG_YELL },
    { 6,  CHAT_MSG_WHISPER },
    { 7,  CHAT_MSG_WHISPER_INFORM },
    { 8,  CHAT_MSG_EMOTE },
    { 9,  CHAT_MSG_TEXT_EMOTE },
    { 10, CHAT_MSG_SYSTEM },
    { 11, CHAT_MSG_MONSTER_SAY },
    { 12, CHAT_MSG_MONSTER_YELL },
    { 13, CHAT_MSG_MONSTER_EMOTE },
    { 14, CHAT_MSG_CHANNEL },
    { 20, CHAT_MSG_AFK },
    { 21, CHAT_MSG_DND },
    { 22, CHAT_MSG_IGNORED },
    { 23, CHAT_MSG_SKILL },
    { 24, CHAT_MSG_LOOT },
    { 26, CHAT_MSG_MONSTER_WHISPER },
    { 82, CHAT_MSG_BG_EVENT_NEUTRAL },
    { 83, CHAT_MSG_BG_EVENT_ALLIANCE },
    { 84, CHAT_MSG_BG_EVENT_HORDE },
    { 87, CHAT_MSG_RAID_LEADER },
    { 88, CHAT_MSG_RAID_WARNING },
    { 90, CHAT_MSG_RAID_BOSS_EMOTE },
    { 92, CHAT_MSG_BATTLEGROUND },
    { 93, CHAT_MSG_BATTLEGROUND_LEADER },
    { 1,  CHAT_MSG_PARTY_LEADER }
} };

[[nodiscard]] static constexpr uint32_t mapClassicToInternalType(uint32_t wireType) noexcept
{
    for (const auto& entry : classicChatMap)
    {
        if (entry.classicWireType == wireType)
            return entry.internalChatType;
    }
    return wireType;
}

[[nodiscard]] static constexpr uint8_t mapInternalToClassicType(uint32_t internalType) noexcept
{
    for (const auto& entry : classicChatMap)
    {
        if (entry.internalChatType == internalType)
            return static_cast<uint8_t>(entry.classicWireType);
    }
    return static_cast<uint8_t>(internalType);
}
