/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Logging/Logger.hpp"
#include "Management/Group.h"
#include "Server/Packets/MsgInspectHonorStats.h"
#include "Server/Packets/CmsgBattlemasterJoinArena.h"
#include "Server/Packets/CmsgBattlefieldPort.h"
#include "Server/Packets/CmsgBattlefieldList.h"
#include "Server/Packets/CmsgBattlemasterHello.h"
#include "Server/Packets/MsgBattlegroundPlayerPosition.h"
#include "Server/Packets/CmsgAreaSpiritHealerQueue.h"
#include "Server/Packets/CmsgAreaSpiritHealerQuery.h"
#include "Server/Packets/SmsgAreaSpiritHealerTime.h"
#include "Server/Packets/CmsgBattlemasterJoin.h"
#include "Server/WorldSession.h"
#include "Objects/Units/Players/Player.hpp"
#include "Management/Battleground/Battleground.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Management/ObjectMgr.hpp"
#include "Management/Battleground/BattlegroundMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/Units/Creatures/Creature.h"
#include "Storage/MySQLDataStore.hpp"

#include "Server/Packets/CmsgRequestRatedBgInfo.h"
#include "Server/Packets/SmsgPvpOptionsEnabled.h"
#include "Server/Packets/SmsgRatedBgInfo.h"
#include "Server/Packets/SmsgRatedBgStats.h"
#include "Server/Packets/SmsgRequestPvpRewardsResponse.h"

using namespace AscEmu::Packets;

void WorldSession::handlePVPLogDataOpcode(WorldPacket& /*recvPacket*/)
{
    if (_player->m_bg != nullptr)
        _player->m_bg->sendPVPData(_player);
}

void WorldSession::handleInspectHonorStatsOpcode(WorldPacket& recvPacket)
{
    MsgInspectHonorStats srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    sLogger.debugOpcode("Received CMSG_INSPECT_HONOR_STATS: {} (guidLow).", srlPacket.guid.getLowGuid());

    const auto player = _player->getWorldMapPlayer(srlPacket.guid.getRawGuid());
    if (player == nullptr)
        return;

    // a field the client version lacks reads as 0
    const auto honorCurrency = static_cast<uint8_t>(player->getHonorCurrency());
    const uint32_t lifetimeKills = player->getLifetimeHonorableKills();
    const bool isClassic = _socket->getClientProtocol().isClassic();
    const uint32_t kills = isClassic ? (player->getKillsToday() & 0xFFFF) | (player->getKillsYesterday() << 16) : player->getFieldKills();
    const uint32_t todayContrib = player->getContributionToday();
    const uint32_t yesterdayContrib = isClassic ? player->getHonorYesterday() : player->getContributionYesterday();

    MsgInspectHonorStats sendPacket(player->getGuid(), honorCurrency, kills, todayContrib, yesterdayContrib, lifetimeKills);
    sendPacket.classicHighestRank = player->getPvpRank();
    sendManagedPacket(sendPacket);
}

void WorldSession::handleArenaJoinOpcode(WorldPacket& recvPacket)
{
    if (_player->getGroup() && _player->getGroup()->m_isqueued)
    {
        systemMessage("You are already in a queued battleground group.");
        return;
    }

    if (_player->m_isQueuedForBg)
        sBattlegroundManager.removePlayerFromQueues(_player);

    CmsgBattlemasterJoinArena srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    uint32_t battlegroundType;
    uint8_t slot;

    if (_socket->getClientProtocol().expansion >= WoW::Expansion::_Cata)
    {
        // Cata+: the opcode is always a group, always-rated join - the client no longer
        // sends asGroup/ratedMatch at all.
        slot = srlPacket.arenaSlot;
    }
    else
    {
        slot = srlPacket.category;
    }

    switch (slot)
    {
        case 0:
            battlegroundType = BattlegroundDef::TYPE_ARENA_2V2;
            break;
        case 1:
            battlegroundType = BattlegroundDef::TYPE_ARENA_3V3;
            break;
        case 2:
            battlegroundType = BattlegroundDef::TYPE_ARENA_5V5;
            break;
        default:
            sLogger.debugOpcode("Received CMSG_BATTLEMASTER_JOIN_ARENA: with invalid slot ({}).", slot);
            battlegroundType = 0;
            break;
    }

    if (battlegroundType == 0)
        return;

    if (_socket->getClientProtocol().expansion >= WoW::Expansion::_Cata)
        sBattlegroundManager.handleArenaJoin(this, battlegroundType, 1, 1);
    else
        sBattlegroundManager.handleArenaJoin(this, battlegroundType, srlPacket.asGroup, srlPacket.ratedMatch);
}

void WorldSession::handleBattlefieldPortOpcode(WorldPacket& recvPacket)
{
    CmsgBattlefieldPort srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    if (srlPacket.action != 0)
    {
        if (_player->m_pendingBattleground)
            _player->m_pendingBattleground->portPlayer(_player);
    }
    else
    {
        sBattlegroundManager.removePlayerFromQueues(_player);
    }
}

void WorldSession::handleLeaveBattlefieldOpcode(WorldPacket& /*recvPacket*/)
{
    if (_player->m_bg && _player->IsInWorld())
        _player->m_bg->removePlayer(_player, false);
}

void WorldSession::handleBattlefieldListOpcode(WorldPacket& recvPacket)
{
    CmsgBattlefieldList srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    sLogger.debugOpcode("Received CMSG_BATTLEFIELD_LIST: {} (bgType), {} (fromType).", srlPacket.bgType, srlPacket.fromType);

    if (_socket->getClientProtocol().isClassic())
        srlPacket.bgType = sBattlegroundManager.getBattlegroundTypeForMap(srlPacket.bgType);

    WoWGuid guid;
    guid.init(uint64_t(0));
    sBattlegroundManager.handleBattlegroundListPacket(guid, this, srlPacket.bgType, srlPacket.fromType);
}

void WorldSession::handleBattleMasterHelloOpcode(WorldPacket& recvPacket)
{
    CmsgBattlemasterHello srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    sLogger.debugOpcode("Received CMSG_BATTLEMASTER_HELLO: {} (guidLowPart).", srlPacket.guid.getCounter());

    const auto creature = _player->getWorldMapCreature(srlPacket.guid.getRawGuid());
    if (creature == nullptr || !creature->isBattleMaster())
        return;

    sendBattlegroundList(creature, 0);
}

void WorldSession::handleBattlegroundPlayerPositionsOpcode(WorldPacket& /*recvPacket*/)
{
    const auto Battleground = _player->m_bg;
    if (Battleground == nullptr)
        return;

    uint32_t flagHolders = 0;

    const auto alliancePlayer = sObjectMgr.getPlayer(static_cast<uint32_t>(Battleground->GetFlagHolderGUID(TEAM_ALLIANCE)));
    if (alliancePlayer)
        ++flagHolders;

    const auto hordePlayer = sObjectMgr.getPlayer(static_cast<uint32_t>(Battleground->GetFlagHolderGUID(TEAM_HORDE)));
    if (hordePlayer)
        ++flagHolders;

    // 1.x shows the carrier of the own team only
    const bool ownTeamOnly = _socket->getClientProtocol().isClassic();
    const bool isHorde = _player->getBgTeam() == TEAM_HORDE;
    MsgBattlegroundPlayerPosition sendPacket(0, flagHolders, ownTeamOnly && isHorde ? nullptr : alliancePlayer, ownTeamOnly && !isHorde ? nullptr : hordePlayer);
    sendManagedPacket(sendPacket);
}

void WorldSession::handleAreaSpiritHealerQueueOpcode(WorldPacket& recvPacket)
{
    const auto Battleground = _player->m_bg;
    if (Battleground == nullptr)
        return;

    CmsgAreaSpiritHealerQueue srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    sLogger.debugOpcode("Received CMSG_AREA_SPIRIT_HEALER_QUEUE: {} (guidLowPart).", srlPacket.guid.getCounter());

    const auto spiritHealer = _player->getWorldMapCreature(srlPacket.guid.getRawGuid());
    if (spiritHealer == nullptr)
        return;

    Battleground->queuePlayerForResurrect(_player, spiritHealer);
    _player->castSpell(_player, 2584, true);
}

void WorldSession::handleAreaSpiritHealerQueryOpcode(WorldPacket& recvPacket)
{
    const auto Battleground = _player->m_bg;
    if (Battleground == nullptr)
        return;

    CmsgAreaSpiritHealerQuery srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    sLogger.debugOpcode("Received CMSG_AREA_SPIRIT_HEALER_QUEUE: {} (guidLowPart).", srlPacket.guid.getCounter());

    const auto spiritHealer = _player->getWorldMapCreature(srlPacket.guid.getRawGuid());
    if (spiritHealer == nullptr)
        return;

    uint32_t restTime = Battleground->getLastResurrect() + 30;
    if (static_cast<uint32_t>(UNIXTIME) > restTime)
        restTime = 1000;
    else
        restTime = (restTime - static_cast<uint32_t>(UNIXTIME)) * 1000;

    SmsgAreaSpiritHealerTime managedPacket(srlPacket.guid.getRawGuid(), restTime);
    sendManagedPacket(managedPacket);
}

void WorldSession::handleBattlefieldStatusOpcode(WorldPacket& /*recvPacket*/)
{
    const auto pendingBattleground = _player->m_pendingBattleground;
    const auto Battleground = _player->m_bg;

    // 6.x+: a status goes out only for queues the player is in
    if (_socket->getClientProtocol().expansion >= WoW::Expansion::_WoD && Battleground == nullptr && pendingBattleground == nullptr && !_player->isQueuedForBg())
        return;

    if (Battleground)
        sBattlegroundManager.sendBattlefieldStatus(_player, BattlegroundDef::STATUS_TIME, Battleground->getType(), Battleground->getId(), static_cast<uint32_t>(UNIXTIME) - Battleground->getStartTime(), _player->GetMapId(), Battleground->Rated());
    else if (pendingBattleground)
        sBattlegroundManager.sendBattlefieldStatus(_player, BattlegroundDef::STATUS_READY, pendingBattleground->getType(), pendingBattleground->getId(), 120000, 0, pendingBattleground->Rated());
    else if (_player->isQueuedForBg())
        sBattlegroundManager.sendBattlefieldStatus(_player, BattlegroundDef::STATUS_INQUEUE, _player->getBgQueueType(), _player->getQueuedBgInstanceId(), 0, 0, 0);
    else
        sBattlegroundManager.sendBattlefieldStatus(_player, BattlegroundDef::STATUS_NOFLAGS, 0, 0, 0, 0, 0);
}

void WorldSession::handleBattlefieldJoinOpcode(WorldPacket& recvPacket)
{
    // 1.x: the join button without a battlemaster, the request has no guid in front
    WorldPacket joinPacket(CMSG_BATTLEMASTER_JOIN, sizeof(uint64_t) + recvPacket.size());
    joinPacket << uint64_t(0);
    joinPacket.append(recvPacket.contents(), recvPacket.size());
    handleBattleMasterJoinOpcode(joinPacket);
}

void WorldSession::handleBattleMasterJoinOpcode(WorldPacket& recvPacket)
{
    CmsgBattlemasterJoin srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    // 8.x+ clients send no group flag, a party joins as a party
    if (_socket->getClientProtocol().expansion >= WoW::Expansion::_BfA && _player->getGroup() != nullptr)
        srlPacket.asGroup = 1;

    if (_socket->getClientProtocol().isClassic())
        srlPacket.bgType = sBattlegroundManager.getBattlegroundTypeForMap(srlPacket.bgType);

    // 8.3+: the remade Warsong Gulch and Arathi Basin lists, the server runs the classic maps
    if (srlPacket.bgType == 1014)
        srlPacket.bgType = BattlegroundDef::TYPE_WARSONG_GULCH;
    else if (srlPacket.bgType == 1018)
        srlPacket.bgType = BattlegroundDef::TYPE_ARATHI_BASIN;

    if (_player->hasAurasWithId(BattlegroundDef::DESERTER))
    {
        sBattlegroundManager.sendGroupJoinedBattleground(_player, BattlegroundDef::GROUP_JOIN_STATUS_DESERTERS, srlPacket.bgType);
        return;
    }

    if (_player->getGroup() && _player->getGroup()->m_isqueued)
    {
        systemMessage("You are already in a group queued for a battleground or are currently inside a battleground. Leave it first.");
        return;
    }

    if (_player->m_isQueuedForBg)
        sBattlegroundManager.removePlayerFromQueues(_player);

    if (_player->IsInWorld())
        sBattlegroundManager.handleBattlegroundJoin(this, srlPacket.bgType, srlPacket.instanceId, srlPacket.asGroup != 0);
}

void WorldSession::sendBattlegroundList(Creature* creature, uint32_t mapId)
{
    if (creature == nullptr)
        return;

    WoWGuid guid;

    uint32_t battlegroundType = BattlegroundDef::TYPE_WARSONG_GULCH;
    if (mapId == 0)
    {
        if (creature->GetCreatureProperties()->SubName != "Arena")
        {
            battlegroundType = BattlegroundDef::TYPE_ARENA_2V2;
        }
        else
        {
            if (const auto battleMaster = sMySQLStore.getBattleMaster(creature->GetCreatureProperties()->Id))
            {
                battlegroundType = battleMaster->battlegroundId;
                guid.init(creature->getGuid());
            }
        }
    }
    else
    {
        battlegroundType = mapId;
    }

    sBattlegroundManager.handleBattlegroundListPacket(guid, this, battlegroundType);
}

void WorldSession::handleRequestRatedBgInfoOpcode(WorldPacket& recvPacket)
{
    CmsgRequestRatedBgInfo srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    sLogger.debugOpcode("Received CMSG_REQUEST_RATED_BG_INFO received with unk_type = {}.", srlPacket.type);

    SmsgRatedBgInfo managedPacket(0);
    sendManagedPacket(managedPacket);
}

void WorldSession::handleRequestRatedBgStatsOpcode(WorldPacket& /*recvPacket*/)
{
    sLogger.debugOpcode("Received CMSG_REQUEST_RATED_BG_STATS received.");

    SmsgRatedBgStats managedPacket(3);
    sendManagedPacket(managedPacket);
}

void WorldSession::handleRequestPvPRewardsOpcode(WorldPacket& /*recvPacket*/)
{
    sLogger.debugOpcode("Received CMSG_REQUEST_RATED_BG_STATS received.");

    // 8.x+ clients get no answer
    if (_socket->getClientProtocol().expansion >= WoW::Expansion::_BfA)
        return;

    SmsgRequestPvpRewardsResponse managedPacket(0, 0, 0, 0, 0, 0);
    sendManagedPacket(managedPacket);
}

void WorldSession::handleRequestPvpOptionsOpcode(WorldPacket& /*recvPacket*/)
{
    sLogger.debugOpcode("Received CMSG_REQUEST_RATED_BG_STATS received.");

    SmsgPvpOptionsEnabled managedPacket(true, true, true);
    sendManagedPacket(managedPacket);
}

