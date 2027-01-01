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

#include "WorldSession.h"

#include "DatabaseDefinition.hpp"
#include "Threading/ThreadSafeQueue.hpp"
#include "Network/WorldPacket.hpp"
#include "Objects/Item.hpp"
#include "Exceptions/PlayerExceptions.hpp"
#include "Management/ItemInterface.h"
#include "Management/Battleground/Battleground.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Storage/MySQLStructures.h"
#include "Map/Management/MapMgr.hpp"
#include "Spell/Definitions/PowerType.hpp"
#include "WorldSocket.hpp"
#include "Packets/SmsgNotification.h"
#include "Packets/SmsgLogoutComplete.h"
#include "Version/VersionRegistry.hpp"
#include "World.h"
#include "Management/Group.h"
#include "Management/ObjectMgr.hpp"
#include "Management/Battleground/BattlegroundMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Packets/SmsgMessageChat.h"
#include "Objects/Transporter.hpp"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Creatures/Summons/SummonHandler.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Script/HookInterface.hpp"
#include "Management/BattlePets/BattlePetCollection.hpp"
#include "Management/Achievements/AccountAchievements.hpp"
#include <cstdarg>
#include "OpcodeHandlerRegistry.hpp"

using namespace AscEmu::Packets;

WorldSession::WorldSession(uint32_t id, std::string name, WorldSocket* sock) :
    m_loggingInPlayer(nullptr),
    m_currMsTime(Util::getMSTime()),
    m_lastPing(0),
    m_loginTime(0),
    bDeleted(false),
    m_moveDelayTime(0),
    m_clientTimeDelay(0),
    m_wLevel(0),
    m_bIsWLevelSet(false),
    _player(nullptr),
    _socket(sock),
    _accountId(id),
    _accountFlags(0),
    _accountName(name),
    has_level_55_char(false),
    has_dk(false),
    _side(255),
    _logoutTime(0),
    _loggingOut(false),
    LoggingOut(false),
    _latency(0),
    client_build(0),
    instanceId(GLOBAL_SESSION_INSTANCE),
    _updatecount(0),
    floodLines(0),
    floodTime(UNIXTIME),
    language(0),
    m_muted(0)
{
    isAddonMessageFiltered = false;

    m_battlePets = std::make_unique<BattlePetCollection>(*this);
    m_accountAchievements = std::make_unique<Achievements::AccountAchievements>(*this);

    for (uint8_t x = 0; x < 8; x++)
        sAccountData[x].data = nullptr;
}

WorldSession::~WorldSession()
{
    std::lock_guard guard(deleteMutex);

    if (_player)
    {
        sLogger.failure("warning: logged out player in worldsession destructor");
        bDeleted = true;
        LogoutPlayer(true);
    }

    while (auto packet = _recvQueue.tryPop())
    {
    }

    if (_socket)
        _socket->setSession(nullptr);

    if (_instanceSocket)
    {
        _instanceSocket->setSession(nullptr);
        _instanceSocket->disconnect();
        _instanceSocket = nullptr;
    }

    if (m_loggingInPlayer)
        m_loggingInPlayer->setSession(nullptr);
}

uint8_t WorldSession::Update(uint32_t InstanceID)
{
    // A session can briefly be present in both ownership containers during a
    // global <-> map handoff. Only one thread may execute Update() at a time.
    if (m_updateInProgress.exchange(true, std::memory_order_acquire))
    {
        // every 50th skipped update is reported: a blocked update keeps the session from its packets and timers
        if (++m_skippedUpdates % 50 == 0)
            sLogger.warning("WorldSession::Update: update of account {} skipped {} times, another update is still in progress (instance {})", _accountId, m_skippedUpdates, InstanceID);
        return 0;
    }
    m_skippedUpdates = 0;

    struct SessionUpdateGuard
    {
        std::atomic_bool& flag;
        ~SessionUpdateGuard() { flag.store(false, std::memory_order_release); }
    } updateGuard{ m_updateInProgress };

    m_currMsTime = Util::getMSTime();

    if (!((++_updatecount) % 2) && _socket)
        _socket->updateQueuedPackets();

    if (m_loginTime == 0)
        m_loginTime = Util::getMSTime();

    if (InstanceID != GetInstance())
    {
        // We're being updated by the wrong thread.
        // "Remove us!" - 2
        return 2;
    }

    // Socket disconnection.
    if (!_socket)
    {
        // Check if the player is in the process of being moved. We can't delete him if we are.
        if (_player && _player->m_beingPushed)
        {
            // Abort..
            return 0;
        }

        // the long delay is for the character; a session at the character list only waits until its map has
        // destroyed the character that logged out
        if (!_logoutTime)
            _logoutTime = m_currMsTime + (_player != nullptr || m_loggingInPlayer != nullptr ? PLAYER_LOGOUT_DELAY : 2000);
    }

    while (auto packet = _recvQueue.tryPop())
    {
        if (packet.value() != nullptr)
        {
            // handling opcode
            OpcodeHandlerRegistry::instance().handleOpcode(*this, *packet.value());

            // set pointer to nullptr since it was processed
            packet.value() = nullptr;

            // If we hit this -> means a packet has changed our map.
            if (InstanceID != GetInstance())
                return 2;

            if (bDeleted)
                return 1;
        }
    }

    // If we hit this -> means a packet has changed our map.
    if (InstanceID != GetInstance())
        return 2;

    m_battlePets->update();
    m_accountAchievements->update();

    if (_logoutTime && (m_currMsTime >= _logoutTime) && GetInstance() == InstanceID)
    {
        // Check if the player is in the process of being moved. We can't delete him if we are.
        if (_player && _player->m_beingPushed)
        {
            // Abort..
            return 0;
        }

        if (_socket == nullptr)
        {
            bDeleted = true;
            LogoutPlayer(true);
            return 1;
        }
        else
            LogoutPlayer(true);
    }

    if (m_lastPing + WORLDSOCKET_TIMEOUT < static_cast<uint32_t>(UNIXTIME))
    {
        // Check if the player is in the process of being moved. We can't delete him if we are.
        if (_player && _player->m_beingPushed)
        {
            // Abort..
            return 0;
        }

        // ping timeout!
        if (_socket != nullptr)
        {
            Disconnect();
            _socket = nullptr;
        }

        m_lastPing = static_cast<uint32_t>(UNIXTIME); // Prevent calling this code over and over.

        if (!_logoutTime)
            _logoutTime = m_currMsTime + PLAYER_LOGOUT_DELAY;
    }

    return 0;
}

uint8_t WorldSession::processQueuedPackets(uint32_t InstanceID)
{
    if (m_updateInProgress.exchange(true, std::memory_order_acquire))
        return 0;

    struct SessionUpdateGuard
    {
        std::atomic_bool& flag;
        ~SessionUpdateGuard() { flag.store(false, std::memory_order_release); }
    } updateGuard{ m_updateInProgress };

    if (InstanceID != GetInstance())
        return 2;
    uint32_t processed = 0;
    sLogger.info("WORLD: ProcessQueuedPackets called (InstanceID={}, instanceId={})", InstanceID, GetInstance());
    while (auto packet = _recvQueue.tryPop())
    {
        if (packet.value() != nullptr)
        {
            OpcodeHandlerRegistry::instance().handleOpcode(*this, *packet.value());
            packet.value() = nullptr;
            ++processed;
            if (InstanceID != GetInstance())
                return 2;
            if (bDeleted)
                return 1;
        }
    }
    if (processed > 0)
        sLogger.info("WORLD: ProcessQueuedPackets processed {} packets (instanceId={})", processed, GetInstance());
    return 0;
}

void WorldSession::LogoutPlayer(bool Save)
{
    Player* pPlayer = _player;

    if (_loggingOut)
        return;

    _loggingOut = true;
    m_loginTime = 0;

    if (_player != nullptr)
    {
        m_battlePets->dismiss();

        // Logout must not leave a possessed NPC behind as a temporary
        // visibility viewer/activator. Do this before aura/spell/session cleanup.
        _player->resetPossessionBeforeRelocation();

        _player->setFaction(_player->getInitialFactionId());

        sObjectMgr.removePlayer(_player);
        _player->m_isReadyToBeRemoved = true;

        sHookInterface.OnLogout(pPlayer);
        if (_player->m_duelPlayer)
            _player->m_duelPlayer->endDuel(DUEL_WINNER_RETREAT);

        if (_player->m_currentLoot && _player->IsInWorld())
        {
            Object* obj = _player->getWorldMapObject(_player->m_currentLoot);
            if (obj != nullptr)
            {
                switch (obj->getObjectTypeId())
                {
                    case TYPEID_UNIT:
                    {
                        if (const auto creature = dynamic_cast<Creature*>(obj))
                            creature->loot.removeLooter(_player->getGuidLow());
                    } break;
                    case TYPEID_GAMEOBJECT:
                    {
                        if (const auto go = dynamic_cast<GameObject*>(obj))
                        {
                            if (!go->IsLootable())
                                break;

                            if (const auto pLGO = dynamic_cast<GameObject_Lootable*>(go))
                                pLGO->loot.removeLooter(_player->getGuidLow());
                        }
                    } break;
                }
            }
        }

        // part channels
        _player->removeAllChannels();

        // cancel current spell
        for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
        {
            if (_player->getCurrentSpell(CurrentSpellType(i)) != nullptr)
                _player->interruptSpellWithSpellType(CurrentSpellType(i));
        }

        _player->sendFriendStatus(false);

        // Decrement the global player count
        sWorld.decrementPlayerCount(_player->getTeam());

        if (_player->m_isQueuedForBg)
            sBattlegroundManager.removePlayerFromQueues(_player);

        // Repop or Resurrect and remove from battlegrounds
        if (_player->m_bg)
        {
            if (pPlayer->getDeathState() == JUST_DIED)
                pPlayer->setResurrect();
            if (pPlayer->getDeathState() != ALIVE)
                pPlayer->resurrect();
            _player->m_bg->removePlayer(_player, true);
        }
        else if (_player->isDead() && _player->getDeathState() == JUST_DIED)
            _player->repopRequest();

        // Issue a message telling all guild members that this player signed
        // off

        _player->getItemInterface()->EmptyBuyBack();
        _player->getItemInterface()->removeLootableItems();

        // Save HP/Mana
        _player->m_loadHealth = _player->getHealth();
        _player->m_loadMana = _player->getPower(POWER_TYPE_MANA);

        // _player->SaveAuras();

        if (Save)
            _player->saveToDB(false);

        // Keep the transport association intact until after saveToDB().
        // Character persistence stores the transport entry and offsets from
        // GetTransport()/obj_movement_info. RemovePassenger() clears both.
        if (auto* transport = _player->GetTransport())
            transport->RemovePassenger(_player);

        // Remove pet/summons after save so current pet is properly saved
        // Keep pet active so it will be summoned again when player logs in
        _player->unSummonPetTemporarily();
        _player->getSummonInterface()->removeAllSummons();

        // Dismounting with removeAllAuras may in certain cases add a player
        // aura,
        // which can result in a nice crash during shutdown. Therefore let's
        // dismount on logout.
        // Ofc if the player was mounted on login they will be still mounted
        // ;)
        _player->dismount();

        _player->cleanupAfterTaxiFlight();

        _player->removeAllAuras();

        // Keep the lifecycle map before onPlayerLeave() unregisters the Player.
        // onPlayerLeave() is map cleanup only; the actual Player destruction is
        // deliberately deferred until every logout-side Player access is done.
        WorldMap* lifecycleMap = _player->IsInWorld() ? _player->getWorldMap() : _player->getLifecycleMap();
        if (_player->IsInWorld())
            _player->getWorldMap()->onPlayerLeave(_player);

        if (_player->m_playerInfo->m_Group != nullptr)
            _player->m_playerInfo->m_Group->Update();

        // Remove the "player locked" flag, to allow movement on next login
        _player->removeUnitFlags(UNIT_FLAG_LOCK_PLAYER);

        // Save Honor Points
        // _player->SaveHonorFields();

        // Update any dirty account_data fields.
        bool dirty = false;

        if (worldConfig.server.useAccountData)
        {
            std::stringstream ss;
            ss << "UPDATE account_data SET ";
            for (uint32_t ui = 0; ui < 8; ui++)
            {
                if (sAccountData[ui].bIsDirty)
                {
                    if (dirty)
                        ss << ",";
                    ss << "uiconfig" << ui << "=\"";

                    if (sAccountData[ui].data)
                    {
                        CharacterDatabase.escapeLongString(sAccountData[ui].data.get(), sAccountData[ui].sz, ss);
                        // ss.write(sAccountData[ui].data,sAccountData[ui].sz);
                    }
                    ss << "\"";
                    dirty = true;
                    sAccountData[ui].bIsDirty = false;
                }
            }
            if (dirty)
            {
                ss << " WHERE acct=" << _accountId << ";";
                CharacterDatabase.executeNA(ss.str().c_str());
            }
        }

        Player* detachedPlayer = _player;
        _player = nullptr;

        // The player object is destroyed later, by its map. A session without a client is
        // deleted before that (the same map update): the player must not write to it then.
        if (detachedPlayer != nullptr && (_socket == nullptr || bDeleted))
            detachedPlayer->setSession(nullptr);

        if (lifecycleMap)
            lifecycleMap->getObjectFactory().recycleAndDestroy(detachedPlayer, true);

        // A connected client is now back at character select and must be
        // processed by the global world-session thread. Sessions that are
        // about to be deleted must never be re-added globally. The socket is
        // not asked here: it can close during this logout, and then only the
        // global thread is left to remove the session. Publish global
        // ownership only after all Player cleanup has finished.
        if (!bDeleted)
        {
            SetGlobalUpdateOwner();
            sWorld.addGlobalSession(this);
        }

        SmsgLogoutComplete managedPacket;
        sendManagedPacket(managedPacket);

        sLogger.debug("SESSION: Sent SMSG_LOGOUT_COMPLETE Message");
    }
    _loggingOut = false;
    LoggingOut = false;

    SetLogoutTimer(0);
}

Player* WorldSession::GetPlayerOrThrow()
{
    Player* player = this->_player;
    if (player == nullptr)
        throw AscEmu::Exception::PlayerNotFoundException();

    return player;
}

void WorldSession::LoadSecurity(std::string securitystring)
{
    permissions = securitystring;

    sLogger.debug("Loaded permissions for {}. [{}]", this->GetAccountId(), permissions);
}

std::unique_ptr<char[]> WorldSession::GetPermissions() const
{
    auto charPtr = std::make_unique<char[]>(permissions.size() + 1);
    std::strcpy(charPtr.get(), permissions.c_str());
    return charPtr;
}

bool WorldSession::hasPermissions() const
{
    return permissions.size() > 1 ? true : false;
}

bool WorldSession::hasPermission(const char* requiredPermission) const
{
    if (requiredPermission == nullptr || permissions.empty())
        return false;

    //sLogger.info("Your permission string is \"{}\"", permissions);

    if (permissions.find(requiredPermission) != std::string::npos)
        return true;
    return false;
}

bool WorldSession::HasGMPermissions() const
{
    return hasPermission("a");
}

bool WorldSession::CanUseCommand(char cmdstr)
{
    std::string commandPermission;
    commandPermission.append(1, cmdstr);
    return canUseCommand(commandPermission);
}

bool WorldSession::canUseCommand(const std::string& cmdstr) const
{
    return hasPermission(cmdstr.c_str());
}

AccountDataEntry* WorldSession::GetAccountData(uint32_t index)
{
    if (index < 8)
    {
        return &sAccountData[index];
    }

    sLogger.failure("GetAccountData tried to get invalid index {}", index);
    return nullptr;
}

void WorldSession::sendNotification(std::string_view message)
{
    SmsgNotification managedPacket(message);
    sendManagedPacket(managedPacket);
}

void SessionLog::writefromsession(WorldSession* session, std::string_view message)
{
    if (!isSessionLogOpen())
        return;

    fmt::println(mSessionLogFile, "[{}] Account {} [{}], IP {}, Player {} :: {}",
        Util::GetCurrentDateTimeString(),
        session->GetAccountId(),
        session->GetAccountName(),
        session->GetSocket() ? session->GetSocket()->getRemoteIp() : "NOIP",
        session->GetPlayer() ? session->GetPlayer()->getName() : "nologin",
        message);

    fflush(mSessionLogFile);
}

void WorldSession::sendSystemMessagePacket(std::string_view message)
{
    SmsgMessageChat messagePacket(SystemMessagePacket{std::string(message)});
    sendManagedPacket(messagePacket);
}

void WorldSession::sendChatPacket(AscEmu::Packets::SmsgMessageChat& data, uint32_t lang, WorldSession* originator)
{
    if (CanUseCommand('c') || (originator && originator->CanUseCommand('c')))
        data.language = LANG_UNIVERSAL;
    else
       data.language = lang;

    sendManagedPacket(data);
}

// MIT
std::string WorldSession::localizedGossipOption(uint32_t id) const
{
    const auto* gossip = sMySQLStore.getGossipMenuOption(id);
    if (!gossip)
    {
        sLogger.failure("ID:{} is a bad GossipMenuOption TEXT!", id);
        return "";
    }

    if (language > 0)
    {
        if (const auto* locale = sMySQLStore.getLocalizedGossipMenuOption(id, language))
            return locale->name;
    }

    return gossip->text;
}

std::string WorldSession::localizedWorldSrv(uint32_t id) const
{
    const auto* worldString = sMySQLStore.getWorldString(id);
    if (!worldString)
    {
        sLogger.failure("ID:{} is a bad WorldString TEXT!", id);
        return "";
    }

    if (language > 0)
    {
        if (const auto* locale = sMySQLStore.getLocalizedWorldStringTable(id, language))
            return locale->text;
    }

    return worldString->text;
}

std::string WorldSession::localizedMapName(uint32_t id) const
{
    const auto* map = sMySQLStore.getWorldMapInfo(id);
    if (!map)
    {
        sLogger.failure("ID:{} still has no map title yet!", id);
        return "";
    }

    if (language > 0)
    {
        if (const auto* locale = sMySQLStore.getLocalizedWorldmapInfo(id, language))
            return locale->text;
    }

    return map->name;
}

std::string WorldSession::localizedBroadCast(uint32_t id) const
{
    const auto* broadcast = sMySQLStore.getWorldBroadcastById(id);
    if (!broadcast)
    {
        sLogger.failure("ID:{} is an invalid WorldBroadCast message!", id);
        return "";
    }

    if (language > 0)
    {
        if (const auto* locale = sMySQLStore.getLocalizedWorldbroadcast(id, language))
            return locale->text;
    }

    return broadcast->text;
}
// MIT end

void WorldSession::Unhandled(WorldPacket& recv_data)
{
    recv_data.rfinish();
}

void WorldSession::nothingToHandle(WorldPacket& recv_data)
{
    if (!recv_data.isEmpty())
    {
        sLogger.debugOpcode("Opcode {} [{}] (0x{:04X}) received. Apply nothingToHandle handler but size is {}!",
            Version::opcodeNameForHex(recv_data.getOpcode(), getClientProtocol()), WoW::getExpansionName(getClientProtocol().expansion), recv_data.getOpcode(), recv_data.size());
    }
}

void WorldSession::SendPacket(WorldPacket* packet)
{
    if (!packet)
        return;

    if (packet->getOpcode() == 0x0000)
    {
        sLogger.failure("Return, packet 0x0000 is not a valid packet!");
        return;
    }

    WorldSocket* socket = socketForServerPacket(packet->getOpcode());
    if (socket && socket->isConnected())
        socket->sendPacket(packet);
}

void WorldSession::OutPacket(uint16_t opcode)
{
    WorldSocket* socket = socketForServerPacket(opcode);
    if (socket && socket->isConnected())
        socket->outPacket(opcode, 0, nullptr);
}

void WorldSession::OutPacket(uint16_t opcode, uint16_t len, const void* data)
{
    WorldSocket* socket = socketForServerPacket(opcode);
    if (socket && socket->isConnected())
        socket->outPacket(opcode, len, data);
}

WorldSocket* WorldSession::socketForServerPacket(uint32_t opcode) const
{
    // 7.x clients accept these packets on their second connection only
    if (_instanceSocket != nullptr)
    {
        switch (opcode)
        {
            case SMSG_FORCE_SEND_QUEUED_PACKETS:
            case SMSG_QUESTGIVER_STATUS:
            case SMSG_QUERY_TIME_RESPONSE:
            case SMSG_ATTACK_START:
            case SMSG_ATTACK_STOP:
            case SMSG_DUEL_REQUESTED:
            case SMSG_DUEL_INBOUNDS:
            case SMSG_DUEL_OUTOFBOUNDS:
            case SMSG_DUEL_WINNER:
            case SMSG_DUEL_COMPLETE:
            case SMSG_LOGOUT_RESPONSE:
            case SMSG_LOGOUT_CANCEL_ACK:
                return _instanceSocket;
            default:
                break;
        }
    }

    return _socket;
}

void WorldSession::QueuePacket(std::unique_ptr<WorldPacket> packet)
{
    m_lastPing = static_cast<uint32_t>(UNIXTIME);
    _recvQueue.push(std::move(packet));
}

uint32_t WorldSession::getPlayerMapId() const
{
    return _player != nullptr ? _player->GetMapId() : 0;
}

void WorldSession::Disconnect()
{
    sLogger.info("WORLD: Disconnecting session for account {} (IP: {})", GetAccountId(), _socket ? _socket->getRemoteIp() : "NOIP");
    if (_socket && _socket->isConnected())
    {
        _socket->disconnect();
    }

    if (_instanceSocket && _instanceSocket->isConnected())
        _instanceSocket->disconnect();
}

// MIT
void WorldSession::registerOpcodeHandler()
{
    // Register opcodes using the new OpcodeHandlerRegistry
    OpcodeHandlerRegistry& registry = OpcodeHandlerRegistry::instance();

    // Login
    registry.registerOpcode<STATUS_AUTHED>(CMSG_ENUM_CHARACTERS, &WorldSession::handleCharEnumOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CHAR_CREATE, &WorldSession::handleCharCreateOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CHECK_CHARACTER_NAME_AVAILABILITY, &WorldSession::handleCheckCharacterNameAvailabilityOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_GET_REGIONWIDE_CHARACTER_RESTRICTION_AND_MAIL_DATA, &WorldSession::handleGetRegionwideCharacterDataOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_SET_FOREVER_EXPERIENCE_PRESET, &WorldSession::handleSetForeverExperiencePresetOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_SELECT_FOREVER_EXPERIENCE_PRESET, &WorldSession::handleSelectForeverExperiencePresetOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CHAR_DELETE, &WorldSession::handleCharDeleteOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CHAR_RENAME, &WorldSession::handleCharRenameOpcode, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CHAR_CUSTOMIZE, &WorldSession::handleCharCustomizeLooksOpcode, false, false, true, true, false);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CHAR_FACTION_CHANGE, &WorldSession::handleCharFactionOrRaceChange, false, false, true, false, false);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CHAR_RACE_CHANGE, &WorldSession::handleCharFactionOrRaceChange, false, false, true, false, false);

    // declined names (Cyrillic client)
    registry.registerOpcode<STATUS_AUTHED>(CMSG_SET_PLAYER_DECLINED_NAMES, &WorldSession::handleSetPlayerDeclinedNamesOpcode, false, true, true, true, true, false, false, false, false, false, false, true);

    registry.registerOpcode<STATUS_AUTHED>(CMSG_PLAYER_LOGIN, &WorldSession::handlePlayerLoginOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    // 7.x: the second connection of the session is open or could not be opened
    registry.registerOpcode<STATUS_AUTHED>(CMSG_AUTH_CONTINUED_SESSION, &WorldSession::handleAuthContinuedSessionOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CONNECT_TO_FAILED, &WorldSession::handleConnectToFailedOpcode, false, false, false, false, false, true, true, true, true, true, true, true);

    registry.registerOpcode<STATUS_AUTHED>(CMSG_REALM_SPLIT, &WorldSession::handleRealmSplitOpcode, true, true, true, true, true, true, true, true, true, true, true, true);

    // character list of 6.x and 7.x clients
    registry.registerOpcode<STATUS_AUTHED>(CMSG_GET_UNDELETE_CHARACTER_COOLDOWN_STATUS, &WorldSession::handleGetUndeleteCooldownStatusOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_UI_TIME_REQUEST, &WorldSession::handleUITimeRequestOpcode, false, false, false, false, false, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_BATTLE_PAY_GET_PRODUCT_LIST, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);

    // glue screen requests of the 10.x client
    registry.registerOpcode<STATUS_AUTHED>(CMSG_SERVER_TIME_OFFSET_REQUEST, &WorldSession::handleServerTimeOffsetRequestOpcode, false, false, false, false, false, false, false, false, false, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_SOCIAL_CONTRACT_REQUEST, &WorldSession::handleSocialContractRequestOpcode, false, false, false, false, false, false, false, false, false, true, true, true);

    // Battle.net rpc calls of the 11.x client on the glue screen (resource service), answered as not implemented
    registry.registerOpcode<STATUS_AUTHED>(CMSG_BATTLENET_REQUEST, &WorldSession::handleBattlenetRequestOpcode, false, false, false, false, false, false, false, false, false, false, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_UPDATE_VAS_PURCHASE_STATES, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_ENABLE_NAGLE, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_GET_REMAINING_GAME_TIME, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_REORDER_CHARACTERS, &WorldSession::handleNoResponseOpcode, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_QUEUED_MESSAGES_END, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CAN_REDEEM_WOW_TOKEN_FOR_BALANCE, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_GET_RAF_ACCOUNT_INFO, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_SET_EXCLUDED_CHAT_CENSOR_SOURCES, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_SETUP_WARBAND_GROUPS, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_FETCH_BLEEP_PROXIES, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode(CMSG_QUERY_COUNTDOWN_TIMER, &WorldSession::handleQueryCountdownTimerOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_SCHEDULED_PVP_INFO, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_INIT_ACTIVE_MOVER_COMPLETE, &WorldSession::handleMoveInitActiveMoverCompleteOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_LFG_LIST_BLACKLIST, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LFG_LIST_GET_STATUS, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GET_CHARACTER_CURRENCY_TRANSFER_LOG, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode(CMSG_GET_LANDING_PAGE_SHIPMENTS, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLEMASTER_JOIN_SKIRMISH, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_GET_LAST_CATALOG_FETCH, &WorldSession::handleGetLastCatalogFetchOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_UPDATE_LAST_CATALOG_FETCH, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_ACCEPT_SOCIAL_CONTRACT, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_KEEP_ALIVE, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    // no hotfixes are announced, a request has nothing to deliver
    registry.registerOpcode<STATUS_AUTHED>(CMSG_HOTFIX_REQUEST, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode(CMSG_OPEN_TRADESKILL_NPC, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GET_GARRISON_INFO, &WorldSession::handleGetGarrisonInfoOpcode, false, false, false, false, false, false, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_OVERRIDE_SCREEN_FLASH, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_MYTHIC_PLUS_SEASON_DATA, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_LATEST_SPLASH_SCREEN, &WorldSession::handleRequestLatestSplashScreenOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_WEEKLY_REWARDS, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_SET_EMPOWER_MIN_HOLD_STAGE_PERCENT, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, true, true, true);
    registry.registerOpcode(CMSG_HOUSING_SVCS_GET_PLAYER_HOUSES_INFO, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode(CMSG_ADVENTURE_JOURNAL_UPDATE_SUGGESTIONS, &WorldSession::handleAdventureJournalUpdateSuggestionsOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    // the client reports the SpellXSpellVisual it chose for one of its auras, the server keeps the row it sent
    registry.registerOpcode(CMSG_UPDATE_SPELL_VISUAL, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PERKS_PROGRAM_STATUS_REQUEST, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, true, true, true);
    registry.registerOpcode(CMSG_TRAITS_COMMIT_CONFIG, &WorldSession::handleTraitsCommitConfigOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode(CMSG_GUILD_SET_ACHIEVEMENT_TRACKING, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_INSTANCE_ENCOUNTER_EVENT_SYNC, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, false, false, false, false, false, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_ENGINE_SURVEY, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_QUICK_JOIN_AUTO_ACCEPT_REQUESTS, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_GET_ACCOUNT_CHARACTER_LIST, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, false, true, true, true, true, true, true);
    // the client only tells that it closed a window
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CLOSE_INTERACTION, &WorldSession::handleNoResponseOpcode, false, false, false, false, false, true, true, true, true, true, true, true);

    // Queries
    registry.registerOpcode(MSG_CORPSE_QUERY, &WorldSession::handleCorpseQueryOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_CORPSE_QUERY, &WorldSession::handleCorpseQueryOpcode, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_NAME_QUERY, &WorldSession::handleNameQueryOpcode, true, true, true, true, true);
    // 7.x asks with this id, on the character list as well
    registry.registerOpcode<STATUS_AUTHED>(CMSG_QUERY_PLAYER_NAME, &WorldSession::handleNameQueryOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    // the Battle.net clients ask for the realm names of the character list before the login
    registry.registerOpcode<STATUS_AUTHED>(CMSG_REALM_NAME_QUERY, &WorldSession::handleRealmNameQueryOpcode, false, false, false, false, true, false, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUERY_TIME, &WorldSession::handleQueryTimeOpcode, false, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CREATURE_QUERY, &WorldSession::handleCreatureQueryOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GAMEOBJECT_QUERY, &WorldSession::handleGameObjectQueryOpcode, false, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PAGE_TEXT_QUERY, &WorldSession::handlePageTextQueryOpcode, false, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ITEM_NAME_QUERY, &WorldSession::handleItemNameQueryOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_QUERY_INSPECT_ACHIEVEMENTS, &WorldSession::handleAchievmentQueryOpcode, false, false, true, true, true, true, true, true, true, true, true, true);

    // Movement
    registry.registerOpcode(MSG_MOVE_HEARTBEAT, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_WORLDPORT_ACK, &WorldSession::handleMoveWorldportAckOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_JUMP, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_ASCEND, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_STOP_ASCEND, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_FORWARD, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_BACKWARD, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_SET_FACING, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_SET_FACING_HEARTBEAT, &WorldSession::handleMovementOpcodes, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_STRAFE_LEFT, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_STRAFE_RIGHT, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_STOP_STRAFE, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_TURN_LEFT, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_TURN_RIGHT, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_STOP_TURN, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_PITCH_UP, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_PITCH_DOWN, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_STOP_PITCH, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_SET_RUN_MODE, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_SET_WALK_MODE, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_SET_PITCH, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_SWIM, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_STOP_SWIM, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_FALL_LAND, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_STOP, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_SET_FLY, &WorldSession::handleMovementOpcodes, true, true, true, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_NOT_ACTIVE_MOVER, &WorldSession::handleMoveNotActiveMoverOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_SET_ACTIVE_MOVER, &WorldSession::handleSetActiveMoverOpcode, false, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_TIME_SKIPPED, &WorldSession::handleMoveTimeSkippedOpcode, false, true, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_CHNG_TRANSPORT, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_FALL_RESET, &WorldSession::handleMovementOpcodes, false, false, false, true, true, true, true, true, true, true, true, true);

    // ACK
    registry.registerOpcode(MSG_MOVE_TELEPORT_ACK, &WorldSession::handleMoveTeleportAckOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_MOVE_TELEPORT_ACK, &WorldSession::handleMoveTeleportAckOpcode, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_FEATHER_FALL_ACK, &WorldSession::handleAcknowledgementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_WATER_WALK_ACK, &WorldSession::handleAcknowledgementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_MOVE_ROOT_ACK, &WorldSession::handleAcknowledgementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_MOVE_UNROOT_ACK, &WorldSession::handleAcknowledgementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_KNOCK_BACK_ACK, &WorldSession::handleAcknowledgementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_HOVER_ACK, &WorldSession::handleAcknowledgementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_SET_CAN_FLY_ACK, &WorldSession::handleAcknowledgementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_MOVE_START_DESCEND, &WorldSession::handleMovementOpcodes, true, true, true, true, true, true, true, true, true, true, true, true);

    // Force Speed Change
    registry.registerOpcode(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, &WorldSession::handleForceSpeedChangeAck, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK, &WorldSession::handleForceSpeedChangeAck, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_SWIM_SPEED_CHANGE_ACK, &WorldSession::handleForceSpeedChangeAck, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_WALK_SPEED_CHANGE_ACK, &WorldSession::handleForceSpeedChangeAck, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK, &WorldSession::handleForceSpeedChangeAck, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_TURN_RATE_CHANGE_ACK, &WorldSession::handleForceSpeedChangeAck, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK, &WorldSession::handleForceSpeedChangeAck, true, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK, &WorldSession::handleForceSpeedChangeAck, true, false, true, true, true, true, true, true, true, true, true, true);

    // Action Buttons
    registry.registerOpcode(CMSG_SET_ACTION_BUTTON, &WorldSession::handleSetActionButtonOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REPOP_REQUEST, &WorldSession::handleRepopRequestOpcode, true, true, true, true, true, true, true, true, true, true, true, true);

    // Loot
    // 6.x and later: CMSG_AUTOSTORE_LOOT_ITEM carries the loot list ids of the client (one request per item)
    registry.registerOpcode(CMSG_AUTOSTORE_LOOT_ITEM, &WorldSession::handleAutostoreLootItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    // Cata only - no Mop opcode value yet.
    registry.registerOpcode(CMSG_LOOT_CURRENCY, &WorldSession::handleLootCurrencyOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_LOOT_MONEY, &WorldSession::handleLootMoneyOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LOOT, &WorldSession::handleLootOpcode, true, true, true, true, true);
    // 6.x and later name the loot request CMSG_LOOT_UNIT
    registry.registerOpcode(CMSG_LOOT_UNIT, &WorldSession::handleLootOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LOOT_RELEASE, &WorldSession::handleLootReleaseOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LOOT_ROLL, &WorldSession::handleLootRollOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_LOOT_MASTER_GIVE, &WorldSession::handleLootMasterGiveOpcode, true, true, true, true, true);

    // Player Interaction
    registry.registerOpcode(CMSG_WHO, &WorldSession::handleWhoOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_WHOIS, &WorldSession::handleWhoIsOpcode, true, false, true, true, true);
    registry.registerOpcode(CMSG_LOGOUT_REQUEST, &WorldSession::handleLogoutRequestOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PLAYER_LOGOUT, &WorldSession::handlePlayerLogoutOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_LOGOUT_CANCEL, &WorldSession::handleLogoutCancelOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    // registry.registerOpcode(CMSG_LOGOUT_CANCEL].status = STATUS_LOGGEDIN_RECENTLY_LOGGOUT, false, false, true, false, false);

    registry.registerOpcode(CMSG_ZONEUPDATE, &WorldSession::handleZoneupdate, true, true, true, true, false);
    // registry.registerOpcode(CMSG_SET_TARGET_OBSOLETE, &WorldSession::HandleSetTargetOpcode, false, false, true, false, false);
    registry.registerOpcode(CMSG_SET_SELECTION, &WorldSession::handleSetSelectionOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_STANDSTATECHANGE, &WorldSession::handleStandStateChangeOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CANCEL_MOUNT_AURA, &WorldSession::handleDismountOpcode, true, true, true, true, true, true, true, true, true, true, true, true);

    // Friends
    registry.registerOpcode(CMSG_CONTACT_LIST, &WorldSession::handleFriendListOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ADD_FRIEND, &WorldSession::handleAddFriendOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_DEL_FRIEND, &WorldSession::handleDelFriendOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ADD_IGNORE, &WorldSession::handleAddIgnoreOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_DEL_IGNORE, &WorldSession::handleDelIgnoreOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BUG, &WorldSession::handleBugOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_SET_CONTACT_NOTES, &WorldSession::handleSetFriendNote, false, true, true, true, true, true, true, true, true, true, true, true);

    // Areatrigger
    registry.registerOpcode(CMSG_AREATRIGGER, &WorldSession::handleAreaTriggerOpcode, true, true, true, true, true, true, true, true, true, true, true, true);

    // Account Data
    registry.registerOpcode<STATUS_AUTHED>(CMSG_UPDATE_ACCOUNT_DATA, &WorldSession::handleUpdateAccountData, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_ACCOUNT_DATA, &WorldSession::handleRequestAccountData, true, true, true, true, true);
    registry.registerOpcode(CMSG_TOGGLE_PVP, &WorldSession::handleTogglePVPOpcode, true, true, true, true, true);

    // Faction / Reputation
    registry.registerOpcode(CMSG_SET_FACTION_ATWAR, &WorldSession::handleSetFactionAtWarOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_SET_WATCHED_FACTION, &WorldSession::handleSetWatchedFactionIndexOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_FORCED_REACTIONS, &WorldSession::handleRequestForcedReactions, false, false, false, false, true);
    registry.registerOpcode(CMSG_REQUEST_CONQUEST_FORMULA_CONSTANTS, &WorldSession::handleRequestConquestFormulaConstants, false, false, false, false, true);
    registry.registerOpcode(CMSG_SET_FACTION_INACTIVE, &WorldSession::handleSetFactionInactiveOpcode, true, true, true, true, true);

    // Player Interaction
    registry.registerOpcode(CMSG_GAMEOBJ_USE, &WorldSession::handleGameObjectUse, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_PLAYED_TIME, &WorldSession::handlePlayedTimeOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_SETSHEATHED, &WorldSession::handleSetSheathedOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT, &WorldSession::handleMessageChatOpcode, true, true, true, false, false);
    registry.registerOpcode(CMSG_EMOTE, &WorldSession::handleEmoteOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_TEXT_EMOTE, &WorldSession::handleTextEmoteOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_INSPECT, &WorldSession::handleInspectOpcode, true, true, true, true, true);
    // clearly wrong naming!
    //registry.registerOpcode(SMSG_BARBER_SHOP_RESULT, &WorldSession::handleBarberShopResult, false, false, true, false, false);

    // Channels
    registry.registerOpcode(CMSG_JOIN_CHANNEL, &WorldSession::handleChannelJoin, false, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LEAVE_CHANNEL, &WorldSession::handleChannelLeave, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_LIST, &WorldSession::handleChannelList, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_PASSWORD, &WorldSession::handleChannelPassword, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_SET_OWNER, &WorldSession::handleChannelSetOwner, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_OWNER, &WorldSession::handleChannelOwner, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_MODERATOR, &WorldSession::handleChannelModerator, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_UNMODERATOR, &WorldSession::handleChannelUnmoderator, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_MUTE, &WorldSession::handleChannelMute, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_UNMUTE, &WorldSession::handleChannelUnmute, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_INVITE, &WorldSession::handleChannelInvite, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_KICK, &WorldSession::handleChannelKick, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_BAN, &WorldSession::handleChannelBan, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_UNBAN, &WorldSession::handleChannelUnban, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_ANNOUNCEMENTS, &WorldSession::handleChannelAnnounce, true, true, true, true, true);
    registry.registerOpcode(CMSG_CHANNEL_MODERATE, &WorldSession::handleChannelModerate, true, true, true, true, false);
    registry.registerOpcode(CMSG_GET_CHANNEL_MEMBER_COUNT, &WorldSession::handleGetChannelMemberCount, false, true, true, true, false);
    registry.registerOpcode(CMSG_CHANNEL_DISPLAY_LIST, &WorldSession::handleChannelRosterQuery, true, true, true, true, false);

    // Groups / Raids
    registry.registerOpcode(CMSG_GROUP_INVITE, &WorldSession::handleGroupInviteOpcode, true, true, true, true, true);
    // Client-side only cancel of a not-yet-answered outgoing invite; the invite simply expires
    // client-side, so the server has nothing to undo
    registry.registerOpcode(CMSG_GROUP_CANCEL, &WorldSession::nothingToHandle, true, true, true, true, true);
    registry.registerOpcode(CMSG_GROUP_ACCEPT, &WorldSession::handleGroupAcceptOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_GROUP_DECLINE, &WorldSession::handleGroupDeclineOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_GROUP_UNINVITE, &WorldSession::handleGroupUninviteOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_GROUP_UNINVITE_GUID, &WorldSession::handleGroupUninviteGuidOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_GROUP_SET_LEADER, &WorldSession::handleGroupSetLeaderOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_GROUP_DISBAND, &WorldSession::handleGroupDisbandOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_LOOT_METHOD, &WorldSession::handleLootMethodOpcode, true, true, true, true, true);
    registry.registerOpcode(MSG_MINIMAP_PING, &WorldSession::handleMinimapPingOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_GROUP_RAID_CONVERT, &WorldSession::handleConvertGroupToRaidOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_GROUP_CHANGE_SUB_GROUP, &WorldSession::handleGroupChangeSubGroup, true, true, true, true, true);
    registry.registerOpcode(CMSG_GROUP_ASSISTANT_LEADER, &WorldSession::handleGroupAssistantLeader, true, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_RAID_INFO, &WorldSession::handleRequestRaidInfoOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_RAID_READY_CHECK, &WorldSession::handleReadyCheckOpcode, true, false, true, true, false);
    registry.registerOpcode(MSG_RAID_TARGET_UPDATE, &WorldSession::handleSetPlayerIconOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_REQUEST_PARTY_MEMBER_STATS, &WorldSession::handlePartyMemberStatsOpcode, true, true, true, true, true);
    registry.registerOpcode(MSG_PARTY_ASSIGNMENT, &WorldSession::handleGroupPromote, true, true, true, true, false);
    registry.registerOpcode(CMSG_MINIMAP_PING, &WorldSession::handleMinimapPingOpcode, false, false, false, false, true);
    registry.registerOpcode(CMSG_RAID_TARGET_UPDATE, &WorldSession::handleSetPlayerIconOpcode, false, false, false, false, true);
    registry.registerOpcode(CMSG_RAID_READY_CHECK, &WorldSession::handleRaidReadyCheckOpcode, false, false, false, false, true);
    registry.registerOpcode(CMSG_RAID_READY_CHECK_CONFIRM, &WorldSession::handleRaidReadyCheckConfirmOpcode, false, false, false, false, true);
    registry.registerOpcode(CMSG_SET_PARTY_ASSIGNMENT, &WorldSession::handleSetPartyAssignmentOpcode, false, false, false, false, true);
    registry.registerOpcode(CMSG_GROUP_INITIATE_ROLE_POLL, &WorldSession::handleGroupInitiateRolePollOpcode, false, false, false, false, true);

    // LFG System (WotLK+ Dungeon Finder)
    // the 2.x meeting stone and the 3.x dungeon finder share the comment opcode
    registry.registerOpcode(CMSG_SET_LFG_COMMENT, [](WorldSession& session, WorldPacket& packet)
    {
        if (WoW::isServerExpansion(WoW::Expansion::_TBC))
            session.handleMeetingStoneSetCommentOpcode(packet);
        else
            session.handleLfgSetCommentOpcode(packet);
    }, false, true, true, false, false);
    registry.registerOpcode(CMSG_LFG_JOIN, &WorldSession::handleLfgJoinOpcode, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LFG_LEAVE, &WorldSession::handleLfgLeaveOpcode, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SEARCH_LFG_JOIN, &WorldSession::handleLfgSearchOpcode, false, false, true, true, false);
    registry.registerOpcode(CMSG_SEARCH_LFG_LEAVE, &WorldSession::handleLfgSearchLeaveOpcode, false, false, true, true, false);
    registry.registerOpcode(CMSG_LFG_PROPOSAL_RESULT, &WorldSession::handleLfgProposalResultOpcode, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LFG_SET_ROLES, &WorldSession::handleLfgSetRolesOpcode, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LFG_SET_BOOT_VOTE, &WorldSession::handleLfgSetBootVoteOpcode, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LFD_PLAYER_LOCK_INFO_REQUEST, &WorldSession::handleLfgPlayerLockInfoRequestOpcode, false, false, true, true, false);
    registry.registerOpcode(CMSG_LFG_TELEPORT, &WorldSession::handleLfgTeleportOpcode, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LFD_PARTY_LOCK_INFO_REQUEST, &WorldSession::handleLfgPartyLockInfoRequestOpcode, false, false, true, true, false);
    // 6.x+: lock info and queue status requests of the dungeon finder
    registry.registerOpcode(CMSG_DF_GET_SYSTEM_INFO, &WorldSession::handleLfgLockInfoOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_DF_GET_JOIN_STATUS, &WorldSession::handleLfgGetStatusOpcode, false, false, false, false, false, true, true, true, true, true, true, true);

    // Meeting Stone "Looking For Group" matchmaking - TBC ONLY, do not confuse with the WotLK+
    // Dungeon Finder above.
    //
    // Verified independently for both Classic and TBC (not just assumed identical): Classic's
    // meeting stones use a completely different, simpler mechanic - the whole group queues by
    // area id via CMSG_MEETINGSTONE_JOIN/LEAVE/INFO. TBC replaced that with the per-player
    // LFG(3 slots)/LFM slot system below (CMSG_SET_LOOKING_FOR_GROUP etc.) and stopped handling
    // CMSG_MEETINGSTONE_JOIN/LEAVE/CHEAT entirely - CMSG_MEETINGSTONE_INFO survives only as an
    // empty logging stub, which is what handleMeetingstoneInfoOpcode replicates. Classic's own
    // group+area-id system is not implemented here and is out of scope for this opcode-warning
    // fix - none of the below is registered for Classic.
    registry.registerOpcode(CMSG_SET_LOOKING_FOR_GROUP, &WorldSession::handleSetLookingForGroupOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_CLEAR_LOOKING_FOR_GROUP, &WorldSession::handleClearLookingForGroupOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_SET_LOOKING_FOR_MORE, &WorldSession::handleSetLookingForMoreOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_CLEAR_LOOKING_FOR_MORE, &WorldSession::handleClearLookingForMoreOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_LFG_SET_AUTOJOIN, &WorldSession::handleLfgSetAutoJoinOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_LFG_CLEAR_AUTOJOIN, &WorldSession::handleLfgClearAutoJoinOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_LFM_SET_AUTOFILL, &WorldSession::handleLfmSetAutoFillOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_LFM_CLEAR_AUTOFILL, &WorldSession::handleLfmClearAutoFillOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_MEETINGSTONE_INFO, &WorldSession::handleMeetingstoneInfoOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_ACCEPT_LFG_MATCH, &WorldSession::handleAcceptLfgMatchOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_DECLINE_LFG_MATCH, &WorldSession::handleDeclineLfgMatchOpcode, false, true, false, false, false);
    registry.registerOpcode(CMSG_CANCEL_PENDING_LFG, &WorldSession::handleCancelPendingLfgOpcode, false, true, false, false, false);
    registry.registerOpcode(MSG_LOOKING_FOR_GROUP, &WorldSession::handleMsgLookingForGroupOpcode, false, true, false, false, false);

    // Taxi / NPC Interaction
    registry.registerOpcode(CMSG_ENABLETAXI, &WorldSession::handleEnabletaxiOpcode, false, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_TAXINODE_STATUS_QUERY, &WorldSession::handleTaxiNodeStatusQueryOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_TAXIQUERYAVAILABLENODES, &WorldSession::handleTaxiQueryAvaibleNodesOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ACTIVATE_TAXI, &WorldSession::handleActivateTaxiOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_TABARDVENDOR_ACTIVATE, &WorldSession::handleTabardVendorActivateOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_BANKER_ACTIVATE, &WorldSession::handleBankerActivateOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BUY_BANK_SLOT, &WorldSession::handleBuyBankSlotOpcode, true, true, true, true, true, true, true, true, true, true, false, false);
    registry.registerOpcode(CMSG_TRAINER_LIST, &WorldSession::handleTrainerListOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_TRAINER_BUY_SPELL, &WorldSession::handleTrainerBuySpellOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PETITION_SHOWLIST, &WorldSession::handleCharterShowListOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_AUCTION_HELLO, &WorldSession::handleAuctionHelloOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_AUCTION_HELLO, &WorldSession::handleAuctionHelloRequestOpcode, false, false, false, false, true);
    registry.registerOpcode(CMSG_GOSSIP_HELLO, &WorldSession::handleGossipHelloOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GOSSIP_SELECT_OPTION, &WorldSession::handleGossipSelectOptionOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SPIRIT_HEALER_ACTIVATE, &WorldSession::handleSpiritHealerActivateOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_NPC_TEXT_QUERY, &WorldSession::handleNpcTextQueryOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BINDER_ACTIVATE, &WorldSession::handleBinderActivateOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ACTIVATE_TAXI_EXPRESS, &WorldSession::handleMultipleActivateTaxiOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_SPLINE_DONE, &WorldSession::handleMoveSplineDoneOpcode, true, true, true, true, true);
    // Item / Vendors
    registry.registerOpcode(CMSG_SWAP_INV_ITEM, &WorldSession::handleSwapInvItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SWAP_ITEM, &WorldSession::handleSwapItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_DESTROY_ITEM, &WorldSession::handleDestroyItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUTOEQUIP_ITEM, &WorldSession::handleAutoEquipItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUTOEQUIP_ITEM_SLOT, &WorldSession::handleAutoEquipItemSlotOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ITEM_QUERY_SINGLE, &WorldSession::handleItemQuerySingleOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_SELL_ITEM, &WorldSession::handleSellItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BUY_ITEM_IN_SLOT, &WorldSession::handleBuyItemInSlotOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_BUY_ITEM, &WorldSession::handleBuyItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LIST_INVENTORY, &WorldSession::handleListInventoryOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUTOSTORE_BAG_ITEM, &WorldSession::handleAutoStoreBagItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SET_AMMO, &WorldSession::handleAmmoSetOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_BUY_BACK_ITEM, &WorldSession::handleBuyBackOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SPLIT_ITEM, &WorldSession::handleSplitOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_READ_ITEM, &WorldSession::handleReadItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REPAIR_ITEM, &WorldSession::handleRepairItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUTOBANK_ITEM, &WorldSession::handleAutoBankItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUTOSTORE_BANK_ITEM, &WorldSession::handleAutoStoreBankItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CANCEL_TEMP_ENCHANTMENT, &WorldSession::handleCancelTemporaryEnchantmentOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SOCKET_GEMS, &WorldSession::handleInsertGemOpcode, false, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_WRAP_ITEM, &WorldSession::handleWrapItemOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_ITEMREFUNDINFO, &WorldSession::handleItemRefundInfoOpcode, false, false, true, true, true, false, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ITEMREFUNDREQUEST, &WorldSession::handleItemRefundRequestOpcode, false, false, true, false, true);

    registry.registerOpcode(CMSG_EQUIPMENT_SET_SAVE, &WorldSession::handleEquipmentSetSave, false, false, true, true, true);
    registry.registerOpcode(CMSG_EQUIPMENT_SET_USE, &WorldSession::handleEquipmentSetUse, false, false, true, true, true);
    registry.registerOpcode(CMSG_EQUIPMENT_SET_DELETE, &WorldSession::handleEquipmentSetDelete, false, false, true, true, true);

    // Spell System / Talent System
    registry.registerOpcode(CMSG_USE_ITEM, &WorldSession::handleUseItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CAST_SPELL, &WorldSession::handleCastSpellOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SPELL_CLICK, &WorldSession::handleSpellClick, true, false, true, true, true);
    registry.registerOpcode(CMSG_CANCEL_CAST, &WorldSession::handleCancelCastOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CANCEL_AURA, &WorldSession::handleCancelAuraOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CANCEL_CHANNELLING, &WorldSession::handleCancelChannellingOpcode, true, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CANCEL_AUTO_REPEAT_SPELL, &WorldSession::handleCancelAutoRepeatSpellOpcode, true, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_TOTEM_DESTROYED, &WorldSession::handleCancelTotem, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LEARN_TALENT, &WorldSession::handleLearnTalentOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_LEARN_TALENTS_MULTIPLE, &WorldSession::handleLearnMultipleTalentsOpcode, false, false, true, false, false);
    registry.registerOpcode(CMSG_UNLEARN_TALENTS, &WorldSession::handleUnlearnTalents, true, false, true, true, true);
    registry.registerOpcode(CMSG_SET_PRIMARY_TALENT_TREE, &WorldSession::handleSetPrimaryTalentTreeOpcode, false, false, false, false, true);
    registry.registerOpcode(MSG_TALENT_WIPE_CONFIRM, &WorldSession::handleUnlearnTalents, true, true, true, true, false);
    registry.registerOpcode(CMSG_REQUEST_CATEGORY_COOLDOWNS, &WorldSession::handleRequestCategoryCooldownsOpcode, false, false, false, true, true, true, true, true, true, false, false, false);
    registry.registerOpcode(CMSG_UPDATE_PROJECTILE_POSITION, &WorldSession::handleUpdateProjectilePosition, false, false, true, true, false);
    // Combat / Duel
    registry.registerOpcode(CMSG_ATTACKSWING, &WorldSession::handleAttackSwingOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ATTACK_STOP, &WorldSession::handleAttackStopOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_DUEL_ACCEPTED, &WorldSession::handleDuelAccepted, true, true, true, true, false);
    registry.registerOpcode(CMSG_DUEL_CANCELLED, &WorldSession::handleDuelCancelled, true, true, true, true, false);
    registry.registerOpcode(CMSG_DUEL_PROPOSED, &WorldSession::handleDuelProposed, false, false, false, false, true);
    registry.registerOpcode(CMSG_DUEL_RESPONSE, &WorldSession::handleDuelResponse, false, false, false, false, true);

    // Trade
    registry.registerOpcode(CMSG_INITIATE_TRADE, &WorldSession::handleInitiateTradeOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_BEGIN_TRADE, &WorldSession::handleBeginTradeOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_BUSY_TRADE, &WorldSession::handleBusyTrade, true, true, true, true, true);
    registry.registerOpcode(CMSG_IGNORE_TRADE, &WorldSession::handleIgnoreTrade, true, true, true, true, true);
    registry.registerOpcode(CMSG_ACCEPT_TRADE, &WorldSession::handleAcceptTrade, true, true, true, true, true);
    registry.registerOpcode(CMSG_UNACCEPT_TRADE, &WorldSession::handleUnacceptTrade, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_CANCEL_TRADE, &WorldSession::handleCancelTrade, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SET_TRADE_ITEM, &WorldSession::handleSetTradeItem, true, true, true, true, true);
    registry.registerOpcode(CMSG_CLEAR_TRADE_ITEM, &WorldSession::handleClearTradeItem, true, true, true, true, true);
    registry.registerOpcode(CMSG_SET_TRADE_GOLD, &WorldSession::handleSetTradeGold, true, true, true, true, true);

    // Quest System
    registry.registerOpcode(CMSG_QUEST_GIVER_STATUS_MULTIPLE_QUERY, &WorldSession::handleInrangeQuestgiverQuery, false, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTGIVER_STATUS_QUERY, &WorldSession::handleQuestgiverStatusQueryOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTGIVER_HELLO, &WorldSession::handleQuestgiverHelloOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTGIVER_ACCEPT_QUEST, &WorldSession::handleQuestgiverAcceptQuestOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTGIVER_CANCEL, &WorldSession::handleQuestgiverCancelOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTGIVER_CHOOSE_REWARD, &WorldSession::handleQuestgiverChooseRewardOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTGIVER_REQUEST_REWARD, &WorldSession::handleQuestgiverRequestRewardOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUEST_QUERY, &WorldSession::handleQuestQueryOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTGIVER_QUERY_QUEST, &WorldSession::handleQuestGiverQueryQuestOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTGIVER_COMPLETE_QUEST, &WorldSession::handleQuestgiverCompleteQuestOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUESTLOG_REMOVE_QUEST, &WorldSession::handleQuestlogRemoveQuestOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_RECLAIM_CORPSE, &WorldSession::handleCorpseReclaimOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_RESURRECT_RESPONSE, &WorldSession::handleResurrectResponse, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PUSHQUESTTOPARTY, &WorldSession::handlePushQuestToPartyOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_QUEST_PUSH_RESULT, &WorldSession::handleQuestPushResultOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUEST_PUSH_RESULT, &WorldSession::handleQuestPushResultOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUEST_POI_QUERY, &WorldSession::handleQuestPOIQueryOpcode, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_QUEST_NPC_QUERY, &WorldSession::handleQuestNpcQueryOpcode, false, false, false, false, true, true, true, true, true, true, true, true);

    // Auction System
    registry.registerOpcode(CMSG_AUCTION_LIST_ITEMS, &WorldSession::handleAuctionListItems, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUCTION_LIST_BIDDER_ITEMS, &WorldSession::handleAuctionListBidderItems, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUCTION_SELL_ITEM, &WorldSession::handleAuctionSellItem, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUCTION_LIST_OWNER_ITEMS, &WorldSession::handleAuctionListOwnerItems, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUCTION_PLACE_BID, &WorldSession::handleAuctionPlaceBid, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUCTION_REMOVE_ITEM, &WorldSession::handleCancelAuction, true, true, true, true, true);
    registry.registerOpcode(CMSG_AUCTION_LIST_PENDING_SALES, &WorldSession::handleAuctionListPendingSales, false, true, true, true, false);

    // Mail System
    registry.registerOpcode(CMSG_GET_MAIL_LIST, &WorldSession::handleGetMailOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_ITEM_TEXT_QUERY, &WorldSession::handleItemTextQueryOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SEND_MAIL, &WorldSession::handleSendMailOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MAIL_TAKE_MONEY, &WorldSession::handleTakeMoneyOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MAIL_TAKE_ITEM, &WorldSession::handleTakeItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MAIL_MARK_AS_READ, &WorldSession::handleMarkAsReadOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MAIL_RETURN_TO_SENDER, &WorldSession::handleReturnToSenderOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MAIL_DELETE, &WorldSession::handleMailDeleteOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_QUERY_NEXT_MAIL_TIME, &WorldSession::handleMailTimeOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MAIL_CREATE_TEXT_ITEM, &WorldSession::handleMailCreateTextItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);

    // Guild Query (called when not logged in sometimes)
    registry.registerOpcode<STATUS_AUTHED>(CMSG_GUILD_QUERY, &WorldSession::handleGuildQuery, true, true, true, true, false, true, true, true, true, true, true, true);

    // Guild System
    //registry.registerOpcode(CMSG_GUILD_CREATE, &WorldSession::HandleCreateGuild, false, false, true, false, false);
    registry.registerOpcode(CMSG_GUILD_INVITE, &WorldSession::handleInviteToGuild, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_ACCEPT, &WorldSession::handleGuildAccept, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_DECLINE, &WorldSession::handleGuildDecline, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_INFO, &WorldSession::handleGuildInfo, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_ROSTER, &WorldSession::handleGuildRoster, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_PROMOTE, &WorldSession::handleGuildPromote, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_DEMOTE, &WorldSession::handleGuildDemote, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_LEAVE, &WorldSession::handleGuildLeave, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_REMOVE, &WorldSession::handleGuildRemove, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_DISBAND, &WorldSession::handleGuildDisband, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_LEADER, &WorldSession::handleGuildLeader, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_MOTD, &WorldSession::handleGuildMotd, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_SET_RANK, &WorldSession::handleGuildSetRank, true, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_ADD_RANK, &WorldSession::handleGuildAddRank, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_DEL_RANK, &WorldSession::handleGuildDelRank, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_SET_PUBLIC_NOTE, &WorldSession::handleGuildSetPublicNote, true, true, true, false, false);
    registry.registerOpcode(CMSG_GUILD_SET_OFFICER_NOTE, &WorldSession::handleGuildSetOfficerNote, true, true, true, false, false);
    registry.registerOpcode(CMSG_PETITION_BUY, &WorldSession::handleCharterBuy, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PETITION_SHOW_SIGNATURES, &WorldSession::handleCharterShowSignatures, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_TURN_IN_PETITION, &WorldSession::handleCharterTurnInCharter, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PETITION_QUERY, &WorldSession::handleCharterQuery, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_OFFER_PETITION, &WorldSession::handleCharterOffer, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PETITION_SIGN, &WorldSession::handleCharterSign, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_PETITION_DECLINE, &WorldSession::handleCharterDecline, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_PETITION_RENAME, &WorldSession::handleCharterRename, true, true, true, true, false);
    registry.registerOpcode(MSG_SAVE_GUILD_EMBLEM, &WorldSession::handleSaveGuildEmblem, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_INFO_TEXT, &WorldSession::handleSetGuildInfo, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_QUERY_GUILD_BANK_TEXT, &WorldSession::handleGuildBankQueryText, true, true, true, true, true);
    registry.registerOpcode(CMSG_SET_GUILD_BANK_TEXT, &WorldSession::handleSetGuildBankText, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_GUILD_EVENT_LOG_QUERY, &WorldSession::handleGuildLog, true, true, true, false, false);
    registry.registerOpcode(CMSG_GUILD_BANKER_ACTIVATE, &WorldSession::handleGuildBankerActivate, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_BANK_BUY_TAB, &WorldSession::handleGuildBankBuyTab, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_GUILD_BANK_MONEY_WITHDRAWN, &WorldSession::handleGuildBankMoneyWithdrawn, true, true, true, true, false);
    registry.registerOpcode(CMSG_GUILD_BANK_UPDATE_TAB, &WorldSession::handleGuildBankUpdateTab, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_BANK_SWAP_ITEMS, &WorldSession::handleGuildBankSwapItems, true, true, true, true, false, true, false, false, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_WITHDRAW_MONEY, &WorldSession::handleGuildBankWithdrawMoney, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_BANK_DEPOSIT_MONEY, &WorldSession::handleGuildBankDepositMoney, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_BANK_QUERY_TAB, &WorldSession::handleGuildBankQueryTab, true, true, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_GUILD_BANK_LOG_QUERY, &WorldSession::handleGuildBankLogQuery, true, true, true, true, false);
    registry.registerOpcode(MSG_GUILD_PERMISSIONS, &WorldSession::handleGuildPermissions, true, true, true, false, false);

    // Tutorials
    registry.registerOpcode(CMSG_TUTORIAL_FLAG, &WorldSession::handleTutorialFlag, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_TUTORIAL_CLEAR, &WorldSession::handleTutorialClear, true, true, true, true, true);
    registry.registerOpcode(CMSG_TUTORIAL_RESET, &WorldSession::handleTutorialReset, true, true, true, true, true);

    // Pets
    registry.registerOpcode(MSG_LIST_STABLED_PETS, &WorldSession::handleStabledPetList, true, true, true, true, false);

    registry.registerOpcode(CMSG_PET_ACTION, &WorldSession::handlePetAction, true, true, true, true, true);
    registry.registerOpcode(CMSG_PET_NAME_QUERY, &WorldSession::handlePetNameQuery, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BUY_STABLE_SLOT, &WorldSession::handleBuyStableSlot, true, true, true, true, true);
    registry.registerOpcode(CMSG_STABLE_PET, &WorldSession::handleStablePet, true, true, true, true, true);
    registry.registerOpcode(CMSG_UNSTABLE_PET, &WorldSession::handleUnstablePet, true, true, true, true, false);
    registry.registerOpcode(CMSG_STABLE_SWAP_PET, &WorldSession::handleStableSwapPet, true, true, true, true, false);
    registry.registerOpcode(CMSG_PET_SET_ACTION, &WorldSession::handlePetSetActionOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_PET_RENAME, &WorldSession::handlePetRename, true, true, true, true, true);
    registry.registerOpcode(CMSG_PET_ABANDON, &WorldSession::handlePetAbandon, true, true, true, true, true);
    registry.registerOpcode(CMSG_PET_UNLEARN, &WorldSession::handlePetUnlearn, true, true, true, true, false);
    registry.registerOpcode(CMSG_PET_SPELL_AUTOCAST, &WorldSession::handlePetSpellAutocast, true, true, true, true, true);
    registry.registerOpcode(CMSG_PET_CANCEL_AURA, &WorldSession::handlePetCancelAura, true, true, true, true, true);
    registry.registerOpcode(CMSG_PET_LEARN_TALENT, &WorldSession::handlePetLearnTalent, false, false, true, true, false);
    registry.registerOpcode(CMSG_DISMISS_CRITTER, &WorldSession::handleDismissCritter, false, false, true, true, true);

    // Battlegrounds
    registry.registerOpcode(CMSG_BATTLEFIELD_PORT, &WorldSession::handleBattlefieldPortOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLEFIELD_STATUS, &WorldSession::handleBattlefieldStatusOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_LOGGEDIN>(CMSG_BATTLEFIELD_LIST, &WorldSession::handleBattlefieldListOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLEMASTER_HELLO, &WorldSession::handleBattleMasterHelloOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_BATTLEMASTER_JOIN_ARENA, &WorldSession::handleArenaJoinOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLEFIELD_JOIN, &WorldSession::handleBattlefieldJoinOpcode, true, false, false, false, false);
    registry.registerOpcode(CMSG_BATTLEMASTER_JOIN, &WorldSession::handleBattleMasterJoinOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LEAVE_BATTLEFIELD, &WorldSession::handleLeaveBattlefieldOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_AREA_SPIRIT_HEALER_QUERY, &WorldSession::handleAreaSpiritHealerQueryOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_AREA_SPIRIT_HEALER_QUEUE, &WorldSession::handleAreaSpiritHealerQueueOpcode, true, true, true, true, true);
    registry.registerOpcode(MSG_BATTLEGROUND_PLAYER_POSITIONS, &WorldSession::handleBattlegroundPlayerPositionsOpcode, true, true, true, true, true);
    registry.registerOpcode(MSG_PVP_LOG_DATA, &WorldSession::handlePVPLogDataOpcode, true, true, true, true, true);
    registry.registerOpcode(MSG_INSPECT_HONOR_STATS, &WorldSession::handleInspectHonorStatsOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_SET_ACTIONBAR_TOGGLES, &WorldSession::handleSetActionBarTogglesOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    //registry.registerOpcode(CMSG_BATTLEFIELD_MGR_ENTRY_INVITE_RESPONSE, &WorldSession::HandleBgInviteResponse, false, false, true, false, false);

    // GM Ticket System
    registry.registerOpcode(CMSG_GMTICKET_CREATE, &WorldSession::handleGMTicketCreateOpcode, false, true, true, true, true);
    registry.registerOpcode(CMSG_GMTICKET_UPDATETEXT, &WorldSession::handleGMTicketUpdateOpcode, false, true, true, true, true);
    registry.registerOpcode(CMSG_GMTICKET_DELETETICKET, &WorldSession::handleGMTicketDeleteOpcode, false, true, true, true, true);
    registry.registerOpcode(CMSG_GMTICKET_GETTICKET, &WorldSession::handleGMTicketGetTicketOpcode, false, true, true, true, true);
    registry.registerOpcode(CMSG_GMTICKET_SYSTEMSTATUS, &WorldSession::handleGMTicketSystemStatusOpcode, false, true, true, true, true);
    registry.registerOpcode(CMSG_GMTICKETSYSTEM_TOGGLE, &WorldSession::handleGMTicketToggleSystemStatusOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_GM_TICKET_CASE_STATUS, &WorldSession::handleGMTicketCaseStatusOpcode, false, false, false, false, true);

    // Lag report
    registry.registerOpcode(CMSG_GM_REPORT_LAG, &WorldSession::handleReportLag, false, false, true, false, false);
    registry.registerOpcode(CMSG_GMSURVEY_SUBMIT, &WorldSession::handleGMSurveySubmitOpcode, false, false, true, true, true);

    // Meeting Stone / Instances
    registry.registerOpcode(CMSG_SUMMON_RESPONSE, &WorldSession::handleSummonResponseOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_RESET_INSTANCES, &WorldSession::handleResetInstanceOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_SELF_RES, &WorldSession::handleSelfResurrect, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(MSG_RANDOM_ROLL, &WorldSession::handleRandomRollOpcode, true, true, true, true, true);
    registry.registerOpcode(MSG_SET_DUNGEON_DIFFICULTY, &WorldSession::handleDungeonDifficultyOpcode, true, true, true, true, false);
    registry.registerOpcode(CMSG_SET_DUNGEON_DIFFICULTY, &WorldSession::handleDungeonDifficultyOpcode, false, false, false, false, true);
    registry.registerOpcode(MSG_SET_RAID_DIFFICULTY, &WorldSession::handleRaidDifficultyOpcode, false, false, true, true, false);
    registry.registerOpcode(CMSG_SET_RAID_DIFFICULTY, &WorldSession::handleRaidDifficultyOpcode, false, false, false, false, true);
    registry.registerOpcode(CMSG_INSTANCE_LOCK_RESPONSE, &WorldSession::handleInstanceLockResponse, false, false, true, true, false);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_VIOLENCE_LEVEL, &WorldSession::handleViolenceLevel, false, false, false, true, true, true, true, true, true, true, true, true);

    // Misc
    registry.registerOpcode(CMSG_OPEN_ITEM, &WorldSession::handleOpenItemOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_COMPLETE_CINEMATIC, &WorldSession::handleCompleteCinematic, true, true, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_NEXT_CINEMATIC_CAMERA, &WorldSession::handleNextCinematic, true, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOUNTSPECIAL_ANIM, &WorldSession::handleMountSpecialAnimOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_TOGGLE_CLOAK, &WorldSession::handleToggleCloakOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_TOGGLE_HELM, &WorldSession::handleToggleHelmOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_SET_TITLE, &WorldSession::handleSetTitle, true, true, true, true, true);
    registry.registerOpcode(CMSG_COMPLAIN, &WorldSession::handleReportSpamOpcode, true, false, true, false, false);
    registry.registerOpcode(CMSG_GAMEOBJ_REPORT_USE, &WorldSession::handleGameobjReportUseOpCode, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PET_CAST_SPELL, &WorldSession::handlePetCastSpell, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_WORLD_STATE_UI_TIMER_UPDATE, &WorldSession::handleWorldStateUITimerUpdate, false, false, true, true, true);
    registry.registerOpcode(CMSG_SET_TAXI_BENCHMARK_MODE, &WorldSession::handleSetTaxiBenchmarkOpcode, true, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_UNLEARN_SKILL, &WorldSession::handleUnlearnSkillOpcode, true, true, true, true, true);

    // Chat
    registry.registerOpcode(CMSG_CHAT_IGNORED, &WorldSession::handleChatIgnoredOpcode, true, false, true, true, true);
    registry.registerOpcode(CMSG_SET_CHANNEL_WATCH, &WorldSession::handleChatChannelWatchOpcode, true, false, true, true, false);

    // Arenas
    registry.registerOpcode(CMSG_ARENA_TEAM_QUERY, &WorldSession::handleArenaTeamQueryOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_ARENA_TEAM_ROSTER, &WorldSession::handleArenaTeamRosterOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_ARENA_TEAM_INVITE, &WorldSession::handleArenaTeamAddMemberOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_ARENA_TEAM_ACCEPT, &WorldSession::handleArenaTeamInviteAcceptOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_ARENA_TEAM_DECLINE, &WorldSession::handleArenaTeamInviteDenyOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_ARENA_TEAM_LEAVE, &WorldSession::handleArenaTeamLeaveOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_ARENA_TEAM_REMOVE, &WorldSession::handleArenaTeamRemoveMemberOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_ARENA_TEAM_DISBAND, &WorldSession::handleArenaTeamDisbandOpcode, false, true, true, true, false);
    registry.registerOpcode(CMSG_ARENA_TEAM_LEADER, &WorldSession::handleArenaTeamPromoteOpcode, false, true, true, true, false);
    registry.registerOpcode(MSG_INSPECT_ARENA_TEAMS, &WorldSession::handleInspectArenaStatsOpcode, false, true, true, true, false);

    // cheat/gm commands?
    registry.registerOpcode(CMSG_WORLD_TELEPORT, &WorldSession::handleWorldTeleportOpcode, true, true, true, true, false);

    // Vehicle
    registry.registerOpcode(CMSG_DISMISS_CONTROLLED_VEHICLE, &WorldSession::handleDismissVehicle, false, false, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_VEHICLE_EXIT, &WorldSession::handleLeaveVehicle, false, false, true, true, false);
    registry.registerOpcode(CMSG_REQUEST_VEHICLE_PREV_SEAT, &WorldSession::handleRequestVehiclePreviousSeat, false, false, true, true, false);
    registry.registerOpcode(CMSG_REQUEST_VEHICLE_NEXT_SEAT, &WorldSession::handleRequestVehicleNextSeat, false, false, true, true, false);
    registry.registerOpcode(CMSG_REQUEST_VEHICLE_SWITCH_SEAT, &WorldSession::handleRequestVehicleSwitchSeat, false, false, true, true, true);
    registry.registerOpcode(CMSG_CHANGE_SEATS_ON_CONTROLLED_VEHICLE, &WorldSession::handleChangeSeatsOnControlledVehicle, false, false, true, true, false);
    registry.registerOpcode(CMSG_PLAYER_VEHICLE_ENTER, &WorldSession::handleEnterVehicle, false, false, true, true, false);
    registry.registerOpcode(CMSG_EJECT_PASSENGER, &WorldSession::handleRemoveVehiclePassenger, false, false, true, true, false);

    // Unsorted
    registry.registerOpcode<STATUS_AUTHED>(CMSG_READY_FOR_ACCOUNT_DATA_TIMES, &WorldSession::handleReadyForAccountDataTimes, false, false, true, true, true);

    registry.registerOpcode(CMSG_OPT_OUT_OF_LOOT, &WorldSession::handleSetAutoLootPassOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_REMOVE_GLYPH, &WorldSession::handleRemoveGlyph, false, false, true, false, false);
    registry.registerOpcode(CMSG_ALTER_APPEARANCE, &WorldSession::handleBarberShopResult, false, false, true, true, true);
    registry.registerOpcode(CMSG_GET_MIRRORIMAGE_DATA, &WorldSession::HandleMirrorImageOpcode, true, false, true, true, true);

    // Calendar
    registry.registerOpcode(CMSG_CALENDAR_GET_CALENDAR, &WorldSession::handleCalendarGetCalendar, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_COMPLAIN, &WorldSession::handleCalendarComplain, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_GET_NUM_PENDING, &WorldSession::handleCalendarGetNumPending, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_ADD_EVENT, &WorldSession::handleCalendarAddEvent, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_GET_EVENT, &WorldSession::handleCalendarGetEvent, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_GUILD_FILTER, &WorldSession::handleCalendarGuildFilter, false, false, true, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_ARENA_TEAM, &WorldSession::handleCalendarArenaTeam, false, false, true, true, false, false, false);
    registry.registerOpcode(CMSG_CALENDAR_UPDATE_EVENT, &WorldSession::handleCalendarUpdateEvent, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_REMOVE_EVENT, &WorldSession::handleCalendarRemoveEvent, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_COPY_EVENT, &WorldSession::handleCalendarCopyEvent, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_EVENT_INVITE, &WorldSession::handleCalendarEventInvite, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_EVENT_RSVP, &WorldSession::handleCalendarEventRsvp, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_EVENT_REMOVE_INVITE, &WorldSession::handleCalendarEventRemoveInvite, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_EVENT_STATUS, &WorldSession::handleCalendarEventStatus, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_EVENT_MODERATOR_STATUS, &WorldSession::handleCalendarEventModeratorStatus, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_EVENT_SIGNUP, &WorldSession::handleCalendarEventSignup, false, false, true, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_CALENDAR_EVENT_INVITE_NOTES, &WorldSession::handleCalendarEventInviteNotes, false, false, true, false, false);
    registry.registerOpcode(CMSG_SET_SAVED_INSTANCE_EXTEND, &WorldSession::handleSetSavedInstanceExtend, false, false, true, true, false, true, true, true, true, true, true, true);

    //Misc - Unhandled
    registry.registerOpcode(CMSG_FAR_SIGHT, &WorldSession::handleFarSightOpcode, true, true, true, true, true);
    registry.registerOpcode(CMSG_LFG_GET_STATUS, &WorldSession::handleLfgGetStatusOpcode, false, false, true, true, true);
    registry.registerOpcode(CMSG_VOICE_SESSION_ENABLE, &WorldSession::Unhandled, true, false, true, true, false);
    registry.registerOpcode(CMSG_SET_ACTIVE_VOICE_CHANNEL, &WorldSession::Unhandled, true, true, true, false, false);

    // new since cata
    registry.registerOpcode<STATUS_AUTHED>(CMSG_OBJECT_UPDATE_FAILED, &WorldSession::handleObjectUpdateFailedOpcode, false, false, false, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_LOADING_SCREEN_NOTIFY, &WorldSession::handleLoadScreenOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_TIME_SYNC_RESPONSE, &WorldSession::handleTimeSyncRespOpcode, true, true, true, true, true, true, true, true, true, true, true, true);
    // 6.x and later report dropped time sync answers on logout, nothing to do with them
    registry.registerOpcode<STATUS_AUTHED>(CMSG_DISCARDED_TIME_SYNC_ACKS, &WorldSession::Unhandled, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_SET_CAN_FLY, &WorldSession::handleMovementOpcodes, false, false, false, true, false);
    registry.registerOpcode(CMSG_FORCE_PITCH_RATE_CHANGE_ACK, &WorldSession::handleAcknowledgementOpcodes, false, false, false, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_SAY, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_YELL, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_CHANNEL, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_WHISPER, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    // 11.x: the second whisper opcode of the client
    registry.registerOpcode(CMSG_MESSAGE_WHISPER, &WorldSession::handleMessageChatOpcode, false, false, false, false, false, false, false, false, false, false, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_GUILD, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_OFFICER, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_AFK, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_DND, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_EMOTE, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_PARTY, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_RAID, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_RAID_WARNING, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_MESSAGECHAT_BATTLEGROUND, &WorldSession::handleMessageChatOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GROUP_INVITE_RESPONSE, &WorldSession::handleGroupInviteResponseOpcode, false, false, false, true, true);
    registry.registerOpcode(CMSG_GROUP_SET_ROLES, &WorldSession::handleGroupSetRolesOpcode, false, false, false, true, true);
    registry.registerOpcode(CMSG_GROUP_REQUEST_JOIN_UPDATES, &WorldSession::handleGroupRequestJoinUpdatesOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_ROLE_CHECK_BEGIN, &WorldSession::handleGroupRoleCheckBeginOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_MAKE_EVERYONE_ASSISTANT, &WorldSession::nothingToHandle, false, false, false, true, false);
    registry.registerOpcode(MSG_RAID_READY_CHECK_FINISHED, &WorldSession::nothingToHandle, false, false, false, true, false);
    registry.registerOpcode(CMSG_LFG_LOCK_INFO_REQUEST, &WorldSession::handleLfgLockInfoOpcode, false, false, false, true, true);
    registry.registerOpcode(CMSG_TRANSMOGRIFY_ITEMS, &WorldSession::handleTransmogrifyItems, false, false, false, true, true);
    registry.registerOpcode(CMSG_REFORGE_ITEM, &WorldSession::handleReforgeItemOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_VOID_STORAGE_QUERY, &WorldSession::handleVoidStorageQuery, false, false, false, true, true);
    registry.registerOpcode(CMSG_VOID_STORAGE_TRANSFER, &WorldSession::handleVoidStorageTransfer, false, false, false, true, true);
    registry.registerOpcode(CMSG_VOID_STORAGE_UNLOCK, &WorldSession::handleVoidStorageUnlock, false, false, false, true, true);
    registry.registerOpcode(CMSG_VOID_SWAP_ITEM, &WorldSession::handleVoidSwapItem, false, false, false, true, true);
    registry.registerOpcode(CMSG_LEARN_PREVIEW_TALENTS, &WorldSession::handleLearnPreviewTalentsOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MONEY_WITHDRAWN_QUERY, &WorldSession::handleGuildBankMoneyWithdrawn, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_REQUEST_JOURNAL, &WorldSession::handleBattlePetRequestJournal, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_REQUEST_JOURNAL_LOCK, &WorldSession::handleBattlePetRequestJournalLock, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_DELETE_PET, &WorldSession::handleBattlePetDeletePet, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_SUMMON_COMPANION, &WorldSession::handleBattlePetSummon, false, false, false, false, true, false, false, false, false, false, false, false);
    registry.registerOpcode(CMSG_BATTLE_PET_SUMMON, &WorldSession::handleBattlePetSummon, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_SET_BATTLE_SLOT, &WorldSession::handleBattlePetSetBattleSlot, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_MODIFY_NAME, &WorldSession::handleBattlePetModifyName, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_QUERY_NAME, &WorldSession::handleBattlePetQueryName, false, false, false, false, true, false, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_SET_FLAGS, &WorldSession::handleBattlePetSetFlags, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_BATTLE_PET_CLEAR_FANFARE, &WorldSession::handleBattlePetClearFanfare, false, false, false, false, false, false, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_USE_CRITTER_ITEM, &WorldSession::handleUseCritterItem, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SAVE_CUF_PROFILES, &WorldSession::handleSaveCufProfiles, false, false, false, true, true);
    registry.registerOpcode(CMSG_GUILD_BANK_QUERY_TEXT, &WorldSession::handleQueryGuildBankTabText, false, false, false, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_BANK_LOG_QUERY, &WorldSession::handleGuildBankLogQuery, false, false, false, false, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_BANK_SWAP_ITEMS_LEGACY, &WorldSession::handleGuildBankSwapItems, false, false, false, false, false, false, true, false, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MOVE_ITEMS_PLAYER_BANK, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MOVE_ITEMS_BANK_PLAYER, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_SWAP_ITEMS_BANK_PLAYER, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MOVE_ITEMS_PLAYER_BANK_COUNT, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MERGE_ITEMS_PLAYER_BANK, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MOVE_ITEMS_BANK_PLAYER_COUNT, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MERGE_ITEMS_BANK_PLAYER, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MOVE_ITEMS_BANK_PLAYER_AUTO, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MOVE_ITEMS_BANK_BANK, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_SWAP_ITEMS_BANK_BANK, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MOVE_ITEMS_BANK_BANK_COUNT, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_GUILD_BANK_MERGE_ITEMS_BANK_BANK, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, true, true, false, false, false, false);
    registry.registerOpcode(CMSG_AUTO_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_STORE_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_SWAP_ITEM_WITH_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_SWAP_GUILD_BANK_ITEM_WITH_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_MOVE_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_MERGE_ITEM_WITH_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_SPLIT_ITEM_TO_GUILD_BANK, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_MERGE_GUILD_BANK_ITEM_WITH_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_SPLIT_GUILD_BANK_ITEM_TO_INVENTORY, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_AUTO_STORE_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_MERGE_GUILD_BANK_ITEM_WITH_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_SPLIT_GUILD_BANK_ITEM, &WorldSession::handleGuildBankMoveItemOpcode, false, false, false, false, false, false, false, false, true, true, true, true);
    registry.registerOpcode(CMSG_QUERY_GUILD_XP, &WorldSession::handleGuildQueryXPOpcode, false, false, false, true, true);
    registry.registerOpcode(CMSG_GUILD_SET_NOTE, &WorldSession::handleGuildSetNoteOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_PROMOTE_MEMBER, &WorldSession::handleGuildPromote, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_DEMOTE_MEMBER, &WorldSession::handleGuildDemote, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_TABARD_VENDOR_ACTIVATE, &WorldSession::handleTabardVendorActivateOpcode, false, false, false, false, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PETITION_RENAME_GUILD, &WorldSession::handleCharterRename, false, false, false, false, false, true, true, true, true, true, true, true);

    registry.registerOpcode(CMSG_QUERY_GUILD_REWARDS, &WorldSession::handleGuildRewardsQueryOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_GUILD_QUERY_RANKS, &WorldSession::handleGuildQueryRanksOpcode, false, false, false, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_ASSIGN_MEMBER_RANK, &WorldSession::handleGuildAssignRankOpcode, false, false, false, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_EVENT_LOG_QUERY, &WorldSession::handleGuildLog, false, false, false, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_REQUEST_CHALLENGE_UPDATE, &WorldSession::handleGuildRequestChallengeUpdate, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_REQUEST_MAX_DAILY_XP, &WorldSession::handleGuildRequestMaxDailyXP, false, false, false, true, false);
    registry.registerOpcode(CMSG_GUILD_QUERY_NEWS, &WorldSession::handleGuildQueryNewsOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_GUILD_NEWS_UPDATE_STICKY, &WorldSession::handleGuildNewsUpdateStickyOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_AUTO_DECLINE_GUILD_INVITES, &WorldSession::handleAutoDeclineGuildInvites, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REPLACE_GUILD_MASTER, &WorldSession::handleGuildSetGuildMaster, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_GUILD_PERMISSIONS, &WorldSession::handleGuildPermissions, false, false, false, true, false, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_LF_GUILD_GET_RECRUITS, &WorldSession::handleGuildFinderGetRecruits, false, false, false, true, false);
    registry.registerOpcode(CMSG_LF_GUILD_ADD_RECRUIT, &WorldSession::handleGuildFinderAddRecruit, false, false, false, true, false);
    registry.registerOpcode(CMSG_LF_GUILD_BROWSE, &WorldSession::handleGuildFinderBrowse, false, false, false, true, false);
    registry.registerOpcode(CMSG_LF_GUILD_DECLINE_RECRUIT, &WorldSession::handleGuildFinderDeclineRecruit, false, false, false, true, false);
    registry.registerOpcode(CMSG_LF_GUILD_GET_APPLICATIONS, &WorldSession::handleGuildFinderGetApplications, false, false, false, true, false);
    registry.registerOpcode(CMSG_LF_GUILD_POST_REQUEST, &WorldSession::handleGuildFinderPostRequest, false, false, false, true, false);
    registry.registerOpcode(CMSG_LF_GUILD_REMOVE_RECRUIT, &WorldSession::handleGuildFinderRemoveRecruit, false, false, false, true, false);
    registry.registerOpcode(CMSG_LF_GUILD_SET_GUILD_POST, &WorldSession::handleGuildFinderSetGuildPost, false, false, false, true, false);
    registry.registerOpcode(CMSG_REQUEST_RATED_BG_INFO, &WorldSession::handleRequestRatedBgInfoOpcode, false, false, false, true, true);
    registry.registerOpcode(CMSG_REQUEST_RATED_BG_STATS, &WorldSession::handleRequestRatedBgStatsOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_PVP_REWARDS, &WorldSession::handleRequestPvPRewardsOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REQUEST_PVP_OPTIONS_ENABLED, &WorldSession::handleRequestPvpOptionsOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_REPORT, &WorldSession::handleReportOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_REPORT_PLAYER, &WorldSession::handleReportPlayerOpcode, false, false, false, true, false);
    registry.registerOpcode(CMSG_REQUEST_CEMETERY_LIST, &WorldSession::handleRequestCemeteryListOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_REQUEST_HOTFIX, &WorldSession::handleRequestHotfix, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_RETURN_TO_GRAVEYARD, &WorldSession::handleReturnToGraveyardOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_SUGGESTION_SUBMIT, &WorldSession::handleSuggestionOpcode, false, false, false, true, false);
    registry.registerOpcode<STATUS_AUTHED>(CMSG_LOG_DISCONNECT, &WorldSession::handleLogDisconnectOpcode, false, false, false, true, true, true, true, true, true, true, true, true);
    registry.registerOpcode(CMSG_PET_LEVEL_CHEAT, &WorldSession::Unhandled, false, false, false, true, false);
    registry.registerOpcode(CMSG_QUERY_BATTLEFIELD_STATE, &WorldSession::Unhandled, false, false, false, true, false);
    registry.registerOpcode(CMSG_ADDON_REGISTERED_PREFIXES, &WorldSession::handleAddonRegisteredPrefixesOpcode, false, false, false, true, true);
    registry.registerOpcode(CMSG_UNREGISTER_ALL_ADDON_PREFIXES, &WorldSession::handleUnregisterAddonPrefixesOpcode, false, false, false, true, true, true, true, true, true, true, true, true);

    registry.registerOpcode(SMSG_CLEAR_TARGET, &WorldSession::handleClearTargetOpcode, false, false, false, true, true);
}
