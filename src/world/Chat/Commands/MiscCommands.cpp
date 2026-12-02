/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Chat/ChatDefines.hpp"
#include "Chat/ChatCommand.hpp"
#include "Chat/ChatCommandHandler.hpp"
#include "Logging/Logger.hpp"
#include "Management/ObjectMgr.hpp"
#include "Management/Battleground/Battleground.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Players/Player.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Server/EventMgr.h"
#include "Server/World.h"
#include "Server/WorldSession.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/WorldSocket.hpp"
#include "Server/LogonCommClient/LogonCommHandler.h"
#include "Spell/Spell.hpp"
#include "Spell/SpellMgr.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Utilities/Strings.hpp"

#include <charconv>

// .command
bool ChatCommandHandler::handleCommandsCommand(const char* args, WorldSession* m_session)
{
    std::string output;
    uint32_t count = 0;

    output = "Available commands: \n\n";

    for (const auto& table : sCommandTableStorage.getCommandRegistry())
    {
        if (std::string top; *args && !resolveTopLevelAbbrev(args, m_session, top))
            continue;

        if (table.commandPermission == "z")
        {
            output += "|cffff6060";
            output += table.command;
            output += "|r, ";
        }
        else if (table.commandPermission == "m")
        {
            output += "|cff00ffff";
            output += table.command;
            output += "|r, ";
        }
        else if (table.commandPermission == "c")
        {
            output += "|cff00ff00";
            output += table.command;
            output += "|r, ";
        }
        else
        {
            output += "|cff00ccff";
            output += table.command;
            output += "|r, ";
        }

        count++;
        if (count == 5) // 5 per line
        {
            output += "\n";
            count = 0;
        }
    }
    if (count)
        output += "\n";

    SendMultilineMessage(m_session, output.c_str());

    return true;
}

bool ChatCommandHandler::showHelpForCommand(WorldSession* m_session, const char* args)
{
    auto& reg = sCommandTableStorage.getCommandRegistry();

    // normalize input: strip leading spaces and an optional dot
    std::string_view sv = args ? std::string_view(args) : std::string_view{};
    size_t i = 0;

    while (i < sv.size() && std::isspace(static_cast<unsigned char>(sv[i])))
        ++i;

    // be consequent if you allow '.' or '!' in the normalization, you need to allow it here too
    if (i < sv.size() && (sv[i] == '.' || sv[i] == '!'))
        ++i;

    while (i < sv.size() && std::isspace(static_cast<unsigned char>(sv[i])))
        ++i;

    sv.remove_prefix(i);
    if (sv.empty())
        return false;

    // split input into tokens (views)
    std::vector<std::string_view> tokens;
    {
        size_t p = 0;
        while (p < sv.size())
        {
            while (p < sv.size() && std::isspace(static_cast<unsigned char>(sv[p])))
                ++p;

            if (p >= sv.size())
                break;

            size_t q = p;
            while (q < sv.size() && !std::isspace(static_cast<unsigned char>(sv[q])))
                ++q;

            tokens.emplace_back(sv.substr(p, q - p));
            p = q;
        }
    }

    if (tokens.empty())
        return false;

    // resolve ONLY the first token to a top-level command
    std::string top;
    if (!resolveTopLevelAbbrev(tokens[0], m_session, top))
        return false; // unknown/ambiguous top-level

    auto lo = [](char c) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    };

    auto istarts_with = [&](std::string_view a, std::string_view b) {
        if (b.size() > a.size())
            return false;

        for (size_t k = 0; k < b.size(); ++k)
            if (lo(a[k]) != lo(b[k]))
                return false;

        return true;
    };

    // exact depth we want help for (do NOT auto-descend)
    const size_t wantedDepth = tokens.size();

    // Try to find an entry exactly at that depth: first word == resolved top-level,
    // the remaining words are matched by abbreviation.
    const ChatCommand* match = nullptr;

    for (const auto& e : reg)
    {
        if (e.command.empty())
            continue;

        // split command into words
        std::vector<std::string> words;
        {
            std::istringstream is(e.command);
            for (std::string w; is >> w;)
                words.push_back(std::move(w));
        }

        if (words.size() != wantedDepth)
            continue; // exact depth only

        if (words.empty())
            continue;

        // first word must equal resolved top (case-insensitive)
        if (words[0].size() != top.size())
        {
            continue;
        }


        bool eq = true;
        for (size_t k = 0; k < top.size(); ++k)
        {
            if (lo(words[0][k]) != lo(top[k]))
            {
                eq = false; break;
            }
        }
        if (!eq) continue;


        // remaining words matched by abbreviation
        bool ok = true;
        for (size_t w = 1; w < wantedDepth; ++w)
        {
            if (!istarts_with(words[w], tokens[w]))
            {
                ok = false;
                break;
            }
        }

        if (!ok)
            continue;

        const char perm = e.commandPermission.empty() ? '0' : e.commandPermission[0];
        if (perm != '0' && !m_session->CanUseCommand(perm))
            continue;

        match = &e;
        break;
    }

    if (match)
    {
        // exact-depth entry exists → show its help (or say there is none)
        if (!match->help.empty())
            SendMultilineMessage(m_session, match->help.c_str());
        else
            systemMessage(m_session, "There is no help for that command");

        return true;
    }

    // No exact-depth entry → treat as a node: list children under that prefix.
    // Build the typed prefix string: <top> + the typed (abbrev) tokens joined by spaces.
    std::string typedPrefix = top;
    for (size_t t = 1; t < tokens.size(); ++t)
    {
        typedPrefix.push_back(' ');
        typedPrefix.append(tokens[t].data(), tokens[t].size());
    }

    // But for listing children we need the *resolved* prefix (first word = resolved top),
    // without auto-resolving further words. So children start with "<top> ".
    const std::string listPrefix = top + ' ';

    bool any = false;
    for (const auto& cmd : reg)
    {
        if (cmd.command.size() <= listPrefix.size())
            continue;

        // starts with "<top> " (case-insensitive)
        bool starts = true;
        for (size_t k = 0; k < listPrefix.size(); ++k)
        {
            if (lo(cmd.command[k]) != lo(listPrefix[k]))
            {
                starts = false;
                break;
            }
        }

        if (!starts)
            continue;

        const char perm = cmd.commandPermission.empty() ? '0' : cmd.commandPermission[0];
        if (perm != '0' && !m_session->CanUseCommand(perm))
            continue;

        // show only the remainder after "<top> "
        auto help = cmd.help.empty() ? "No Help Available" : cmd.help;

        blueSystemMessage(m_session, " {} - {}", cmd.command.substr(listPrefix.size()), help);

        any = true;
    }

    if (!any)
        systemMessage(m_session, "There is no help for that command");
    else
        greenSystemMessage(m_session, "Available Subcommands:");

    return true;
}

// .help
bool ChatCommandHandler::handleHelpCommand(const char* args, WorldSession* m_session)
{
    if (!args || !*args)
        return false;

    if (!showHelpForCommand(m_session, args))
        redSystemMessage(m_session, "Sorry, no help was found for this command, or that command does not exist.");

    return true;
}

//.mount
bool ChatCommandHandler::HandleMountCommand(const char* args, WorldSession* m_session)
{
    Unit* unit_target = GetSelectedUnit(m_session, true);
    if (unit_target == nullptr)
        return true;

    if (!args)
    {
        redSystemMessage(m_session, "No model specified!");
        return true;
    }

    uint32_t modelid = std::stoul(args);
    if (!modelid)
    {
        redSystemMessage(m_session, "No model specified!");
        return true;
    }

    if (unit_target->getMountDisplayId() != 0)
    {
        redSystemMessage(m_session, "Target is already mounted.");
        return true;
    }

    unit_target->setMountDisplayId(modelid);

    blueSystemMessage(m_session, "Used mount command to model {}.", modelid);
    sGMLog.writefromsession(m_session, "Used mount command to model {}.", modelid);

    return true;
}

//.dismount
bool ChatCommandHandler::HandleDismountCommand(const char* /*args*/, WorldSession* m_session)
{
    Unit* unit_target = GetSelectedUnit(m_session, true);
    if (unit_target == nullptr)
        return true;

    if (unit_target->getMountDisplayId() == 0)
    {
        redSystemMessage(m_session, "Target is not mounted.");
        return true;
    }

    if (unit_target->isPlayer())
        static_cast<Player*>(unit_target)->dismount();

    unit_target->setMountDisplayId(0);

    blueSystemMessage(m_session, "Target is now unmounted.");
    return true;
}

//.gocreature
bool ChatCommandHandler::HandleGoCreatureSpawnCommand(const char* args, WorldSession* m_session)
{
    uint32_t spawnId = 0;
    auto [ptr, ec] = std::from_chars(args, args + std::strlen(args), spawnId);

    if (ec != std::errc{})
    {
        redSystemMessage(m_session, "Command must be in format: .gocreature <creature_spawnid>.");
        return true;
    }

    for (const auto& creatureSpawnMap : sMySQLStore._creatureSpawnsStore)
    {
        if (creatureSpawnMap.empty())
            continue;

        for (const auto& creatureSpawn : creatureSpawnMap)
        {
            if (creatureSpawn->id == spawnId)
            {
                m_session->GetPlayer()->safeTeleport(creatureSpawn->mapId, 0, creatureSpawn->spawnPoint);
                return true;
            }
        }
    }

    redSystemMessage(m_session, "No creature found in creature_spawns table with id {}.", spawnId);
    return true;
}

//.gogameobject
bool ChatCommandHandler::HandleGoGameObjectSpawnCommand(const char* args, WorldSession* m_session)
{
    uint32_t spawnId = 0;

    if (auto [ptr, ec] = std::from_chars(args, args + std::strlen(args), spawnId); ec != std::errc{})
    {
        redSystemMessage(m_session, "Command must be in format: .gogameobject <gameobject_spawnid>.");
        return true;
    }

    for (const auto& goSpawnMap : sMySQLStore._gameobjectSpawnsStore)
    {
        if (goSpawnMap.empty())
            continue;

        for (const auto& goSpawn : goSpawnMap)
        {
            if (goSpawn->id == spawnId)
            {
                m_session->GetPlayer()->safeTeleport(goSpawn->map, 0, LocationVector(goSpawn->spawnPoint.x, goSpawn->spawnPoint.y, goSpawn->spawnPoint.z));
                return true;
            }
        }
    }

    redSystemMessage(m_session, "No gameobject found in gameobject_spawns table with id {}.", spawnId);
    return true;
}

//.gostartlocation
bool ChatCommandHandler::HandleGoStartLocationCommand(const char* args, WorldSession* m_session)
{
    auto playerTarget = GetSelectedPlayer(m_session, true, true);
    if (playerTarget == nullptr)
        return true;

    std::string race;
    uint8_t raceId = 0;
    uint8_t classId = 0;

    const bool cataclysmRaces = WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata);
    if (strlen(args) > 0)
    {
        race = args;
        if (race == "human")
            raceId = 1;
        else if (race == "orc")
            raceId = 2;
        else if (race == "dwarf")
            raceId = 3;
        else if (race == "nightelf")
            raceId = 4;
        else if (race == "undead")
            raceId = 5;
        else if (race == "tauren")
            raceId = 6;
        else if (race == "gnome")
            raceId = 7;
        else if (race == "troll")
            raceId = 8;
        else if (race == "goblin" && cataclysmRaces)
            raceId = 9;
        else if (race == "bloodelf")
            raceId = 10;
        else if (race == "draenei")
            raceId = 11;
        else if (race == "deathknight")
            classId = 6;
        else if (race == "worgen" && cataclysmRaces)
            raceId = 22;
        else
        {
            if (cataclysmRaces)
                redSystemMessage(m_session, "Invalid start location! Valid locations are: human, dwarf, gnome, nightelf, draenei, orc, troll, goblin, tauren, undead, bloodelf, worgen, deathknight");
            else
                redSystemMessage(m_session, "Invalid start location! Valid locations are: human, dwarf, gnome, nightelf, draenei, orc, troll, tauren, undead, bloodelf, deathknight");
            return true;
        }
    }
    else
    {
        raceId = playerTarget->getRace();
        classId = playerTarget->getClass();
        race = "own";
    }

    PlayerCreateInfo const* playerInfo = nullptr;
    for (uint8_t i = 1; i <= 11; ++i)
    {
        playerInfo = sMySQLStore.getPlayerCreateInfo((raceId ? raceId : i), (classId ? classId : i));
        if (playerInfo != nullptr)
            break;
    }

    if (playerInfo == nullptr)
    {
        redSystemMessage(m_session, "Internal error: Could not find create info for race {} and class {}.", raceId, classId);
        return false;
    }

    greenSystemMessage(m_session, "Teleporting {} to {} starting location.", playerTarget->getName(), race);

    playerTarget->safeTeleport(playerInfo->mapId, 0, LocationVector(playerInfo->positionX, playerInfo->positionY, playerInfo->positionZ));
    return true;
}

//.gotrig
bool ChatCommandHandler::HandleGoTriggerCommand(const char* args, WorldSession* m_session)
{
    uint32_t triggerId;
    int32_t instanceId = 0;

    if (sscanf(args, "%u %d", &triggerId, &instanceId) < 1)
    {
        redSystemMessage(m_session, "Command must be at least in format: .gotrig <trigger_id>.");
        redSystemMessage(m_session, "You can use: .gotrig <trigger_id> <instance_id>");
        return true;
    }

    auto areaTriggerEntry = sAreaTriggerStore.lookupEntry(triggerId);
    if (areaTriggerEntry == nullptr)
    {
        redSystemMessage(m_session, "Could not find trigger {}", args);
        return true;
    }

    m_session->GetPlayer()->safeTeleport(areaTriggerEntry->mapId, instanceId, LocationVector(areaTriggerEntry->x, areaTriggerEntry->y, areaTriggerEntry->z, areaTriggerEntry->boxRadius));
    blueSystemMessage(m_session, "Teleported to trigger {} on [{}][{}][{}][{}]", areaTriggerEntry->id, areaTriggerEntry->mapId, areaTriggerEntry->x, areaTriggerEntry->y, areaTriggerEntry->z);
    return true;
}

//.kill - kills target or player with <name>
bool ChatCommandHandler::HandleKillCommand(const char* args, WorldSession* m_session)
{
    bool is_name_set = false;
    auto unit_target = GetSelectedUnit(m_session);

    if (*args)
        is_name_set = true;

    if (is_name_set)
    {
        auto named_player = sObjectMgr.getPlayer(args, false);
        if (named_player == nullptr)
        {
            redSystemMessage(m_session, "Player {} is not online or does not exist!", args);
            return true;
        }
        named_player->die(nullptr, 0, 0);
        redSystemMessage(named_player->getSession(), "You were killed by GM {}.", m_session->GetPlayer()->getName());
        greenSystemMessage(m_session, "Killed player {}.", named_player->getName());
        sGMLog.writefromsession(m_session, "Killed player {} (guid: {}).", named_player->getName(), named_player->getGuid());
    }
    else
    {
        if (unit_target != nullptr)
        {
            switch (unit_target->getObjectTypeId())
            {
                case TYPEID_UNIT:
                {
                    auto creature = static_cast<Creature*>(unit_target);
                    auto kill_spell = sSpellMgr.getSpellInfo(5);
                    if (kill_spell == nullptr)
                        return true;

                    SpellCastTargets targets(unit_target->getGuid());
                    Spell* spell = sSpellMgr.newSpell(m_session->GetPlayer(), kill_spell, true, 0);
                    spell->prepare(&targets);

                    greenSystemMessage(m_session, "Killed Creature {}.", creature->GetCreatureProperties()->Name);
                    sGMLog.writefromsession(m_session, "Killed creature {} (entry: {}, spawn ID: {}).", creature->GetCreatureProperties()->Name, creature->getEntry(), creature->getSpawnId());
                    break;
                }
                case TYPEID_PLAYER:
                {
                    auto player = static_cast<Player*>(unit_target);

                    player->setHealth(0);
                    player->die(nullptr, 0, 0);
                    redSystemMessage(player->getSession(), "You were killed by GM {}.", m_session->GetPlayer()->getName());
                    greenSystemMessage(m_session, "Killed player {}.", player->getName());
                    sGMLog.writefromsession(m_session, "Killed player {} (guid: {}).", player->getName(), player->getGuid());
                    break;
                }
                default:
                    redSystemMessage(m_session, "Failed to execute the kill command.");
                    break;
            }
        }
        else
        {
            redSystemMessage(m_session, "No target selected and no player name specified.");
            redSystemMessage(m_session, "Use .kill on a selected player or creature.");
            redSystemMessage(m_session, "Use .kill <playername> to kill a player.");
            return true;
        }
    }

    return true;
}

//.revive - revives self or player with <name>
// if player is not dead, player is revived to full health and mana
bool ChatCommandHandler::HandleReviveCommand(const char* args, WorldSession* m_session)
{
    Player* reviveTarget = nullptr;
    if (*args)
        reviveTarget = sObjectMgr.getPlayer(args, false);
    else
        reviveTarget = GetSelectedPlayer(m_session, false, true);

    if (reviveTarget == nullptr)
    {
        redSystemMessage(m_session, "Player not found!");
        return true;
    }

    const auto revivedSelf = reviveTarget == m_session->GetPlayer();
    if (reviveTarget->isDead())
    {
        reviveTarget->setMoveRoot(false);
        reviveTarget->resurrect();

        if (!revivedSelf)
            greenSystemMessage(m_session, "Player {} revived.", reviveTarget->getName());
    }

    reviveTarget->setFullHealthMana();

    // write to GM log
    if (revivedSelf)
        sGMLog.writefromsession(m_session, "Revived self.");
    else
        sGMLog.writefromsession(m_session, "Revived player {}.", reviveTarget->getName());

    return true;
}

//.root
bool ChatCommandHandler::HandleRootCommand(const char* /*args*/, WorldSession* m_session)
{
    Unit* unit = GetSelectedUnit(m_session, true);
    if (unit == nullptr)
        return true;

    unit->setMoveRoot(true);

    if (unit->isPlayer())
    {
        systemMessage(m_session, "Rooted player {}.", static_cast<Player*>(unit)->getName());
        blueSystemMessage(static_cast<Player*>(unit)->getSession(), "You were rooted by GM {}.", m_session->GetPlayer()->getName());
        sGMLog.writefromsession(m_session, "Rooted player {}.", static_cast<Player*>(unit)->getName());
    }
    else
    {
        blueSystemMessage(m_session, "Rooting creature {}.", static_cast<Creature*>(unit)->GetCreatureProperties()->Name);
        sGMLog.writefromsession(m_session, "Rooted creature {}.", static_cast<Creature*>(unit)->GetCreatureProperties()->Name);
    }

    return true;
}

//.unroot
bool ChatCommandHandler::HandleUnrootCommand(const char* /*args*/, WorldSession* m_session)
{
    auto unit = GetSelectedUnit(m_session, true);
    if (unit == nullptr)
        return true;

    unit->setMoveRoot(false);

    if (unit->isPlayer())
    {
        systemMessage(m_session, "Unrooted player {}.", static_cast<Player*>(unit)->getName());
        blueSystemMessage(static_cast<Player*>(unit)->getSession(), "You were unrooted by GM {}.", m_session->GetPlayer()->getName());
        sGMLog.writefromsession(m_session, "Unrooted player {}.", static_cast<Player*>(unit)->getName());
    }
    else
    {
        blueSystemMessage(m_session, "Unrooting creature {}.", static_cast<Creature*>(unit)->GetCreatureProperties()->Name);
        sGMLog.writefromsession(m_session, "Unrooted creature {}.", static_cast<Creature*>(unit)->GetCreatureProperties()->Name);
    }

    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////
// .kick commands
//.kick player
bool ChatCommandHandler::HandleKickByNameCommand(const char* args, WorldSession* m_session)
{
    if (!args)
    {
        redSystemMessage(m_session, "Player name required.");
        redSystemMessage(m_session, "Usage: .kick player <player_name>");
        redSystemMessage(m_session, "Optional: .kick player <player_name> <reason>");
        return true;
    }

    char* player_name = strtok((char*)args, " ");
    auto player_target = sObjectMgr.getPlayer(player_name, false);
    if (player_target != nullptr)
    {
        char* reason = strtok(nullptr, "\n");
        std::string kickreason = "No reason";

        if (reason)
            kickreason = reason;

        blueSystemMessage(m_session, "Kicked player {} from the server. Reason: {}.", player_target->getName(), kickreason);
        sGMLog.writefromsession(m_session, "Kicked player {} from the server. Reason: {}.", player_target->getName(), kickreason);

        if (!m_session->CanUseCommand('z') && player_target->getSession()->CanUseCommand('z'))
        {
            redSystemMessage(m_session, "You cannot kick {} because their permissions outrank yours.", player_target->getName());
            return true;
        }

        if (worldConfig.gm.worldAnnounceOnKickPlayer)
        {
            std::stringstream worldAnnounce;
            worldAnnounce << MSG_COLOR_RED << "GM: " << player_target->getName().c_str() << " was kicked from the server by " << m_session->GetPlayer()->getName().c_str() << ". Reason: " << kickreason;
            sWorld.sendMessageToAll(worldAnnounce.str(), nullptr);
        }

        systemMessage(player_target->getSession(), "You are being kicked from the server by GM {}. Reason: {}.", m_session->GetPlayer()->getName(), kickreason);
        player_target->kickFromServer(6000);
        return true;
    }
    redSystemMessage(m_session, "Player is not online at the moment.");

    return true;
}

//.kick account
bool ChatCommandHandler::HandleKKickBySessionCommand(const char* args, WorldSession* m_session)
{
    if (!args)
    {
        redSystemMessage(m_session, "A account name is required!");
        redSystemMessage(m_session, "Usage: .kick account <account_name>");
        return true;
    }

    char* player_name = strtok((char*)args, " ");
    auto player_target = sObjectMgr.getPlayer(player_name, false);
    if (player_target != nullptr)
    {
        if (!m_session->CanUseCommand('z') && player_target->getSession()->CanUseCommand('z'))
        {
            redSystemMessage(m_session, "You cannot kick {}, a GM whose permissions outrank yours.", player_target->getName());
            return true;
        }

        sWorld.disconnectSessionByAccountName(args, m_session);
        sGMLog.writefromsession(m_session, "Kicked player on account {}.", args);
    }
    else
    {
        redSystemMessage(m_session, "Player is not online at the moment.");
    }

    return true;
}

//.kick ip
bool ChatCommandHandler::HandleKickByIPCommand(const char* args, WorldSession* m_session)
{
    if (!args || strlen(args) < 8)
    {
        redSystemMessage(m_session, "An IP is required!");
        redSystemMessage(m_session, "Usage: .kick ip <ip_address>");
        return true;
    }

    sWorld.disconnectSessionByIp(args, m_session);
    sGMLog.writefromsession(m_session, "Kicked players with IP address {}.", args);

    return true;
}

//.worldport
bool ChatCommandHandler::HandleWorldPortCommand(const char* args, WorldSession* m_session)
{
    if (!args || !*args)
    {
        redSystemMessage(m_session, "You have to use at least .worldport <mapid> <x> <y> <z> [o] [force]");
        return true;
    }

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float o = 0.0f;
    uint32_t mapId = 0;
    char extraFlag[16] = {};

    const int parsed = std::sscanf(args, "%u %f %f %f %f %15s", &mapId, &x, &y, &z, &o, extraFlag);
    if (parsed < 4)
    {
        redSystemMessage(m_session, "You have to use at least .worldport <mapid> <x> <y> <z>");
        return true;
    }

    // Handle optional 'force' passed as 5th argument without orientation
    bool force = (parsed == 6 && std::strcmp(extraFlag, "force") == 0);
    if (parsed == 4)
    {
        char optArg[16] = {};
        if (std::sscanf(args, "%*u %*f %*f %*f %15s", optArg) == 1 && std::strcmp(optArg, "force") == 0)
        {
            o = 0.0f;
            force = true;
        }
    }

    // Guard against NaN/Inf (which bypass < and > comparisons) and out-of-bounds coordinates
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || !std::isfinite(o) ||
        x >= visibility::Terrain::MaxX || x <= visibility::Terrain::MinX ||
        y >= visibility::Terrain::MaxY || y <= visibility::Terrain::MinY)
    {
        redSystemMessage(m_session, "<x> <y> <z> value is out of range!");
        return true;
    }

    const auto* mapEntry = sMapStore.lookupEntry(mapId);
    if (!mapEntry)
    {
        redSystemMessage(m_session, "Invalid map ID %u!", mapId);
        return true;
    }

    // Verify ADT map tile exists on maps that use terrain tiles (WMO-only maps like Deeprun Tram 369 have none)
    if (!force)
    {
        const auto tileX = static_cast<uint32_t>((visibility::Terrain::MaxX - x) / visibility::Terrain::TileSize);
        const auto tileY = static_cast<uint32_t>((visibility::Terrain::MaxY - y) / visibility::Terrain::TileSize);

        char mapPath[64];
        std::snprintf(mapPath, sizeof(mapPath), "./maps/%04u_%02u_%02u.map", mapId, tileX, tileY);

        std::error_code ec;
        if (!std::filesystem::exists(mapPath, ec))
        {
            char prefix[8];
            std::snprintf(prefix, sizeof(prefix), "%04u_", mapId);
            const std::string_view prefixView(prefix);

            bool mapUsesTerrainTiles = false;
            for (const auto& entry : std::filesystem::directory_iterator("./maps", ec))
            {
                if (!entry.is_regular_file(ec))
                    continue;

                const auto filename = entry.path().filename().string();
                if (filename.starts_with(prefixView) && filename.ends_with(".map"))
                {
                    mapUsesTerrainTiles = true;
                    break;
                }
            }

            if (mapUsesTerrainTiles)
            {
                redSystemMessage(m_session, "Target map tile %04u_%02u_%02u.map does not exist! Append 'force' to override.", mapId, tileX, tileY);
                return true;
            }
        }
    }

    LocationVector vec(x, y, z, o);
    m_session->GetPlayer()->safeTeleport(mapId, 0, vec);

    return true;
}

//.gps
bool ChatCommandHandler::HandleGPSCommand(const char* args, WorldSession* m_session)
{
    Object* obj;
    uint64_t guid = m_session->GetPlayer()->getTargetGuid();
    if (guid != 0)
    {
        if ((obj = m_session->GetPlayer()->getWorldMapUnit(guid)) == 0)
        {
            systemMessage(m_session, "You should select a character or a creature.");
            return true;
        }
    }
    else
        obj = m_session->GetPlayer();

    auto at = obj->GetArea();
    if (!at)
    {
        systemMessage(m_session, "Current Position: Map:{} X:{} Y:{} Z:{} Orientation:{}", obj->GetMapId(), obj->GetPositionX(), obj->GetPositionY(), obj->GetPositionZ(), obj->GetOrientation());
        return true;
    }

    auto out_map_id = obj->GetMapId();
    uint32_t out_zone_id = (at->zone == 0) ? at->id : at->zone;
    uint32_t out_area_id = (at->zone == 0) ? 0 : at->id;
    auto out_phase = obj->GetPhase();
    auto out_x = obj->GetPositionX();
    auto out_y = obj->GetPositionY();
    auto out_z = obj->GetPositionZ();
    auto out_o = obj->GetOrientation();
    auto out_area_name = at->area_name;

    systemMessage(m_session, "Current Position: Map:{} Zone:{} Area:{} Phase:{} X:{} Y:{} Z:{} Orientation:{} Area Name: {}",
                  out_map_id, out_zone_id, out_area_id, out_phase, out_x, out_y, out_z, out_o, out_area_name);

    systemMessage(m_session, "[DBC Debug] AreaID: {} | ZoneID: {} | ExploreFlag: {} | Flags: {:#x}",
                  at->id, at->zone, at->explore_flag, at->flags);

    if (obj->obj_movement_info.hasMovementFlag(MOVEFLAG_TRANSPORT))
    {
        systemMessage(m_session, "Transport position:");
        systemMessage(m_session, "  X: {}  Y: {}  Z: {}  O: {}", obj->GetTransOffsetX(), obj->GetTransOffsetY(), obj->GetTransOffsetZ(), obj->GetTransOffsetO());
    }

    // ".gps 1" will save gps info to file logs/gps.log - This probably isn't very multithread safe so don't have many gms spamming it!
    if (args != nullptr && *args == '1')
    {
        FILE* gpslog = fopen(AscEmu::Logging::getFormattedFileName("logs", "gps", false).c_str(), "at");
        if (gpslog)
        {
            fprintf(gpslog, "%d, %u, %u, %f, %f, %f, %f, \'%s\'", out_map_id, out_zone_id, out_area_id, out_x, out_y, out_z, out_o, out_area_name.c_str());
            // ".gps 1 comment" will save comment after the gps data
            if (*(args + 1) == ' ')
                fprintf(gpslog, ",%s\n", args + 2);
            else
                fprintf(gpslog, "\n");
            fclose(gpslog);
        }
    }
    return true;
}

//.invincible
bool ChatCommandHandler::HandleInvincibleCommand(const char* /*args*/, WorldSession* m_session)
{
    Player* selected_player = GetSelectedPlayer(m_session, true, true);
    if (selected_player == nullptr)
        return true;

    if (selected_player->m_isInvincible)
    {
        selected_player->m_isInvincible = false;

        if (selected_player != m_session->GetPlayer())
        {
            greenSystemMessage(selected_player->getSession(), "{} turns your invincibility off", m_session->GetPlayer()->getName());
            sGMLog.writefromsession(m_session, "Turns invincibility off for {}.", selected_player->getName());
        }
        else
        {
            greenSystemMessage(m_session, "Invincibility is now off");
        }
    }
    else
    {
        selected_player->m_isInvincible = true;

        if (selected_player != m_session->GetPlayer())
        {
            greenSystemMessage(selected_player->getSession(), "{} disabled your invincibility.", m_session->GetPlayer()->getName());
            sGMLog.writefromsession(m_session, "Disabled invincibility for {}.", selected_player->getName());
        }
        else
        {
            greenSystemMessage(m_session, "Enabled invincibility.");
        }
    }

    return true;
}

//.invisible
bool ChatCommandHandler::HandleInvisibleCommand(const char* /*args*/, WorldSession* m_session)
{
    Player* selected_player = GetSelectedPlayer(m_session, true, true);
    if (selected_player == nullptr)
        return true;

    if (selected_player->m_isGmInvisible)
    {
        selected_player->m_isGmInvisible = false;
        selected_player->m_isInvincible = false;

        selected_player->sendFriendStatus(true);

        if (selected_player->getBattleground())
            selected_player->getBattleground()->removeInvisGM();

        if (selected_player != m_session->GetPlayer())
        {
            greenSystemMessage(selected_player->getSession(), "{} turns your invisibility and invincibility off.", m_session->GetPlayer()->getName());
            sGMLog.writefromsession(m_session, "Turns invisibility and invincibility off for {}.", selected_player->getName());
        }
        else
        {
            greenSystemMessage(m_session, "Disabled invincibility.");
        }
    }
    else
    {
        selected_player->m_isGmInvisible = true;
        selected_player->m_isInvincible = true;

        selected_player->sendFriendStatus(false);

        if (selected_player->getBattleground())
            selected_player->getBattleground()->addInvisGM();

        if (selected_player != m_session->GetPlayer())
        {
            greenSystemMessage(selected_player->getSession(), "{} disabled your invisibility and invincibility.", m_session->GetPlayer()->getName());
            sGMLog.writefromsession(m_session, "Disabled invisibility and invincibility for {}.", selected_player->getName());
        }
        else
        {
            greenSystemMessage(m_session, "Enabled invisibility and invincibility.");
        }
    }

    if (selected_player->IsInWorld())
        selected_player->getWorldMap()->refreshVisibilityForObject(selected_player);

    return true;
}

//.announce
bool ChatCommandHandler::HandleAnnounceCommand(const char* args, WorldSession* m_session)
{
    if (!*args || strlen(args) < 4 || strchr(args, '%'))
    {
        m_session->systemMessage("Announcement must be at least 4 characters long and cannot contain the '%%' character.");
        return true;
    }

    std::stringstream worldAnnounce;
    worldAnnounce << worldConfig.getColorStringForNumber(worldConfig.announce.tagColor);
    worldAnnounce << "[";
    worldAnnounce << worldConfig.announce.announceTag;
    worldAnnounce << "]";
    worldAnnounce << worldConfig.getColorStringForNumber(worldConfig.announce.tagGmColor);

    if (worldConfig.announce.enableGmAdminTag)
    {
        if (m_session->CanUseCommand('z'))
            worldAnnounce << "<Admin>";
        else if (m_session->hasPermissions())
            worldAnnounce << "<GM>";
    }

    if (worldConfig.announce.showNameInAnnounce)
    {
        worldAnnounce << "|r" << worldConfig.getColorStringForNumber(worldConfig.announce.tagColor) << "|Hplayer:";
        worldAnnounce << m_session->GetPlayer()->getName().c_str();
        worldAnnounce << "|h[";
        worldAnnounce << m_session->GetPlayer()->getName().c_str();
        worldAnnounce << "]|h:|r " << worldConfig.getColorStringForNumber(worldConfig.announce.msgColor);
    }
    else if (!worldConfig.announce.showNameInAnnounce)
    {
        worldAnnounce << ": ";
        worldAnnounce << worldConfig.getColorStringForNumber(worldConfig.announce.msgColor);
    }

    worldAnnounce << args;

    sWorld.sendMessageToAll(worldAnnounce.str());

    sGMLog.writefromsession(m_session, "Sent announcement: [{}].", args);

    return true;
}

// .wannounce
bool ChatCommandHandler::handleWAnnounceCommand(std::string_view args, WorldSession* m_session)
{
    if (args.empty())
        return false;

    const auto& announce = worldConfig.announce;
    const auto& playerName = m_session->GetPlayer()->getName();

    std::string gmTag;
    if (announce.enableGmAdminTag)
    {
        if (m_session->CanUseCommand('z'))
            gmTag = "<Admin>";
        else if (m_session->hasPermissions())
            gmTag = "<GM>";
    }

    std::string coloredWidescreenText = fmt::format("{}[{}]{}{}", worldConfig.getColorStringForNumber(announce.tagColor), announce.announceTag, worldConfig.getColorStringForNumber(announce.tagGmColor),gmTag);

    if (announce.showNameInWAnnounce)
    {
        coloredWidescreenText += fmt::format("|r{}[{}]:|r {}{}", worldConfig.getColorStringForNumber(announce.tagColor), playerName, worldConfig.getColorStringForNumber(announce.msgColor), args);
    }
    else
    {
        coloredWidescreenText += fmt::format(": {}{}", worldConfig.getColorStringForNumber(announce.msgColor), args);
    }

    sWorld.sendAreaTriggerMessage(coloredWidescreenText);

    sGMLog.writefromsession(m_session, "Sent wannounce: [{}].", args);

    return true;
}

//.appear
bool ChatCommandHandler::HandleAppearCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    Player* chr = sObjectMgr.getPlayer(args, false);
    if (chr)
    {
        if (!m_session->CanUseCommand('z') && chr->isAppearingDisabled())
        {
            systemMessage(m_session, "{} has blocked other GMs from appearing to them.", chr->getName());
            return true;
        }
        if (chr->getWorldMap() == nullptr)
        {
            systemMessage(m_session, "{} is already being teleported.", chr->getName());
            return true;
        }
        systemMessage(m_session, "Teleporting to {}.", chr->getName());
        if (!m_session->GetPlayer()->m_isGmInvisible)
        {
            systemMessage(chr->getSession(),"GM {} teleported to your location.", m_session->GetPlayer()->getName());
        }

        if (m_session->GetPlayer()->GetMapId() == chr->GetMapId() && m_session->GetPlayer()->GetInstanceID() == chr->GetInstanceID())
            m_session->GetPlayer()->safeTeleport(chr->GetMapId(), chr->GetInstanceID(), chr->GetPosition());
        else
            m_session->GetPlayer()->safeTeleport(chr->getWorldMap(), chr->GetPosition());
    }
    else
    {
        systemMessage(m_session, "Player ({}) does not exist or is not logged in.", args);
    }
    return true;
}

//.blockappear
bool ChatCommandHandler::HandleBlockAppearCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    if (AscEmu::Util::Strings::isEqual(args, "on"))
    {
        if (m_session->GetPlayer()->isAppearingDisabled())
        {
            blueSystemMessage(m_session, "Appear blocking is already enabled");
        }
        else
        {
            m_session->GetPlayer()->disableAppearing(true);
            greenSystemMessage(m_session, "Appear blocking is now enabled");
        }
    }
    else if (AscEmu::Util::Strings::isEqual(args, "off"))
    {
        if (m_session->GetPlayer()->isAppearingDisabled())
        {
            m_session->GetPlayer()->disableAppearing(false);
            greenSystemMessage(m_session, "Appear blocking is now disabled");
        }
        else
        {
            blueSystemMessage(m_session, "Appear blocking is already disabled");
        }
    }

    return true;
}

//.summon
bool ChatCommandHandler::HandleSummonCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    Player* chr = sObjectMgr.getPlayer(args, false);
    if (chr)
    {
        if (!m_session->CanUseCommand('z') && chr->isSummoningDisabled())
        {
            systemMessage(m_session, "{} has blocked other GMs from summoning them.", chr->getName());
            return true;
        }

        if (chr->getWorldMap() == nullptr)
        {
            systemMessage(m_session, "{} is already being teleported.", chr->getName());
            return true;
        }

        systemMessage(m_session, "You are summoning {}.", chr->getName());

        if (!m_session->GetPlayer()->m_isGmInvisible)
            systemMessage(chr->getSession(), "You are being summoned by %s.", m_session->GetPlayer()->getName().c_str());

        Player* plr = m_session->GetPlayer();
        if (plr->getWorldMap() == chr->getWorldMap())
            chr->_Relocate(plr->GetMapId(), plr->GetPosition(), false, false, plr->GetInstanceID());
        else
            sEventMgr.AddEvent(chr, &Player::eventPortToGm, plr, 0, 1, 1, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
    }
    else
    {
        const auto pinfo = sObjectMgr.getCachedCharacterInfoByName(args);
        if (!pinfo)
        {
            systemMessage(m_session, "Player ({}) does not exist.", args);
            return true;
        }
        Player* pPlayer = m_session->GetPlayer();
        char query[512];
        snprintf((char*)&query, 512, "UPDATE characters SET mapId = %u, positionX = %f, positionY = %f, positionZ = %f, zoneId = %u WHERE guid = %u;", pPlayer->GetMapId(), pPlayer->GetPositionX(), pPlayer->GetPositionY(), pPlayer->GetPositionZ(), pPlayer->getZoneId(), pinfo->guid);
        CharacterDatabase.execute(query);

        systemMessage(m_session, "(Offline) {} has been summoned.", pinfo->name);
        return true;
    }
    sGMLog.writefromsession(m_session, "Summoned {} on map {}, {} {} {}.", args, m_session->GetPlayer()->GetMapId(), m_session->GetPlayer()->GetPositionX(), m_session->GetPlayer()->GetPositionY(), m_session->GetPlayer()->GetPositionZ());
    return true;
}

//.blocksummon
bool ChatCommandHandler::HandleBlockSummonCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    if (AscEmu::Util::Strings::isEqual(args, "on"))
    {
        if (m_session->GetPlayer()->isSummoningDisabled())
        {
            blueSystemMessage(m_session, "Summon blocking is already enabled");
        }
        else
        {
            m_session->GetPlayer()->disableSummoning(true);
            greenSystemMessage(m_session, "Summon blocking is now enabled");
        }
    }
    else if (AscEmu::Util::Strings::isEqual(args, "off"))
    {
        if (m_session->GetPlayer()->isSummoningDisabled())
        {
            m_session->GetPlayer()->disableSummoning(false);
            greenSystemMessage(m_session, "Summon blocking is now disabled");
        }
        else
        {
            blueSystemMessage(m_session, "Summon blocking is already disabled");
        }
    }

    return true;
}

//.playerinfo
bool ChatCommandHandler::HandlePlayerInfo(const char* args, WorldSession* m_session)
{
    Player* plr;
    if (strlen(args) >= 4)
    {
        plr = sObjectMgr.getPlayer(args, false);
        if (!plr)
        {
            redSystemMessage(m_session, "Unable to locate player {}.", args);
            return true;
        }
    }
    else
        plr = GetSelectedPlayer(m_session, true, true);

    if (!plr) return true;
    if (!plr->getSession())
    {
        redSystemMessage(m_session, "ERROR: this player hasn't got any session !");
        return true;
    }
    if (!plr->getSession()->GetSocket())
    {
        redSystemMessage(m_session, "ERROR: this player hasn't got any socket !");
        return true;
    }
    WorldSession* session = plr->getSession();

    std::string raceName = "Unknown Race";
    if (auto const* raceEntry = sChrRacesStore.lookupEntry(plr->getRace()))
    {
        raceName = raceEntry->name;
    }

    std::string className = "Unknown Class";
    if (auto const* classEntry = sChrClassesStore.lookupEntry(plr->getClass()))
    {
        className = classEntry->name;
    }

    auto formatPlayedTime = [](uint32_t totalSeconds) -> std::string
    {
        uint32_t days = totalSeconds / 86400;
        uint32_t hours = (totalSeconds / 3600) % 24;
        uint32_t mins = (totalSeconds / 60) % 60;
        uint32_t secs = totalSeconds % 60;

        return std::format("[{} days, {} hours, {} minutes, {} seconds]", days, hours, mins, secs);
    };

    auto const& playedTime = plr->getPlayedTime();

    std::string playedLevel = formatPlayedTime(playedTime[0]);
    std::string playedTotal = formatPlayedTime(playedTime[1]);

    greenSystemMessage(m_session, "{} is a {} {} {}", plr->getName(), plr->getGender() ? "Female" : "Male", raceName, className);

    blueSystemMessage(m_session, "{} has played {} at this level", (plr->getGender() ? "She" : "He"), playedLevel);
    blueSystemMessage(m_session, "and {} overall", playedTotal);

    blueSystemMessage(m_session, "{} is connecting from account '{}'[{}] with permissions '{}'", (plr->getGender() ? "She" : "He"), session->GetAccountName(), session->GetAccountId(), session->GetPermissions().get());

    blueSystemMessage(m_session, "Factiontemplate: {}", plr->getFactionTemplate());

    std::string clientFlags = "WoW";

    if (session->GetFlags() == AF_FULL_MOP)
        clientFlags += " TBC, WotLK, Cata and MoP";
    else if (session->GetFlags() == AF_FULL_CATA)
        clientFlags += " TBC, WotLK and Cata";
    else if (session->GetFlags() == AF_FULL_WOTLK)
        clientFlags += " TBC and WotLK";
    else if (session->HasFlag(ACCOUNT_FLAG_XPACK_04))
        clientFlags += " Mists of Pandaria";
    else if (session->HasFlag(ACCOUNT_FLAG_XPACK_03))
        clientFlags += " Cataclysm";
    else if (session->HasFlag(ACCOUNT_FLAG_XPACK_02))
        clientFlags += " Wrath of the Lich King";
    else if (session->HasFlag(ACCOUNT_FLAG_XPACK_01))
        clientFlags += " The Burning Crusade";

    blueSystemMessage(m_session, "{} uses {} (build {})", (plr->getGender() ? "She" : "He"), clientFlags, session->GetClientBuild());

    blueSystemMessage(m_session, "{} IP is '{}', and has a latency of {}ms", (plr->getGender() ? "Her" : "His"), session->GetSocket()->getRemoteIp(), session->GetLatency());

    return true;
}

//.unban ip
bool ChatCommandHandler::HandleIPUnBanCommand(const char* args, WorldSession* m_session)
{
    std::string pIp = args;
    if (pIp.length() == 0)
        return false;

    if (pIp.find("/") == std::string::npos)
    {
        redSystemMessage(m_session, "Lack of CIDR address assumes a 32bit match (if you don't understand, don't worry, it worked)");
        pIp.append("/32");
    }

    systemMessage(m_session, "Deleting [{}] from ip ban table if it exists", pIp);
    sLogonCommHandler.removeIpBan(pIp.c_str());
    sGMLog.writefromsession(m_session, "Unbanned ip address {}.", pIp);
    return true;
}

//.unban character
bool ChatCommandHandler::HandleUnBanCharacterCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    std::string character;

    std::istringstream iss(std::string{args});

    if (!(iss >> character))
    {
        redSystemMessage(m_session, "A character name is required.");
        return true;
    }

    Player* pPlayer = sObjectMgr.getPlayer(character.c_str(), false);
    if (pPlayer != nullptr)
    {
        greenSystemMessage(m_session, "Unbanned player {} ingame.", pPlayer->getName());
        pPlayer->unsetBanned();
    }
    else
    {
        greenSystemMessage(m_session, "Player {} not found ingame.", character);
    }

    CharacterDatabase.execute("UPDATE characters SET banned = 0 WHERE name = '%s'", CharacterDatabase.escapeString(character).c_str());

    systemMessage(m_session, "Unbanned character {} in database.", character);
    sGMLog.writefromsession(m_session, "Unbanned {}.", character);

    return true;
}

void ParseBanArgs(char* args, char** BanDuration, char** BanReason)
{
    char* pBanDuration = strchr(args, ' ');
    char* pReason = nullptr;
    if (pBanDuration != nullptr)
    {
        if (isdigit(*(pBanDuration + 1)))               // this is the duration of the ban
        {
            *pBanDuration = 0;                          // nullptr-terminate the first string (character/account/ip)
            ++pBanDuration;                             // point to next arg
            pReason = strchr(pBanDuration + 1, ' ');
            if (pReason != nullptr)                     // BanReason is OPTIONAL
            {
                *pReason = 0;                           // BanReason was given, so nullptr-terminate the duration string
                ++pReason;                              // and point to the ban reason
            }
        }
        else                                            // no duration was given (didn't start with a digit) - so this arg must be ban reason and duration defaults to permanent
        {
            pReason = pBanDuration;
            pBanDuration = nullptr;
            *pReason = 0;
            ++pReason;
        }
    }
    *BanDuration = pBanDuration;
    *BanReason = pReason;
}

//.ban ip
bool ChatCommandHandler::HandleIPBanCommand(const char* args, WorldSession* m_session)
{
    char* pIp = (char*)args;
    char* pReason;
    char* pDuration;
    ParseBanArgs(pIp, &pDuration, &pReason);

    uint32_t timeperiod = 0;
    if (pDuration != nullptr)
    {
        timeperiod = Util::GetTimePeriodFromString(pDuration);
        if (timeperiod == 0)
            return false;
    }

    uint32_t o1, o2, o3, o4;
    if (sscanf(pIp, "%3u.%3u.%3u.%3u", &o1, &o2, &o3, &o4) != 4
        || o1 > 255 || o2 > 255 || o3 > 255 || o4 > 255)
    {
        redSystemMessage(m_session, "Invalid IPv4 address [{}]", pIp);
        return true; // error in syntax, but we wont remind client of command usage
    }

    time_t expire_time;

    if (timeperiod == 0) // permanent ban
        expire_time = 0;
    else
        expire_time = UNIXTIME + (time_t)timeperiod;

    std::string IP = pIp;
    std::string::size_type i = IP.find("/");

    if (i == std::string::npos)
    {
        redSystemMessage(m_session, "Lack of CIDR address assumes a 32bit match (if you don't understand, don't worry, it worked)");
        IP.append("/32");
    }

    const std::string reason = pReason;

    systemMessage(m_session, "Adding [{}] to IP ban table, expires {}. Reason is: {}", pIp, (expire_time == 0) ? "Never" : ctime(&expire_time), reason);
    sLogonCommHandler.addIpBan(IP.c_str(), (uint32_t)expire_time, reason.c_str());
    sWorld.disconnectSessionByIp(IP.substr(0, IP.find("/")), m_session);
    sGMLog.writefromsession(m_session, "Banned ip address {}, expires {}", pIp, (expire_time == 0) ? "Never" : ctime(&expire_time));

    return true;
}

//.ban character
bool ChatCommandHandler::HandleBanCharacterCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    char* pCharacter = (char*)args;
    CachedCharacterInfo const* pInfo = nullptr;
    char* pReason;
    char* pDuration;
    uint32_t BanTime = 0;
    ParseBanArgs(pCharacter, &pDuration, &pReason);
    if (pDuration != nullptr)
    {
        BanTime = Util::GetTimePeriodFromString(pDuration);
        if (BanTime == 0)
            return false;
    }

    Player* pPlayer = sObjectMgr.getPlayer(pCharacter, false);
    if (pPlayer == nullptr)
    {
        pInfo = sObjectMgr.getCachedCharacterInfoByName(pCharacter);
        if (pInfo == nullptr)
        {
            systemMessage(m_session, "Player not found.");
            return true;
        }
        systemMessage(m_session, "Banning player '{}' in database for '{}'.", pCharacter, (pReason == nullptr) ? "No reason." : pReason);
        std::string escaped_reason = (pReason == nullptr) ? "No reason." : CharacterDatabase.escapeString(std::string(pReason));
        CharacterDatabase.execute("UPDATE characters SET banned = %u, banReason = '%s' WHERE guid = %u",
            BanTime ? BanTime + (uint32_t)UNIXTIME : 1, escaped_reason.c_str(), pInfo->guid);
    }
    else
    {
        systemMessage(m_session, "Banning player '{}' ingame for '{}'.", pCharacter, (pReason == nullptr) ? "No reason." : pReason);
        std::string sReason = (pReason == nullptr) ? "No Reason." : std::string(pReason);
        uint32_t uBanTime = BanTime ? BanTime + (uint32_t)UNIXTIME : 1;
        pPlayer->setBanned(uBanTime, sReason);
        pInfo = pPlayer->getPlayerInfo();
    }
    systemMessage(m_session, "This ban is due to expire {}{}.", BanTime ? "on " : "", BanTime ? Util::GetDateTimeStringFromTimeStamp(BanTime + (uint32_t)UNIXTIME) : "Never");
    sGMLog.writefromsession(m_session, "Banned character {}, reason {}, for {}", pCharacter, (pReason == nullptr) ? "No reason" : pReason, BanTime ? Util::GetDateStringFromSeconds(BanTime) : "ever");

    std::stringstream worldAnnounce;
    worldAnnounce << MSG_COLOR_RED << "GM: " << pCharacter << " has been banned by " << m_session->GetPlayer()->getName().c_str() << " for ";
    worldAnnounce << (BanTime ? Util::GetDateStringFromSeconds(BanTime) : "ever") << " Reason: " << ((pReason == nullptr) ? "No reason." : pReason);
    sWorld.sendMessageToAll(worldAnnounce.str());

    if (sWorld.settings.logger.enableSqlBanLog && pInfo)
    {
        CharacterDatabase.execute("INSERT INTO `banned_char_log` VALUES('%s', '%s', %u, %u, '%s')", m_session->GetPlayer()->getName().c_str(), pInfo->name.c_str(), (uint32_t)UNIXTIME, (uint32_t)UNIXTIME + BanTime, (pReason == nullptr) ? "No reason." : CharacterDatabase.escapeString(std::string(pReason)).c_str());
    }

    if (pPlayer)
    {
        systemMessage(m_session, "Kicking {}.", pPlayer->getName());
        pPlayer->kickFromServer();
    }

    return true;
}

//.ban all
bool ChatCommandHandler::HandleBanAllCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    Player* pBanned;
    std::string pAcc;
    std::string pIP;
    std::string pArgs = args;
    char* pCharacter = (char*)args;
    char* pReason;
    char* pDuration;
    ParseBanArgs(pCharacter, &pDuration, &pReason);
    uint32_t BanTime = 0;

    if (pDuration != nullptr)
    {
        BanTime = Util::GetTimePeriodFromString(pDuration);
        if (BanTime == 0)
            return false;
    }

    pBanned = sObjectMgr.getPlayer(pCharacter, false);
    if (!pBanned || !pBanned->IsInWorld())
    {
        redSystemMessage(m_session, "Player \'{}\' is not online or does not exists!", pCharacter);
        return true;
    }

    if (pBanned == m_session->GetPlayer())
    {
        redSystemMessage(m_session, "You cannot ban yourself!");
        return true;
    }

    if (pBanned->getSession() == nullptr)
    {
        redSystemMessage(m_session, "Player does not have a session!");
        return true;
    }

    if (pBanned->getSession()->GetSocket() == nullptr)
    {
        redSystemMessage(m_session, "Player does not have a socket!");
        return true;
    }

    pAcc = pBanned->getSession()->GetAccountName();
    pIP = pBanned->getSession()->GetSocket()->getRemoteIp();
    if (pIP == m_session->GetSocket()->getRemoteIp())
    {
        redSystemMessage(m_session, "That player has the same IP as you - ban failed");
        return true;
    }

    HandleBanCharacterCommand(pArgs.c_str(), m_session);
    char pIPCmd[256];
    snprintf(pIPCmd, 254, "%s %s %s", pIP.c_str(), pDuration, pReason);
    HandleIPBanCommand(pIPCmd, m_session);
    char pAccCmd[256];
    snprintf(pAccCmd, 254, "%s %s %s", pAcc.c_str(), pDuration, pReason);
    handleAccountBannedCommand(pAccCmd, m_session);

    return true;
}
