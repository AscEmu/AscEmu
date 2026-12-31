/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "BuildInfo.hpp"
#include "Server/ClientProtocol.hpp"
#include "Chat/ChatDefines.hpp"
#include "Server/WorldSession.h"
#include "Utilities/Random.hpp"
#include "Server/Packets/CmsgSetFactionAtWar.h"
#include "Server/Packets/CmsgSetFactionInactive.h"
#include "Objects/Units/Players/Player.hpp"
#include "Server/Packets/CmsgCharDelete.h"
#include "Server/Packets/SmsgCharDelete.h"
#include "Server/Packets/SmsgHotfixNotifyBlob.h"
#include "Server/Packets/CmsgCharFactionChange.h"
#include "Server/Packets/SmsgCharFactionChange.h"
#include "Server/Packets/SmsgCharacterLoginFailed.h"
#include "Server/Packets/CmsgPlayerLogin.h"
#include "Server/Packets/CmsgCharRename.h"
#include "Server/Packets/SmsgCharRename.h"
#include "Management/ObjectMgr.hpp"
#include "Management/Group.h"
#include "Storage/MySQLDataStore.hpp"
#include "Server/Packets/SmsgCharCreate.h"
#include "Server/Packets/CmsgCharCreate.h"
#include "Server/Packets/CmsgCheckCharacterNameAvailability.h"
#include "Server/Packets/SmsgCheckCharacterNameAvailabilityResult.h"
#include "Server/Packets/CmsgGetRegionwideCharacterRestrictionAndMailData.h"
#include "Server/Packets/CmsgSetForeverExperiencePreset.h"
#include "Server/Packets/CmsgSelectForeverExperiencePreset.h"
#include "Server/Packets/CmsgCharCustomize.h"
#include "Server/Packets/SmsgCharCustomize.h"
#include "Server/LogonCommClient/LogonCommHandler.h"
#include "Server/Packets/SmsgLearnedDanceMoves.h"
#include "Server/Packets/SmsgFeatureSystemStatus.h"
#include "Server/Packets/SmsgInitialSetup.h"
#include "Server/Packets/CmsgSetPlayerDeclinedNames.h"
#include "Server/Packets/SmsgSetPlayerDeclinedNamesResult.h"
#include "Server/Packets/SmsgEnumCharactersResult.h"
#include "Server/Packets/SmsgAccountItemCollectionData.h"
#include "Server/Packets/SmsgRegionwideCharacterRestrictionsData.h"
#include "Server/Packets/SmsgSetTimeZoneInformation.h"
#include "Server/Packets/SmsgSetupCurrency.h"
#include "Management/Guild/GuildMgr.hpp"
#include "Server/CharacterErrors.h"
#include "AuthCodes.hpp"
#include "Logging/Logger.hpp"
#include "Management/ArenaTeam.hpp"
#include "Management/Charter.hpp"
#include "Objects/Units/Creatures/Corpse.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Version/VersionRegistry.hpp"
#include "Server/World.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/Packets/SmsgLoginVerifyWorld.h"
#include "Server/Script/HookInterface.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Server/Script/ScriptMgr.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Utilities/Strings.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Map/Maps/BaseMap.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Utilities/utf8.hpp"

#include <algorithm>
#include <array>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include "utf8.h"

using namespace AscEmu::Packets;

namespace
{
    bool isCyrillicCharacter(char32_t character)
    {
        return (character >= U'\u0410' && character <= U'\u044F')
            || character == U'\u0401' || character == U'\u0451';
    }

    std::u32string getMainPartOfName(std::u32string const& name, size_t declension)
    {
        static constexpr std::array<std::array<std::u32string_view, 7>, 6> droppedEndings = {{
            { U"\u0430", U"\u043E", U"\u044F", U"\u0435", U"\u044C", U"\u0439", {} },
            { U"\u0430", U"\u044F", U"\u044B", U"\u0438", {}, {}, {} },
            { U"\u0435", U"\u0443", U"\u044E", U"\u0438", {}, {}, {} },
            { U"\u0443", U"\u044E", U"\u043E", U"\u0435", U"\u044C", U"\u044F", U"\u0430" },
            { U"\u043E\u0439", U"\u0451\u0439", U"\u0435\u0439", U"\u043E\u043C", U"\u0451\u043C", U"\u0435\u043C", U"\u044E" },
            { U"\u0435", U"\u0438", {}, {}, {}, {}, {} }
        }};

        if (name.empty() || !isCyrillicCharacter(name.front()) || declension >= droppedEndings.size())
            return name;

        for (const auto ending : droppedEndings[declension])
        {
            if (!ending.empty() && name.size() >= ending.size()
                && std::u32string_view(name).ends_with(ending))
                return name.substr(0, name.size() - ending.size());
        }

        return name;
    }

    std::u32string toLowerCyrillic(std::u32string value)
    {
        for (auto& character : value)
        {
            if (character >= U'\u0410' && character <= U'\u042F')
                character += U'\u0020';
            else if (character == U'\u0401')
                character = U'\u0451';
        }

        return value;
    }

    bool validateDeclinedNames(std::string const& characterName, DeclinedNamesArray const& declinedNames)
    {
        if (!AscEmu::Util::utf8::is_valid(characterName))
            return false;

        std::u32string originalName;
        ::utf8::utf8to32(characterName.begin(), characterName.end(), std::back_inserter(originalName));
        if (originalName.empty() || !isCyrillicCharacter(originalName.front()))
            return false;

        const std::u32string normalizedOriginalName = toLowerCyrillic(originalName);
        const std::u32string originalMainPart = toLowerCyrillic(getMainPartOfName(originalName, 0));
        bool hasSameMainPart = true;
        bool allNamesIdentical = true;

        for (size_t i = 0; i < MAX_DECLINED_NAME_CASES; ++i)
        {
            const std::string& declinedName = declinedNames[i];
            if (declinedName.empty() || !AscEmu::Util::utf8::is_valid(declinedName)
                || AscEmu::Util::utf8::length(declinedName) > MAX_DECLINED_NAME_LENGTH)
                return false;

            std::u32string convertedName;
            ::utf8::utf8to32(declinedName.begin(), declinedName.end(), std::back_inserter(convertedName));
            hasSameMainPart = hasSameMainPart && originalMainPart == toLowerCyrillic(getMainPartOfName(convertedName, i + 1));
            allNamesIdentical = allNamesIdentical && normalizedOriginalName == toLowerCyrillic(convertedName);
        }

        return hasSameMainPart || allNamesIdentical;
    }

    bool validateDeclinedSurnames(std::string const& characterSurname, DeclinedNamesArray const& declinedSurnames)
    {
        if (!AscEmu::Util::utf8::is_valid(characterSurname))
            return false;

        if (characterSurname.empty())
            return std::all_of(declinedSurnames.begin(), declinedSurnames.end(),
                [](const std::string& surname) { return surname.empty(); });

        return std::all_of(declinedSurnames.begin(), declinedSurnames.end(),
            [](const std::string& surname)
            {
                return !surname.empty()
                    && AscEmu::Util::utf8::is_valid(surname)
                    && AscEmu::Util::utf8::length(surname) <= MAX_DECLINED_NAME_LENGTH;
            });
    }
}

CharacterErrorCodes VerifyName(utf8_string name)
{
    const std::size_t MIN_NAME_LENGTH = 2;
    const std::size_t MAX_NAME_LENGTH = 12;

    if(!AscEmu::Util::utf8::is_valid(name))
        return E_CHAR_NAME_INVALID_CHARACTER;

    if (worldConfig.server.enableLimitedNames)
    {
        if(!AscEmu::Util::utf8::is_valid(name))
            return E_CHAR_NAME_INVALID_CHARACTER;

        const std::size_t length = AscEmu::Util::utf8::length(name);

        if (length == 0)
            return E_CHAR_NAME_NO_NAME;

        if (length < MIN_NAME_LENGTH)
            return E_CHAR_NAME_TOO_SHORT;

        if (length > MAX_NAME_LENGTH)
            return E_CHAR_NAME_TOO_LONG;
    }
    return E_CHAR_NAME_SUCCESS;
}

void WorldSession::handleSetFactionAtWarOpcode(WorldPacket& recvPacket)
{
    CmsgSetFactionAtWar srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    _player->setFactionAtWar(srlPacket.id, srlPacket.state == 1);
}

void WorldSession::handleSetFactionInactiveOpcode(WorldPacket& recvPacket)
{
    CmsgSetFactionInactive srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    _player->setFactionInactive(srlPacket.id, srlPacket.state == 1);
}

void WorldSession::handleCharDeleteOpcode(WorldPacket& recvPacket)
{
    CmsgCharDelete srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    const uint8_t deleteResult = deleteCharacter(srlPacket.guid);

    SmsgCharDelete managedPacket(deleteResult);
    sendManagedPacket(managedPacket);
}


// \todo port player to a main city of his new faction
void WorldSession::handleCharFactionOrRaceChange(WorldPacket& recvPacket)
{
    CmsgCharFactionChange srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    const auto playerInfoPacket = sObjectMgr.getCachedCharacterInfo(srlPacket.guid.getLowGuid());
    if (playerInfoPacket == nullptr)
    {
        SmsgCharFactionChange managedPacket(E_CHAR_CREATE_ERROR);
        sendManagedPacket(managedPacket);
        return;
    }

    const auto opcode = Version::opcodeIdForHex(recvPacket.getOpcode(), getClientProtocol());
    const uint32_t used_loginFlag = ((opcode == CMSG_CHAR_RACE_CHANGE) ? LOGIN_CUSTOMIZE_RACE : LOGIN_CUSTOMIZE_FACTION);
    uint32_t newflags = 0;

    const auto loginFlagsQuery = CharacterDatabase.query("SELECT login_flags FROM characters WHERE guid = %u", srlPacket.guid.getLowGuid());
    if (loginFlagsQuery)
    {
        uint16_t loginFlags = loginFlagsQuery->fetch()[0].asUint16();
        if (!(loginFlags & used_loginFlag))
        {
            SmsgCharFactionChange managedPacket(E_CHAR_CREATE_ERROR);
            sendManagedPacket(managedPacket);
            return;
        }
        newflags = loginFlags - used_loginFlag;
    }

    if (!sMySQLStore.getPlayerCreateInfo(srlPacket.charCreate._race, playerInfoPacket->cl))
    {
        SmsgCharFactionChange managedPacket(E_CHAR_CREATE_ERROR);
        sendManagedPacket(managedPacket);
        return;
    }

    const auto loginErrorCode = VerifyName(srlPacket.charCreate.name);
    if (loginErrorCode != E_CHAR_NAME_SUCCESS)
    {
        SmsgCharFactionChange managedPacket(loginErrorCode);
        sendManagedPacket(managedPacket);
        return;
    }

    if (!HasGMPermissions())
    {
        const auto bannedNamesQuery = CharacterDatabase.query("SELECT COUNT(*) FROM `banned_names` WHERE name = '%s'",
            CharacterDatabase.escapeString(srlPacket.charCreate.name).c_str());
        if (bannedNamesQuery)
        {
            if (bannedNamesQuery->fetch()[0].asUint32() > 0)
            {
                SmsgCharFactionChange managedPacket(E_CHAR_NAME_RESERVED);
                sendManagedPacket(managedPacket);
                return;
            }
        }
    }

    const auto playerInfo = sObjectMgr.getCachedCharacterInfoByName(srlPacket.charCreate.name);
    if (playerInfo != nullptr && playerInfo->guid != srlPacket.guid.getLowGuid())
    {
        SmsgCharFactionChange managedPacket(E_CHAR_CREATE_NAME_IN_USE);
        sendManagedPacket(managedPacket);
        return;
    }

    Player::changeLooks(srlPacket.guid, srlPacket.charCreate.gender, srlPacket.charCreate.skin,
        srlPacket.charCreate.face, srlPacket.charCreate.hairStyle, srlPacket.charCreate.hairColor, srlPacket.charCreate.facialHair);

    std::string newname = srlPacket.charCreate.name;
    AscEmu::Util::Strings::capitalize(newname);
    std::string oldName = playerInfoPacket->name;

    sObjectMgr.updateCachedCharacterInfoName(playerInfoPacket, newname);

    _player->setName(newname);
    if (newname != oldName)
        _player->saveDeclinedNames(DeclinedNamesArray{}, DeclinedNamesArray{});

    CharacterDatabase.execute("UPDATE `characters` set name = '%s', login_flags = %u, race = %u WHERE guid = %u",
        newname.c_str(), newflags, static_cast<uint32_t>(srlPacket.charCreate._race), srlPacket.guid.getLowGuid());

    SmsgCharFactionChange managedPacket(0, srlPacket.guid, srlPacket.charCreate);
    sendManagedPacket(managedPacket);
}

void WorldSession::handlePlayerLoginOpcode(WorldPacket& recvPacket)
{
    CmsgPlayerLogin srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    sLogger.debugOpcode("Received CMSG_PLAYER_LOGIN {} (guidLow).", srlPacket.guid.getLowGuid());

    if (sObjectMgr.getPlayer(srlPacket.guid.getLowGuid()) != nullptr || m_loggingInPlayer || _player)
    {
        SmsgCharacterLoginFailed managedPacket(E_CHAR_LOGIN_DUPLICATE_CHARACTER);
        sendManagedPacket(managedPacket);
        return;
    }

    // 6.x and 7.x clients send movement, queries and interaction through a second connection: the login
    // continues once the client opened it
    if (getClientProtocol().expansion >= WoW::Expansion::_WoD && _instanceSocket == nullptr)
    {
        constexpr uint32_t firstWorldAttempt = 17;

        m_pendingLoginGuid = srlPacket.guid.getLowGuid();
        sendConnectToInstance(firstWorldAttempt);
        return;
    }

    continuePlayerLogin(srlPacket.guid.getLowGuid());
}

void WorldSession::continuePlayerLogin(uint32_t guidLow)
{
    auto query = std::make_unique<AsyncQuery>(std::make_unique<SQLClassCallbackP0<WorldSession>>(this, &WorldSession::loadPlayerFromDBProc));
    query->addQuery("SELECT guid,class FROM characters WHERE guid = %u AND login_flags = %u",
        guidLow, static_cast<uint32_t>(LOGIN_NO_FLAG));
    CharacterDatabase.queueAsyncQuery(std::move(query));
}

void WorldSession::sendConnectToInstance(uint32_t serial)
{
    // key the client answers with: account (32 bit), connection type (1 bit), random part (31 bit)
    constexpr uint64_t instanceConnection = 1;

    m_connectToSerial = serial;
    m_instanceConnectKey = uint64_t(_accountId) | (instanceConnection << 32) | (uint64_t(Util::getRandomUInt(1, 0x7FFFFFFF)) << 33);

    if (_socket != nullptr && _socket->sendConnectTo(m_instanceConnectKey, serial))
        return;

    m_instanceConnectKey = 0;
    m_pendingLoginGuid = 0;

    SmsgCharacterLoginFailed managedPacket(E_CHAR_LOGIN_NO_WORLD);
    sendManagedPacket(managedPacket);
}

void WorldSession::handleAuthContinuedSessionOpcode(WorldPacket& /*recvPacket*/)
{
    // queued by the second connection after its authentication
    if (_instanceSocket == nullptr)
        return;

    // the client resumes sending on the new connection
    WorldPacket resumeComms(SMSG_FORCE_SEND_QUEUED_PACKETS, 0);
    SendPacket(&resumeComms);

    if (m_pendingLoginGuid == 0)
        return;

    const uint32_t guidLow = m_pendingLoginGuid;
    m_pendingLoginGuid = 0;

    if (sObjectMgr.getPlayer(guidLow) != nullptr || m_loggingInPlayer || _player)
    {
        SmsgCharacterLoginFailed managedPacket(E_CHAR_LOGIN_DUPLICATE_CHARACTER);
        sendManagedPacket(managedPacket);
        return;
    }

    continuePlayerLogin(guidLow);
}

void WorldSession::handleConnectToFailedOpcode(WorldPacket& recvPacket)
{
    uint32_t serial = 0;
    uint8_t connection = 0;
    recvPacket >> serial >> connection;

    sLogger.debug("WorldSession: account {} could not open its second connection (serial {})", _accountId, serial);

    if (m_pendingLoginGuid == 0 || serial != m_connectToSerial)
        return;

    // five attempts with these serials, then the login fails
    switch (serial)
    {
        case 17: sendConnectToInstance(35); break;
        case 35: sendConnectToInstance(53); break;
        case 53: sendConnectToInstance(71); break;
        case 71: sendConnectToInstance(89); break;
        default:
        {
            m_instanceConnectKey = 0;
            m_pendingLoginGuid = 0;

            SmsgCharacterLoginFailed managedPacket(E_CHAR_LOGIN_NO_WORLD);
            sendManagedPacket(managedPacket);
        } break;
    }
}

void WorldSession::handleCharRenameOpcode(WorldPacket& recvPacket)
{
    CmsgCharRename srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    const auto playerInfo = sObjectMgr.getCachedCharacterInfo(srlPacket.guid.getLowGuid());
    if (playerInfo == nullptr)
        return;

    auto result = CharacterDatabase.query("SELECT login_flags FROM characters WHERE guid = %u AND acct = %u",
        srlPacket.guid.getLowGuid(), _accountId);
    if (result == nullptr)
        return;

    const auto loginErrorCode = VerifyName(srlPacket.name);
    if (loginErrorCode != E_CHAR_NAME_SUCCESS)
    {
        SmsgCharRename managedPacket(srlPacket.size, loginErrorCode, srlPacket.guid, srlPacket.name);
        sendManagedPacket(managedPacket);
        return;
    }

    auto result2 = CharacterDatabase.query("SELECT COUNT(*) FROM banned_names WHERE name = '%s'",
        CharacterDatabase.escapeString(srlPacket.name).c_str());
    if (result2)
    {
        if (result2->fetch()[0].asUint32() > 0)
        {
            SmsgCharRename managedPacket(srlPacket.size, E_CHAR_NAME_PROFANE, srlPacket.guid, srlPacket.name);
            sendManagedPacket(managedPacket);
            return;
        }
    }

    if (sObjectMgr.getCachedCharacterInfoByName(srlPacket.name) != nullptr)
    {
        SmsgCharRename managedPacket(srlPacket.size, E_CHAR_CREATE_NAME_IN_USE, srlPacket.guid, srlPacket.name);
        sendManagedPacket(managedPacket);
        return;
    }

    std::string newName = srlPacket.name;
    AscEmu::Util::Strings::capitalize(newName);
    std::string oldName = playerInfo->name;
    sObjectMgr.updateCachedCharacterInfoName(playerInfo, newName);

    _player->setName(newName);
    _player->saveDeclinedNames(DeclinedNamesArray{}, DeclinedNamesArray{});

    sPlrLog.writefromsession(this, "Renamed character {}, {} (guid), to {}.", oldName, playerInfo->guid, newName);

    CharacterDatabase.waitExecute("UPDATE characters SET name = '%s' WHERE guid = %u",
        newName.c_str(), srlPacket.guid.getLowGuid());
    CharacterDatabase.waitExecute("UPDATE characters SET login_flags = %u WHERE guid = %u",
        static_cast<uint32_t>(LOGIN_NO_FLAG), srlPacket.guid.getLowGuid());

    SmsgCharRename managedPacket(srlPacket.size, E_RESPONSE_SUCCESS, srlPacket.guid, newName);
    sendManagedPacket(managedPacket);
}

void WorldSession::loadPlayerFromDBProc(QueryResultVector& results)
{
    if (results.empty())
    {
        SmsgCharacterLoginFailed managedPacket(E_CHAR_LOGIN_NO_CHARACTER);
        sendManagedPacket(managedPacket);
        return;
    }

    QueryResult* result = results[0].result.get();
    if (result == nullptr)
    {
        SmsgCharacterLoginFailed managedPacket(E_CHAR_LOGIN_NO_CHARACTER);
        sendManagedPacket(managedPacket);
        return;
    }

    Field* fields = result->fetch();
    const uint32_t playerGuid = fields[0].asUint32();
    const uint8_t _class = fields[1].asUint8();

    Player* player = sObjectMgr.createPlayerByGuid(_class, playerGuid);

    if (player == nullptr)
    {
        sLogger.failure("Unknown class {}!", _class);
        SmsgCharacterLoginFailed managedPacket(E_CHAR_LOGIN_NO_CHARACTER);
        sendManagedPacket(managedPacket);
        return;
    }

    player->setSession(this);
    m_bIsWLevelSet = false;

    sLogger.debug("Async loading player {}", static_cast<uint32_t>(playerGuid));
    m_loggingInPlayer = player;
    player->loadFromDB(playerGuid);
}

uint8_t WorldSession::deleteCharacter(WoWGuid guid)
{
    const auto playerInfo = sObjectMgr.getCachedCharacterInfo(guid.getLowGuid());
    if (playerInfo != nullptr && sObjectMgr.getPlayer(playerInfo->guid) == nullptr)
    {
        auto result = CharacterDatabase.query("SELECT name FROM characters WHERE guid = %u AND acct = %u", guid.getLowGuid(), _accountId);
        if (!result)
            return E_CHAR_DELETE_FAILED;

        std::string name = result->fetch()[0].asCString();

        if (playerInfo->m_guild)
        {
            const auto guild = sGuildMgr.getGuildById(playerInfo->m_guild);
            if (guild != nullptr && guild->getLeaderGUID() == playerInfo->guid)
                return E_CHAR_DELETE_FAILED_GUILD_LEADER;

            if (guild != nullptr)
                guild->handleRemoveMember(this, playerInfo->guid);
        }

        for (uint8_t i = 0; i < NUM_CHARTER_TYPES; ++i)
        {
            if (const auto charter = sObjectMgr.getCharterByGuid(guid, static_cast<CharterTypes>(i)))
                charter->removeSignature(guid);
        }


        for (uint8_t i = 0; i < NUM_ARENA_TEAM_TYPES; ++i)
        {
            const auto arenaTeam = sObjectMgr.getArenaTeamByGuid(guid.getLowGuid(), i);
            if (arenaTeam != nullptr && arenaTeam->m_leader == guid.getLowGuid())
                return E_CHAR_DELETE_FAILED_ARENA_CAPTAIN;

            if (arenaTeam != nullptr)
                arenaTeam->removeMember(playerInfo);
        }

        sPlrLog.writefromsession(this, "Deleted character {} (guidLow: {})", name, guid.getLowGuid());

        CharacterDatabase.waitExecute("DELETE FROM characters WHERE guid = %u", guid.getLowGuid());
        CharacterDatabase.waitExecute("DELETE FROM character_declinedname WHERE guid = %u", guid.getLowGuid());

        CharacterDatabase.execute("DELETE FROM playeritems WHERE ownerguid=%u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM gm_tickets WHERE playerguid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playerpets WHERE ownerguid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playerpetspells WHERE ownerguid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM tutorials WHERE playerId = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM questlog WHERE player_guid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playercooldowns WHERE player_guid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM mailbox WHERE player_guid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM social_friends WHERE character_guid = %u OR friend_guid = %u",
            guid.getLowGuid(), guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM social_ignores WHERE character_guid = %u OR ignore_guid = %u",
            guid.getLowGuid(), guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM character_achievement WHERE guid = %u AND achievement NOT IN "
            "(457, 467, 466, 465, 464, 463, 462, 461, 460, 459, 458, 1404, 1405, 1406, 1407, 1408, 1409, 1410, 1411, 1412, "
            "1413, 1415, 1414, 1416, 1417, 1418, 1419, 1420, 1421, 1422, 1423, 1424, 1425, 1426, 1427, 1463, 1400, 456, 1402)",
            guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM character_achievement_progress WHERE guid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playerspells WHERE GUID = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playerdeletedspells WHERE GUID = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playerreputations WHERE guid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playerskills WHERE GUID = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM character_customizations WHERE guid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM character_traits WHERE guid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM character_trait_ranks WHERE guid = %u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playersummons WHERE ownerguid=%u", guid.getLowGuid());
        CharacterDatabase.execute("DELETE FROM playersummonspells WHERE ownerguid=%u", guid.getLowGuid());

        sObjectMgr.deleteCachedCharacterInfo(guid.getLowGuid());
        return E_CHAR_DELETE_SUCCESS;
    }
    return E_CHAR_DELETE_FAILED;
}

void WorldSession::handleCheckCharacterNameAvailabilityOpcode(WorldPacket& recvPacket)
{
    CmsgCheckCharacterNameAvailability srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    // the client asks before it sends the character itself, the same checks as on creation
    if (srlPacket.surname.size() > 48)
        srlPacket.surname.clear();

    auto errorCode = VerifyName(srlPacket.name);
    if (errorCode == E_CHAR_NAME_SUCCESS && !sMySQLStore.isCharacterNameAllowed(srlPacket.name))
        errorCode = E_CHAR_NAME_PROFANE;
    if (errorCode == E_CHAR_NAME_SUCCESS &&
        sObjectMgr.getCachedCharacterInfoByNameAndSurname(srlPacket.name, srlPacket.surname) != nullptr)
        errorCode = E_CHAR_CREATE_NAME_IN_USE;

    SmsgCheckCharacterNameAvailabilityResult managedPacket(srlPacket.sequenceIndex, errorCode);
    sendManagedPacket(managedPacket);
}

void WorldSession::handleGetRegionwideCharacterDataOpcode(WorldPacket& recvPacket)
{
    CmsgGetRegionwideCharacterRestrictionAndMailData srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    // the restriction data already follows every list; a list sent right after a creation is sent once more
    if (!m_characterListRefreshPending)
        return;

    m_characterListRefreshPending = false;
    handleCharEnumOpcode(recvPacket);
}

void WorldSession::handleSetForeverExperiencePresetOpcode(WorldPacket& recvPacket)
{
    CmsgSetForeverExperiencePreset srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    m_classicExperiencePreset = srlPacket.classic;
}

void WorldSession::handleSelectForeverExperiencePresetOpcode(WorldPacket& recvPacket)
{
    CmsgSelectForeverExperiencePreset srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    m_classicExperiencePreset = srlPacket.classic;
}

void WorldSession::handleCharCreateOpcode(WorldPacket& recvPacket)
{
    CmsgCharCreate srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    // 9.x and later send the look as customization choices, the stored bytes come from them
    if (!srlPacket.customizations.empty())
    {
        const auto look = CharacterCustomizations::convertChoices(srlPacket.createStruct._race, srlPacket.createStruct._class,
            srlPacket.createStruct.gender, srlPacket.customizations);
        srlPacket.createStruct.skin = look.skin;
        srlPacket.createStruct.face = look.face;
        srlPacket.createStruct.hairStyle = look.hairStyle;
        srlPacket.createStruct.hairColor = look.hairColor;
        srlPacket.createStruct.facialHair = look.facialStyle;
    }

    if (getClientProtocol().isForever() && srlPacket.createStruct.surname.size() > 48)
        srlPacket.createStruct.surname.clear();

    const auto loginErrorCode = VerifyName(srlPacket.createStruct.name);
    if (loginErrorCode != E_CHAR_NAME_SUCCESS)
    {
        SmsgCharCreate managedPacket(loginErrorCode);
        sendManagedPacket(managedPacket);
        return;
    }

    const auto isAllowed = sMySQLStore.isCharacterNameAllowed(srlPacket.createStruct.name);
    if (!isAllowed)
    {
        SmsgCharCreate managedPacket(E_CHAR_NAME_PROFANE);
        sendManagedPacket(managedPacket);
        return;
    }

    const auto existingCharacter = getClientProtocol().isForever()
        ? sObjectMgr.getCachedCharacterInfoByNameAndSurname(srlPacket.createStruct.name, srlPacket.createStruct.surname)
        : sObjectMgr.getCachedCharacterInfoByName(srlPacket.createStruct.name);
    if (existingCharacter != nullptr)
    {
        SmsgCharCreate managedPacket(E_CHAR_CREATE_NAME_IN_USE);
        sendManagedPacket(managedPacket);
        return;
    }

    const auto isValid = sHookInterface.OnNewCharacter(srlPacket.createStruct._race, srlPacket.createStruct._class,
        this, srlPacket.createStruct.name.c_str());
    if (!isValid)
    {
        SmsgCharCreate managedPacket(E_CHAR_CREATE_ERROR);
        sendManagedPacket(managedPacket);
        return;
    }

    const auto bannedNamesQuery = CharacterDatabase.query("SELECT COUNT(*) FROM banned_names WHERE name = '%s'",
        CharacterDatabase.escapeString(srlPacket.createStruct.name).c_str());
    if (bannedNamesQuery)
    {
        if (bannedNamesQuery->fetch()[0].asUint32() > 0)
        {
            SmsgCharCreate managedPacket(E_CHAR_NAME_PROFANE);
            sendManagedPacket(managedPacket);
            return;
        }
    }

    if (worldConfig.player.deathKnightLimit && has_dk && srlPacket.createStruct._class == DEATHKNIGHT)
    {
        SmsgCharCreate managedPacket(E_CHAR_CREATE_UNIQUE_CLASS_LIMIT);
        sendManagedPacket(managedPacket);
        return;
    }

    const auto charactersQuery = CharacterDatabase.query("SELECT COUNT(*) FROM characters WHERE acct = %u", GetAccountId());
    if (charactersQuery)
    {
        if (charactersQuery->fetch()[0].asUint32() >= 10)
        {
            SmsgCharCreate managedPacket(E_CHAR_CREATE_SERVER_LIMIT);
            sendManagedPacket(managedPacket);
            return;
        }
    }

    const auto newPlayer = sObjectMgr.createPlayer(srlPacket.createStruct._class);
    newPlayer->setSession(this);

    if (!newPlayer->create(srlPacket.createStruct))
    {
        newPlayer->m_isReadyToBeRemoved = true;
        delete newPlayer;

        SmsgCharCreate managedPacket(E_CHAR_CREATE_FAILED);
        sendManagedPacket(managedPacket);
        return;
    }

    const auto realmType = sLogonCommHandler.getRealmType();
    if (!HasGMPermissions() && realmType == REALMTYPE_PVP && _side != 255 && !worldConfig.player.isCrossoverCharsCreationEnabled)
    {
        if ((newPlayer->isTeamAlliance() && _side == 1) || (newPlayer->isTeamHorde() && _side == 0))
        {
            newPlayer->m_isReadyToBeRemoved = true;
            delete newPlayer;

            SmsgCharCreate managedPacket(E_CHAR_CREATE_PVP_TEAMS_VIOLATION);
            sendManagedPacket(managedPacket);
            return;
        }
    }

    if (worldConfig.player.deathKnightPreReq && !has_level_55_char && srlPacket.createStruct._class == DEATHKNIGHT)
    {
        newPlayer->m_isReadyToBeRemoved = true;
        delete newPlayer;

        SmsgCharCreate managedPacket(E_CHAR_CREATE_LEVEL_REQUIREMENT);
        sendManagedPacket(managedPacket);
        return;
    }

    newPlayer->unsetBanned();

    if (newPlayer->getClass() == WARLOCK)
    {
        newPlayer->addSummonSpell(416, 3110);
        newPlayer->addSummonSpell(417, 19505);
        newPlayer->addSummonSpell(1860, 3716);
        newPlayer->addSummonSpell(1863, 7814);
    }

    // the look is stored as the customization list of every version
    if (!srlPacket.customizations.empty())
        newPlayer->setCustomizations(srlPacket.customizations);
    else
        newPlayer->refreshCustomizationsFromLook();

    newPlayer->saveToDB(true);

    auto playerInfo = std::make_unique<CachedCharacterInfo>();
    playerInfo->guid = newPlayer->getGuidLow();
    utf8_string name = newPlayer->getName();
    AscEmu::Util::Strings::capitalize(name);
    playerInfo->name = name;
    playerInfo->surname = srlPacket.createStruct.surname;
    AscEmu::Util::Strings::capitalize(playerInfo->surname);
    playerInfo->cl = newPlayer->getClass();
    playerInfo->race = newPlayer->getRace();
    playerInfo->gender = newPlayer->getGender();
    playerInfo->acct = GetAccountId();
    playerInfo->m_Group = nullptr;
    playerInfo->subGroup = 0;
    playerInfo->team = newPlayer->getTeam();
    playerInfo->m_guild = 0;
    playerInfo->guildRank = GUILD_RANK_NONE;
    playerInfo->lastOnline = UNIXTIME;

    sObjectMgr.addCachedCharacterInfo(std::move(playerInfo));

    newPlayer->m_isReadyToBeRemoved = true;
    delete newPlayer;

    m_characterListRefreshPending = getClientProtocol().isForever();

    SmsgCharCreate managedPacket(E_CHAR_CREATE_SUCCESS);
    sendManagedPacket(managedPacket);

    sLogonCommHandler.updateAccountCount(GetAccountId(), 1);
}

void WorldSession::handleCharCustomizeLooksOpcode(WorldPacket& recvPacket)
{
    CmsgCharCustomize srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    const auto loginErrorCode = VerifyName(srlPacket.createStruct.name);
    if (loginErrorCode != E_CHAR_NAME_SUCCESS)
    {
        SmsgCharCustomize managedPacket(loginErrorCode);
        sendManagedPacket(managedPacket);
        return;
    }

    auto result = CharacterDatabase.query("SELECT COUNT(*) FROM `banned_names` WHERE name = '%s'",
        CharacterDatabase.escapeString(srlPacket.createStruct.name).c_str());
    if (result)
    {
        if (result->fetch()[0].asUint32() > 0)
        {
            SmsgCharCustomize managedPacket(E_CHAR_NAME_PROFANE);
            sendManagedPacket(managedPacket);
            return;
        }
    }

    const auto playerInfo = sObjectMgr.getCachedCharacterInfoByName(srlPacket.createStruct.name);
    if (playerInfo != nullptr && playerInfo->guid != srlPacket.guid.getLowGuid())
    {
        SmsgCharCustomize managedPacket(E_CHAR_CREATE_NAME_IN_USE);
        sendManagedPacket(managedPacket);
        return;
    }

    AscEmu::Util::Strings::capitalize(srlPacket.createStruct.name);

    const auto currentPlayerInfo = sObjectMgr.getCachedCharacterInfo(srlPacket.guid.getLowGuid());
    if (currentPlayerInfo != nullptr && currentPlayerInfo->name != srlPacket.createStruct.name)
        CharacterDatabase.waitExecute("DELETE FROM character_declinedname WHERE guid = %u", srlPacket.guid.getLowGuid());

    CharacterDatabase.waitExecute("UPDATE `characters` set name = '%s' WHERE guid = %u",
        srlPacket.createStruct.name.c_str(), srlPacket.guid.getLowGuid());
    CharacterDatabase.waitExecute("UPDATE `characters` SET login_flags = %u WHERE guid = %u",
        static_cast<uint32_t>(LOGIN_NO_FLAG), srlPacket.guid.getLowGuid());

    Player::changeLooks(srlPacket.guid, srlPacket.createStruct.gender, srlPacket.createStruct.skin,
        srlPacket.createStruct.face, srlPacket.createStruct.hairStyle, srlPacket.createStruct.hairColor,
        srlPacket.createStruct.facialHair);

    SmsgCharCustomize managedPacket(E_RESPONSE_SUCCESS, srlPacket.guid, srlPacket.createStruct);
    sendManagedPacket(managedPacket);
}

void WorldSession::sendServerStats()
{
    if (worldConfig.server.sendStatsOnJoin)
    {
        _player->broadcastMessage("Info: {}AscEmu {}/{}-{}-{} {}(www.ascemu.org)", MSG_COLOR_WHITE, BuildInfo::hash,
            BuildInfo::config.c_str(), BuildInfo::platform.c_str(), BuildInfo::architecture.c_str(), MSG_COLOR_SEXBLUE);
        _player->broadcastMessage("Online Players: {}{} |rPeak: {}{}|r Accepted Connections: {}{}", MSG_COLOR_SEXBLUE,
            static_cast<uint32_t>(sWorld.getSessionCount()), MSG_COLOR_SEXBLUE, sWorld.getPeakSessionCount(), MSG_COLOR_SEXBLUE, sWorld.getAcceptedConnections());

        _player->broadcastMessage("Uptime: |r{}", sWorld.getWorldUptimeString());
    }
}

void WorldSession::fullLogin(Player* player)
{
    sLogger.debug("WorldSession : Fully loading player {} ({})", player->getLogName(), player->getGuidLow());

    //////////////////////////////////////////////////////////////////////////////////////////
    // basic setup
    SetPlayer(player);
    m_MoverWoWGuid.init(player->getGuid());
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // maybe you logged out inside a bg
    player->logIntoBattleground();
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // start on GM Island or normal position for first login. Check out the config.
    player->setLoginPosition();
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // send feature packet... mostly unknown content.
    SmsgFeatureSystemStatus featurePacket(2, 0);
    sendManagedPacket(featurePacket);

    // 6.x, 7.x and 8.x clients: the expansion of the server (WoD = 5, Legion = 6, BfA = 7)
    SmsgInitialSetup initialSetupPacket(WoW::getClientExpansionLevel(getClientProtocol().expansion), 0);
    sendManagedPacket(initialSetupPacket);
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // dance moves - unknown 2x uint32_t(0)
    SmsgLearnedDanceMoves dancePacket(0, 0);
    sendManagedPacket(dancePacket);
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // hotfix data for cata
    //\todo send Hotfixdata
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // update/set attack speed - mostly 0 on login
    player->updateAttackSpeed();
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // set playerinfo - should be already set, just in case.
    player->setPlayerInfoIfNeeded();
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // account data times - since we just logged in, it is 0
    sendAccountDataTimes(PER_CHARACTER_CACHE_MASK);
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // if we are on a transport we need a lot more checks, otherwise the mapmgr complains
    const bool canEnterWorld = player->logOntoTransport();
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // set db, time and count - our db now knows that we are online.
    CharacterDatabase.execute("UPDATE characters SET online = 1 WHERE guid = %u", player->getGuidLow());
    sLogger.debug("Player {} logged in.", player->getLogName());
    sWorld.incrementPlayerCount(player->getTeam());

    player->m_playedTime[2] = uint32_t(UNIXTIME);
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // send cinematic on first login if we still allow it in the config
    player->sendCinematicOnFirstLogin();
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // send social packets and lists
    player->sendFriendStatus(true);
    player->sendFriendLists(7);

    //////////////////////////////////////////////////////////////////////////////////////////
    // dungeon and raid setup
    // sent from 3.x on
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        player->sendDungeonDifficultyPacket();
        player->sendRaidDifficultyPacket();
    }
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // Send Equipment set list - not sure what the intent was here.
    // sent here up to 3.x
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        player->sendEquipmentSetList();
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // GMMyMaster is a custom addon, we send special chat messages to trigger it.
    // send serverstats (uptime, playerpeak,..)
    // server Message of the day from config (Welcome to the world of warcraft)

    sendMOTD();

    sendServerStats();

    // new since Mop
    {
        std::string timeZone = "Etc/UTC";

        SmsgSetTimeZoneInformation timeZonePacket(timeZone);
        sendManagedPacket(timeZonePacket);
    }

    SmsgHotfixNotifyBlob hotfixPacket;
    sendManagedPacket(hotfixPacket);

    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////
    // the restxp is calculated with our offline time
    if (player->m_isResting)
        player->applyPlayerRestState(true);

    if (player->m_timeLogoff > 0 && player->getLevel() < player->getMaxLevel())
    {
        const uint32_t currenttime = uint32_t(UNIXTIME);
        const uint32_t timediff = currenttime - player->m_timeLogoff;

        if (timediff > 0)
            player->addCalculatedRestXp(timediff);
    }
    //////////////////////////////////////////////////////////////////////////////////////////

    //////////////////////////////////////////////////////////////////////////////////////////

    // Make sure CompleteLoading is always called
    // Without this if player is entering to a faulty map it would not be ever called
    player->setEnteringToWorld();

    // add us to the world if we are not already added
    if (canEnterWorld && !player->getWorldMap())
    {
        const auto mapInfo = sMySQLStore.getWorldMapInfo(player->GetMapId());
        if (mapInfo == nullptr || player->GetMapId() >= MAX_NUM_MAPS)
        {
            sLogger.failure("Player {} can not enter world: map {} has no worldmap_info row or exceeds MAX_NUM_MAPS.", player->getName(), player->GetMapId());
            return;
        }

        WorldMap* map = sMapMgr.findWorldMap(player->GetMapId(), player->GetInstanceID());

        // A continent never fails on the instance id: the layer the player was resolved to
        // can be gone (merged, or a login that returned from a battleground to a stored
        // layer id), the client does not know layers, so it is assigned again here.
        if (map == nullptr)
        {
            const BaseMap* loginBaseMap = sMapMgr.findBaseMap(player->GetMapId());
            if (loginBaseMap && !loginBaseMap->isInstanceableMap())
            {
                map = sMapMgr.resolveContinentForPlayer(player->GetMapId(), player);
                if (map)
                    player->SetInstanceID(static_cast<int32_t>(map->getInstanceId()));
            }
        }

        // The final login destination must already be resolved before
        // LOGIN_VERIFY_WORLD. Never switch maps here after loading started.
        if (map == nullptr)
        {
            sLogger.failure("AddToWorld() failed for Object with GUID {} MapId {} InstanceId {}: resolved login map is unavailable.",
                std::to_string(player->getGuid()), player->GetMapId(), player->GetInstanceID());
            Disconnect();
            return;
        }

        if (!map->onPlayerEnter(player))
        {
            sLogger.failure("Cant Enter World: map attach rejected for Object with GUID {} MapId {} InstanceId {}",
                std::to_string(player->getGuid()), player->GetMapId(), player->GetInstanceID());
            Disconnect();
            return;
        }
    }
    else
    {
        sLogger.failure("Cant Enter World: failed for Object with GUID {} MapId {} InstanceId {}", std::to_string(player->getGuid()), player->GetMapId(), player->GetInstanceID());
    }
    //////////////////////////////////////////////////////////////////////////////////////////

    player->sendSmsgSetupCurrency();

    sHookInterface.OnFullLogin(player);

    // Register the player globally only after the world attach/login lifecycle is complete.
    sObjectMgr.addPlayer(player);

    // completeLoading() runs before the player is registered in ObjectMgr, so the
    // initial Group::Update() skips this member as offline. Refresh the group once
    // more now that the player is both in world and globally registered.
    if (Group* group = player->getGroup())
        group->Update();
}

void WorldSession::handleSetPlayerDeclinedNamesOpcode(WorldPacket& recvPacket)
{
    CmsgSetPlayerDeclinedNames srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
    {
        sLogger.warning("Declined names: failed to parse CMSG_SET_PLAYER_DECLINED_NAMES from account {} (expansion {}, packet size {}).",
            GetAccountId(), static_cast<uint32_t>(getClientProtocol().expansion), recvPacket.size());
        return;
    }

    const uint32_t guidLow = WoWGuid::getLowGuidFromRaw(srlPacket.guid);
    const bool supportsSurnameDeclensions = getClientProtocol().isForever();
    sLogger.debug("Declined names: received request for character {} from account {} ({} name forms, {} surname forms, expansion {}).",
        guidLow, GetAccountId(), srlPacket.declinedNames.size(), srlPacket.declinedSurnames.size(),
        static_cast<uint32_t>(getClientProtocol().expansion));

    uint32_t error = 1;
    if (!worldConfig.server.useDeclinedNames)
    {
        sLogger.warning("Declined names: request for character {} rejected because Server.DeclinedNames is disabled.", guidLow);
    }
    else if (srlPacket.declinedNames.size() != MAX_DECLINED_NAME_CASES
        || (supportsSurnameDeclensions && srlPacket.declinedSurnames.size() != MAX_DECLINED_NAME_CASES))
    {
        sLogger.warning("Declined names: request for character {} contains {} name forms and {} surname forms; expected {} name forms{}.",
            guidLow, srlPacket.declinedNames.size(), srlPacket.declinedSurnames.size(), MAX_DECLINED_NAME_CASES,
            supportsSurnameDeclensions ? " and 5 surname forms" : "");
    }
    else
    {
        std::string characterName;
        std::string characterSurname;
        const bool currentPlayer = _player != nullptr && _player->getGuidLow() == guidLow;

        if (auto characterResult = CharacterDatabase.query(
            "SELECT name, surname FROM characters WHERE guid = %u AND acct = %u", guidLow, GetAccountId()))
        {
            Field* characterFields = characterResult->fetch();
            characterName = characterFields[0].asCString();
            characterSurname = characterFields[1].asCString();
        }

        if (characterName.empty())
        {
            sLogger.warning("Declined names: character {} was not found for account {}.", guidLow, GetAccountId());
        }
        else
        {
            DeclinedNamesArray declinedNames{};
            DeclinedNamesArray declinedSurnames{};
            for (size_t i = 0; i < MAX_DECLINED_NAME_CASES; ++i)
            {
                declinedNames[i] = srlPacket.declinedNames[i];
                if (supportsSurnameDeclensions)
                    declinedSurnames[i] = srlPacket.declinedSurnames[i];
            }

            if (!validateDeclinedNames(characterName, declinedNames))
            {
                sLogger.warning("Declined names: validation failed for character '{}' (guid {}). Forms: '{}', '{}', '{}', '{}', '{}'.",
                    characterName, guidLow, declinedNames[0], declinedNames[1], declinedNames[2],
                    declinedNames[3], declinedNames[4]);
            }
            else if (supportsSurnameDeclensions && !validateDeclinedSurnames(characterSurname, declinedSurnames))
            {
                sLogger.warning("Declined surnames: validation failed for character '{}' (guid {}). Forms: '{}', '{}', '{}', '{}', '{}'.",
                    characterSurname, guidLow, declinedSurnames[0], declinedSurnames[1], declinedSurnames[2],
                    declinedSurnames[3], declinedSurnames[4]);
            }
            else
            {
                if (currentPlayer)
                {
                    _player->saveDeclinedNames(declinedNames, declinedSurnames);
                }
                else
                {
                    std::array<std::string, MAX_DECLINED_NAME_CASES> escapedNames;
                    std::array<std::string, MAX_DECLINED_NAME_CASES> escapedSurnames;
                    for (size_t i = 0; i < MAX_DECLINED_NAME_CASES; ++i)
                    {
                        escapedNames[i] = CharacterDatabase.escapeString(declinedNames[i]);
                        escapedSurnames[i] = CharacterDatabase.escapeString(declinedSurnames[i]);
                    }

                    CharacterDatabase.waitExecute(
                        "REPLACE INTO character_declinedname (guid, genitive, dative, accusative, instrumental, prepositional, "
                        "genitive_surname, dative_surname, accusative_surname, instrumental_surname, prepositional_surname) "
                        "VALUES (%u, '%s', '%s', '%s', '%s', '%s', '%s', '%s', '%s', '%s', '%s')",
                        guidLow, escapedNames[0].c_str(), escapedNames[1].c_str(), escapedNames[2].c_str(),
                        escapedNames[3].c_str(), escapedNames[4].c_str(), escapedSurnames[0].c_str(), escapedSurnames[1].c_str(),
                        escapedSurnames[2].c_str(), escapedSurnames[3].c_str(), escapedSurnames[4].c_str());
                }

                sLogger.debug("Declined names: saved forms for character '{}' (guid {}).", characterName, guidLow);
                error = 0;
            }
        }
    }

    SmsgSetPlayerDeclinedNamesResult managedPacket(error, srlPacket.guid);
    sendManagedPacket(managedPacket);
}

void WorldSession::characterEnumProc(QueryResult* result)
{
    sLogger.debug("characterEnumProc called. Result: {}", result ? "Yes" : "No");
    std::vector<CharEnumData> enumData;

    has_dk = false;
    _side = 255;

    uint8_t charRealCount = 0;

    const auto startTime = Util::TimeNow();

    if (result)
    {
        do
        {
            Field* fields = result->fetch();

            CharEnumData charEnum;

            charEnum.guid = fields[0].asUint64();
            charEnum.level = fields[1].asUint8();
            charEnum.race = fields[2].asUint8();
            charEnum.Class = fields[3].asUint8();

            if (sMySQLStore.getPlayerCreateInfo(charEnum.race, charEnum.Class) == nullptr)
            {
                sLogger.debug("Class {} and race {} have no player create info for build {} - skipped",
                    static_cast<uint32_t>(charEnum.Class),
                    static_cast<uint32_t>(charEnum.race),
                    WoW::getDBDataBuildExpansion(WoW::getServerExpansion()));
                continue;
            }

            charEnum.gender = fields[4].asUint8();
            charEnum.bytes = fields[5].asUint32();
            charEnum.bytes2 = fields[6].asUint32();
            charEnum.name = fields[7].asCString();
            charEnum.x = fields[8].asFloat();
            charEnum.y = fields[9].asFloat();
            charEnum.z = fields[10].asFloat();
            charEnum.mapId = fields[11].asUint32();
            charEnum.zoneId = fields[12].asUint32();
            charEnum.banned = fields[13].asUint32();

            charEnum.deathState = fields[15].asUint32();
            charEnum.loginFlags = fields[16].asUint32();
            charEnum.flags = fields[17].asUint32();
            charEnum.guildId = fields[18].asUint32();
            charEnum.surname = fields[19].asCString();
            const char* genitiveName = fields[20].asCString();

            if (_side == 255)
                _side = getSideByRace(charEnum.race);

            has_level_55_char = has_level_55_char || (charEnum.level >= 55);
            has_dk = has_dk || (charEnum.Class == DEATHKNIGHT);

            charEnum.char_flags = 0;

            if (charEnum.banned && (charEnum.banned < 10 || charEnum.banned >static_cast<uint32_t>(UNIXTIME)))
                charEnum.char_flags |= CHARACTER_SCREEN_FLAG_BANNED;
            if (charEnum.deathState != 0)
                charEnum.char_flags |= CHARACTER_SCREEN_FLAG_DEAD;
            if (charEnum.flags & PLAYER_FLAG_NOHELM)
                charEnum.char_flags |= CHARACTER_SCREEN_FLAG_HIDE_HELM;
            if (charEnum.flags & PLAYER_FLAG_NOCLOAK)
                charEnum.char_flags |= CHARACTER_SCREEN_FLAG_HIDE_CLOAK;
            if (charEnum.loginFlags == 1)
                charEnum.char_flags |= CHARACTER_SCREEN_FLAG_FORCED_RENAME;
            if (worldConfig.server.useDeclinedNames && genitiveName != nullptr && genitiveName[0] != '\0')
                charEnum.char_flags |= CHARACTER_SCREEN_FLAG_DECLINED;

            // read by the character lists from 3.x on
            switch (charEnum.loginFlags)
            {
                case LOGIN_CUSTOMIZE_LOOKS:
                    charEnum.customization_flag = CHAR_CUSTOMIZE_FLAG_CUSTOMIZE;
                    break;
                case LOGIN_CUSTOMIZE_RACE:
                    charEnum.customization_flag = CHAR_CUSTOMIZE_FLAG_RACE;
                    break;
                case LOGIN_CUSTOMIZE_FACTION:
                    charEnum.customization_flag = CHAR_CUSTOMIZE_FLAG_FACTION;
                    break;
                default:
                    charEnum.customization_flag = CHAR_CUSTOMIZE_FLAG_NONE;
            }

            charEnum.pet_data.display_id = 0;
            charEnum.pet_data.level = 0;
            charEnum.pet_data.family = 0;

            // death knights and mages have pets from 3.x on
            const bool hasPetClass = charEnum.Class == WARLOCK || charEnum.Class == HUNTER
                || (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && (charEnum.Class == DEATHKNIGHT || charEnum.Class == MAGE));
            if (hasPetClass)
            {
                auto player_pet_db_result = CharacterDatabase.query("SELECT entry, model, level FROM playerpets WHERE ownerguid = %u "
                    "AND active = TRUE AND alive = TRUE LIMIT 1;", WoWGuid::getLowGuidFromRaw(charEnum.guid));
                if (player_pet_db_result)
                {
                    if (const auto petInfo = sMySQLStore.getCreatureProperties(player_pet_db_result->fetch()[0].asUint32()))
                    {
                        charEnum.pet_data.display_id = player_pet_db_result->fetch()[1].asUint32();
                        charEnum.pet_data.level = player_pet_db_result->fetch()[2].asUint32();
                        charEnum.pet_data.family = petInfo->Family;
                    }
                }
            }

            // items outside the inventory (mail, auction) carry slot -1
            auto item_db_result = CharacterDatabase.query("SELECT slot, entry, enchantments FROM playeritems "
                "WHERE ownerguid=%u AND containerslot = '-1' AND slot >= 0 AND (slot < %u OR slot BETWEEN %u AND %u)",
                WoWGuid::getLowGuidFromRaw(charEnum.guid), uint32_t(EQUIPMENT_SLOT_END), uint32_t(INVENTORY_SLOT_BAG_START), uint32_t(INVENTORY_SLOT_BAG_END - 1));

            memset(charEnum.player_items, 0, sizeof(PlayerItem) * DBC_PLAYER_ITEMS);

            if (item_db_result)
            {
                do
                {
                    int8_t item_slot = item_db_result->fetch()[0].asInt8();
                    if (item_slot >= INVENTORY_SLOT_BAG_START)
                        item_slot = static_cast<int8_t>(EQUIPMENT_SLOT_END + (item_slot - INVENTORY_SLOT_BAG_START));   // the bags follow the equipment
                    if (item_slot < 0 || item_slot >= DBC_PLAYER_ITEMS)
                        continue;
                    const uint32_t itemId = item_db_result->fetch()[1].asUint32();
                    const auto itemProperties = sMySQLStore.getItemProperties(itemId);
                    if (itemProperties)
                    {
                        charEnum.player_items[item_slot].itemId = itemId;
                        charEnum.player_items[item_slot].displayId = itemProperties->DisplayInfoID;
                        charEnum.player_items[item_slot].inventoryType = static_cast<uint8_t>(itemProperties->InventoryType);
                        charEnum.player_items[item_slot].subclass = static_cast<uint8_t>(itemProperties->SubClass);

                        // a client with its own item data numbers the display ids differently than the item table
                        // (the appearance tables since 7.x), its store carries the ids the client expects
                        if (WoW::hasOwnClientData(WoW::getServerExpansion()))
                        {
                            if (const auto itemEntry = sItemStore.lookupEntry(itemId); itemEntry != nullptr && itemEntry->displayId != 0)
                            {
                                charEnum.player_items[item_slot].displayId = itemEntry->displayId;
                                charEnum.player_items[item_slot].inventoryType = static_cast<uint8_t>(itemEntry->inventoryType);
                                charEnum.player_items[item_slot].subclass = static_cast<uint8_t>(itemEntry->itemSubClass);
                                charEnum.player_items[item_slot].sheatheCategory = static_cast<uint8_t>(itemEntry->sheath);
                            }
                        }

                        std::string enchant_field = item_db_result->fetch()[2].asCString();
                        if (!enchant_field.empty())
                        {
                            std::vector<std::string> enchants = AscEmu::Util::Strings::split(enchant_field, ";");
                            uint32_t enchant_id;
                            uint32_t enchslot;

                            for (auto& enchant : enchants)
                            {
                                if (sscanf(enchant.c_str(), "%u,0,%u", &enchant_id, &enchslot) == 2)
                                {
                                    // 4.x shows the transmogrified look
                                    if (WoW::isServerExpansion(WoW::Expansion::_Cata) && enchslot == TRANSMOGRIFY_ENCHANTMENT_SLOT)
                                    {
                                        if (const auto properties = sMySQLStore.getItemProperties(enchant_id))
                                            charEnum.player_items[item_slot].displayId = properties->DisplayInfoID;
                                    }
                                    // Only Display Perm Enchants on Weapons
                                    if ((item_slot == EQUIPMENT_SLOT_MAINHAND || item_slot == EQUIPMENT_SLOT_OFFHAND) && enchslot == PERM_ENCHANTMENT_SLOT)
                                    {
                                        const auto spellItemEnchantmentEntry = sSpellItemEnchantmentStore.lookupEntry(enchant_id);
                                        if (spellItemEnchantmentEntry != nullptr)
                                            charEnum.player_items[item_slot].enchantmentId = spellItemEnchantmentEntry->visual;
                                    }
                                }
                            }
                        }
                    }
                } while (item_db_result->nextRow());
            }

            // save data to serialize it in packet serialisation SmsgEnumCharactersResult.
            enumData.push_back(charEnum);

            ++charRealCount;
        } while (result->nextRow());
    }

    // 9.x and later: the look as the stored customization choices
    if (!enumData.empty())
    {
        std::stringstream guids;
        for (const auto& data : enumData)
            guids << (guids.tellp() > 0 ? "," : "") << static_cast<uint32_t>(data.guid);

        if (auto customizationResult = CharacterDatabase.query("SELECT guid, option_id, choice_id FROM character_customizations WHERE guid IN (%s) ORDER BY guid, option_id", guids.str().c_str()))
        {
            do
            {
                Field* fields = customizationResult->fetch();
                const auto guid = fields[0].asUint32();
                for (auto& data : enumData)
                    if (static_cast<uint32_t>(data.guid) == guid)
                        data.customizations.push_back({ fields[1].asUint32(), fields[2].asUint32() });
            } while (customizationResult->nextRow());
        }
    }

    sLogger.debug("Character Enum Built in {} ms.", static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));
    SmsgEnumCharactersResult enumPacket(charRealCount, enumData);
    sendManagedPacket(enumPacket);

    // 1.60: the restrictions of the listed characters come first
    if (getClientProtocol().isForever() && !enumData.empty())
    {
        std::vector<uint32_t> listedCharacters;
        for (const auto& data : enumData)
            listedCharacters.push_back(WoWGuid::getLowGuidFromRaw(data.guid));

        SmsgRegionwideCharacterRestrictionsData restrictions(std::move(listedCharacters));
        sendManagedPacket(restrictions);
    }

    // 11.x: the warband scenes of the account follow the character list
    if (getClientProtocol().isTheWarWithinOrLater())
    {
        SmsgAccountItemCollectionData warbandScenes(7);
        sendManagedPacket(warbandScenes);
    }
}

void WorldSession::handleCharEnumOpcode(WorldPacket& /*recvPacket*/)
{
    sLogger.debug("handleCharEnumOpcode called");
    auto asyncQuery = std::make_unique<AsyncQuery>(std::make_unique<SQLClassCallbackP1<World, uint32_t>>(&sWorld,
        &World::sendCharacterEnumToAccountSession, GetAccountId()));

    asyncQuery->addQuery("SELECT characters.guid, level, race, class, gender, bytes, bytes2, name, positionX, positionY, "
        "positionZ, mapId, zoneId, banned, restState, deathstate, login_flags, player_flags, guild_members.guildId, characters.surname, character_declinedname.genitive "
        "FROM characters LEFT JOIN guild_members ON characters.guid = guild_members.playerid "
        "LEFT JOIN character_declinedname ON characters.guid = character_declinedname.guid "
        "WHERE acct=%u ORDER BY characters.guid LIMIT 10",
        GetAccountId());

    CharacterDatabase.queueAsyncQuery(std::move(asyncQuery));
}

void WorldSession::loadAccountDataProc(QueryResult* result)
{
    if (result == nullptr)
    {
        CharacterDatabase.execute("INSERT INTO account_data VALUES(%u, '', '', '', '', '', '', '', '', '')", _accountId);
        return;
    }

    for (uint8_t i = 0; i < 7; ++i)
    {
        const char* accountData = result->fetch()[1 + i].asCString();
        const size_t length = accountData ? strlen(accountData) : 0;
        if (length > 1)
        {
            auto d = std::make_unique<char[]>(length + 1);
            memcpy(d.get(), accountData, length + 1);
            SetAccountData(i, std::move(d), true, static_cast<uint32_t>(length));
        }
    }
}
