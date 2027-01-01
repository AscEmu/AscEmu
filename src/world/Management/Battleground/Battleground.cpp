/*
 * AscEmu Framework based on ArcEmu MMORPG Server
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (C) 2008-2012 ArcEmu Team <http://www.ArcEmu.org/>
 * Copyright (C) 2005-2007 Ascent Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Management/Achievements/AchievementEvents.hpp"
#include "Management/Battleground/Battleground.hpp"
#include "Objects/Units/Players/PlayerDefines.hpp"
#include "Management/HonorHandler.h"
#include "BattlegroundMgr.hpp"
#include "Management/Arenas.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Spell/Definitions/AuraInterruptFlags.hpp"
#include "Logging/Logger.hpp"
#include "Management/Group.h"
#include "Management/ObjectMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/GameObject.h"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Players/Player.hpp"
#include "Server/EventMgr.h"
#include "Server/WorldSession.h"
#include "Spell/Definitions/PowerType.hpp"
#include "Server/Packets/MsgPvpLogData.h"
#include "Server/Packets/SmsgPlaySound.h"
#include "Server/Packets/SmsgBattlegroundPlayerLeft.h"
#include "Server/Packets/SmsgBattlegroundPlayerJoined.h"
#include "Server/Packets/SmsgMessageChat.h"
#include "Server/Packets/SmsgSpellStart.h"
#include "Server/Packets/SmsgSpellGo.h"
#include "Server/PacketBroadcast.hpp"
#include "Storage/WorldStrings.h"
#include <algorithm>
#include <cstdarg>

using namespace AscEmu::Packets;

// the preparation countdown: 10 seconds, then the 60, 30 and 15 second stages
static constexpr uint32_t PreparationSeconds = 85;

Battleground::Battleground(WorldMap* worldMap, uint32_t id, uint32_t levelGroup, uint32_t type) : m_mapMgr(worldMap), m_id(id), m_type(type), m_levelGroup(levelGroup)
{
    sEventMgr.AddEvent(this, &Battleground::eventResurrectPlayers, EVENT_BATTLEGROUND_QUEUE_UPDATE, 30000, 0, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);

    for (auto& group : m_groups)
    {
        group = sObjectMgr.createGroup();
        group->m_disbandOnNoMembers = false;
        group->ExpandToRaid();
    }

    m_honorPerKill = HonorHandler::CalculateHonorPointsForKill(m_levelGroup * 10, m_levelGroup * 10);
}

uint32_t Battleground::getId()
{
    return m_id;
}

uint32_t Battleground::getLevelGroup()
{
    return m_levelGroup;
}

WorldMap* Battleground::getWorldMap()
{
    return m_mapMgr;
}

Battleground::~Battleground()
{
    sEventMgr.RemoveEvents(this);

    // Players that were invited and have not come in yet still point at this battleground.
    // It goes away with its map when the last player inside leaves: an invited player that
    // accepts after that would enter a deleted object.
    for (auto& pending : m_pendPlayers)
    {
        for (const uint32_t guidLow : pending)
        {
            Player* player = sObjectMgr.getPlayer(guidLow);
            if (player != nullptr && player->getPendingBattleground() == this)
                player->setPendingBattleground(nullptr);
        }

        pending.clear();
    }

    for (auto& m_group : m_groups)
    {
        m_group->Disband();
        m_group = nullptr;
    }

    m_resurrectMap.clear();
    m_players[0].clear();
    m_players[1].clear();
}

void Battleground::updatePvPData()
{
    // the client opens the score window when the log arrives: only at the end, requests use sendPVPData
    if (!m_hasEnded)
        return;

    if (UNIXTIME >= m_nextPvPUpdateTime)
    {
        std::lock_guard lock(m_mutex);

        MsgPvpLogData logDataPacket(buildPvPLogDataInput());
        PacketBroadcast::sendFromBattleground(*this, logDataPacket);

        m_nextPvPUpdateTime = UNIXTIME + 2;
    }
}

uint32_t Battleground::getStartTime()
{
    return m_startTime;
}

uint32_t Battleground::getType()
{
    return m_type;
}

PvpLogDataInput Battleground::buildPvPLogDataInput()
{
    PvpLogDataInput input;

    input.isArena = isTypeArena(m_type);
    input.hasEnded = m_hasEnded;
    input.rated = Rated() != 0;
    input.winningTeam = m_winningTeam;
    input.fieldCount = getFieldCount(getType());
    input.deltaRating[0] = m_deltaRating[0];
    input.deltaRating[1] = m_deltaRating[1];

    for (auto& teamPlayers : m_players)
    {
        for (const auto itr : teamPlayers)
        {
            if (itr == nullptr || itr->m_isGmInvisible)
                continue;

            PvpPlayerScoreEntry entry;
            entry.guid = itr->getGuid();
            entry.bgTeam = itr->getBgTeam();
            entry.pvpRank = itr->getPvpRank();

            const BGScore& bs = itr->m_bgScore;
            entry.killingBlows = bs.KillingBlows;
            entry.honorableKills = bs.HonorableKills;
            entry.deaths = bs.Deaths;
            entry.bonusHonor = bs.BonusHonor;
            entry.damageDone = bs.DamageDone;
            entry.healingDone = bs.HealingDone;
            for (uint32_t x = 0; x < input.fieldCount && x < 5; ++x)
                entry.miscData[x] = bs.MiscData[x];

            input.players.push_back(entry);
        }
    }

    if (input.isArena && input.hasEnded && input.rated)
    {
        /* Grab some arena teams */
        auto** teams = dynamic_cast<Arena*>(this)->GetTeams();
        input.arenaTeamExists[0] = teams[0] != nullptr;
        input.arenaTeamExists[1] = teams[1] != nullptr;
    }

    return input;
}

uint8_t Battleground::Rated()
{
    return 0;
}

void Battleground::addPlayer(Player* plr, uint32_t team)
{
    std::lock_guard lock(m_mutex);

    // This is called when the player is added, not when they port. So, they're essentially still queued, but not inside the bg yet
    m_pendPlayers[team].insert(plr->getGuidLow());

    // Send a packet telling them that they can enter
    plr->setPendingBattleground(this);
    sBattlegroundManager.sendBattlefieldStatus(plr, BattlegroundDef::STATUS_READY, m_type, m_id, 80000, m_mapMgr->getBaseMap()->getMapId(), Rated());        // You will be removed from the queue in 2 minutes.

    // Add an event to remove them in 1 minute 20 seconds time
    sEventMgr.AddEvent(plr, &Player::removeFromBgQueue, EVENT_BATTLEGROUND_QUEUE_UPDATE, 80000, 1, 0);
}

void Battleground::removePendingPlayer(Player* plr)
{
    std::lock_guard lock(m_mutex);

    m_pendPlayers[plr->getBgTeam()].erase(plr->getGuidLow());

    // send a null bg update (so they don't join)
    sBattlegroundManager.sendBattlefieldStatus(plr, BattlegroundDef::STATUS_NOFLAGS, 0, 0, 0, 0, 0);
    plr->setPendingBattleground(nullptr);
    plr->setBgTeam(plr->getTeam());
}

void Battleground::onPlayerPushed(Player* plr)
{
    if (plr->getGroup() && !Rated())
        plr->getGroup()->RemovePlayer(plr->getPlayerInfo());

    plr->processPendingUpdates();

    if (plr->getGroup() == nullptr)
        if (plr->m_isGmInvisible == false)    //do not join invisible gm's into bg groups.
            m_groups[plr->getBgTeam()]->AddMember(plr->getPlayerInfo());
}

void Battleground::SetIsWeekend(bool /*isweekend*/)
{
}

void Battleground::portPlayer(Player* plr, bool skip_teleport)
{
    std::lock_guard lock(m_mutex);

    if (m_hasEnded)
    {
        plr->getSession()->systemMessage(plr->getSession()->localizedWorldSrv(ServerString::SS_YOU_CANNOT_JOIN_BG_AS_IT_HAS_ALREADY_ENDED));
        sBattlegroundManager.sendBattlefieldStatus(plr, BattlegroundDef::STATUS_NOFLAGS, 0, 0, 0, 0, 0);
        plr->setPendingBattleground(nullptr);
        return;
    }

    m_pendPlayers[plr->getBgTeam()].erase(plr->getGuidLow());
    if (m_players[plr->getBgTeam()].find(plr) != m_players[plr->getBgTeam()].end())
        return;

    plr->setFullHealthMana();
    plr->setTeam(plr->getBgTeam());

    // Do not let everyone know an invisible gm has joined.
    if (plr->m_isGmInvisible == false)
    {
        AscEmu::Packets::SmsgBattlegroundPlayerJoined joinedPacket(plr->getGuid());
        PacketBroadcast::sendFromBattlegroundTeam(*this, plr->getBgTeam(), joinedPacket);
    }
    else
        ++m_invisGMs;

    m_players[plr->getBgTeam()].insert(plr);

    // remove from any auto queue remove events
    sEventMgr.RemoveEvents(plr, EVENT_BATTLEGROUND_QUEUE_UPDATE);

    // Do not detach here. safeTeleport() owns the complete old-map leave /
    // transfer handoff and must be the single path for map changes.

    plr->setPendingBattleground(nullptr);
    if (skip_teleport)
        plr->setBattleground(this);
    plr->setLastBattlegroundPetId(0);
    plr->setLastBattlegroundPetSpell(0);

    if (!plr->isPvpFlagSet())
        plr->setPvpFlag();

    plr->removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_PVP_ENTER);

    // Reset the score
    memset(&plr->m_bgScore, 0, sizeof(BGScore));

    // update pvp data
    updatePvPData();

    // add the player to the group
    if (plr->getGroup() && !Rated())
    {
        // remove them from their group
        plr->getGroup()->RemovePlayer(plr->getPlayerInfo());
    }

    if (!m_countdownStage)
    {
        m_countdownStage = 1;
        for (auto& group : m_groups)
            if (group)
                group->startCountdown(0, PreparationSeconds, static_cast<uint32_t>(UNIXTIME));
        sEventMgr.AddEvent(this, &Battleground::eventCountdown, EVENT_BATTLEGROUND_COUNTDOWN, 30000, 0, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
        sEventMgr.ModifyEventTimeLeft(this, EVENT_BATTLEGROUND_COUNTDOWN, 10000);
    }

    sEventMgr.RemoveEvents(this, EVENT_BATTLEGROUND_CLOSE);

    if (!skip_teleport)
    {
        // safeTeleport() performs the authoritative old-map leave. Assign the
        // destination battleground only after that detach, otherwise
        // Player::onPreDetachFromWorld() would treat the destination BG as the
        // battleground being left and remove the player from it again.
        plr->safeTeleport(m_mapMgr, GetStartingCoords(plr->getBgTeam()));
        plr->setBattleground(this);
        sBattlegroundManager.sendBattlefieldStatus(plr, BattlegroundDef::STATUS_TIME, m_type, m_id, static_cast<uint32_t>(UNIXTIME) - m_startTime, m_mapMgr->getBaseMap()->getMapId(), Rated());     // Elapsed time is the last argument
    }
    else
    {
        // If we are not ported, call this immediatelly, otherwise its called after teleportation in Player::OnPushToWorld
        OnAddPlayer(plr);
    }
}

GameObject* Battleground::createGameObject(uint32_t entry, LocationVector const& v, uint32_t flags, uint32_t faction, float scale)
{
    // the client places the object by its rotation, the orientation alone is not enough from 4.x on
    return createGameObject(entry, v, QuaternionData::fromEulerAnglesZYX(v.o, 0.0f, 0.0f), flags, faction, scale);
}

GameObject* Battleground::createGameObject(uint32_t entry, LocationVector const& v, QuaternionData const& rotation, uint32_t flags, uint32_t faction, float scale)
{
    if (GameObject* go = m_mapMgr->getSpawnManager().createGameObject(entry, v, rotation))
    {
        go->setState(GO_STATE_CLOSED);
        go->SetFaction(faction);
        go->setScale(scale);
        go->setFlags(flags);
        go->SetPosition(v);
        go->SetInstanceID(m_mapMgr->getInstanceId());
        return go;
    }

    return nullptr;
}

GameObject* Battleground::spawnGameObject(uint32_t entry, LocationVector const& v, uint32_t flags, uint32_t faction, float scale)
{
    GameObject* go = createGameObject(entry, v, flags, faction, scale);
    if (!go)
        return nullptr;

    return m_mapMgr->getSpawnManager().pushToWorld(go) ? go : nullptr;
}

Creature* Battleground::spawnCreature(uint32_t entry, float x, float y, float z, float o, uint32_t faction)
{
    CreatureProperties const* cp = sMySQLStore.getCreatureProperties(entry);
    if (cp == nullptr)
    {
        sLogger.failure("tried to push a invalid creature with entry {}!", entry);
        return nullptr;
    }

    if (Creature* c = m_mapMgr->getSpawnManager().createCreature(entry, LocationVector(x, y, z, o)))
    {
        if (faction != 0)
            c->setFaction(faction);

        return m_mapMgr->getSpawnManager().pushToWorld(c) ? c : nullptr;
    }

    return nullptr;
}

Creature* Battleground::spawnCreature(uint32_t entry, LocationVector &v, uint32_t faction)
{
    return spawnCreature(entry, v.x, v.y, v.z, v.o, faction);
}

void Battleground::addInvisGM()
{
    ++m_invisGMs;
}

void Battleground::removeInvisGM()
{
    --m_invisGMs;
}

std::recursive_mutex& Battleground::GetMutex()
{
    return m_mutex;
}

void Battleground::startBattleground()
{
    this->OnStart();

    for (auto const& team : m_players)
        for (Player* player : team)
            if (player != nullptr)
                player->startAchievementCriteria(Achievements::StartBattleground, player->GetMapId());
}

//todo Move reward calculations to seperate functions
void Battleground::endBattleground(PlayerTeam winningTeam)
{
    std::lock_guard lock(m_mutex);

    this->m_hasEnded = true;
    this->m_winningTeam = winningTeam;
    this->m_nextPvPUpdateTime = 0;

    const auto losingTeam = winningTeam == TEAM_ALLIANCE ? TEAM_HORDE : TEAM_ALLIANCE;

    /* If we still need to handle reward calculations */
    if (this->HandleFinishBattlegroundRewardCalculation(winningTeam))
    {
        for (const auto winningPlr : m_players[winningTeam])
        {
            if (winningPlr->isQueuedForRbg())
            {
                winningPlr->applyRandomBattlegroundReward(true);
                winningPlr->setHasWonRbgToday(true);
            }

            winningPlr->saveToDB(false);
        }
        for (const auto losingPlr : m_players[losingTeam])
        {
            if (losingPlr->isQueuedForRbg())
            {
                losingPlr->applyRandomBattlegroundReward(false);
            }

            losingPlr->saveToDB(false);
        }

        this->addHonorToTeam(winningTeam, 3 * 185);
        this->addHonorToTeam(losingTeam, 1 * 185);
        this->addObjectiveXpToTeam(winningTeam, 3);
        this->addObjectiveXpToTeam(losingTeam, 1);
    }

    this->playSoundToAll(winningTeam == TEAM_ALLIANCE ? BattlegroundDef::ALLIANCEWINS : BattlegroundDef::HORDEWINS);

    for (uint8_t team = 0; team < 2; ++team)
    {
        for (Player* player : m_players[team])
        {
            if (player == nullptr)
                continue;

            int32_t const mapId = static_cast<int32_t>(player->GetMapId());
            bool const won = team == static_cast<uint8_t>(winningTeam);
            if (isArena())
            {
                player->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_PLAY_ARENA, mapId);
                if (won)
                {
                    player->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WIN_ARENA, mapId);
                    if (Rated())
                        player->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WIN_RATED_ARENA, 1);
                }
            }
            else
            {
                player->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_COMPLETE_BATTLEGROUND, mapId);
                if (won)
                    player->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WIN_BG, mapId);
            }
        }
    }

    this->updatePvPData();
}

bool Battleground::hasStarted()
{
    return this->m_hasStarted;
}

bool Battleground::hasEnded()
{
    return this->m_hasEnded;
}

void Battleground::addHonorToTeam(uint32_t team, uint32_t amount)
{
    std::lock_guard lock(m_mutex);

    for (const auto p : m_players[team])
        HonorHandler::AddHonorPointsToPlayer(p, amount);
}

void Battleground::addObjectiveXpToTeam(uint32_t team, uint32_t honorableKillEquivalents)
{
    std::lock_guard lock(m_mutex);

    for (const auto p : m_players[team])
        HonorHandler::AddBattlegroundObjectiveXp(p, honorableKillEquivalents);
}

void Battleground::castSpellOnTeam(uint32_t team, uint32_t spell)
{
    std::lock_guard lock(m_mutex);

    for (const auto p : m_players[team])
        p->castSpell(p, spell, false);
}

void Battleground::removeAuraFromTeam(uint32_t team, uint32_t aura)
{
    std::lock_guard lock(m_mutex);

    for (const auto p : m_players[team])
        p->removeAllAurasById(aura);
}

void Battleground::sendChatMessage(uint8_t Type, uint64_t Guid, std::string_view message)
{
    AscEmu::Packets::SmsgMessageChat messagePacket(Type, 0, 0, std::string(message), Guid);

    std::lock_guard lock(m_mutex);

    for (auto& m_player : m_players)
    {
        for (const auto itr : m_player)
            if (itr && itr->getSession())
                itr->getSession()->sendManagedPacket(messagePacket);
    }
}

bool Battleground::HandleFinishBattlegroundRewardCalculation(PlayerTeam /*winningTeam*/)
{
    return true;
}

void Battleground::HookOnPlayerResurrect(Player* /*player*/)
{
}

void Battleground::HookOnUnitDied(Unit* /*victim*/)
{
}

void Battleground::distributePacketToAll(WorldPacket* packet)
{
    std::lock_guard lock(m_mutex);

    for (auto& m_player : m_players)
    {
        for (const auto itr : m_player)
            if (itr && itr->getSession())
                itr->getSession()->SendPacket(packet);
    }
}

void Battleground::distributePacketToTeam(WorldPacket* packet, uint32_t Team)
{
    std::lock_guard lock(m_mutex);

    for (const auto itr : m_players[Team])
        if (itr && itr->getSession())
            itr->getSession()->SendPacket(packet);
}

void Battleground::playSoundToAll(uint32_t Sound)
{
    AscEmu::Packets::SmsgPlaySound sendPacket(Sound);

    std::lock_guard lock(m_mutex);

    for (auto& m_player : m_players)
    {
        for (const auto itr : m_player)
            if (itr && itr->getSession())
                itr->getSession()->sendManagedPacket(sendPacket);
    }
}

bool Battleground::isFull() { return !(hasFreeSlots(0, m_type) || hasFreeSlots(1, m_type)); }

void Battleground::playSoundToTeam(uint32_t Team, uint32_t Sound)
{
    AscEmu::Packets::SmsgPlaySound sendPacket(Sound);

    std::lock_guard lock(m_mutex);

    for (const auto itr : m_players[Team])
        if (itr && itr->getSession())
            itr->getSession()->sendManagedPacket(sendPacket);
}

void Battleground::removePlayer(Player* plr, bool logout, bool teleport)
{
    if (!plr)
        return;

    plr->failAchievementCriteria(Achievements::FailLeaveBattleground, 0);

    // Never call packet distribution or virtual battleground hooks while
    // holding m_mutex. Both paths may legitimately call back into
    // Battleground helpers which acquire m_mutex themselves.
    if (plr->m_isGmInvisible == false)
    {
        AscEmu::Packets::SmsgBattlegroundPlayerLeft leftPacket(plr->getGuid());
        PacketBroadcast::sendFromBattleground(*this, leftPacket);
    }
    else
        --m_invisGMs;

    OnRemovePlayer(plr);

    bool shouldClose = false;

    {
        std::lock_guard lock(m_mutex);

        if (plr->m_isGmInvisible)
            --m_invisGMs;

        // Clean-up
        plr->setBattleground(nullptr);
        plr->setFullHealthMana();
        plr->setLastBattlegroundPetId(0);
        plr->setLastBattlegroundPetSpell(0);
        m_players[plr->getBgTeam()].erase(plr);
        memset(&plr->m_bgScore, 0, sizeof(BGScore));

        // are we in the group?
        if (plr->getGroup() == m_groups[plr->getBgTeam()])
            plr->getGroup()->RemovePlayer(plr->getPlayerInfo());

        // reset team
        plr->resetTeam();

        // revive the player if he is dead
        if (!plr->isAlive())
        {
            plr->setHealth(plr->getMaxHealth());
            plr->resurrect();
        }

        plr->removeAllAurasById(32727); // Arena preparation
        plr->removeAllAurasById(44521); // BG preparation
        plr->removeAllAurasById(44535);
        plr->removeAllAurasById(21074);

        plr->setMoveRoot(false);

        shouldClose = m_players[0].empty() && m_players[1].empty();

        plr->setBgTeam(plr->getTeam());
    }

    // Teleporting/casting can enter map/session code. Keep it outside the
    // battleground mutex for the same reason as the virtual hook above.
    if (!logout)
    {
        if (!m_hasEnded)
        {
            if (!plr->getSession()->HasGMPermissions())
                plr->castSpell(plr, BattlegroundDef::DESERTER, true);
        }

        // a teleport that already runs leaves the battleground on its own way
        if (teleport)
        {
            if (!isInstance(plr->getBGEntryMapId()))
                plr->safeTeleport(plr->getBGEntryMapId(), plr->getBGEntryInstanceId(), plr->getBGEntryPosition());
            else
                plr->safeTeleport(plr->getBindMapId(), 0, plr->getBindPosition());
        }

        sBattlegroundManager.sendBattlefieldStatus(plr, BattlegroundDef::STATUS_NOFLAGS, 0, 0, 0, 0, 0);
    }

    if (shouldClose)
    {
        sEventMgr.RemoveEvents(this, EVENT_BATTLEGROUND_CLOSE);
        close();
    }
}

void Battleground::sendPVPData(Player* plr)
{
    std::lock_guard lock(m_mutex);

    MsgPvpLogData logDataPacket(buildPvPLogDataInput());
    plr->getSession()->sendManagedPacket(logDataPacket);
}

void Battleground::eventCreate()
{
    OnCreate();
}

uint32_t Battleground::GetNameID()
{
    return 34;
}

int32_t Battleground::event_GetInstanceID()
{
    return m_mapMgr->getInstanceId();
}

void Battleground::eventCountdown()
{
    if (m_countdownStage == 1)
    {
        std::lock_guard lock(m_mutex);
        m_countdownStage = 2;

        for (auto& m_player : m_players)
        {
            for (const auto itr : m_player)
                if (itr && itr->getSession())
                    itr->getSession()->systemMessage(fmt::runtime(itr->getSession()->localizedWorldSrv(ServerString::SS_BATTLE_BEGIN_ONE_MINUTE)), itr->getSession()->localizedWorldSrv(GetNameID()));
        }
    }
    else if (m_countdownStage == 2)
    {
        std::lock_guard lock(m_mutex);

        m_countdownStage = 3;

        for (auto& m_player : m_players)
        {
            for (const auto itr : m_player)
                if (itr && itr->getSession())
                    itr->getSession()->systemMessage(fmt::runtime(itr->getSession()->localizedWorldSrv(ServerString::SS_THIRTY_SECONDS_UNTIL_THE_BATTLE)), itr->getSession()->localizedWorldSrv(GetNameID()));
        }
    }
    else if (m_countdownStage == 3)
    {
        std::lock_guard lock(m_mutex);

        m_countdownStage = 4;

        for (auto& m_player : m_players)
        {
            for (const auto itr : m_player)
                if (itr && itr->getSession())
                    itr->getSession()->systemMessage(fmt::runtime(itr->getSession()->localizedWorldSrv(ServerString::SS_FIFTEEN_SECONDS_UNTIL_THE_BATTLE)), itr->getSession()->localizedWorldSrv(GetNameID()));
        }

        sEventMgr.ModifyEventTime(this, EVENT_BATTLEGROUND_COUNTDOWN, 150);
        sEventMgr.ModifyEventTimeLeft(this, EVENT_BATTLEGROUND_COUNTDOWN, 15000);
    }
    else
    {
        std::lock_guard lock(m_mutex);
        for (auto& m_player : m_players)
        {
            for (const auto itr : m_player)
                if (itr && itr->getSession())
                    itr->getSession()->systemMessage(fmt::runtime(itr->getSession()->localizedWorldSrv(ServerString::SS_THE_BATTLE_FOR_HAS_BEGUN)), itr->getSession()->localizedWorldSrv(GetNameID()));
        }

        sEventMgr.RemoveEvents(this, EVENT_BATTLEGROUND_COUNTDOWN);
        this->startBattleground();
    }
}

void Battleground::OnStart()
{
}

void Battleground::setWorldState(uint32_t Index, uint32_t Value)
{
    if (m_zoneId == 0)
        return;

    m_mapMgr->getWorldStatesHandler().SetWorldStateForZone(m_zoneId, 0, Index, Value);
}

void Battleground::close()
{
    std::vector<Player*> playersToRemove;
    std::vector<uint32_t> pendingPlayersToRemove;

    {
        std::lock_guard lock(m_mutex);

        if (m_hasEnded)
            return;

        m_hasEnded = true;

        for (uint8_t i = 0; i < 2; ++i)
        {
            playersToRemove.insert(
                playersToRemove.end(),
                m_players[i].begin(),
                m_players[i].end());

            pendingPlayersToRemove.insert(
                pendingPlayersToRemove.end(),
                m_pendPlayers[i].begin(),
                m_pendPlayers[i].end());
        }
    }

    // removePlayer() and removePendingPlayer() both take m_mutex.
    // Perform those operations only after releasing the close() lock.
    for (Player* plr : playersToRemove)
    {
        if (plr && plr->getBattleground() == this)
            removePlayer(plr, false);
    }

    for (uint32_t guid : pendingPlayersToRemove)
    {
        Player* plr = sObjectMgr.getPlayer(guid);
        if (plr)
        {
            removePendingPlayer(plr);
        }
        else
        {
            std::lock_guard lock(m_mutex);
            m_pendPlayers[0].erase(guid);
            m_pendPlayers[1].erase(guid);
        }
    }

    // call the virtual on close for cleanup etc
    OnClose();
}

void Battleground::OnClose()
{
}

Creature* Battleground::spawnSpiritGuide(float x, float y, float z, float o, uint32_t horde)
{
    horde = std::min<uint32_t>(horde, 1);

    CreatureProperties const* pInfo = sMySQLStore.getCreatureProperties(13116 + horde);
    if (pInfo == nullptr)
        return nullptr;

    if (Creature* pCreature = m_mapMgr->getSpawnManager().createCreature(pInfo->Id, LocationVector(x, y, z, o)))
    {
        pCreature->setEntry(13116 + horde);
        pCreature->setScale(1.0f);

        pCreature->setMaxHealth(10000);
        pCreature->setMaxPower(POWER_TYPE_MANA, 4868);
        pCreature->setMaxPower(POWER_TYPE_FOCUS, 200);

        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        {
            pCreature->setMaxPower(POWER_TYPE_HAPPINESS, 2000000);
            pCreature->setPower(POWER_TYPE_HAPPINESS, 2000000);
        }

        pCreature->setHealth(10000);
        pCreature->setPower(POWER_TYPE_MANA, 4868);
        pCreature->setPower(POWER_TYPE_FOCUS, 200);

        pCreature->setLevel(60);
        pCreature->setFaction(84 - horde);

        pCreature->setRace(0);
        pCreature->setClass(2);
        pCreature->setGender(1);
        pCreature->setPowerType(0);

        pCreature->setVirtualItemSlotOrDisplayId(MELEE, 22802);

        pCreature->setUnitFlags(UNIT_FLAG_PLUS_MOB | UNIT_FLAG_IGNORE_PLAYER_COMBAT | UNIT_FLAG_IGNORE_CREATURE_COMBAT); // 832
        pCreature->setPvpFlag();

        pCreature->setBaseAttackTime(MELEE, 2000);
        pCreature->setBaseAttackTime(OFFHAND, 2000);
        pCreature->setBoundingRadius(0.208f);
        pCreature->setCombatReach(1.5f);

        pCreature->setDisplayId(13337 + horde);
        pCreature->setNativeDisplayId(13337 + horde);

        pCreature->setChannelSpellId(22011);
        pCreature->setModCastSpeed(1.0f);

        pCreature->setNpcFlags(UNIT_NPC_FLAG_SPIRITGUIDE);
        pCreature->setSheathType(SHEATH_STATE_MELEE);

        if (WoW::getServerExpansion() == WoW::Expansion::_TBC)
            pCreature->setPositiveAuraLimit(POS_AURA_LIMIT_CREATURE);

        pCreature->setAItoUse(false);

        pCreature->SetCreatureProperties(sMySQLStore.getCreatureProperties(pInfo->Id));

        return m_mapMgr->getSpawnManager().pushToWorld(pCreature) ? pCreature : nullptr;
    }

    return nullptr;
}

Creature* Battleground::spawnSpiritGuide(LocationVector& v, uint32_t faction)
{
    return spawnSpiritGuide(v.x, v.y, v.z, v.o, faction);
}

uint32_t Battleground::getLastResurrect()
{
    return m_lastResurrectTime;
}

void Battleground::queuePlayerForResurrect(Player* plr, Creature* spirit_healer)
{
    std::scoped_lock lock(m_mutex);

    const auto itr = m_resurrectMap.find(spirit_healer);
    if (itr != m_resurrectMap.end())
        itr->second.insert(plr->GetNewGUID());
    plr->setAreaSpiritHealerGuid(spirit_healer->getGuid());
}

void Battleground::removePlayerFromResurrect(Player* plr, Creature* spirit_healer)
{
    std::scoped_lock lock(m_mutex);

    const auto itr = m_resurrectMap.find(spirit_healer);
    if (itr != m_resurrectMap.end())
        itr->second.erase(plr->GetNewGUID());
    plr->setAreaSpiritHealerGuid(0);
}

void Battleground::addSpiritGuide(Creature* pCreature)
{
    std::scoped_lock lock(m_mutex);

    m_resurrectMap.try_emplace(pCreature);
}

void Battleground::removeSpiritGuide(Creature* pCreature)
{
    std::scoped_lock lock(m_mutex);

    m_resurrectMap.erase(pCreature);
}

void Battleground::eventResurrectPlayers()
{
    std::scoped_lock lock(m_mutex);

    for (auto& i : m_resurrectMap)
    {
        for (const WoWGuid& itr : i.second)
        {
            Player* plr = m_mapMgr->getPlayer(itr);
            if (plr && plr->isDead())
            {
                SpellCastTargets target;
                target.setTargetMask(2);
                target.setUnitTarget(plr->getGuid());

                SmsgSpellStart startPacket(plr->GetNewGUID(), plr->GetNewGUID(), BattlegroundDef::RESURRECT, 0, 0, 0, 0, target);
                PacketBroadcast::sendToSet(*plr, startPacket, true);

                SmsgSpellGo goPacket(plr->GetNewGUID(), plr->GetNewGUID(), BattlegroundDef::RESURRECT, 0, 0, 0, 0, target);
                goPacket.hittedTargets.push_back(SpellUniqueTarget(plr->getGuid(), {}));
                PacketBroadcast::sendToSet(*plr, goPacket, true);

                plr->resurrect();
                plr->setHealth(plr->getMaxHealth());
                // TODO: Check for other power types like focus (hunter since cataclysm), runepower (deathknight), etc. and restore them as well
                plr->setPower(POWER_TYPE_MANA, plr->getMaxPower(POWER_TYPE_MANA));
                plr->setPower(POWER_TYPE_ENERGY, plr->getMaxPower(POWER_TYPE_ENERGY));
                plr->castSpell(plr, BattlegroundDef::REVIVE_PREPARATION, true);

                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
                {
                    // Spawn last active pet
                    if (plr->getLastBattlegroundPetId() != 0)
                    {
                        plr->spawnPet(plr->getLastBattlegroundPetId());
                    }
                    else if (plr->getLastBattlegroundPetSpell() != 0)
                    {
                        // TODO: not correct, according to classic spell should not be casted
                        // instead the pet should just spawn
                        // Hackfixing for now
                        plr->addUnitFlags(UNIT_FLAG_NO_REAGANT_COST);
                        plr->castSpell(plr, plr->getLastBattlegroundPetSpell(), true);
                        plr->removeUnitFlags(UNIT_FLAG_NO_REAGANT_COST);
                    }
                }

                // TODO: Check if this is correct, should it be in the >= TBC block?
                plr->setLastBattlegroundPetId(0);
                plr->setLastBattlegroundPetSpell(0);
            }
        }
        i.second.clear();
    }
    m_lastResurrectTime = static_cast<uint32_t>(UNIXTIME);
}

bool Battleground::CanPlayerJoin(Player* plr, uint32_t type)
{
    return hasFreeSlots(plr->getBgTeam(), type) && (plr->getLevelGrouping() == getLevelGroup()) && (!plr->hasAurasWithId(BattlegroundDef::DESERTER));
}

bool Battleground::CreateCorpse(Player* /*plr*/)
{
    return true;
}

bool Battleground::HookSlowLockOpen(GameObject* /*pGo*/, Player* /*pPlayer*/, Spell* /*pSpell*/)
{
    return false;
}

bool Battleground::HookQuickLockOpen(GameObject* /*go*/, Player* /*player*/, Spell* /*spell*/)
{
    return false;
}

void Battleground::queueAtNearestSpiritGuide(Player* plr, Creature* old)
{
    float dist = 999999.0f;
    const Creature* cl = nullptr;
    std::set<WoWGuid>* closest = nullptr;

    std::lock_guard lock(m_lock);

    for (auto& itr : m_resurrectMap)
    {
        if (itr.first == old)
            continue;

        const float dd = plr->GetDistance2dSq(itr.first);
        if (dd < dist)
        {
            cl = itr.first;
            closest = &itr.second;
            dist = dd;
        }
    }

    if (closest != nullptr)
    {
        closest->insert(plr->GetNewGUID());
        plr->setAreaSpiritHealerGuid(cl->getGuid());
        plr->castSpell(plr, 2584, true);
    }
}

uint64_t Battleground::GetFlagHolderGUID(uint32_t /*faction*/) const
{
    return 0;
}

uint32_t Battleground::getFreeSlots(uint32_t t, uint32_t type)
{
    std::lock_guard lock(m_mutex);

    const uint32_t maxPlayers = sBattlegroundManager.getMaximumPlayers(type);

    const size_t s = maxPlayers - m_players[t].size() - m_pendPlayers[t].size();
    return static_cast<uint32_t>(s);
}

bool Battleground::hasFreeSlots(uint32_t Team, uint32_t type)
{
    std::lock_guard lock(m_mutex);

    const uint32_t maxPlayers = sBattlegroundManager.getMaximumPlayers(type);

    if (isTypeArena(type))
        return m_players[Team].size() + m_pendPlayers[Team].size() < maxPlayers;

    uint32_t size[2];
    size[0] = uint32_t(m_players[0].size() + m_pendPlayers[0].size());
    size[1] = uint32_t(m_players[1].size() + m_pendPlayers[1].size());
    return (size[Team] < maxPlayers) && ((static_cast<int>(size[Team]) - static_cast<int>(size[1 - Team])) <= 0);
}

bool Battleground::isTypeArena(uint32_t x)
{
    return (x >= BattlegroundDef::TYPE_ARENA_2V2 && x <= BattlegroundDef::TYPE_ARENA_5V5);
}

bool Battleground::isArena()
{
    return m_type >= BattlegroundDef::TYPE_ARENA_2V2 && m_type <= BattlegroundDef::TYPE_ARENA_5V5;
}

uint32_t Battleground::getFieldCount(uint32_t BGType)
{
    switch (BGType)
    {
        case BattlegroundDef::TYPE_ALTERAC_VALLEY:
            return 5;
        case BattlegroundDef::TYPE_ARATHI_BASIN:
        case BattlegroundDef::TYPE_WARSONG_GULCH:
        case BattlegroundDef::TYPE_STRAND_OF_THE_ANCIENT:
        case BattlegroundDef::TYPE_ISLE_OF_CONQUEST:
            return 2;
        case BattlegroundDef::TYPE_EYE_OF_THE_STORM:
            return 1;
        default:
            return 0;
    }
}
