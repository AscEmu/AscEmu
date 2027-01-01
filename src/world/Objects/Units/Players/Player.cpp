/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Map/Management/MapPartitioning.hpp"
#include <charconv>
#include <array>
#include <zlib.h>

#include "Player.hpp"
#include "PlayerTraits.hpp"
#include "Objects/Units/Creatures/AIInterface.h"

#include "TradeData.hpp"
#include "Chat/ChatDefines.hpp"
#include "Chat/Channel.hpp"
#include "Chat/ChannelMgr.hpp"
#include "Macros/CorpseMacros.hpp"
#include "Management/ArenaTeam.hpp"
#include "Management/CUFProfileMgr.h"
#include "Management/AuctionHouse.h"
#include "Management/Charter.hpp"
#include "Management/Group.h"
#include "Management/HonorHandler.h"
#include "Management/Battleground/Battleground.hpp"
#include "Management/Guild/GuildMgr.hpp"
#include "Management/ItemInterface.h"
#include "Management/Loot/LootMgr.hpp"
#include "Management/MailMgr.h"
#include "Management/QuestLogEntry.hpp"
#include "Management/Skill.hpp"
#include "Map/Area/AreaManagementGlobals.hpp"
#include "Map/Area/AreaStorage.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Map/Management/ObjectFactory.hpp"
#include "Map/Visibility/VisibilityTypes.hpp"
#include "Map/Visibility/VisibilitySystem.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/GameObject.h"
#include "Management/ObjectMgr.hpp"
#include "Management/QuestMgr.h"
#include "Management/TaxiMgr.hpp"
#include "Management/WeatherMgr.hpp"
#include "Management/Tickets/TicketMgr.hpp"
#include "Map/Maps/BattleGroundMap.hpp"
#include "Movement/MovementManager.h"
#include "Objects/Container.hpp"
#include "Objects/DynamicObject.hpp"
#include "Server/Opcodes.hpp"
#include "Server/Packets/SmsgGossipComplete.h"
#include "Server/Packets/SmsgTaxinodeStatus.h"
#include "Server/Packets/SmsgUpdateInstanceOwnership.h"
#include "Server/Packets/SmsgUpdateLastInstance.h"
#include "Server/Packets/MsgTalentWipeConfirm.h"
#include "Server/Packets/SmsgPetUnlearnConfirm.h"
#include "Server/Packets/MsgSetDungeonDifficulty.h"
#include "Server/Packets/MsgSetRaidDifficulty.h"
#include "Server/Packets/SmsgInstanceDifficulty.h"
#include "Server/Packets/SmsgCrossedInebriationThreshold.h"
#include "Server/Packets/SmsgSetProficiency.h"
#include "Server/Packets/SmsgPartyKillLog.h"
#include "Server/Packets/SmsgEquipmentSetUseResult.h"
#include "Server/Packets/SmsgTotemCreated.h"
#include "Server/Packets/SmsgGossipPoi.h"
#include "Server/Packets/SmsgStopMirrorTimer.h"
#include "Server/Packets/SmsgMeetingstoneSetQueue.h"
#include "Server/Packets/SmsgPlayObjectSound.h"
#include "Server/Packets/SmsgPlaySound.h"
#include "Server/Packets/SmsgExplorationExperience.h"
#include "Server/Packets/SmsgCooldownEvent.h"
#include "Server/Packets/SmsgSetFlatSpellModifier.h"
#include "Server/Packets/SmsgSetPctSpellModifier.h"
#include "Server/Packets/SmsgLoginVerifyWorld.h"
#include "Server/Packets/SmsgMountResult.h"
#include "Server/Packets/SmsgDismountResult.h"
#include "Server/Packets/SmsgLogXpGain.h"
#include "Server/Packets/SmsgCastFailed.h"
#include "Server/Packets/SmsgLevelupInfo.h"
#include "Server/Packets/SmsgItemPushResult.h"
#include "Server/Packets/SmsgClientControlUpdate.h"
#include "Server/Packets/SmsgGuildEvent.h"
#include "Server/Packets/SmsgDestoyObject.h"
#include "Server/Packets/SmsgNewWorld.h"
#include "Server/Packets/SmsgPvpCredit.h"
#include "Server/Packets/SmsgRaidGroupOnly.h"
#include "Server/Packets/SmsgAuctionCommandResult.h"
#include "Server/Packets/SmsgClearCooldown.h"
#include "Server/Packets/SmsgLootReleaseResponse.h"
#include "Server/Packets/SmsgLootRemoved.h"
#include "Server/Packets/SmsgInstanceReset.h"
#include "Server/Packets/SmsgStableResult.h"
#include "Server/Packets/SmsgPetSpells.h"
#include "Server/World.h"
#include "Server/Packets/SmsgContactList.h"
#include "Server/Packets/SmsgIgnoreList.h"
#include "Server/Packets/SmsgFriendStatus.h"
#include "Spell/Definitions/AuraInterruptFlags.hpp"
#include "Spell/Definitions/PowerType.hpp"
#include "Spell/Definitions/Spec.hpp"
#include "Spell/Definitions/SpellDamageType.hpp"
#include "Spell/Definitions/SpellFailure.hpp"
#include "Spell/Definitions/SpellIsFlags.hpp"
#include "Spell/Definitions/SummonTypes.hpp"
#include "Spell/Spell.hpp"
#include "Spell/SpellAura.hpp"
#include "Spell/SpellDefines.hpp"
#include "Spell/SpellInfo.hpp"
#include "Spell/SpellMgr.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Objects/Units/Creatures/Pet.h"
#include "Objects/Units/UnitDefines.hpp"
#include "Server/Definitions.h"
#include "Server/LogonCommClient/LogonCommHandler.h"
#include "Server/Packets/SmsgAreaTriggerMessage.h"
#include "Server/Packets/SmsgAttackSwingBadFacing.h"
#include "Server/Packets/SmsgAttackSwingNotInRange.h"
#include "Server/Packets/SmsgBindPointUpdate.h"
#include "Server/Packets/SmsgLoadEquipmentSet.h"
#include "Server/Packets/SmsgSetupCurrency.h"
#include "Server/Packets/SmsgUpdateCurrency.h"
#include "Server/Packets/SmsgWeeklyResetCurrency.h"
#include "Server/Packets/SmsgCancelCombat.h"
#include "Server/Packets/SmsgCharacterLoginFailed.h"
#include "Server/Packets/SmsgCorpseReclaimDelay.h"
#include "Server/Packets/SmsgDeathReleaseLoc.h"
#include "Server/Packets/SmsgDuelComplete.h"
#include "Server/Packets/SmsgDuelInbounds.h"
#include "Server/Packets/SmsgDuelOutOfBounds.h"
#include "Server/Packets/SmsgDuelRequested.h"
#include "Server/Packets/SmsgDuelWinner.h"
#include "Server/Packets/SmsgDurabilityDamageDeath.h"
#include "Server/Packets/SmsgSendKnownSpells.h"
#include "Server/Packets/SmsgLearnedSpell.h"
#include "Server/Packets/SmsgLoginSetTimeSpeed.h"
#include "Server/Packets/SmsgMessageChat.h"
#include "Server/Packets/SmsgMoveKnockBack.h"
#include "Server/Packets/SmsgPreResurrect.h"
#include "Server/Packets/SmsgRemovedSpell.h"
#include "Server/Packets/SmsgSendUnlearnSpells.h"
#include "Server/Packets/SmsgSetFactionStanding.h"
#include "Server/Packets/SmsgSetFactionVisible.h"
#include "Server/Packets/SmsgPhaseShiftChange.h"
#include "Server/Packets/SmsgTriggerMovie.h"
#include "Server/Packets/SmsgTriggerCinematic.h"
#include "Server/Packets/SmsgSpellCooldown.h"
#include "Server/Packets/SmsgSpellCategoryCooldown.h"
#include "Server/Packets/SmsgStartMirrorTimer.h"
#include "Server/Packets/SmsgSummonRequest.h"
#include "Server/Packets/SmsgSupercededSpell.h"
#include "Server/Packets/SmsgTimeSyncRequest.h"
#include "Server/Packets/SmsgTitleEarned.h"
#include "Server/Packets/SmsgTransferAborted.h"
#include "Server/Packets/SmsgTransferPending.h"
#include "Server/Packets/SmsgTutorialFlags.h"
#include "Server/Packets/SmsgUpdateWorldState.h"
#include "Server/Packets/SmsgCancelAutoRepeat.h"
#include "Server/Packets/SmsgUpdateTalentData.h"
#include "Server/Packets/SmsgSetActiveMover.h"
#include "Server/Packets/SmsgRaidInstanceMessage.h"
#include "Server/Packets/SmsgInstanceResetFailed.h"
#include "Server/Packets/SmsgResetFailedNotify.h"
#include "Server/Packets/SmsgPetTameFailure.h"
#include "Server/Packets/SmsgInitWorldStates.h"
#include "Server/Packets/SmsgEquipmentSetSaved.h"
#include "Server/Packets/SmsgEquipmentSetList.h"
#include "Server/Packets/SmsgLoadCufProfiles.h"
#include "Management/BattlePets/BattlePetCollection.hpp"
#include "Management/Achievements/AchievementEvents.hpp"
#include "Server/Packets/SmsgWorldServerInfo.h"
#include "Server/Packets/SmsgUpdateActionButtons.h"
#include "Server/Packets/SmsgLootList.h"
#include "Server/Packets/SmsgLootResponse.h"
#include "Server/Packets/SmsgInitializeFactions.h"
#include "Server/Packets/SmsgInstanceSaveCreated.h"
#include "Server/Packets/SmsgRaidInstanceInfo.h"
#include "Server/Script/CreatureAIScript.hpp"
#include "Server/Script/ScriptMgr.hpp"
#include "Server/Warden/SpeedDetector.h"
#include "Spell/Definitions/SpellEffects.hpp"
#include "Storage/WorldStrings.h"
#include "Utilities/Strings.hpp"
#include "Objects/Transporter.hpp"
#include "Movement/MovementGenerators/FlightPathMovementGenerator.h"
#include "Objects/GameObjectProperties.hpp"
#include "Objects/Units/Creatures/Corpse.hpp"
#include "Objects/Units/Creatures/CreatureLevelTuning.hpp"
#include "Objects/Units/Creatures/Summons/SummonHandler.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Server/EventMgr.h"
#include "Server/ClientProtocol.hpp"
#include "Server/WorldSession.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/Script/HookInterface.hpp"
#include "Server/Script/InstanceScript.hpp"
#include "Server/Script/QuestScript.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include <cstdarg>

#include "Utilities/Narrow.hpp"
#include "Utilities/MathConstants.hpp"

#include "Management/AchievementMgr.h"
#include <Server/Packets/SmsgMoveUpdateTeleport.h>
#include <Server/Packets/MsgMoveTeleport.h>
#include <Server/Packets/MsgMoveTeleportAck.h>

#include "Server/PacketBroadcast.hpp"

#include <algorithm>
#include <sstream>
#include <vector>

#include "Management/Battleground/BattlegroundDefines.hpp"
#include "Version/ObjectLayout.hpp"

using Version::GameObjectField;
using Version::UnitField;

using Version::ObjectField;
using Version::PlayerField;

using namespace AscEmu::Packets;

static uint32_t getInitialSpecialization(uint8_t playerClass);

namespace
{
    void sendMapTransferFailure(Player* player, uint32_t mapId, EnterState state)
    {
        if (!player || !player->getSession())
            return;

        auto abortReason = INSTANCE_ABORT_ERROR;
        switch (state)
        {
            case CANNOT_ENTER_DIFFICULTY_UNAVAILABLE:
                abortReason = INSTANCE_ABORT_HEROIC_MODE_NOT_AVAILABLE;
                break;
            case CANNOT_ENTER_INSTANCE_BIND_MISMATCH:
                abortReason = INSTANCE_ABORT_ERROR;
                break;
            case CANNOT_ENTER_TOO_MANY_INSTANCES:
                abortReason = INSTANCE_ABORT_TOO_MANY;
                break;
            case CANNOT_ENTER_MAX_PLAYERS:
                abortReason = INSTANCE_ABORT_FULL;
                break;
            case CANNOT_ENTER_ENCOUNTER:
                abortReason = INSTANCE_ABORT_ENCOUNTER;
                break;
            case CANNOT_ENTER_NOT_IN_RAID:
                abortReason = INSTANCE_ABORT_NOT_IN_RAID_GROUP;
                break;
            case CANNOT_ENTER_XPACK01:
            case CANNOT_ENTER_XPACK02:
                abortReason = INSTANCE_ABORT_EXPANSION;
                break;
            default:
                break;
        }

        SmsgTransferAborted packet(mapId, abortReason);
        player->sendManagedPacket(packet);
    }

    [[nodiscard]] QueryResult* getQueryResult(const QueryResultVector& results, size_t index) noexcept
    {
        return index < results.size() ? results[index].result.get() : nullptr;
    }

    [[nodiscard]] bool parseUint32(std::string_view text, uint32_t& out) noexcept
    {
        if (text.empty())
            return false;

        const char* begin = text.data();
        const char* end = begin + text.size();
        const auto [ptr, ec] = std::from_chars(begin, end, out);
        return ec == std::errc{} && ptr == end;
    }

    [[nodiscard]] bool parseInt32(std::string_view text, int32_t& out) noexcept
    {
        if (text.empty())
            return false;

        const char* begin = text.data();
        const char* end = begin + text.size();
        const auto [ptr, ec] = std::from_chars(begin, end, out);
        return ec == std::errc{} && ptr == end;
    }

    // Requires trailing delimiter (matches legacy strchr loops).
    [[nodiscard]] bool nextTerminatedToken(std::string_view& remaining, char delimiter, std::string_view& token) noexcept
    {
        const size_t pos = remaining.find(delimiter);
        if (pos == std::string_view::npos)
            return false;

        token = remaining.substr(0, pos);
        remaining.remove_prefix(pos + 1);
        return true;
    }

    // Allows final token without trailing delimiter (matches legacy std::getline loops).
    [[nodiscard]] bool nextTokenAllowLast(std::string_view& remaining, char delimiter, std::string_view& token) noexcept
    {
        if (remaining.empty())
            return false;

        const size_t pos = remaining.find(delimiter);
        if (pos == std::string_view::npos)
        {
            token = remaining;
            remaining = {};
            return true;
        }

        token = remaining.substr(0, pos);
        remaining.remove_prefix(pos + 1);
        return true;
    }

    [[nodiscard]] size_t parseSpaceSeparatedPair(std::string_view raw, uint32_t (&out)[2], bool allowSigned) noexcept
    {
        out[0] = 0;
        out[1] = 0;
        size_t parsedCount = 0;

        for (uint32_t& target : out)
        {
            while (!raw.empty() && raw.front() == ' ')
                raw.remove_prefix(1);

            if (raw.empty())
                break;

            const size_t spacePos = raw.find(' ');
            const std::string_view token = (spacePos == std::string_view::npos) ? raw : raw.substr(0, spacePos);

            bool ok = false;
            if (allowSigned)
            {
                int32_t value = 0;
                ok = parseInt32(token, value);
                if (ok)
                    target = static_cast<uint32_t>(value);
            }
            else
            {
                ok = parseUint32(token, target);
            }

            if (!ok)
                break;

            ++parsedCount;

            if (spacePos == std::string_view::npos)
                break;
            raw.remove_prefix(spacePos + 1);
        }

        return parsedCount;
    }
}
using namespace MapManagement::AreaManagement;
using namespace InstanceDifficulty;

CachedCharacterInfo::CachedCharacterInfo() = default;

CachedCharacterInfo::CachedCharacterInfo(Field const* fields)
{
    guid = fields[0].asUint32();

    std::string characterNameDB = fields[1].asCString();
    AscEmu::Util::Strings::capitalize(characterNameDB);

    name = characterNameDB;
    surname = fields[9].asCString();
    race = fields[2].asUint8();
    cl = fields[3].asUint8();
    lastLevel = fields[4].asUint32();
    gender = fields[5].asUint8();
    lastZone = fields[6].asUint32();
    lastOnline = fields[7].asUint32();
    acct = fields[8].asUint32();
    m_Group = nullptr;
    subGroup = 0;
    m_guild = 0;
    guildRank = GUILD_RANK_NONE;
    team = getSideByRace(race);
}

CachedCharacterInfo::~CachedCharacterInfo()
{
    if (m_Group != nullptr)
        m_Group->RemovePlayer(this);
}

Player::Player(uint32_t guid) :
    m_updateMgr(this, static_cast<size_t>(worldConfig.server.compressionThreshold), 40000, 30000, 1000),
    m_TradeData(nullptr),
    m_groupUpdateFlags(GROUP_UPDATE_FLAG_NONE),
    m_speedCheatDetector(std::make_unique<SpeedCheatDetector>()),
    m_nextSave(Util::getMSTime() + worldConfig.getIntRate(INTRATE_SAVE)),
    m_mailBox(std::make_unique<Mailbox>(guid)),
    m_cufProfiles(std::make_unique<CUFProfileMgr>(guid))
{
    //////////////////////////////////////////////////////////////////////////
    m_objectType |= TYPE_PLAYER;
    m_objectTypeId = TYPEID_PLAYER;
    m_valuesCount = Version::layouts().player.valueCount();
    //////////////////////////////////////////////////////////////////////////

    //\todo Why is there a pointer to the same thing in a derived class? ToDo: sort this out..
    m_uint32Values = _fields;
    memset(m_uint32Values, 0, (Version::layouts().player.valueCount()) * sizeof(uint32_t));
    m_updateMask.SetCount(Version::layouts().player.valueCount());

    setObjectType(TYPEID_PLAYER);
    setGuidLow(guid);

    setRuneRegen(0, 0.100000f);
    setRuneRegen(1, 0.100000f);
    setRuneRegen(2, 0.100000f);
    setRuneRegen(3, 0.100000f);

    m_playerControler = this;

    setAttackPowerMultiplier(0.f);
    setRangedAttackPowerMultiplier(0.f);

    m_sentTeleportPosition.changeCoords({999999.0f, 999999.0f, 999999.0f});

    // Zyres: initialise here because ItemInterface needs the guid from object data
    m_itemInterface = std::make_unique<ItemInterface>(this);
    // make_unique does not work with private ctor -Appled
    m_achievementMgr = std::unique_ptr<AchievementMgr>(new AchievementMgr(this));
    m_traits = std::make_unique<PlayerTraits>(this);
    m_taxi = std::make_unique<TaxiPath>();

    m_underwaterLastDamage = Util::getMSTime();
    m_explorationTimer = Util::getMSTime();

    std::fill(m_questlog.begin(), m_questlog.end(), nullptr);
    std::fill(_voidStorageItems.begin(), _voidStorageItems.end(), nullptr);

    // Override initialization from Unit class
    getThreatManager().initialize();
}

Player::~Player()
{
    // Only a logout takes a player out of its chat channels. A player that goes another way
    // (a login that did not finish, a session that ends between two maps) would stay in their
    // member lists as a dangling pointer.
    {
        std::set<Channel*> stillJoined;
        {
            std::lock_guard<std::mutex> guard(m_mutexChannel);
            stillJoined = m_channels;
        }

        for (Channel* channel : stillJoined)
            channel->leaveChannel(this, false);
    }

    if (!m_isReadyToBeRemoved)
    {
        sLogger.failure("Player deleted from non-logout player!");
        sObjectMgr.removePlayer(this);
    }

    if (m_session)
    {
        m_session->SetPlayer(nullptr);
        if (!m_isReadyToBeRemoved)
            m_session->Disconnect();
    }

    if (m_TradeData != nullptr)
        cancelTrade(false);

    if (Player* inviterPlayer = sObjectMgr.getPlayer(getGroupInviterId()))
        inviterPlayer->setGroupInviterId(0);

    if (m_duelPlayer != nullptr)
        m_duelPlayer->m_duelPlayer = nullptr;

    m_duelPlayer = nullptr;

    m_cachedPets.clear();
    removeGarbageItems();
}

void Player::resetPossessionBeforeRelocation()
{
    if (!getCharmGuid())
        return;

    unPossess();

    // unPossess() should clear the charm guid in the normal path. Keep this
    // as a defensive fallback for stale/broken states where the possessed unit
    // can no longer be resolved.
    if (getCharmGuid())
        setCharmGuid(0);

    if (isCastingSpell())
        interruptSpell();
}

void Player::resetVisibilityBeforeRelocation()
{
    if (!IsInWorld() || !m_WorldMap)
        return;

    m_WorldMap->resetVisibilityForPlayerRelocation(this);
}

void Player::refreshVisibilityAfterRelocation()
{
    if (!IsInWorld() || !m_WorldMap)
        return;

    // resetVisibilityBeforeRelocation() removes the stale viewer/activator
    // subscriptions from the old position. Re-apply the normal player interest
    // profile at the new position before processing pending creates.
    const WoWGuid guid = GetNewGUID();
    if (auto h = m_WorldMap->getSpatialIndex().handleByGuid(guid); h.id)
    {
        auto profile = m_WorldMap->getVisibilitySystem().buildInterestProfile(this);
        m_WorldMap->getVisibilitySystem().applyInterestProfile(h, profile);
    }

    // A same-map teleport/repop can relocate the player without an immediate
    // client movement packet. Force the visibility/activation state to the new
    // position now, otherwise nearby creatures may remain inactive until the
    // ghost moves once.
    m_WorldMap->onObjectMoved(this);
    m_WorldMap->processPendingVisibilityChangesForViewer(guid, 512, 512);
}

void Player::collectVisibleObjectGuidsForRelocation(std::vector<WoWGuid>& out) const
{
    std::set<uint64_t> unique;

    {
        const std::shared_lock lock(m_visibleMutex);
        for (uint64_t raw : visible_.any)
            unique.insert(raw);
    }


    out.reserve(out.size() + unique.size());
    for (uint64_t raw : unique)
        out.emplace_back(WoWGuid(raw));
}

void Player::clearVisibleObjectCachesForRelocation()
{
    _visReset();
    _visAdd(GetNewGUID());
}

//////////////////////////////////////////////////////////////////////////////////////////
// Essential functions
void Player::Update(unsigned long time_passed)
{
    if (getSession() && !getSession()->GetSocket())
    {
        // Lost connection: save like the session's own logout paths do, otherwise the character keeps
        // online = 1 in the database and loses everything since its last save.
        // (Map Partitioning: not from a task. The map thread updates this player itself next time.)
        if (MapPartitioning::currentTask() == nullptr)
            getSession()->LogoutPlayer(true);
        return;
    }

    if (!IsInWorld())
        return;

    Unit::Update(time_passed);
    uint32_t mstime = Util::getMSTime();

    m_achievementMgr->updateCriteriaTimers(static_cast<uint32_t>(time_passed));

    if (m_attacking)
    {
        // Check attack timer.
        if (isAttackReady(MELEE))
            _eventAttack(false);

        if (hasOffHandWeapon() && isAttackReady(OFFHAND))
            _eventAttack(true);
    }

    // Breathing
    if (m_underwaterState & UNDERWATERSTATE_UNDERWATER)
    {
        // keep subtracting timer
        if (m_underwaterTime)
        {
            // not taking dmg yet
            if (time_passed >= m_underwaterTime)
                m_underwaterTime = 0;
            else
                m_underwaterTime -= time_passed;
        }

        if (!m_underwaterTime)
        {
            // check last damage dealt timestamp, and if enough time has elapsed deal damage
            if (mstime >= m_underwaterLastDamage)
            {
                uint32_t damage = getMaxHealth() / 10;

                sendEnvironmentalDamageLogPacket(getGuid(), DAMAGE_DROWNING, damage);
                addSimpleEnvironmentalDamageBatchEvent(DAMAGE_DROWNING, damage);
                m_underwaterLastDamage = mstime + 1000;
            }
        }
    }
    else
    {
        // check if we're not on a full breath timer
        if (m_underwaterTime < m_underwaterMaxTime)
        {
            // regenning
            m_underwaterTime += (time_passed * 10);

            if (m_underwaterTime >= m_underwaterMaxTime)
            {
                m_underwaterTime = m_underwaterMaxTime;
                sendStopMirrorTimerPacket(MIRROR_TYPE_BREATH);
            }
        }
    }

    // Lava Damage
    if (m_underwaterState & UNDERWATERSTATE_LAVA)
    {
        // check last damage dealt timestamp, and if enough time has elapsed deal damage
        if (mstime >= m_underwaterLastDamage)
        {
            uint32_t damage = getMaxHealth() / 5;

            sendEnvironmentalDamageLogPacket(getGuid(), DAMAGE_LAVA, damage);
            addSimpleEnvironmentalDamageBatchEvent(DAMAGE_LAVA, damage);
            m_underwaterLastDamage = mstime + 1000;
        }
    }

    // Autosave
    if (mstime >= m_nextSave)
        saveToDB(false);

    // Exploration
    if (mstime >= m_explorationTimer)
    {
        eventExploration();
        m_explorationTimer = mstime + 3000;
    }

    // Autocast Spells in Area
    if (time_passed >= m_spellAreaUpdateTimer)
    {
        _castSpellArea();
        m_spellAreaUpdateTimer = 1000;
    }
    else
    {
        m_spellAreaUpdateTimer -= static_cast<uint16_t>(time_passed);
    }

    if (m_pvpTimer)
    {
        if (time_passed >= m_pvpTimer)
        {
            removePvpFlag();
            m_pvpTimer = 0;
        }
        else
            m_pvpTimer -= time_passed;
    }

    indoorCheckUpdate(mstime);

    if (m_serversideDrunkValue > 0)
    {
        m_drunkTimer += time_passed;

        if (m_drunkTimer > 10000)
            handleSobering();
    }

    // Instance Hourly Limit
    if (!m_instanceResetTimes.empty())
    {
        time_t now = Util::getTimeNow();
        for (InstanceTimeMap::iterator itr = m_instanceResetTimes.begin(); itr != m_instanceResetTimes.end();)
        {
            if (itr->second < now)
                m_instanceResetTimes.erase(itr++);
            else
                ++itr;
        }
    }

    // Instance Binds
    if (hasPendingBind())
    {
        if (m_pendingBindTimer <= time_passed)
        {
            // Player left the instance
            if (m_pendingBindId == static_cast<uint32_t>(GetInstanceID()))
                bindToInstance();
            setPendingBind(0, 0);
        }
        else
        {
            m_pendingBindTimer -= time_passed;
        }
    }

    if (m_timeSyncTimer > 0)
    {
        if (time_passed >= m_timeSyncTimer)
            sendTimeSync();
        else
            m_timeSyncTimer -= time_passed;
    }

    if (time_passed >= m_partyUpdateTimer)
    {
        sendUpdateToOutOfRangeGroupMembers();
        m_partyUpdateTimer = 1000;
    }
    else
    {
        m_partyUpdateTimer -= static_cast<uint16_t>(time_passed);
    }

    // Update items
    if (m_itemUpdateTimer >= 1000)
    {
        removeGarbageItems();
        getItemInterface()->update(m_itemUpdateTimer);
        m_itemUpdateTimer = 0;
    }
    else
    {
        m_itemUpdateTimer += time_passed;
    }
}

void Player::onPreAttachToWorld()
{
    // When a released ghost enters the instance that contains the corpse, the
    // corpse must be converted before this player receives the destination
    // map's initial visibility/create packets. ObjectFactory builds that
    // visibility between onPreAttachToWorld() and onAttachToWorld(), while the
    // actual resurrection happens later in onWorldPortAck().
    if (m_WorldMap && isDead() && hasCorpseData() &&
        m_WorldMap->getBaseMap()->isInstanceableMap() &&
        getCorpseMapId() == m_WorldMap->getBaseMap()->getMapId())
    {
        if (Corpse* corpse = m_WorldMap->getRegistry().getCorpseByOwner(getGuidLow()))
        {
            if (corpse->getCorpseState() == CORPSE_STATE_BODY)
            {
                corpse->spawnBones();
                if (corpse->IsInWorld())
                    sObjectMgr.addCorpseDespawnTime(corpse);
            }
        }
    }

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Dragonflight))
    {
        if (WoW::isServerExpansion(WoW::Expansion::_WoWForever))
        {
            // 1.60: one specialization per class, its talents are a trait config
            if (const uint32_t classSpecialization = getClassSpecializations(static_cast<uint8_t>(getClass()))[0])
            {
                getActiveSpec().setSpecializationId(classSpecialization);
                setCurrentSpecId(classSpecialization);
            }
            m_traits->prepareCombatConfig();
        }
        // a character without a chosen specialization logs in with the initial one of its class
        else if (getActiveSpec().getSpecializationId() == 0)
        {
            if (const uint32_t initialSpecialization = getInitialSpecialization(static_cast<uint8_t>(getClass())))
            {
                getActiveSpec().setSpecializationId(initialSpecialization);
                setCurrentSpecId(initialSpecialization);
            }
        }
    }

    sendInitialLogonPackets();
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        m_achievementMgr->sendAllAchievementData(this);

    // Send initial power regen modifiers before push
    updateManaRegeneration(true);
    updateRageRegeneration(true);
    updateFocusRegeneration(true);
    updateEnergyRegeneration(true);
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        updateRunicPowerRegeneration(true);

    m_beingPushed = true;

    if (m_WorldMap == nullptr)
    {
        m_beingPushed = false;
        ejectFromInstance();
    }
    else
    {
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
            sendInstanceDifficultyPacket(m_WorldMap->getDifficulty());
    }

    _visReset();
    _visReserve(256);

    Object::onPreAttachToWorld();
}

void Player::onAttachToWorld()
{
    uint8_t class_ = getClass();
    uint8_t startlevel = 1;

    // Process create packet
    processPendingUpdates();

    // the speed and the time sync follow the create packet of the player
    resendSpeed();
    resetTimeSync();
    sendTimeSync();

    if (getTeleportState() == TeleportState::ATTACHING) // Worldport Ack
        onWorldPortAck();

    speedCheatReset();
    m_beingPushed = false;
    addItemsToWorld();

    // set fly if cheat is active
    setMoveCanFly(m_cheats.hasFlyCheat);

    getMovementManager()->initialize();

    // Update PVP Situation
    setupPvPOnLogin();

    if (m_playerInfo->lastOnline + 900 < UNIXTIME) // did we logged out for more than 15 minutes?
        getItemInterface()->RemoveAllConjured();

    sHookInterface.OnEnterWorld(this);

    if (m_WorldMap && m_WorldMap->getScript())
    {
        m_WorldMap->getScript()->OnZoneChange(this, m_zoneId, 0);
        m_WorldMap->getScript()->OnPlayerEnter(this);
    }

    if (getTeleportState() == TeleportState::PENDING_ACK || m_enteringWorld) // First world enter
        completeLoading();

    m_enteringWorld = false;
    setTeleportState(TeleportState::NONE);

    // can only fly in outlands or northrend (northrend requires cold weather flying)
    if (m_flyingAura && ((m_mapId != 530) && (m_mapId != 571 || !hasSpell(54197) && getDeathState() == ALIVE)))
    {
        removeAllAurasById(m_flyingAura);
        m_flyingAura = 0;
    }

    // send weather
    sWeatherMgr.sendWeather(this);

    setHealth(m_loadHealth > getMaxHealth() ? getMaxHealth() : m_loadHealth);
    if (getPowerType() == POWER_TYPE_MANA)
        setPower(POWER_TYPE_MANA, (m_loadMana > getMaxPower(POWER_TYPE_MANA) ? getMaxPower(POWER_TYPE_MANA) : m_loadMana));

    if (m_firstLogin)
    {
        if (class_ == DEATHKNIGHT)
            startlevel = static_cast<uint8_t>(std::max(55, worldConfig.player.playerStartingLevel));
        else
            startlevel = static_cast<uint8_t>(worldConfig.player.playerStartingLevel);

        applyLevelInfo(startlevel);

        setHealthPct(100);

        // Sometimes power types aren't initialized - so initialize it again
        switch (getClass())
        {
        case WARRIOR:
            setMaxPower(POWER_TYPE_RAGE, 1000);
            setPower(POWER_TYPE_RAGE, 0);
            break;
        case ROGUE:
            setMaxPower(POWER_TYPE_ENERGY, 100);
            setPower(POWER_TYPE_ENERGY, 100);
            break;
        case DEATHKNIGHT:
            setMaxPower(POWER_TYPE_RUNES, 8);
            setMaxPower(POWER_TYPE_RUNIC_POWER, 1000);
            setPower(POWER_TYPE_RUNES, 8);
            break;
        case HUNTER:
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            {
                setPower(POWER_TYPE_FOCUS, 0);
                setMaxPower(POWER_TYPE_FOCUS, 100);
            }
            [[fallthrough]];
        default:
            setPower(POWER_TYPE_MANA, getMaxPower(POWER_TYPE_MANA));
            break;
        }
        m_firstLogin = false;

        for (uint32_t spellId : m_playerCreateInfo->spell_cast_list)
            castSpell(this, spellId, true);
    }

    if (!getSession()->HasGMPermissions())
        getItemInterface()->CheckAreaItems();

    if (m_WorldMap->getBaseMap()->isBattlegroundOrArena())
    {
        if (m_WorldMap && reinterpret_cast<BattlegroundMap*>(m_WorldMap)->getBattleground() != nullptr && m_bg != reinterpret_cast<BattlegroundMap*>(m_WorldMap)->getBattleground())
            reinterpret_cast<BattlegroundMap*>(m_WorldMap)->getBattleground()->portPlayer(this, true);
    }

    if (m_bg != nullptr)
    {
        m_bg->OnAddPlayer(this);   // add buffs and so, must be after zone update and related aura removal
        m_bg->onPlayerPushed(this);
    }

    m_changingMaps = false;
    sendFullAuraUpdate();

    getItemInterface()->HandleItemDurations();
    // Send enchant durations for unequipped items
    getItemInterface()->sendEnchantDurations();

    sendInitialWorldstates();
    sendPhaseShift();

    if (m_resetTalents)
    {
        resetTalents();
        m_resetTalents = false;
    }

    summonTemporarilyUnsummonedPet();

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        getSession()->getBattlePets().sendJournal();

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        SmsgLoadCufProfiles cufProfilesPacket(m_cufProfiles.get());
        getSession()->sendManagedPacket(cufProfilesPacket);
    }

    sendTaxiNodeStatusMultiple();
    continueTaxiFlight();

    Unit::onAttachToWorld();
}

void Player::onPreDetachFromWorld()
{
    // Logout, map detach and forced relocation must never leave a controlled NPC
    // behind as temporary viewer/activator. This is harmless if teleport/death
    // already cleared the possession earlier.
    resetPossessionBeforeRelocation();

    if (m_sendOnlyRaidgroup)
        event_RemoveEvents(EVENT_PLAYER_EJECT_FROM_INSTANCE);

    _visReset();

    m_loadHealth = getHealth();
    m_loadMana = getPower(POWER_TYPE_MANA);

    if (m_bg)
        m_bg->removePlayer(this, true);

    // Cancel trade if it's active.
    if (m_TradeData != nullptr)
        cancelTrade(false);

    //stop dueling
    if (m_duelPlayer != nullptr)
        m_duelPlayer->endDuel(DUEL_WINNER_RETREAT);

    //clear buyback
    getItemInterface()->EmptyBuyBack();

    // Keep current pet active, removes other summons
    unSummonPetTemporarily();

    if (m_summonedObject)
    {
        if (m_summonedObject->GetInstanceID() != GetInstanceID())
        {
            m_summonedObject->ToGameObject()->despawn(100, 0);
        }
        else
        {
            if (m_summonedObject->IsInWorld())
                m_summonedObject->destroy();
        }
        m_summonedObject = nullptr;
    }

    removeItemsFromWorld();

    m_changingMaps = true;
    m_playerInfo->lastOnline = UNIXTIME; // don't destroy conjured items yet

    Unit::onPreDetachFromWorld();
}

//////////////////////////////////////////////////////////////////////////////////////////
// Data
uint64_t Player::getDuelArbiter() const { return getField<uint64_t>(PlayerField::DuelArbiter); }
void Player::setDuelArbiter(uint64_t guid) { setField<uint64_t>(PlayerField::DuelArbiter, guid); }

uint32_t Player::getPlayerFlags() const { return getField<uint32_t>(PlayerField::PlayerFlags); }

void Player::setPlayerFlags(uint32_t flags)
{
    setField<uint32_t>(PlayerField::PlayerFlags, flags);

    if (WoW::isServerExpansion(WoW::Expansion::_TBC))
    {
        // TODO Fix this later
        return;
    }

    // Update player flags also to group
    if (!IsInWorld() || getGroup() == nullptr)
        return;

    addGroupUpdateFlag(GROUP_UPDATE_FLAG_STATUS);
}

void Player::addPlayerFlags(uint32_t flags) { setPlayerFlags(getPlayerFlags() | flags); }
void Player::removePlayerFlags(uint32_t flags) { setPlayerFlags(getPlayerFlags() & ~flags); }
bool Player::hasPlayerFlags(uint32_t flags) const { return (getPlayerFlags() & flags) != 0; }

uint32_t Player::getGuildId() const
{
    // own player field before Cata, the low part of the object data field since
    if (hasField(PlayerField::GuildId))
        return getField<uint32_t>(PlayerField::GuildId);

    return static_cast<uint32_t>(getField<uint64_t>(ObjectField::Data));
}

void Player::setGuildId(uint32_t guildId)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        setField<uint32_t>(PlayerField::GuildId, guildId);
    }
    else
    {
        setField<uint64_t>(ObjectField::Data, WoWGuid(guildId, 0, HIGHGUID_TYPE_GUILD).getRawGuid());

        if (guildId)
            addPlayerFlags(PLAYER_FLAG_GUILD_LVL_ENABLED);
        else
            removePlayerFlags(PLAYER_FLAG_GUILD_LVL_ENABLED);

        setField<uint16_t>(ObjectField::FieldTypeGuildId, static_cast<uint16_t>(guildId != 0 ? 1 : 0));
    }
}

uint32_t Player::getGuildRank() const { return getField<uint32_t>(PlayerField::GuildRank); }
void Player::setGuildRank(uint32_t guildRank) { setField<uint32_t>(PlayerField::GuildRank, guildRank); }

uint32_t Player::getGuildLevel() const { return getField<uint32_t>(PlayerField::GuildLevel); }
void Player::setGuildLevel(uint32_t guildLevel) { setField<uint32_t>(PlayerField::GuildLevel, guildLevel); }

//bytes begin
uint32_t Player::getPlayerBytes() const { return getField<uint32_t>(PlayerField::PlayerBytes); }
void Player::setPlayerBytes(uint32_t bytes) { setField<uint32_t>(PlayerField::PlayerBytes, bytes); }

uint8_t Player::getSkinColor() const { return getField<uint8_t>(PlayerField::PlayerBytesSkinColor); }
void Player::setSkinColor(uint8_t color) { setField<uint8_t>(PlayerField::PlayerBytesSkinColor, color); }

uint8_t Player::getFace() const { return getField<uint8_t>(PlayerField::PlayerBytesFace); }
void Player::setFace(uint8_t face) { setField<uint8_t>(PlayerField::PlayerBytesFace, face); }

uint8_t Player::getHairStyle() const { return getField<uint8_t>(PlayerField::PlayerBytesHairStyle); }
void Player::setHairStyle(uint8_t style) { setField<uint8_t>(PlayerField::PlayerBytesHairStyle, style); }

uint8_t Player::getHairColor() const { return getField<uint8_t>(PlayerField::PlayerBytesHairColor); }
void Player::setHairColor(uint8_t color) { setField<uint8_t>(PlayerField::PlayerBytesHairColor, color); }
//bytes end

//bytes2 begin
uint32_t Player::getPlayerBytes2() const { return getField<uint32_t>(PlayerField::PlayerBytes2); }

// the bytes as the database stores them (Mop order: facial features, -, bank slots, rest state)
uint32_t Player::getStoredPlayerBytes2() const
{
    if (WoW::isServerExpansion(WoW::Expansion::_Legion))
        return uint32_t(getFacialFeatures()) | (uint32_t(getBankSlots()) << 16) | (uint32_t(getRestState()) << 24);
    else
        return getPlayerBytes2();
}
void Player::setPlayerBytes2(uint32_t bytes2) { setField<uint32_t>(PlayerField::PlayerBytes2, bytes2); }

uint8_t Player::getFacialFeatures() const { return getField<uint8_t>(PlayerField::PlayerBytes2FacialHair); }
void Player::setFacialFeatures(uint8_t feature) { setField<uint8_t>(PlayerField::PlayerBytes2FacialHair, feature); }

uint8_t Player::getBankSlots() const { return getField<uint8_t>(PlayerField::PlayerBytes2BankSlots); }
void Player::setBankSlots(uint8_t slots) { setField<uint8_t>(PlayerField::PlayerBytes2BankSlots, slots); }

uint8_t Player::getRestState() const { return getField<uint8_t>(PlayerField::PlayerBytes2RestState); }
void Player::setRestState(uint8_t state) { setField<uint8_t>(PlayerField::PlayerBytes2RestState, state); }
//bytes2 end

//bytes3 begin
uint32_t Player::getPlayerBytes3() const { return getField<uint32_t>(PlayerField::PlayerBytes3); }
void Player::setPlayerBytes3(uint32_t bytes3) { setField<uint32_t>(PlayerField::PlayerBytes3, bytes3); }

uint8_t Player::getPlayerGender() const { return getField<uint8_t>(PlayerField::PlayerBytes3Gender); }
void Player::setPlayerGender(uint8_t gender) { setField<uint8_t>(PlayerField::PlayerBytes3Gender, gender); }

uint8_t Player::getDrunkValue() const { return getField<uint8_t>(PlayerField::PlayerBytes3DrunkValue); }
void Player::setDrunkValue(uint8_t value) { setField<uint8_t>(PlayerField::PlayerBytes3DrunkValue, value); }

uint8_t Player::getPvpRank() const { return getField<uint8_t>(PlayerField::PlayerBytes3PvpRank); }
void Player::setPvpRank(uint8_t rank) { setField<uint8_t>(PlayerField::PlayerBytes3PvpRank, rank); }

uint8_t Player::getArenaFaction() const { return getField<uint8_t>(PlayerField::PlayerBytes3ArenaFaction); }
void Player::setArenaFaction(uint8_t faction) { setField<uint8_t>(PlayerField::PlayerBytes3ArenaFaction, faction); }
//bytes3 end

uint32_t Player::getDuelTeam() const { return getField<uint32_t>(PlayerField::DuelTeam); }
void Player::setDuelTeam(uint32_t team) { setField<uint32_t>(PlayerField::DuelTeam, team); }

uint32_t Player::getGuildTimestamp() const { return getField<uint32_t>(PlayerField::GuildTimestamp); }
void Player::setGuildTimestamp(uint32_t timestamp) { setField<uint32_t>(PlayerField::GuildTimestamp, timestamp); }

//QuestLog start
uint32_t Player::getQuestLogEntryForSlot(uint8_t slot) const { return getField<uint32_t>(PlayerField::QuestsQuestId, slot); }
void Player::setQuestLogEntryBySlot(uint8_t slot, uint32_t questEntry) { setField<uint32_t>(PlayerField::QuestsQuestId, questEntry, slot); }

uint32_t Player::getQuestLogStateForSlot(uint8_t slot) const
{
    if (hasField(PlayerField::QuestsState))
        return getField<uint32_t>(PlayerField::QuestsState, slot);

    //\todo: classic keeps the state in the last 8 bits of the required count field
    return getField<uint32_t>(PlayerField::QuestsRequiredCountState, slot);
}

void Player::setQuestLogStateBySlot(uint8_t slot, uint32_t state)
{
    if (hasField(PlayerField::QuestsState))
    {
        setField<uint32_t>(PlayerField::QuestsState, state, slot);
        return;
    }

    //\todo: classic keeps the state in the last 8 bits of the required count field
    setField<uint32_t>(PlayerField::QuestsRequiredCountState, state, slot);
}

uint64_t Player::getQuestLogRequiredMobOrGoForSlot(uint8_t slot) const
{
    // own field since TBC (32 bit wide there), the first bits of the count/state field in classic
    if (hasField(PlayerField::QuestsRequiredMobOrGo))
        return getField<uint64_t>(PlayerField::QuestsRequiredMobOrGo, slot);

    //\todo: classic keeps the required count in the first 4*6 bits of the count/state field
    return getField<uint32_t>(PlayerField::QuestsRequiredCountState, slot);
}

void Player::setQuestLogRequiredMobOrGoBySlot(uint8_t slot, uint64_t mobOrGoCount)
{
    if (hasField(PlayerField::QuestsRequiredMobOrGo))
    {
        setField<uint64_t>(PlayerField::QuestsRequiredMobOrGo, mobOrGoCount, slot);
        return;
    }

    //\todo: classic keeps the required count in the first 4*6 bits of the count/state field
    setField<uint32_t>(PlayerField::QuestsRequiredCountState, static_cast<uint32_t>(mobOrGoCount), slot);
}

uint32_t Player::getQuestLogExpireTimeForSlot(uint8_t slot) const { return getField<uint32_t>(PlayerField::QuestsExpireTime, slot); }
void Player::setQuestLogExpireTimeBySlot(uint8_t slot, uint32_t expireTime) { setField<uint32_t>(PlayerField::QuestsExpireTime, expireTime, slot); }
//QuestLog end

//VisibleItem start
namespace
{
    // before WotLK the enchantments follow the entry inside the visible item
    uint32_t visibleItemEnchantmentOffset(uint8_t pos)
    {
        const auto& layout = Version::layoutFor<PlayerField>();
        const uint32_t entryOffset = static_cast<uint32_t>(layout.get(PlayerField::VisibleItemsEntry).offset - layout.get(PlayerField::VisibleItems).offset);
        return entryOffset + 4u * (1u + pos);
    }
}

uint32_t Player::getVisibleItemEntry(uint32_t slot) const { return getField<uint32_t>(PlayerField::VisibleItemsEntry, slot); }
void Player::setVisibleItemEntry(uint32_t slot, uint32_t entry) { setField<uint32_t>(PlayerField::VisibleItemsEntry, entry, slot); }

uint32_t Player::getVisibleItemEnchantment(uint32_t slot, uint8_t pos) const
{
    // two uint16 slots (permanent, temporary) since WotLK, an array of uint32 per item before
    if (hasField(PlayerField::VisibleItemsEnchantment))
    {
        if (pos > TEMP_ENCHANTMENT_SLOT)
            return 0;

        return getField<uint16_t>(PlayerField::VisibleItemsEnchantment, slot, pos * 2);
    }

    return getField<uint32_t>(PlayerField::VisibleItems, slot, visibleItemEnchantmentOffset(pos));
}

void Player::setVisibleItemEnchantment(uint32_t slot, uint8_t pos, uint32_t enchantment)
{
    if (hasField(PlayerField::VisibleItemsEnchantment))
    {
        if (pos > TEMP_ENCHANTMENT_SLOT)
            return;

        setField<uint16_t>(PlayerField::VisibleItemsEnchantment, static_cast<uint16_t>(enchantment), slot, pos * 2);
        return;
    }

    setField<uint32_t>(PlayerField::VisibleItems, enchantment, slot, visibleItemEnchantmentOffset(pos));
}
//VisibleItem end

uint64_t Player::getInventorySlotItemGuid(uint8_t slot) const { return getField<uint64_t>(PlayerField::InventorySlot, slot); }
void Player::setInventorySlotItemGuid(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::InventorySlot, guid, slot); }

uint64_t Player::getPackSlotItemGuid(uint8_t slot) const { return getField<uint64_t>(PlayerField::PackSlot, slot); }
void Player::setPackSlotItemGuid(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::PackSlot, guid, slot); }

uint64_t Player::getBankSlotItemGuid(uint8_t slot) const { return getField<uint64_t>(PlayerField::BankSlot, slot); }
void Player::setBankSlotItemGuid(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::BankSlot, guid, slot); }

uint64_t Player::getBankBagSlotItemGuid(uint8_t slot) const { return getField<uint64_t>(PlayerField::BankBagSlot, slot); }
void Player::setBankBagSlotItemGuid(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::BankBagSlot, guid, slot); }

uint64_t Player::getVendorBuybackSlot(uint8_t slot) const { return getField<uint64_t>(PlayerField::VendorBuyBackSlot, slot); }
void Player::setVendorBuybackSlot(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::VendorBuyBackSlot, guid, slot); }

uint64_t Player::getProfessionSlotItemGuid(uint8_t slot) const { return getField<uint64_t>(PlayerField::ProfessionSlot, slot); }
void Player::setProfessionSlotItemGuid(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::ProfessionSlot, guid, slot); }

uint64_t Player::getKeyRingSlotItemGuid(uint8_t slot) const { return getField<uint64_t>(PlayerField::KeyRingSlot, slot); }
void Player::setKeyRingSlotItemGuid(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::KeyRingSlot, guid, slot); }

uint64_t Player::getVanityPetSlotItemGuid(uint8_t slot) const { return getField<uint64_t>(PlayerField::VanityPetSlot, slot); }
void Player::setVanityPetSlotItemGuid(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::VanityPetSlot, guid, slot); }

uint64_t Player::getCurrencyTokenSlotItemGuid(uint8_t slot) const { return getField<uint64_t>(PlayerField::CurrencytokenSlot, slot); }
void Player::setCurrencyTokenSlotItemGuid(uint8_t slot, uint64_t guid) { setField<uint64_t>(PlayerField::CurrencytokenSlot, guid, slot); }

uint64_t Player::getFarsightGuid() const { return getField<uint64_t>(PlayerField::FarsightGuid); }
void Player::setFarsightGuid(uint64_t farsightGuid) { setField<uint64_t>(PlayerField::FarsightGuid, farsightGuid); }

uint64_t Player::getKnownTitles(uint8_t index) const { return getField<uint64_t>(PlayerField::FieldKnownTitles, index); }
void Player::setKnownTitles(uint8_t index, uint64_t title) { setField<uint64_t>(PlayerField::FieldKnownTitles, title, index); }

uint32_t Player::getChosenTitle() const { return getField<uint32_t>(PlayerField::ChosenTitle); }
void Player::setChosenTitle(uint32_t title) { setField<uint32_t>(PlayerField::ChosenTitle, title); }

uint64_t Player::getKnownCurrencies() const { return getField<uint64_t>(PlayerField::FieldKnownCurrencies); }
void Player::setKnownCurrencies(uint64_t currencies) { setField<uint64_t>(PlayerField::FieldKnownCurrencies, currencies); }

uint32_t Player::getXp() const { return getField<uint32_t>(PlayerField::Xp); }
void Player::setXp(uint32_t xp) { setField<uint32_t>(PlayerField::Xp, xp); }
void Player::addXP(uint32_t xp) { setField<uint32_t>(PlayerField::Xp, getXp() + xp); }

uint32_t Player::getNextLevelXp() const { return getField<uint32_t>(PlayerField::NextLevelXp); }
void Player::setNextLevelXp(uint32_t xp) { setField<uint32_t>(PlayerField::NextLevelXp, xp); }

// one skill position for every version: array elements of uint16 fields before Cata, two uint16
// halves per uint32 array element since (position / 2 selects the element, position % 2 the half)
namespace
{
    constexpr uint32_t skillHalfOffset(uint32_t index) { return (index & 1) * 2; }
}

uint32_t Player::getSkillFieldPositionCount() const
{
    if (hasField(PlayerField::FieldSkillInfoSkillLine))
        return Version::fieldCount(PlayerField::FieldSkillInfoSkillLine) * 2;

    return Version::fieldCount(PlayerField::SkillInfo);
}

uint16_t Player::getSkillInfoId(uint32_t index) const
{
    if (hasField(PlayerField::FieldSkillInfoSkillLine))
        return getField<uint16_t>(PlayerField::FieldSkillInfoSkillLine, index / 2, skillHalfOffset(index));

    return getField<uint16_t>(PlayerField::SkillInfoId, index);
}

uint16_t Player::getSkillInfoStep(uint32_t index) const
{
    if (hasField(PlayerField::FieldSkillInfoSkillStep))
        return getField<uint16_t>(PlayerField::FieldSkillInfoSkillStep, index / 2, skillHalfOffset(index));

    return getField<uint16_t>(PlayerField::SkillInfoStep, index);
}

uint16_t Player::getSkillInfoCurrentValue(uint32_t index) const
{
    if (hasField(PlayerField::FieldSkillInfoSkillRank))
        return getField<uint16_t>(PlayerField::FieldSkillInfoSkillRank, index / 2, skillHalfOffset(index));

    return getField<uint16_t>(PlayerField::SkillInfoCurrentValue, index);
}

uint16_t Player::getSkillInfoMaxValue(uint32_t index) const
{
    if (hasField(PlayerField::FieldSkillInfoSkillMaxRank))
        return getField<uint16_t>(PlayerField::FieldSkillInfoSkillMaxRank, index / 2, skillHalfOffset(index));

    return getField<uint16_t>(PlayerField::SkillInfoMaxValue, index);
}

uint16_t Player::getSkillInfoBonusTemporary(uint32_t index) const
{
    if (hasField(PlayerField::FieldSkillInfoSkillMod))
        return getField<uint16_t>(PlayerField::FieldSkillInfoSkillMod, index / 2, skillHalfOffset(index));

    return getField<uint16_t>(PlayerField::SkillInfoBonusTemporary, index);
}

uint16_t Player::getSkillInfoBonusPermanent(uint32_t index) const
{
    if (hasField(PlayerField::FieldSkillInfoSkillTalent))
        return getField<uint16_t>(PlayerField::FieldSkillInfoSkillTalent, index / 2, skillHalfOffset(index));

    return getField<uint16_t>(PlayerField::SkillInfoBonusPermanent, index);
}

void Player::setSkillInfoId(uint32_t index, uint16_t id)
{
    if (hasField(PlayerField::FieldSkillInfoSkillLine))
        setField<uint16_t>(PlayerField::FieldSkillInfoSkillLine, id, index / 2, skillHalfOffset(index));
    else
        setField<uint16_t>(PlayerField::SkillInfoId, id, index);
}

void Player::setSkillInfoStep(uint32_t index, uint16_t step)
{
    if (hasField(PlayerField::FieldSkillInfoSkillStep))
        setField<uint16_t>(PlayerField::FieldSkillInfoSkillStep, step, index / 2, skillHalfOffset(index));
    else
        setField<uint16_t>(PlayerField::SkillInfoStep, step, index);
}

void Player::setSkillInfoCurrentValue(uint32_t index, uint16_t current)
{
    if (hasField(PlayerField::FieldSkillInfoSkillRank))
        setField<uint16_t>(PlayerField::FieldSkillInfoSkillRank, current, index / 2, skillHalfOffset(index));
    else
        setField<uint16_t>(PlayerField::SkillInfoCurrentValue, current, index);
}

void Player::setSkillInfoMaxValue(uint32_t index, uint16_t max)
{
    if (hasField(PlayerField::FieldSkillInfoSkillMaxRank))
        setField<uint16_t>(PlayerField::FieldSkillInfoSkillMaxRank, max, index / 2, skillHalfOffset(index));
    else
        setField<uint16_t>(PlayerField::SkillInfoMaxValue, max, index);
}

void Player::setSkillInfoBonusTemporary(uint32_t index, uint16_t bonus)
{
    if (hasField(PlayerField::FieldSkillInfoSkillMod))
        setField<uint16_t>(PlayerField::FieldSkillInfoSkillMod, bonus, index / 2, skillHalfOffset(index));
    else
        setField<uint16_t>(PlayerField::SkillInfoBonusTemporary, bonus, index);
}

void Player::setSkillInfoBonusPermanent(uint32_t index, uint16_t bonus)
{
    if (hasField(PlayerField::FieldSkillInfoSkillTalent))
        setField<uint16_t>(PlayerField::FieldSkillInfoSkillTalent, bonus, index / 2, skillHalfOffset(index));
    else
        setField<uint16_t>(PlayerField::SkillInfoBonusPermanent, bonus, index);
}

uint32_t Player::getProfessionSkillLine(uint32_t index) const { return getField<uint32_t>(PlayerField::ProfessionSkillLine, index); }
void Player::setProfessionSkillLine(uint32_t index, uint32_t value) { setField<uint32_t>(PlayerField::ProfessionSkillLine, value, index); }

uint32_t Player::getFreeTalentPoints() const
{
    // a character points field before Cata, kept in the active spec since
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        return getField<uint32_t>(PlayerField::CharacterPoints1);

    return m_specs[m_talentActiveSpec].getTalentPoints();
}

void Player::setFreeTalentPoints(uint32_t points) { setField<uint32_t>(PlayerField::CharacterPoints1, points); }

uint32_t Player::getFreePrimaryProfessionPoints() const
{
    // the second character points field before Cata, the first one since (talent points left the fields)
    if (hasField(PlayerField::CharacterPoints2))
        return getField<uint32_t>(PlayerField::CharacterPoints2);

    return getField<uint32_t>(PlayerField::CharacterPoints1);
}

void Player::setFreePrimaryProfessionPoints(uint32_t points)
{
    if (points > worldConfig.player.maxProfessions)
        points = worldConfig.player.maxProfessions;

    if (hasField(PlayerField::CharacterPoints2))
    {
        setField<uint32_t>(PlayerField::CharacterPoints2, points);
        return;
    }

    setField<uint32_t>(PlayerField::CharacterPoints1, points);
}

void Player::modFreePrimaryProfessionPoints(int32_t amount)
{
    int32_t value = getFreePrimaryProfessionPoints();
    value += amount;

    if (value < 0)
        value = 0;

    setFreePrimaryProfessionPoints(value);
}

uint32_t Player::getTrackCreature() const { return getField<uint32_t>(PlayerField::TrackCreatures); }
void Player::setTrackCreature(uint32_t id) { setField<uint32_t>(PlayerField::TrackCreatures, id); }

uint32_t Player::getTrackResource() const { return getField<uint32_t>(PlayerField::TrackResources); }
void Player::setTrackResource(uint32_t id) { setField<uint32_t>(PlayerField::TrackResources, id); }

float Player::getBlockPercentage() const { return getField<float>(PlayerField::BlockPct); }
void Player::setBlockPercentage(float value) { setField<float>(PlayerField::BlockPct, value); }

float Player::getDodgePercentage() const { return getField<float>(PlayerField::DodgePct); }
void Player::setDodgePercentage(float value) { setField<float>(PlayerField::DodgePct, value); }

float Player::getParryPercentage() const { return getField<float>(PlayerField::ParryPct); }
void Player::setParryPercentage(float value) { setField<float>(PlayerField::ParryPct, value); }

uint32_t Player::getExpertise() const { return getField<uint32_t>(PlayerField::Expertise); }
void Player::setExpertise(uint32_t value) { setField<uint32_t>(PlayerField::Expertise, value); }
void Player::modExpertise(int32_t value) { setExpertise(getExpertise() + value); }

uint32_t Player::getOffHandExpertise() const { return getField<uint32_t>(PlayerField::OffhandExpertise); }
void Player::setOffHandExpertise(uint32_t value) { setField<uint32_t>(PlayerField::OffhandExpertise, value); }
void Player::modOffHandExpertise(int32_t value) { setOffHandExpertise(getOffHandExpertise() + value); }

float Player::getMeleeCritPercentage() const { return getField<float>(PlayerField::CritPct); }
void Player::setMeleeCritPercentage(float value) { setField<float>(PlayerField::CritPct, value); }

float Player::getRangedCritPercentage() const { return getField<float>(PlayerField::RangedCritPct); }
void Player::setRangedCritPercentage(float value) { setField<float>(PlayerField::RangedCritPct, value); }

float Player::getOffHandCritPercentage() const { return getField<float>(PlayerField::OffhandCritPct); }
void Player::setOffHandCritPercentage(float value) { setField<float>(PlayerField::OffhandCritPct, value); }

float Player::getSpellCritPercentage(uint8_t school) const { return getField<float>(PlayerField::SpellCritPct, school); }
void Player::setSpellCritPercentage(uint8_t school, float value) { setField<float>(PlayerField::SpellCritPct, value, school); }

uint32_t Player::getShieldBlock() const { return getField<uint32_t>(PlayerField::ShieldBlock); }
void Player::setShieldBlock(uint32_t value) { setField<uint32_t>(PlayerField::ShieldBlock, value); }

float Player::getShieldBlockCritPercentage() const { return getField<float>(PlayerField::ShieldBlockCritPct); }
void Player::setShieldBlockCritPercentage(float value) { setField<float>(PlayerField::ShieldBlockCritPct, value); }

uint32_t Player::getExploredZone(uint32_t idx) const
{
    if (idx < Version::fieldCount(PlayerField::ExploredZones))
        return getField<uint32_t>(PlayerField::ExploredZones, idx);
    return 0;
}

void Player::setExploredZone(uint32_t idx, uint32_t data)
{
    if (idx < Version::fieldCount(PlayerField::ExploredZones))
        setField<uint32_t>(PlayerField::ExploredZones, data, idx);
}

uint32_t Player::getSelfResurrectSpell() const { return getField<uint32_t>(PlayerField::SelfResurrectionSpell); }
void Player::setSelfResurrectSpell(uint32_t spell) { setField<uint32_t>(PlayerField::SelfResurrectionSpell, spell); }

uint32_t Player::getWatchedFaction() const { return getField<uint32_t>(PlayerField::FieldWatchedFactionIdx); }
void Player::setWatchedFaction(uint32_t factionId) { setField<uint32_t>(PlayerField::FieldWatchedFactionIdx, factionId); }

float Player::getManaRegeneration() const { return getField<float>(PlayerField::FieldModManaRegen); }
void Player::setManaRegeneration(float value) { setField<float>(PlayerField::FieldModManaRegen, value); }

float Player::getManaRegenerationWhileCasting() const { return getField<float>(PlayerField::FieldModManaRegenInterrupt); }
void Player::setManaRegenerationWhileCasting(float value) { setField<float>(PlayerField::FieldModManaRegenInterrupt, value); }

uint32_t Player::getMaxLevel() const
{
    if (hasField(PlayerField::FieldMaxLevel))
        return getField<uint32_t>(PlayerField::FieldMaxLevel);

    return m_classicMaxLevel;
}

void Player::setMaxLevel(uint32_t level)
{
    if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        setField<uint32_t>(PlayerField::FieldMaxLevel, level);
    else
        m_classicMaxLevel = level;
}

float Player::getRuneRegen(uint8_t rune) const { return getField<float>(PlayerField::RuneRegen, rune); }
void Player::setRuneRegen(uint8_t rune, float regen) { setField<float>(PlayerField::RuneRegen, regen, rune); }

uint32_t Player::getRestStateXp() const { return getField<uint32_t>(PlayerField::RestStateXp); }
void Player::setRestStateXp(uint32_t xp) { setField<uint32_t>(PlayerField::RestStateXp, xp); }

// a 32 bit field before Cata, 64 bit since; the field size caps the access
uint64_t Player::getCoinage() const { return getField<uint64_t>(PlayerField::FieldCoinage); }
void Player::setCoinage(uint64_t coinage) { setField<uint64_t>(PlayerField::FieldCoinage, coinage); }
bool Player::hasEnoughCoinage(uint64_t coinage) const { return getCoinage() >= coinage; }

void Player::modCoinage(int64_t coinage)
{
    setCoinage(getCoinage() + coinage);
}

// own player fields in classic, the unit fields since TBC
uint32_t Player::getPosStat(uint8_t stat) const
{
    if (hasField(PlayerField::PosStat))
        return getField<uint32_t>(PlayerField::PosStat, stat);

    return Unit::getPosStat(stat);
}

void Player::setPosStat(uint8_t stat, uint32_t value)
{
    if (hasField(PlayerField::PosStat))
    {
        setField<uint32_t>(PlayerField::PosStat, value, stat);
        return;
    }

    Unit::setPosStat(stat, value);
}

// the classic client adds the value to the stat it shows, so it is stored below zero there
uint32_t Player::getNegStat(uint8_t stat) const
{
    if (hasField(PlayerField::NegStat))
        return static_cast<uint32_t>(-getField<int32_t>(PlayerField::NegStat, stat));

    return Unit::getNegStat(stat);
}

void Player::setNegStat(uint8_t stat, uint32_t value)
{
    if (hasField(PlayerField::NegStat))
    {
        setField<int32_t>(PlayerField::NegStat, -static_cast<int32_t>(value), stat);
        return;
    }

    Unit::setNegStat(stat, value);
}

uint32_t Player::getResistanceBuffModPositive(uint8_t type) const
{
    if (hasField(PlayerField::ResistanceBuffModPositive))
        return getField<uint32_t>(PlayerField::ResistanceBuffModPositive, type);

    return Unit::getResistanceBuffModPositive(type);
}

void Player::setResistanceBuffModPositive(uint8_t type, uint32_t value)
{
    if (hasField(PlayerField::ResistanceBuffModPositive))
    {
        setField<uint32_t>(PlayerField::ResistanceBuffModPositive, value, type);
        return;
    }

    Unit::setResistanceBuffModPositive(type, value);
}

uint32_t Player::getResistanceBuffModNegative(uint8_t type) const
{
    if (hasField(PlayerField::ResistanceBuffModNegative))
        return getField<uint32_t>(PlayerField::ResistanceBuffModNegative, type);

    return Unit::getResistanceBuffModNegative(type);
}

void Player::setResistanceBuffModNegative(uint8_t type, uint32_t value)
{
    if (hasField(PlayerField::ResistanceBuffModNegative))
    {
        setField<uint32_t>(PlayerField::ResistanceBuffModNegative, value, type);
        return;
    }

    Unit::setResistanceBuffModNegative(type, value);
}

uint32_t Player::getModDamageDonePositive(uint16_t school) const { return getField<uint32_t>(PlayerField::FieldModDamageDonePositive, school); }
void Player::setModDamageDonePositive(uint16_t school, uint32_t value) { setField<uint32_t>(PlayerField::FieldModDamageDonePositive, value, school); }
void Player::modModDamageDonePositive(uint16_t school, int32_t value) { setModDamageDonePositive(school, getModDamageDonePositive(school) + value); }

uint32_t Player::getModDamageDoneNegative(uint16_t school) const { return getField<uint32_t>(PlayerField::FieldModDamageDoneNegative, school); }
void Player::setModDamageDoneNegative(uint16_t school, uint32_t value) { setField<uint32_t>(PlayerField::FieldModDamageDoneNegative, value, school); }
void Player::modModDamageDoneNegative(uint16_t school, int32_t value) { setModDamageDoneNegative(school, getModDamageDoneNegative(school) + value); }

float Player::getModDamageDonePct(uint8_t school) const { return getField<float>(PlayerField::FieldModDamageDonePct, school); }
void Player::setModDamageDonePct(float damagePct, uint8_t school) { setField<float>(PlayerField::FieldModDamageDonePct, damagePct, school); }
void Player::modModDamageDonePct(float damagePct, uint8_t school) { setModDamageDonePct(getModDamageDonePct(school) + damagePct, school); }

uint32_t Player::getModHealingDone() const { return getField<uint32_t>(PlayerField::FieldModHealingDone); }
void Player::setModHealingDone(uint32_t value) { setField<uint32_t>(PlayerField::FieldModHealingDone, value); }
void Player::modModHealingDone(int32_t value) { setModHealingDone(getModHealingDone() + value); }

uint32_t Player::getModTargetResistance() const { return getField<uint32_t>(PlayerField::FieldModTargetResistance); }
void Player::setModTargetResistance(uint32_t value) { setField<uint32_t>(PlayerField::FieldModTargetResistance, value); }
void Player::modModTargetResistance(int32_t value) { setModTargetResistance(getModTargetResistance() + value); }

uint32_t Player::getModTargetPhysicalResistance() const { return getField<uint32_t>(PlayerField::FieldModTargetPhysicalResistance); }
void Player::setModTargetPhysicalResistance(uint32_t value) { setField<uint32_t>(PlayerField::FieldModTargetPhysicalResistance, value); }
void Player::modModTargetPhysicalResistance(int32_t value) { setModTargetPhysicalResistance(getModTargetPhysicalResistance() + value); }

uint32_t Player::getPlayerFieldBytes() const { return getField<uint32_t>(PlayerField::PlayerFieldBytes); }
void Player::setPlayerFieldBytes(uint32_t bytes) { setField<uint32_t>(PlayerField::PlayerFieldBytes, bytes); }

uint8_t Player::getPlayerFieldBytesMiscFlag() const { return getField<uint8_t>(PlayerField::PlayerFieldBytesMiscFlags); }
void Player::setPlayerFieldBytesMiscFlag(uint8_t miscFlag) { setField<uint8_t>(PlayerField::PlayerFieldBytesMiscFlags, miscFlag); }
void Player::addPlayerFieldBytesMiscFlag(uint8_t miscFlag) { setPlayerFieldBytesMiscFlag(getPlayerFieldBytesMiscFlag() | miscFlag); }
void Player::removePlayerFieldBytesMiscFlag(uint8_t miscFlag) { setPlayerFieldBytesMiscFlag(getPlayerFieldBytesMiscFlag() & ~miscFlag); }

uint8_t Player::getEnabledActionBars() const { return getField<uint8_t>(PlayerField::PlayerFieldBytesEnabledActionBars); }
void Player::setEnabledActionBars(uint8_t actionBarId) { setField<uint8_t>(PlayerField::PlayerFieldBytesEnabledActionBars, actionBarId); }

uint32_t Player::getAmmoId() const { return getField<uint32_t>(PlayerField::AmmoId); }
void Player::setAmmoId(uint32_t id) { setField<uint32_t>(PlayerField::AmmoId, id); }

uint32_t Player::getBuybackPriceSlot(uint8_t slot) const { return getField<uint32_t>(PlayerField::FieldBuyBackPrice, slot); }
void Player::setBuybackPriceSlot(uint8_t slot, uint32_t price) { setField<uint32_t>(PlayerField::FieldBuyBackPrice, price, slot); }

uint32_t Player::getBuybackTimestampSlot(uint8_t slot) const { return getField<uint32_t>(PlayerField::FieldBuyBackTimestamp, slot); }
void Player::setBuybackTimestampSlot(uint8_t slot, uint32_t timestamp) { setField<uint32_t>(PlayerField::FieldBuyBackTimestamp, timestamp, slot); }

uint32_t Player::getFieldKills() const { return getField<uint32_t>(PlayerField::FieldKills); }
void Player::setFieldKills(uint32_t kills) { setField<uint32_t>(PlayerField::FieldKills, kills); }

uint32_t Player::getContributionToday() const { return getField<uint32_t>(PlayerField::FieldContributionToday); }
void Player::setContributionToday(uint32_t contribution) { setField<uint32_t>(PlayerField::FieldContributionToday, contribution); }

uint32_t Player::getContributionYesterday() const { return getField<uint32_t>(PlayerField::FieldContributionYesterday); }
void Player::setContributionYesterday(uint32_t contribution) { setField<uint32_t>(PlayerField::FieldContributionYesterday, contribution); }

uint32_t Player::getLifetimeHonorableKills() const { return getField<uint32_t>(PlayerField::FieldLifetimeHonorableKills); }
void Player::setLifetimeHonorableKills(uint32_t kills) { setField<uint32_t>(PlayerField::FieldLifetimeHonorableKills, kills); }

uint32_t Player::getPlayerFieldBytes2() const { return getField<uint32_t>(PlayerField::PlayerFieldBytes2); }
void Player::setPlayerFieldBytes2(uint32_t bytes) { setField<uint32_t>(PlayerField::PlayerFieldBytes2, bytes); }

uint8_t Player::getAuraVision() const { return getField<uint8_t>(PlayerField::PlayerFieldBytes2AuraVision); }
void Player::setAuraVision(uint8_t auraVision) { setField<uint8_t>(PlayerField::PlayerFieldBytes2AuraVision, auraVision); }
void Player::addAuraVision(uint8_t auraVision) { setAuraVision(getAuraVision() | auraVision); }
void Player::removeAuraVision(uint8_t auraVision) { setAuraVision(getAuraVision() & ~auraVision); }

uint32_t Player::getCombatRating(uint8_t combatRating) const { return getField<uint32_t>(PlayerField::FieldCombatRating, combatRating); }

void Player::setCombatRating(uint8_t combatRating, uint32_t value)
{
    if (combatRating >= getMaxPlayerCombatRatings())
        return;

    setField<uint32_t>(PlayerField::FieldCombatRating, value, combatRating);
}

void Player::modCombatRating(uint8_t combatRating, int32_t value) { setCombatRating(combatRating, getCombatRating(combatRating) + value); }

    // field_arena_team_info start
uint32_t Player::getArenaTeamId(uint8_t teamSlot) const { return getField<uint32_t>(PlayerField::FieldArenaTeamInfoTeamId, teamSlot); }
void Player::setArenaTeamId(uint8_t teamSlot, uint32_t teamId) { setField<uint32_t>(PlayerField::FieldArenaTeamInfoTeamId, teamId, teamSlot); }

uint32_t Player::getArenaTeamMemberRank(uint8_t teamSlot) const { return getField<uint32_t>(PlayerField::FieldArenaTeamInfoMemberRank, teamSlot); }
void Player::setArenaTeamMemberRank(uint8_t teamSlot, uint32_t rank) { setField<uint32_t>(PlayerField::FieldArenaTeamInfoMemberRank, rank, teamSlot); }
    // field_arena_team_info end

uint32_t Player::getHonorCurrency() const { return getField<uint32_t>(PlayerField::FieldHonorCurrency); }
void Player::setHonorCurrency(uint32_t amount) { setField<uint32_t>(PlayerField::FieldHonorCurrency, amount); }
void Player::modHonorCurrency(int32_t value) { setArenaCurrency(getArenaCurrency() + value); }

uint32_t Player::getArenaCurrency() const { return getField<uint32_t>(PlayerField::FieldArenaCurrency); }
void Player::setArenaCurrency(uint32_t amount) { setField<uint32_t>(PlayerField::FieldArenaCurrency, amount); }
void Player::modArenaCurrency(int32_t value) { setArenaCurrency(getArenaCurrency() + value); }

uint32_t Player::getNoReagentCost(uint8_t index) const { return getField<uint32_t>(PlayerField::NoReagentCost, index); }
void Player::setNoReagentCost(uint8_t index, uint32_t value) { setField<uint32_t>(PlayerField::NoReagentCost, value, index); }

uint32_t Player::getGlyphSlot(uint16_t slot) const { return getField<uint32_t>(PlayerField::FieldGlyphSlots, slot); }
void Player::setGlyphSlot(uint16_t slot, uint32_t glyph) { setField<uint32_t>(PlayerField::FieldGlyphSlots, glyph, slot); }

uint32_t Player::getGlyph(uint16_t slot) const { return getField<uint32_t>(PlayerField::FieldGlyphs, slot); }
void Player::setGlyph(uint16_t slot, uint32_t glyph) { setField<uint32_t>(PlayerField::FieldGlyphs, glyph, slot); }

uint32_t Player::getGlyphsEnabled() const { return getField<uint32_t>(PlayerField::GlyphsEnabled); }
void Player::setGlyphsEnabled(uint32_t glyphs) { setField<uint32_t>(PlayerField::GlyphsEnabled, glyphs); }

//////////////////////////////////////////////////////////////////////////////////////////
// Movement
void Player::resendSpeed()
{
    if (m_resendSpeed)
    {
        setSpeedRate(TYPE_RUN, getSpeedRate(TYPE_RUN, true), true);
        setSpeedRate(TYPE_FLY, getSpeedRate(TYPE_FLY, true), true);
        m_resendSpeed = false;
    }
}

bool Player::isMoving() const { return m_isMoving; }

uint32_t Player::getMountSpellId() const { return m_mountSpellId; }
void Player::setMountSpellId(uint32_t id) { m_mountSpellId = id; }

bool Player::isOnVehicle() const { return m_mountVehicleId ? true : false; }
uint32_t Player::getMountVehicleId() const { return m_mountVehicleId; }
void Player::setMountVehicleId(uint32_t id) { m_mountVehicleId = id; }

void Player::handleAuraInterruptForMovementFlags(MovementInfo const& movementInfo)
{
    uint32_t auraInterruptFlags = 0;
    if (movementInfo.hasMovementFlag(motionMovementFlags()))
        auraInterruptFlags |= AURA_INTERRUPT_ON_MOVEMENT;

    if (!(movementInfo.hasMovementFlag(MOVEFLAG_SWIMMING)) || movementInfo.hasMovementFlag(MOVEFLAG_FALLING))
        auraInterruptFlags |= AURA_INTERRUPT_ON_LEAVE_WATER;

    if (movementInfo.hasMovementFlag(MOVEFLAG_SWIMMING))
        auraInterruptFlags |= AURA_INTERRUPT_ON_ENTER_WATER;

    if ((movementInfo.hasMovementFlag(MOVEFLAG_TURNING_MASK)) || m_isTurning)
        auraInterruptFlags |= AURA_INTERRUPT_ON_TURNING;

    removeAllAurasByAuraInterruptFlag(auraInterruptFlags);
}

// Zyres: not used
//bool Player::isInCity() const
//{
//    if (const auto at = GetArea())
//    {
//        ::WDB::Structures::AreaTableEntry const* zt = nullptr;
//        if (at->zone)
//            zt = MapManagement::AreaManagement::AreaStorage::getAreaById(at->zone);
//
//        bool areaIsCity = at->flags & MapManagement::AreaManagement::AREA_CITY_AREA || at->flags & MapManagement::AreaManagement::AREA_CITY;
//        bool zoneIsCity = zt && (zt->flags & MapManagement::AreaManagement::AREA_CITY_AREA || zt->flags & MapManagement::AreaManagement::AREA_CITY);
//
//        return (areaIsCity || zoneIsCity);
//    }
//
//    return false;
//}

void Player::handleBreathing(MovementInfo const& movementInfo, WorldSession* session)
{
    if (!worldConfig.server.enableBreathing || m_cheats.hasFlyCheat || m_isWaterBreathingEnabled || !isAlive() || m_cheats.hasGodModeCheat)
    {
        if (m_underwaterState & UNDERWATERSTATE_SWIMMING)
            m_underwaterState &= ~UNDERWATERSTATE_SWIMMING;

        if (m_underwaterState & UNDERWATERSTATE_UNDERWATER)
        {
            m_underwaterState &= ~UNDERWATERSTATE_UNDERWATER;
            sendMirrorTimer(MIRROR_TYPE_BREATH, m_underwaterTime, m_underwaterMaxTime, -1);
        }

        if (session->m_bIsWLevelSet)
        {
            if (movementInfo.getPosition()->z + m_noseLevel > session->m_wLevel)
            {
                removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_LEAVE_WATER);
                session->m_bIsWLevelSet = false;
            }
        }

        return;
    }

    if (movementInfo.hasMovementFlag(MOVEFLAG_SWIMMING) && !(m_underwaterState & UNDERWATERSTATE_SWIMMING))
    {
        removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_ENTER_WATER);

        if (!session->m_bIsWLevelSet)
        {
            session->m_wLevel = movementInfo.getPosition()->z + m_noseLevel * 0.95f;
            session->m_bIsWLevelSet = true;
        }

        m_underwaterState |= UNDERWATERSTATE_SWIMMING;
    }

    if (!movementInfo.hasMovementFlag(MOVEFLAG_SWIMMING) && movementInfo.flags != MOVEFLAG_NONE && m_underwaterState & UNDERWATERSTATE_SWIMMING)
    {
        if (movementInfo.getPosition()->z + m_noseLevel > session->m_wLevel)
        {
            removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_LEAVE_WATER);
            session->m_bIsWLevelSet = false;

            m_underwaterState &= ~UNDERWATERSTATE_SWIMMING;
        }
    }

    if (m_underwaterState & UNDERWATERSTATE_SWIMMING && !(m_underwaterState & UNDERWATERSTATE_UNDERWATER))
    {
        if (movementInfo.getPosition()->z + m_noseLevel < session->m_wLevel)
        {
            m_underwaterState |= UNDERWATERSTATE_UNDERWATER;
            sendMirrorTimer(MIRROR_TYPE_BREATH, m_underwaterTime, m_underwaterMaxTime, -1);
        }
    }

    if (m_underwaterState & UNDERWATERSTATE_SWIMMING && m_underwaterState & UNDERWATERSTATE_UNDERWATER)
    {
        if (movementInfo.getPosition()->z + m_noseLevel > session->m_wLevel)
        {
            m_underwaterState &= ~UNDERWATERSTATE_UNDERWATER;
            sendMirrorTimer(MIRROR_TYPE_BREATH, m_underwaterTime, m_underwaterMaxTime, 10);
        }
    }

    if (!(m_underwaterState & UNDERWATERSTATE_SWIMMING) && m_underwaterState & UNDERWATERSTATE_UNDERWATER)
    {
        if (movementInfo.getPosition()->z + m_noseLevel > session->m_wLevel)
        {
            m_underwaterState &= ~UNDERWATERSTATE_UNDERWATER;
            sendMirrorTimer(MIRROR_TYPE_BREATH, m_underwaterTime, m_underwaterMaxTime, 10);
        }
    }
}

//\todo: find another solution for this
void Player::initialiseNoseLevel()
{
    // Set the height of the player
    switch (getRace())
    {
    case RACE_HUMAN:
        // female
        if (getGender())
            m_noseLevel = 1.72f;
        // male
        else
            m_noseLevel = 1.78f;
        break;
    case RACE_ORC:
        if (getGender())
            m_noseLevel = 1.82f;
        else
            m_noseLevel = 1.98f;
        break;
    case RACE_DWARF:
        if (getGender())
            m_noseLevel = 1.27f;
        else
            m_noseLevel = 1.4f;
        break;
    case RACE_NIGHTELF:
        if (getGender())
            m_noseLevel = 1.84f;
        else
            m_noseLevel = 2.13f;
        break;
    case RACE_UNDEAD:
        if (getGender())
            m_noseLevel = 1.61f;
        else
            m_noseLevel = 1.8f;
        break;
    case RACE_TAUREN:
        if (getGender())
            m_noseLevel = 2.48f;
        else
            m_noseLevel = 2.01f;
        break;
    case RACE_GNOME:
        if (getGender())
            m_noseLevel = 1.06f;
        else
            m_noseLevel = 1.04f;
        break;
    case RACE_GOBLIN:
        if (getGender())
            m_noseLevel = 1.06f;
        else
            m_noseLevel = 1.04f;
        break;
    case RACE_TROLL:
        if (getGender())
            m_noseLevel = 2.02f;
        else
            m_noseLevel = 1.93f;
        break;
        case RACE_BLOODELF:
        case RACE_SKYBORNE_ALLIANCE:
        case RACE_SKYBORNE_HORDE:
        if (getGender())
            m_noseLevel = 1.83f;
        else
            m_noseLevel = 1.93f;
        break;
    case RACE_DRAENEI:
        if (getGender())
            m_noseLevel = 2.09f;
        else
            m_noseLevel = 2.36f;
        break;
    case RACE_WORGEN:
        if (getGender())
            m_noseLevel = 1.72f;
        else
            m_noseLevel = 1.78f;
        break;
    }
}

void Player::handleKnockback(Object* object, float horizontal, float vertical)
{
    if (object == nullptr)
        object = this;

    float angle = calcRadAngle(object->GetPositionX(), object->GetPositionY(), GetPositionX(), GetPositionY());
    if (object == this)
        angle = (AscEmu::Math::PiF + GetOrientation());

    float sin = sinf(angle);
    float cos = cosf(angle);

    SmsgMoveKnockBack managedPacket(GetNewGUID(), Util::getMSTime(), cos, sin, horizontal, -vertical);
    getSession()->sendManagedPacket(managedPacket);

    m_blinked = true;
    speedCheatDelay(10000);
}

bool Player::teleport(const LocationVector& vec, WorldMap* map)
{
    // Map Partitioning: see safeTeleport()
    if (map && MapPartitioning::currentTask() != nullptr && IsInWorld() && getWorldMap() != nullptr)
    {
        WorldMap* current = getWorldMap();
        const WoWGuid guid = GetNewGUID();
        const uint32_t targetMapId = map->getBaseMap()->getMapId();
        const uint32_t targetInstanceId = map->getInstanceId();
        current->queueMapTask([current, guid, vec, targetMapId, targetInstanceId]()
        {
            if (Player* player = current->getPlayer(guid))
                player->safeTeleport(targetMapId, targetInstanceId, vec);
        });
        return true;
    }

    if (map)
    {
        resetPossessionBeforeRelocation();

        if (map->getPlayer(this->GetNewGUID()))
        {
            resetVisibilityBeforeRelocation();
            this->SetPosition(vec);
            refreshVisibilityAfterRelocation();
        }
        else
        {
            if (map->getBaseMap()->getMapId() == 530 && !this->getSession()->HasFlag(ACCOUNT_FLAG_XPACK_01))
                return false;

            if (map->getBaseMap()->getMapId() == 571 && !this->getSession()->HasFlag(ACCOUNT_FLAG_XPACK_02))
                return false;

            this->safeTeleport(map, vec);
        }

        return true;
    }

    return false;
}

void Player::eventTeleport(uint32_t mapId, LocationVector position, uint32_t instanceId)
{
    safeTeleport(mapId, instanceId, position);
}

bool Player::safeTeleport(uint32_t mapId, uint32_t instanceId, const LocationVector& vec)
{
    // Map Partitioning: a teleport takes the player out of the grids of the task that is
    // updating it (or the creature that casts on it), often out of the map: leaving a map
    // walks over all its creatures. The map thread does it at the start of its next pass.
    if (MapPartitioning::currentTask() != nullptr && IsInWorld() && getWorldMap() != nullptr)
    {
        WorldMap* current = getWorldMap();
        const WoWGuid guid = GetNewGUID();
        current->queueMapTask([current, guid, mapId, instanceId, vec]()
        {
            if (Player* player = current->getPlayer(guid))
                player->safeTeleport(mapId, instanceId, vec);
        });
        return true;
    }

    const bool changesWorld = mapId != m_mapId ||
        (instanceId && static_cast<uint32_t>(m_instanceId) != instanceId);

    if (changesWorld)
    {
        const EnterState denyReason = sMapMgr.canPlayerEnter(mapId, 0, this, false, instanceId);
        if (denyReason != CAN_ENTER)
        {
            sendMapTransferFailure(this, mapId, denyReason);
            return false;
        }

        WorldMap* targetMap = sMapMgr.createMap(mapId, this, instanceId);
        if (!targetMap)
        {
            sendMapTransferFailure(this, mapId, CANNOT_ENTER_INSTANCE_BIND_MISMATCH);
            return false;
        }

        if (targetMap->getBaseMap()->isInstanceMap() &&
            !targetMap->getBaseMap()->isBattlegroundOrArena())
        {
            if (const EnterState targetDenyReason = targetMap->cannotEnter(this))
            {
                sendMapTransferFailure(this, mapId, targetDenyReason);
                return false;
            }
        }

        instanceId = targetMap->getInstanceId();
    }

    if (const auto mapInfo = sMySQLStore.getWorldMapInfo(mapId))
    {
        if (mapInfo->flags & WMI_INSTANCE_XPACK_01 &&
            !m_session->HasFlag(ACCOUNT_FLAG_XPACK_01) &&
            !m_session->HasFlag(ACCOUNT_FLAG_XPACK_02))
        {
            sendChatMessage(CHAT_MSG_SYSTEM, LANG_UNIVERSAL, getSession()->localizedWorldSrv(SS_MUST_HAVE_BC));
            return false;
        }

        if (mapInfo->flags & WMI_INSTANCE_XPACK_02 &&
            !m_session->HasFlag(ACCOUNT_FLAG_XPACK_02))
        {
            sendChatMessage(CHAT_MSG_SYSTEM, LANG_UNIVERSAL, getSession()->localizedWorldSrv(SS_MUST_HAVE_WOTLK));
            return false;
        }
    }

    resetPossessionBeforeRelocation();

    if (m_aiInterfaceWaypoint != nullptr)
        m_aiInterfaceWaypoint->hideWayPoints(this);
    m_aiInterfaceWaypoint = nullptr;

    speedCheatDelay(10000);

    if (m_taxi->getCurrentTaxiPath())
    {
        sEventMgr.RemoveEvents(this, EVENT_PLAYER_TELEPORT);
        setMountDisplayId(0);
        removeUnitFlags(UNIT_FLAG_MOUNTED_TAXI);
        removeUnitFlags(UNIT_FLAG_LOCK_PLAYER);
        setSpeedRate(TYPE_RUN, getSpeedRate(TYPE_RUN, true), true);
    }

    if (obj_movement_info.transport_guid)
    {
        if (const auto transporter = sTransportHandler.getTransporter(obj_movement_info.transport_guid))
            transporter->RemovePassenger(this);
        else
            obj_movement_info.clearTransportData();
    }

    if (m_underwaterState & UNDERWATERSTATE_UNDERWATER)
        m_underwaterState &= ~UNDERWATERSTATE_UNDERWATER;

    // can only fly in outlands or northrend (northrend requires cold weather flying)
    if (m_flyingAura && ((m_mapId != 530) && (m_mapId != 571 || (!hasSpell(54197) && getDeathState() == ALIVE))))
    {
        removeAllAurasById(m_flyingAura);
        m_flyingAura = 0;
    }

    callExitVehicle();

    if (m_bg && m_bg->getWorldMap() && getWorldMap() &&
        getWorldMap()->getBaseMap()->getMapInfo()->mapid != mapId)
    {
        // the battleground must not start a second teleport inside this one
        m_bg->removePlayer(this, false, false);
    }

    if (!changesWorld && IsInWorld())
        resetVisibilityBeforeRelocation();

    if (changesWorld)
        setTeleportState(TeleportState::PENDING_ACK);

    _Relocate(mapId, vec, true, changesWorld, instanceId);

    speedCheatReset();

    if (!changesWorld)
    {
        refreshVisibilityAfterRelocation();
        forceZoneUpdate();
    }

    return true;
}

void Player::safeTeleport(WorldMap* mgr, const LocationVector& vec)
{
    if (!mgr)
        return;

    // Map Partitioning: see safeTeleport() above. The target is named by its ids, the map
    // itself could be gone by the next pass.
    if (MapPartitioning::currentTask() != nullptr && IsInWorld() && getWorldMap() != nullptr)
    {
        safeTeleport(mgr->getBaseMap()->getMapId(), mgr->getInstanceId(), vec);
        return;
    }

    // Use the already resolved map and keep transport data during the transfer.
    const uint32_t mapId = mgr->getBaseMap()->getMapId();
    const uint32_t instanceId = mgr->getInstanceId();

    const bool changesWorld = (mapId != m_mapId || instanceId != static_cast<uint32_t>(m_instanceId));

    if (mgr->getBaseMap()->isInstanceMap() &&
        !mgr->getBaseMap()->isBattlegroundOrArena())
    {
        if (const EnterState denyReason = mgr->cannotEnter(this))
        {
            sendMapTransferFailure(this, mapId, denyReason);
            return;
        }
    }

    if (const auto mapInfo = sMySQLStore.getWorldMapInfo(mapId))
    {
        if (mapInfo->flags & WMI_INSTANCE_XPACK_01 &&
            !m_session->HasFlag(ACCOUNT_FLAG_XPACK_01) &&
            !m_session->HasFlag(ACCOUNT_FLAG_XPACK_02))
        {
            sendChatMessage(CHAT_MSG_SYSTEM, LANG_UNIVERSAL, getSession()->localizedWorldSrv(SS_MUST_HAVE_BC));
            return;
        }

        if (mapInfo->flags & WMI_INSTANCE_XPACK_02 &&
            !m_session->HasFlag(ACCOUNT_FLAG_XPACK_02))
        {
            sendChatMessage(CHAT_MSG_SYSTEM, LANG_UNIVERSAL, getSession()->localizedWorldSrv(SS_MUST_HAVE_WOTLK));
            return;
        }
    }

    resetPossessionBeforeRelocation();
    speedCheatDelay(10000);

    // Can only fly in Outland or Northrend
    // (Northrend requires Cold Weather Flying while alive).
    if (m_flyingAura &&
        ((m_mapId != 530) &&
            (m_mapId != 571 || (!hasSpell(54197) && getDeathState() == ALIVE))))
    {
        removeAllAurasById(m_flyingAura);
        m_flyingAura = 0;
    }

    // Do not remove transport passengers here or their transport data is lost.
    leaveCurrentWorldMapForTransfer();

    resetMovementStateForTeleport();

    SetMapId(mapId);
    SetInstanceID(instanceId);
    setTransferStatus(TRANSFER_PENDING);
    setTeleportState(TeleportState::PENDING_ACK);
    m_sentTeleportPosition = vec;
    SetPosition(vec);

    // Transporters already sent their own transfer-pending packet.
    if (!GetTransport())
    {
        SmsgTransferPending managedPacket(mapId);
        getSession()->sendManagedPacket(managedPacket);
    }

    SmsgNewWorld managedPacket(mapId, vec);
    getSession()->sendManagedPacket(managedPacket);

    speedCheatReset();

    // Rebuild visibility only on same-map teleports; cross-world updates wait for WorldportAck
    if (!changesWorld)
    {
        refreshVisibilityAfterRelocation();
        forceZoneUpdate();
    }
}

void Player::setTransferStatus(uint8_t status) { m_transferStatus = status; }
uint8_t Player::getTransferStatus() const { return m_transferStatus; }
bool Player::isTransferPending() const { return getTransferStatus() == TRANSFER_PENDING; }

void Player::sendTeleportPacket(LocationVector position)
{
    MsgMoveTeleport managedPacket(GetNewGUID(), position, obj_movement_info);
    m_session->sendManagedPacket(managedPacket);

    LocationVector oldPos = LocationVector(GetPositionX(), GetPositionY(), GetPositionZ(), GetOrientation());

    SetPosition(position.x, position.y, position.z, position.o);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        SmsgMoveUpdateTeleport updateTeleport(GetNewGUID(), obj_movement_info);
        PacketBroadcast::sendToSet(*this, updateTeleport, false);
    }
}

void Player::sendTeleportAckPacket(LocationVector position)
{
    setTransferStatus(TRANSFER_PENDING);

    MsgMoveTeleportAck managedPacket(GetNewGUID(), position, obj_movement_info);
    m_session->sendManagedPacket(managedPacket);

    if (WoW::isServerExpansion(WoW::Expansion::_TBC))
        sendTeleportPacket(position);
}

void Player::onWorldPortAck()
{
    WDB::Structures::MapEntry const* mEntry = sMapStore.lookupEntry(GetMapId());
    //only resurrect if player is porting to a instance portal
    if (mEntry->isInstanceMap() && isDead())
        resurrect();

    if (mEntry->isInstanceMap())
    {
        // check if this instance has a reset time and send it to player if so
        InstanceDifficulty::Difficulties diff = getDifficulty(mEntry->isRaid());
        if (WDB::Structures::MapDifficulty const* mapDiff = getMapDifficultyData(mEntry->id, diff))
        {
            if (mapDiff->resetTime)
            {
                if (time_t timeReset = sInstanceMgr.getResetTimeFor(static_cast<uint16_t>(mEntry->id), diff))
                {
                    const auto now = Util::getTimeNow();

                    uint32_t timeleft = static_cast<uint32_t>(timeReset - now);
                    sendInstanceResetWarning(mEntry->id, diff, timeleft, true);
                }
            }
        }
    }

    speedCheatReset();
}

void Player::eventPortToGm(Player* gmPlayer)
{
    safeTeleport(gmPlayer->GetMapId(), gmPlayer->GetInstanceID(), gmPlayer->GetPosition());
}

void Player::indoorCheckUpdate(uint32_t time)
{
    if (worldConfig.terrainCollision.isCollisionEnabled)
    {
        if (time >= m_indoorCheckTimer)
        {
            if (!isOutdoors())
            {
                // this is duplicated check, but some mount auras comes w/o this flag set, maybe due to spellfixes.cpp line:663
                if (isMounted() && !m_taxi->getCurrentTaxiPath())
                    dismount();

                for (const auto& aur : getPositiveAuraRange())
                {
                    if (aur && aur->getSpellInfo()->getAttributes() & ATTRIBUTES_ONLY_OUTDOORS)
                        aur->removeAura();
                }
            }
            m_indoorCheckTimer = time + COLLISION_INDOOR_CHECK_INTERVAL;
        }
    }
}

time_t Player::getFallDisabledUntil() const { return m_fallDisabledUntil; }
void Player::setFallDisabledUntil(time_t time) { m_fallDisabledUntil = time; }

void Player::setMapEntryPoint(uint32_t mapId)
{
    if (isInstance(GetMapId()))
        return;

    if (MySQLStructure::MapInfo const* mapInfo = sMySQLStore.getWorldMapInfo(mapId))
        setBGEntryPoint(mapInfo->repopx, mapInfo->repopy, mapInfo->repopz, GetOrientation(), mapInfo->repopmapid, GetInstanceID());
    else
        setBGEntryPoint(0, 0, 0, 0, 0, 0);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Instance, Zone, Area, Phase

void Player::sendPhaseShift()
{
    if (!getSession())
        return;

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return;

    const uint32_t currentPhase = GetPhase();
    uint32_t phaseFlags = 0;

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        for (uint32_t i = 0; i < sPhaseStore.getNumRows(); ++i)
        {
            if (WDB::Structures::PhaseEntry const* phase = sPhaseStore.lookupEntry(i))
            {
                if (phase->PhaseShift == currentPhase)
                {
                    phaseFlags = phase->Flags;
                    break;
                }
            }
        }
    }

    SmsgPhaseShiftChange managedPacket(currentPhase, getGuid(), phaseFlags, GetMapId());
    getSession()->sendManagedPacket(managedPacket);
}

void Player::setPhase(uint8_t command, uint32_t newPhase)
{
    Unit::setPhase(command, newPhase);

    sendPhaseShift();

    getSummonInterface()->setPhase(command, newPhase);

    if (Unit* charm = getWorldMapUnit(getCharmGuid()))
        charm->setPhase(command, newPhase);
}

void Player::zoneUpdate(uint32_t zoneId)
{
    uint32_t oldzone = m_zoneId;
    if (m_zoneId != zoneId)
    {
        setZoneId(zoneId);
        removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_LEAVE_AREA);
    }

    if (m_playerInfo)
    {
        m_playerInfo->lastZone = zoneId;
        sHookInterface.OnZone(this, zoneId, oldzone);

        if (m_WorldMap && m_WorldMap->getScript())
            m_WorldMap->getScript()->OnZoneChange(this, zoneId, oldzone);

        auto at = GetArea();
        if (at && (at->team == AREAC_SANCTUARY || at->flags & AREA_FLAG_SANCTUARY))
        {
            Unit* pUnit = (getTargetGuid() == 0) ? nullptr : (m_WorldMap ? getWorldMapUnit(getTargetGuid()) : nullptr);
            if (pUnit && m_duelPlayer != pUnit)
            {
                eventAttackStop();
                smsg_AttackStop(pUnit);
            }

            if (isCastingSpell())
            {
                for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
                {
                    if (getCurrentSpell(CurrentSpellType(i)) != nullptr)
                    {
                        Unit* target = getCurrentSpell(CurrentSpellType(i))->getUnitTarget();
                        if (target != nullptr && target != m_duelPlayer && target != this)
                        {
                            interruptSpellWithSpellType(CurrentSpellType(i));
                        }
                    }
                }
            }
        }

        sendInitialWorldstates();

        updateChannels();
    }
    else
    {
        sLogger.failure("Player with invalid player_info tries to call Player::zoneUpdate()!");
        m_session->Disconnect();
    }
}

void Player::forceZoneUpdate()
{
    if (!m_WorldMap)
        return;

    if (auto areaTableEntry = this->GetArea())
    {
        if (areaTableEntry->zone && areaTableEntry->zone != m_zoneId)
            zoneUpdate(areaTableEntry->zone);

        sendInitialWorldstates();
    }
}

bool Player::hasAreaExplored(::WDB::Structures::AreaTableEntry const* areaTableEntry)
{
    if (areaTableEntry)
    {
        uint16_t offset = static_cast<uint16_t>(areaTableEntry->explore_flag / 32);

        uint32_t val = (uint32_t)(1 << (areaTableEntry->explore_flag % 32));
        uint32_t currFields = getExploredZone(offset);

        return (currFields & val) != 0;
    }

    return false;
}

bool Player::hasOverlayUncovered(uint32_t overlayId)
{
    if (auto overlay = sWorldMapOverlayStore.lookupEntry(overlayId))
    {
        if (overlay->areaID && hasAreaExplored(AreaStorage::getAreaById(overlay->areaID)))
            return true;

        if (overlay->areaID_2 && hasAreaExplored(AreaStorage::getAreaById(overlay->areaID_2)))
            return true;

        if (overlay->areaID_3 && hasAreaExplored(AreaStorage::getAreaById(overlay->areaID_3)))
            return true;

        if (overlay->areaID_4 && hasAreaExplored(AreaStorage::getAreaById(overlay->areaID_4)))
            return true;
    }

    return false;
}

void Player::eventExploration()
{
    if (isDead())
        return;

    if (!IsInWorld())
        return;

    if (m_position.x > visibility::Terrain::MaxX || m_position.x < visibility::Terrain::MinX || m_position.y > visibility::Terrain::MaxY || m_position.y < visibility::Terrain::MinY)
        return;

    if (auto areaTableEntry = this->GetArea())
    {
        uint16_t offset = static_cast<uint16_t>(areaTableEntry->explore_flag / 32);
        uint32_t val = (uint32_t)(1 << (areaTableEntry->explore_flag % 32));
        uint32_t currFields = getExploredZone(offset);

        if (areaTableEntry->id != m_areaId)
        {
            m_areaId = areaTableEntry->id;

            updatePvPArea();
            addGroupUpdateFlag(GROUP_UPDATE_FULL);

            if (getGroup())
                getGroup()->UpdateOutOfRangePlayer(this, true);
        }

        if (areaTableEntry->zone == 0 && m_zoneId != areaTableEntry->id)
            zoneUpdate(areaTableEntry->id);
        else if (areaTableEntry->zone != 0 && m_zoneId != areaTableEntry->zone)
            zoneUpdate(areaTableEntry->zone);


        if (areaTableEntry->zone != 0 && m_zoneId != areaTableEntry->zone)
            zoneUpdate(areaTableEntry->zone);

        bool rest_on = false;

        if (areaTableEntry->flags & MapManagement::AreaManagement::AREA_FLAG_CAPITAL)
        {
            // check faction
            if ((areaTableEntry->team == AREAC_ALLIANCE_TERRITORY && isTeamAlliance()) || (areaTableEntry->team == AREAC_HORDE_TERRITORY && isTeamHorde()))
                rest_on = true;
            else if (areaTableEntry->team != AREAC_ALLIANCE_TERRITORY && areaTableEntry->team != AREAC_HORDE_TERRITORY)
                rest_on = true;
        }
        else
        {
            //second AT check for subzones.
            if (areaTableEntry->zone)
            {
                auto at2 = AreaStorage::getAreaById(areaTableEntry->zone);
                if (at2 && (at2->flags & MapManagement::AreaManagement::AREA_FLAG_CAPITAL))
                {
                    if ((at2->team == AREAC_ALLIANCE_TERRITORY && isTeamAlliance()) || (at2->team == AREAC_HORDE_TERRITORY && isTeamHorde()))
                        rest_on = true;
                    else if (at2->team != AREAC_ALLIANCE_TERRITORY && at2->team != AREAC_HORDE_TERRITORY)
                        rest_on = true;
                }
            }
        }

        if (rest_on)
        {
            if (!m_isResting)
                applyPlayerRestState(true);
        }
        else
        {
            if (m_isResting)
                applyPlayerRestState(false);
        }

        if (!(currFields & val) && !m_taxi->getCurrentTaxiPath() && !obj_movement_info.transport_guid)
        {
            setExploredZone(offset, currFields | val);

            uint32_t explore_xp = areaTableEntry->area_level * 10;
            explore_xp *= Util::float2int32(worldConfig.getFloatRate(RATE_EXPLOREXP));

            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_EXPLORE_AREA, getAreaId());

            if (getLevel() < getMaxLevel() && explore_xp > 0)
            {
                sendExploreExperiencePacket(areaTableEntry->id, explore_xp);
                giveXp(explore_xp, 0, false);
            }
            else
            {
                sendExploreExperiencePacket(areaTableEntry->id, 0);
            }
        }
    }
}

void Player::ejectFromInstance()
{
    if (hasValidBGEntryPoint() && !isInstance(getBGEntryMapId()))
        if (safeTeleport(getBGEntryMapId(), getBGEntryInstanceId(), getBGEntryPosition()))
            return;

    safeTeleport(getBindMapId(), 0, getBindPosition());
}

bool Player::exitInstance()
{
    if (!hasValidBGEntryPoint())
        return false;

    return safeTeleport(getBGEntryMapId(), getBGEntryInstanceId(), getBGEntryPosition());
}

//////////////////////////////////////////////////////////////////////////////////////////
// Commands
void Player::disableSummoning(bool disable) { m_disableSummoning = disable; }
bool Player::isSummoningDisabled() const { return m_disableSummoning; }
void Player::disableAppearing(bool disable) { m_disableAppearing = disable; }
bool Player::isAppearingDisabled() const { return m_disableAppearing; }

bool Player::isBanned() const
{
    if (m_banned)
    {
        if (m_banned < 100 || static_cast<uint32_t>(UNIXTIME) < m_banned)
            return true;
    }
    return false;
}

void Player::setBanned(uint32_t timestamp /*= 4*/, std::string Reason /*= ""*/) { m_banned = timestamp; m_banreason = Reason; }
void Player::unsetBanned() { m_banned = 0; }
std::string Player::getBanReason() const { return m_banreason; }

GameObject* Player::getSelectedGo() const
{
    if (m_GMSelectedGO)
        return getWorldMapGameObject(m_GMSelectedGO);

    return nullptr;
}

void Player::setSelectedGo(uint64_t guid) { m_GMSelectedGO = guid; }

void Player::kickFromServer(uint32_t delay)
{
    if (delay)
    {
        m_kickDelay = delay;
        sEventMgr.AddEvent(this, &Player::eventKickFromServer, EVENT_PLAYER_KICK, 1000, 0, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
    }
    else
    {
        m_kickDelay = 0;
        eventKickFromServer();
    }
}

void Player::eventKickFromServer()
{
    if (m_kickDelay)
    {
        if (m_kickDelay < 1500)
            m_kickDelay = 0;
        else
            m_kickDelay -= 1000;

        getSession()->systemMessage("You will be removed from the server in {} seconds.", m_kickDelay / 1000);
    }
    else
    {
        sEventMgr.RemoveEvents(this, EVENT_PLAYER_KICK);
        getSession()->LogoutPlayer(true);
    }
}

void Player::sendSummonRequest(uint32_t requesterId, uint32_t zoneId, uint32_t mapId, uint32_t instanceId, const LocationVector& position)
{
    m_summonData.instanceId = instanceId;
    m_summonData.position = position;
    m_summonData.summonerId = requesterId;
    m_summonData.mapId = mapId;

    SmsgSummonRequest managedPacket(requesterId, zoneId, 120000);
    getSession()->sendManagedPacket(managedPacket);
}

void Player::setAFKReason(std::string reason) { afkReason = reason; }
std::string Player::getAFKReason() const { return afkReason; }

void Player::addToGMTargetList(uint32_t guid)
{
    std::lock_guard<std::mutex> guard(m_lockGMTargetList);
    m_gmPlayerTargetList.push_back(guid);
}

void Player::removeFromGMTargetList(uint32_t guid)
{
    std::lock_guard<std::mutex> guard(m_lockGMTargetList);
    m_gmPlayerTargetList.erase(std::remove(m_gmPlayerTargetList.begin(), m_gmPlayerTargetList.end(), guid), m_gmPlayerTargetList.end());
}

bool Player::isOnGMTargetList(uint32_t guid) const
{
    std::lock_guard<std::mutex> guard(m_lockGMTargetList);
    if (std::find(m_gmPlayerTargetList.begin(), m_gmPlayerTargetList.end(), guid) != m_gmPlayerTargetList.end())
        return true;

    return false;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Basic
bool Player::create(CharCreate& charCreateContent)
{
    m_name = charCreateContent.name;
    AscEmu::Util::Strings::capitalize(m_name);
    m_surname = charCreateContent.surname;
    AscEmu::Util::Strings::capitalize(m_surname);

    //\todo: Zyres: we already have a method to check if the race/class combination is valid (somewhere in the char list generation).
    m_playerCreateInfo = sMySQLStore.getPlayerCreateInfo(charCreateContent._race, charCreateContent._class);
    if (m_playerCreateInfo == nullptr)
    {
        m_session->Disconnect();
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && charCreateContent._class == DEATHKNIGHT)
            sLogger.failure("Account Name: {} tried to create a deathknight, however your playercreateinfo table does not support this class, please update your database.", m_session->GetAccountName());
        else
            sLogger.failure("Account Name: {} tried to create an invalid character with race {} and class {}, if this is intended please update your playercreateinfo table inside your database.", m_session->GetAccountName(), charCreateContent._race, charCreateContent._class);
        return false;
    }

    // check that the account creates only new ones with available races, if we're making some
    const bool raceLocked = WoW::isServerExpansion(WoW::Expansion::_Vanilla)
        ? charCreateContent._race >= RACE_TROLL
        : charCreateContent._race >= RACE_BLOODELF && !(m_session->_accountFlags & ACCOUNT_FLAG_XPACK_01);
    if (raceLocked)
    {
        sLogger.failure("Account {} tried to create race {}, but Account flag is {}!", m_session->GetAccountName(), charCreateContent._race, m_session->_accountFlags);
        m_session->Disconnect();
        return false;
    }

    // check that the account can create deathknights, if we're making one
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && (charCreateContent._class == DEATHKNIGHT && !(m_session->_accountFlags & ACCOUNT_FLAG_XPACK_02)))
    {
        sLogger.failure("Account {} tried to create a DeathKnight, but Account flag is {}!", m_session->GetAccountName(), m_session->_accountFlags);
        m_session->Disconnect();
        return false;
    }

    m_mapId = m_playerCreateInfo->mapId;
    setZoneId(m_playerCreateInfo->zoneId);
    m_position.changeCoords({ m_playerCreateInfo->positionX, m_playerCreateInfo->positionY, m_playerCreateInfo->positionZ, m_playerCreateInfo->orientation });

    setBindPoint(m_playerCreateInfo->positionX, m_playerCreateInfo->positionY, m_playerCreateInfo->positionZ, m_playerCreateInfo->orientation, m_playerCreateInfo->mapId, m_playerCreateInfo->zoneId);
    m_isResting = 0;
    m_restAmount = 0;
    m_restState = 0;

    // set race dbc
    m_dbcRace = sChrRacesStore.lookupEntry(charCreateContent._race);
    m_dbcClass = sChrClassesStore.lookupEntry(charCreateContent._class);
    if (!m_dbcRace || !m_dbcClass)
    {
        // information not found
        sCheatLog.writefromsession(m_session, "Attempted character creation with invalid data. Race: {}, Class: {}. PlayerCreateInfo not found in DBC.", charCreateContent._race, charCreateContent._class);
        m_session->Disconnect();
        return false;
    }

    if (m_dbcRace->teamId == 7)
        m_team = 0;
    else
        m_team = 1;

    // Automatically add the race's taxi hub to the character's taximask at creation time (1 << (taxi_node_id-1))
    // this is defined in table playercreateinfo, field taximask
    //memcpy(m_taxiMask, m_playerCreateInfo->taximask, sizeof(m_taxiMask));

    if (auto playerClassLevelStats = sMySQLStore.getPlayerClassLevelStats(1, charCreateContent._class))
    {
        setMaxHealth(playerClassLevelStats->health);
        setMaxPower(POWER_TYPE_MANA, playerClassLevelStats->mana);     // the new character starts with full mana
    }
    else
        sLogger.failure("No class levelstats found!");

    if (const auto raceEntry = sChrRacesStore.lookupEntry(charCreateContent._race))
        setFaction(raceEntry->factionId);
    else
        setFaction(0);

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) || charCreateContent._class != DEATHKNIGHT || worldConfig.player.playerStartingLevel > 55)
    {
        setLevel(worldConfig.player.playerStartingLevel);
    }
    else
    {
        setLevel(55);
    }

    setRace(charCreateContent._race);
    setClass(charCreateContent._class);
    setGender(charCreateContent.gender);

    initialiseNoseLevel();
    setInitialDisplayIds(charCreateContent.gender, charCreateContent._race);

    eventModelChange();

    // PLAYER_BYTES
    setSkinColor(charCreateContent.skin);
    setFace(charCreateContent.face);
    setHairStyle(charCreateContent.hairStyle);
    setHairColor(charCreateContent.hairColor);

    // PLAYER_BYTES_2
    setPlayerBytes2(0);
    setFacialFeatures(charCreateContent.facialHair);
    setRestState(RESTSTATE_NORMAL);

    // PLAYER_BYTES_3
    setPlayerBytes3(0);
    setPlayerGender(charCreateContent.gender);

    addPlayerFieldBytesMiscFlag(PLAYER_MISC_FLAG_SHOW_RELEASE_TIME);

    // Gold Starting Amount
    setCoinage(worldConfig.player.startGoldAmount);

    // Default value is -1
    setWatchedFaction(std::numeric_limits<uint32_t>::max());

    // Profession points
    setFreePrimaryProfessionPoints(worldConfig.player.maxProfessions);

    m_stableSlotCount = 0;

    m_firstLogin = true;

    // add dbc items
    if (const auto charStartOutfitEntry = getStartOutfitByRaceClass(charCreateContent._race, charCreateContent._class, charCreateContent.gender))
    {
        for (int32_t const rawItemId : charStartOutfitEntry->itemId)
        {
            if (rawItemId <= 0)
                continue;

            auto const itemId = static_cast<uint32_t>(rawItemId);

            const auto itemProperties = sMySQLStore.getItemProperties(itemId);
            if (!itemProperties)
            {
                sLogger.debug("StartOutfit - Item with entry {} not in item_properties table but in CharStartOutfit.dbc!", itemId);
                continue;
            }

            auto item = sObjectMgr.createItem(itemId, this);
            if (item)
            {
                item->setStackCount(1);

                int8_t itemSlot = 0;

                //shitty db lets check for dbc/db2 values
                if (itemProperties->InventoryType == 0)
                {
                    if (const auto itemDB2Properties = sItemStore.lookupEntry(itemId))
                        itemSlot = getItemInterface()->GetItemSlotByType(itemDB2Properties->inventoryType);
                }
                else
                {
                    itemSlot = getItemInterface()->GetItemSlotByType(itemProperties);
                }

                //use safeadd only for equipmentset items... all other items will go to a free bag slot.
                if (itemSlot < INVENTORY_SLOT_BAG_END && (itemProperties->Class == ITEM_CLASS_ARMOR || itemProperties->Class == ITEM_CLASS_WEAPON || itemProperties->Class == ITEM_CLASS_CONTAINER || itemProperties->Class == ITEM_CLASS_QUIVER))
                {
                    const auto [addResult, _] = getItemInterface()->SafeAddItem(std::move(item), INVENTORY_SLOT_NOT_SET, itemSlot);
                    if (!addResult)
                    {
                        sLogger.debug("StartOutfit - Item with entry {} can not be added safe to slot {}!", itemId, static_cast<uint32_t>(itemSlot));
                    }
                }
                else
                {
                    item->setStackCount(itemProperties->MaxCount);
                    const auto [addResult, _] = getItemInterface()->AddItemToFreeSlot(std::move(item));
                    if (!addResult)
                    {
                        sLogger.debug("StartOutfit - Item with entry {} can not be added to a free slot!", itemId);
                    }
                }
            }
        }
    }

    for (std::list<CreateInfo_ItemStruct>::const_iterator is = m_playerCreateInfo->items.begin(); is != m_playerCreateInfo->items.end(); ++is)
    {
        if ((*is).id != 0)
        {
            auto item = sObjectMgr.createItem((*is).id, this);
            if (item)
            {
                item->setStackCount((*is).amount);
                if ((*is).slot < INVENTORY_SLOT_BAG_END)
                {
                    getItemInterface()->SafeAddItem(std::move(item), INVENTORY_SLOT_NOT_SET, (*is).slot);
                }
                else
                {
                    getItemInterface()->AddItemToFreeSlot(std::move(item));
                }
            }
        }
    }

    sHookInterface.OnCharacterCreate(this);
    m_loadHealth = getMaxHealth();
    m_loadMana = getMaxPower(POWER_TYPE_MANA);
    return true;
}

WDB::Structures::ChrRacesEntry const* Player::getDbcRaceEntry() { return m_dbcRace; };
WDB::Structures::ChrClassesEntry const* Player::getDbcClassEntry() { return m_dbcClass; };

utf8_string Player::getName() const { return m_name; }
std::string Player::getLogName() const
{
    if (m_session != nullptr && m_session->getClientProtocol().isForever() && !m_surname.empty())
        return m_name + " " + m_surname;

    return m_name;
}
void Player::setName(utf8_string name) { m_name = name; }
utf8_string Player::getSurname() const { return m_surname; }
void Player::setSurname(std::string surname) { m_surname = surname; }

const DeclinedNamesArray& Player::getDeclinedNames() const { return m_declinedNames; }
const DeclinedNamesArray& Player::getDeclinedSurnames() const { return m_declinedSurnames; }

void Player::saveDeclinedNames(DeclinedNamesArray const& declinedNames, DeclinedNamesArray const& declinedSurnames)
{
    m_declinedNames = declinedNames;
    m_declinedSurnames = declinedSurnames;

    const bool hasDeclinedNames = std::any_of(m_declinedNames.begin(), m_declinedNames.end(),
        [](const std::string& name) { return !name.empty(); });
    const bool hasDeclinedSurnames = std::any_of(m_declinedSurnames.begin(), m_declinedSurnames.end(),
        [](const std::string& surname) { return !surname.empty(); });
    if (!hasDeclinedNames && !hasDeclinedSurnames)
    {
        CharacterDatabase.waitExecute("DELETE FROM character_declinedname WHERE guid = %u", getGuidLow());
        return;
    }

    std::array<std::string, MAX_DECLINED_NAME_CASES> escapedNames;
    std::array<std::string, MAX_DECLINED_NAME_CASES> escapedSurnames;
    for (size_t i = 0; i < MAX_DECLINED_NAME_CASES; ++i)
    {
        escapedNames[i] = CharacterDatabase.escapeString(m_declinedNames[i]);
        escapedSurnames[i] = CharacterDatabase.escapeString(m_declinedSurnames[i]);
    }

    CharacterDatabase.waitExecute(
        "REPLACE INTO character_declinedname (guid, genitive, dative, accusative, instrumental, prepositional, "
        "genitive_surname, dative_surname, accusative_surname, instrumental_surname, prepositional_surname) "
        "VALUES (%u, '%s', '%s', '%s', '%s', '%s', '%s', '%s', '%s', '%s', '%s')",
        getGuidLow(), escapedNames[0].c_str(), escapedNames[1].c_str(), escapedNames[2].c_str(),
        escapedNames[3].c_str(), escapedNames[4].c_str(), escapedSurnames[0].c_str(), escapedSurnames[1].c_str(),
        escapedSurnames[2].c_str(), escapedSurnames[3].c_str(), escapedSurnames[4].c_str());
}

uint32_t Player::getLoginFlag() const { return m_loginFlag; }
void Player::setLoginFlag(uint32_t flag) { m_loginFlag = flag; }

void Player::setInitialDisplayIds(uint8_t gender, uint8_t race)
{
    if (const auto raceEntry = sChrRacesStore.lookupEntry(race))
    {
        switch (gender)
        {
            case GENDER_MALE:
                setDisplayId(raceEntry->modelMale);
                setNativeDisplayId(raceEntry->modelMale);
                break;
            case GENDER_FEMALE:
                setDisplayId(raceEntry->modelFemale);
                setNativeDisplayId(raceEntry->modelFemale);
                break;
            default:
                sLogger.failure("Gender {} is not valid for Player charecters!", gender);
        }
    }
    else
    {
        sLogger.failure("Race {} is not supported by this AEVersion ({})", race, getAEVersion());
    }
}

void Player::applyLevelInfo(uint32_t newLevel)
{
    const auto previousLevel = getLevel();

    if (!m_firstLogin)
    {
        const auto previousLevelInfo = m_levelInfo;

        m_levelInfo = sObjectMgr.getLevelInfo(getRace(), getClass(), newLevel);
        if (m_levelInfo == nullptr)
            return;

        if (isDead())
            resurrect();

        setLevel(newLevel);

        setBaseHealth(m_levelInfo->HP);
        setBaseMana(m_levelInfo->Mana);

        for (uint8_t i = 0; i < STAT_COUNT; ++i)
        {
            m_baseStats[i] = m_levelInfo->Stat[i];
            calcStat(i);
        }

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        {
            for (uint8_t i = 0; i < INVENTORY_SLOT_BAG_END; ++i)
                if (Item* pItem = getItemInterface()->GetInventoryItem(i))
                    applyItemMods(pItem, i, true, false, true);
        }
        updateStats();

        setHealth(getMaxHealth());

        setPower(POWER_TYPE_MANA, getMaxPower(POWER_TYPE_MANA));
        setPower(POWER_TYPE_FOCUS, getMaxPower(POWER_TYPE_FOCUS));
        setPower(POWER_TYPE_ENERGY, getMaxPower(POWER_TYPE_ENERGY));
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
            setPower(POWER_TYPE_RUNES, getMaxPower(POWER_TYPE_RUNES));

        sendLevelupInfoPacket(
            newLevel,
            m_levelInfo->HP - previousLevelInfo->HP,
            m_levelInfo->Mana - previousLevelInfo->Mana,
            m_levelInfo->Stat[STAT_STRENGTH] - previousLevelInfo->Stat[STAT_STRENGTH],
            m_levelInfo->Stat[STAT_AGILITY] - previousLevelInfo->Stat[STAT_AGILITY],
            m_levelInfo->Stat[STAT_STAMINA] - previousLevelInfo->Stat[STAT_STAMINA],
            m_levelInfo->Stat[STAT_INTELLECT] - previousLevelInfo->Stat[STAT_INTELLECT],
            m_levelInfo->Stat[STAT_SPIRIT] - previousLevelInfo->Stat[STAT_SPIRIT]);
    }

    // Classic does not have any level dependant flight paths
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        initTaxiNodesForLevel();

    updateSkillMaximumValues();

    if (newLevel > previousLevel || m_firstLogin)
        setInitialTalentPoints();
    else if (newLevel != previousLevel)
        resetAllTalents();

    m_playerInfo->lastLevel = previousLevel;

    updateGlyphs();
    updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_LEVEL);
    startAchievementCriteria(Achievements::StartReachLevel, getLevel());

    if (m_firstLogin)
        sHookInterface.OnFirstEnterWorld(this);
    else
        sHookInterface.OnPostLevelUp(this);

    if (getClass() == WARLOCK)
    {
        const auto pet = getPet();
        if (pet != nullptr && pet->IsInWorld() && pet->isAlive())
        {
            pet->setLevel(newLevel);
            pet->applyStatsForLevel();
            pet->updateSpellList();
        }
    }

    sendTalentsInfo();

    m_playedTime[0] = 0;

    // creatures with a level range show the new level at once
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Legion) && IsInWorld() && newLevel != previousLevel)
    {
        const uint32_t levelIndex = Version::layouts().unit.index(UnitField::Level);
        for (const auto& inRangeObject : getInRangeObjectsSet())
            if (auto* creature = inRangeObject != nullptr ? inRangeObject->ToCreature() : nullptr; CreatureLevelTuning::isScaling(creature))
                creature->forceBuildUpdateValueForField(levelIndex, this);
    }
}

bool Player::isClassMage() const { return false; }
bool Player::isClassDeathKnight() const { return false; }
bool Player::isClassPriest() const { return false; }
bool Player::isClassRogue() const { return false; }
bool Player::isClassShaman() const { return false; }
bool Player::isClassHunter() const { return false; }
bool Player::isClassWarlock() const { return false; }
bool Player::isClassWarrior() const { return false; }
bool Player::isClassPaladin() const { return false; }
bool Player::isClassMonk() const { return false; }
bool Player::isClassDruid() const { return false; }

PlayerTeam Player::getTeam() const { return m_team == TEAM_ALLIANCE ? TEAM_ALLIANCE : TEAM_HORDE; }
PlayerTeam Player::getBgTeam() const { return m_bgTeam == TEAM_ALLIANCE ? TEAM_ALLIANCE : TEAM_HORDE; }
void Player::setTeam(uint32_t team) { m_team = team; m_bgTeam = team; }
void Player::setBgTeam(uint32_t team) { m_bgTeam = team; }

uint32_t Player::getInitialTeam() const { return m_dbcRace->teamId == 7 ? TEAM_ALLIANCE : TEAM_HORDE; }

void Player::resetTeam()
{
    m_team = m_dbcRace->teamId == 7 ? TEAM_ALLIANCE : TEAM_HORDE;
    m_bgTeam = m_team;
}

bool Player::isTeamHorde() const { return getTeam() == TEAM_HORDE; }
bool Player::isTeamAlliance() const { return getTeam() == TEAM_ALLIANCE; }

Unit* Player::getUnitOwner()
{
    if (getCharmedByGuid() != 0)
        return getWorldMapUnit(getCharmedByGuid());

    return nullptr;
}

Unit const* Player::getUnitOwner() const
{
    if (getCharmedByGuid() != 0)
        return getWorldMapUnit(getCharmedByGuid());

    return nullptr;
}

Unit* Player::getUnitOwnerOrSelf()
{
    if (auto* const unitOwner = getUnitOwner())
        return unitOwner;

    return this;
}

Unit const* Player::getUnitOwnerOrSelf() const
{
    if (auto* const unitOwner = getUnitOwner())
        return unitOwner;

    return this;
}

Player* Player::getPlayerOwner()
{
    if (getCharmedByGuid() != 0)
        return getWorldMapPlayer(getCharmedByGuid());

    return nullptr;
}

Player const* Player::getPlayerOwner() const
{
    if (getCharmedByGuid() != 0)
        return getWorldMapPlayer(getCharmedByGuid());

    return nullptr;
}

Player* Player::getPlayerOwnerOrSelf()
{
    if (auto* const plrOwner = getPlayerOwner())
        return plrOwner;

    return this;
}

Player const* Player::getPlayerOwnerOrSelf() const
{
    if (auto* const plrOwner = getPlayerOwner())
        return plrOwner;

    return this;
}

void Player::toggleAfk()
{
    if (hasPlayerFlags(PLAYER_FLAG_AFK))
    {
        removePlayerFlags(PLAYER_FLAG_AFK);
        if (worldConfig.getKickAFKPlayerTime())
            sEventMgr.RemoveEvents(this, EVENT_PLAYER_SOFT_DISCONNECT);
    }
    else
    {
        addPlayerFlags(PLAYER_FLAG_AFK);

        if (m_bg)
            m_bg->removePlayer(this, false);

        if (worldConfig.getKickAFKPlayerTime())
            sEventMgr.AddEvent(this, &Player::softDisconnect, EVENT_PLAYER_SOFT_DISCONNECT,
                worldConfig.getKickAFKPlayerTime(), 1, 0);
    }
}

void Player::toggleDnd()
{
    if (hasPlayerFlags(PLAYER_FLAG_DND))
        removePlayerFlags(PLAYER_FLAG_DND);
    else
        addPlayerFlags(PLAYER_FLAG_DND);
}

uint32_t* Player::getPlayedTime() { return m_playedTime; }

CachedCharacterInfo* Player::getPlayerInfo() const { return m_playerInfo; }

void Player::changeLooks(uint64_t guid, uint8_t gender, uint8_t skin, uint8_t face, uint8_t hairStyle, uint8_t hairColor, uint8_t facialHair)
{
    auto result = CharacterDatabase.query("SELECT bytes2 FROM `characters` WHERE guid = '%u'", static_cast<uint32_t>(guid));
    if (!result)
        return;

    Field* fields = result->fetch();

    uint32_t player_bytes2 = fields[0].asUint32();
    player_bytes2 &= ~0xFF;
    player_bytes2 |= facialHair;

    CharacterDatabase.execute("UPDATE `characters` SET gender = '%u', bytes = '%u', bytes2 = '%u' WHERE guid = '%u'", gender, skin | (face << 8) | (hairStyle << 16) | (hairColor << 24), player_bytes2, (uint32_t)guid);
}

void Player::changeLanguage(uint64_t guid, uint8_t race)
{
    const auto getSpellIdForLanguage = [](uint16_t skillId) -> uint32_t
    {
        switch (skillId)
        {
            case SKILL_LANG_COMMON:
                return 668;
            case SKILL_LANG_ORCISH:
                return 669;
            case SKILL_LANG_TAURAHE:
                return 670;
            case SKILL_LANG_DARNASSIAN:
                return 671;
            case SKILL_LANG_DWARVEN:
                return 672;
            case SKILL_LANG_THALASSIAN:
                return 813;
            case SKILL_LANG_DRACONIC:
                return 814;
            case SKILL_LANG_DEMON_TONGUE:
                return 815;
            case SKILL_LANG_TITAN:
                return 816;
            case SKILL_LANG_OLD_TONGUE:
                return 817;
            case SKILL_LANG_GNOMISH:
                return 7340;
            case SKILL_LANG_TROLL:
                return 7341;
            case SKILL_LANG_GUTTERSPEAK:
                return 17737;
            case SKILL_LANG_DRAENEI:
                return 29932;
            case SKILL_LANG_GOBLIN:
                return 69269;
            case SKILL_LANG_GILNEAN:
                return 69270;
            case SKILL_LANG_PANDAREN_NEUTRAL:
                return 108127;
            case SKILL_LANG_PANDAREN_ALLIANCE:
                return 108130;
            case SKILL_LANG_PANDAREN_HORDE:
                return 108131;
        }

        return 0;
    };

    std::vector<uint32_t> languageSpellIds =
    {
        getSpellIdForLanguage(SKILL_LANG_ORCISH),
        getSpellIdForLanguage(SKILL_LANG_TAURAHE),
        getSpellIdForLanguage(SKILL_LANG_TROLL),
        getSpellIdForLanguage(SKILL_LANG_GUTTERSPEAK),
        getSpellIdForLanguage(SKILL_LANG_THALASSIAN),
        getSpellIdForLanguage(SKILL_LANG_COMMON),
        getSpellIdForLanguage(SKILL_LANG_DARNASSIAN),
        getSpellIdForLanguage(SKILL_LANG_DWARVEN),
        getSpellIdForLanguage(SKILL_LANG_GNOMISH),
    };

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        languageSpellIds.push_back(getSpellIdForLanguage(SKILL_LANG_DRAENEI));

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        languageSpellIds.push_back(getSpellIdForLanguage(SKILL_LANG_GILNEAN));
        languageSpellIds.push_back(getSpellIdForLanguage(SKILL_LANG_GOBLIN));
    }

    std::ostringstream spellIdList;
    for (size_t i = 0; i < languageSpellIds.size(); ++i)
    {
        if (i != 0)
            spellIdList << ", ";

        spellIdList << languageSpellIds[i];
    }

    CharacterDatabase.execute("DELETE FROM `playerspells` WHERE GUID = '%u' AND SpellID IN (%s);", static_cast<uint32_t>(guid), spellIdList.str().c_str());

    switch (race)
    {
        case RACE_DWARF:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_COMMON));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_DWARVEN));
            break;
        case RACE_DRAENEI:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_COMMON));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_DRAENEI));
            break;
        case RACE_GNOME:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_COMMON));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_GNOMISH));
            break;
        case RACE_NIGHTELF:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_COMMON));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_DARNASSIAN));
            break;
        case RACE_UNDEAD:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_ORCISH));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_GUTTERSPEAK));
            break;
        case RACE_TAUREN:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_ORCISH));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_TAURAHE));
            break;
        case RACE_TROLL:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_ORCISH));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_TROLL));
            break;
        case RACE_BLOODELF:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_ORCISH));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_THALASSIAN));
            break;
        case RACE_WORGEN:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_COMMON));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_GILNEAN));
            break;
        case RACE_GOBLIN:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_ORCISH));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_GOBLIN));
            break;
        case RACE_PANDAREN_NEUTRAL:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_COMMON));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_ORCISH));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_PANDAREN_NEUTRAL));
            break;
        case RACE_PANDAREN_ALLIANCE:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_COMMON));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_PANDAREN_ALLIANCE));
            break;
        case RACE_PANDAREN_HORDE:
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_ORCISH));
            CharacterDatabase.execute("INSERT INTO `playerspells` (GUID, SpellID) VALUES ('%u', '%u')", static_cast<uint32_t>(guid), getSpellIdForLanguage(SKILL_LANG_PANDAREN_HORDE));
            break;
    }
}

void Player::sendInitialLogonPackets()
{
    sLogger.debug("Player {} gets prepared for login.", getLogName());

    SmsgBindPointUpdate bindPointPacket(getBindPosition(), getBindMapId(), getBindZoneId());
    m_session->sendManagedPacket(bindPointPacket);

    std::vector<uint32_t> tutorials;
    for (auto tutorial : m_tutorials)
        tutorials.push_back(tutorial);

    SmsgTutorialFlags tutorialPacket(tutorials);
    m_session->sendManagedPacket(tutorialPacket);

    sendTalentsInfo();

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        SmsgWorldServerInfo worldServerInfoPacket;
        getSession()->sendManagedPacket(worldServerInfoPacket);
    }

    sendSmsgInitialSpells();

    SmsgSendUnlearnSpells unlearnPacket;
    m_session->sendManagedPacket(unlearnPacket);

    sendActionBars(0);

    sendSmsgInitialFactions();

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        SmsgLoadEquipmentSet equipmentSetPacket;
        getSession()->sendManagedPacket(equipmentSetPacket);
    }

    SmsgLoginSetTimeSpeed timeSpeedPacket(Util::getGameTime(), 0.0166666669777748f);
    m_session->sendManagedPacket(timeSpeedPacket);

    updateSpeed();

    SmsgUpdateWorldState worldStatePacket(0xC77, worldConfig.arena.arenaProgress, 0xF3D, worldConfig.arena.arenaSeason);
    m_session->sendManagedPacket(worldStatePacket);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        sendSmsgSetupCurrency();

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        SmsgSetActiveMover moverPacket(getGuid());
        getSession()->sendManagedPacket(moverPacket);
    }

    sLogger.info("WORLD: Sent initial logon packets for {}.", getLogName());
}

//////////////////////////////////////////////////////////////////////////////////////////
// Session & Packets
WorldSession* Player::getSession() const { return m_session; }
void Player::setSession(WorldSession* session) { m_session = session; }

void Player::removePendingPlayer()
{
    if (m_session)
    {
        uint8_t respons = E_CHAR_LOGIN_NO_CHARACTER;

        SmsgCharacterLoginFailed managedPacket(respons);
        m_session->sendManagedPacket(managedPacket);

        m_session->m_loggingInPlayer = nullptr;
    }

    m_isReadyToBeRemoved = true;
    delete this;
}

void Player::softDisconnect()
{
    sEventMgr.RemoveEvents(this, EVENT_PLAYER_SOFT_DISCONNECT);

    if (m_session)
        m_session->LogoutPlayer(true);
}

void Player::outPacket(uint16_t opcode, uint16_t length, const void* data)
{
    if (m_session)
        m_session->OutPacket(opcode, length, data);
}

void Player::sendPacket(WorldPacket* packet)
{
    if (m_session)
        m_session->SendPacket(packet);
}

void Player::sendManagedPacket(ManagedPacket& packet)
{
    if (m_session != nullptr)
        m_session->sendManagedPacket(packet);
}

void Player::outPacketToSet(uint16_t opcode, uint16_t length, const void* data, bool sendToSelf)
{
    if (!IsInWorld())
        return;

    if (sendToSelf)
        outPacket(opcode, length, data);

    thread_local std::vector<Player*> s_recipients;
    m_WorldMap->collectVisibilityRecipientsForObject(GetNewGUID(), s_recipients);

    for (Player* player : s_recipients)
    {
        if (!player || player == this || player->getSession() == nullptr)
            continue;

        if (m_isGmInvisible && !player->getSession()->hasPermissions())
            continue;

        player->outPacket(opcode, length, data);
    }
}

void Player::sendMessageToSet(WorldPacket* data, bool sendToSelf, bool sendToOwnTeam)
{
    if (!IsInWorld())
        return;

    if (sendToSelf)
        sendPacket(data);

    thread_local std::vector<Player*> s_recipients;
    m_WorldMap->collectVisibilityRecipientsForObject(GetNewGUID(), s_recipients);

    for (Player* player : s_recipients)
    {
        if (!player || player == this || player->getSession() == nullptr)
            continue;

        if (sendToOwnTeam && player->getTeam() != getTeam())
            continue;

        if (!player->isInSamePhase(this))
            continue;

        if (data->getOpcode() != SMSG_MESSAGECHAT)
        {
            if (m_isGmInvisible && !player->getSession()->hasPermissions())
                continue;

            player->sendPacket(data);
        }
        else if (!player->isIgnored(getGuidLow()))
        {
            player->sendPacket(data);
        }
    }
}

void Player::sendDelayedPacket(WorldPacket* data, bool deleteDataOnSend)
{
    if (data == nullptr)
        return;

    if (m_session)
        m_session->SendPacket(data);

    if (deleteDataOnSend)
        delete data;
}

bool Player::compressAndSendUpdateBuffer(uint32_t size, const uint8_t* update_buffer)
{
    uint32_t destsize = size + size / 10 + 16;
    int rate = worldConfig.getIntRate(INTRATE_COMPRESSION);
    if (size >= 40000 && rate < 6)
        rate = 6;

    // set up stream
    z_stream stream;
    stream.zalloc = nullptr;
    stream.zfree = nullptr;
    stream.opaque = nullptr;

    if (deflateInit(&stream, rate) != Z_OK)
    {
        sLogger.failure("deflateInit failed.");
        return false;
    }

    auto buffer = std::make_unique<uint8_t[]>(destsize);

    // set up stream pointers
    stream.next_out = (Bytef*)buffer.get() + 4;
    stream.avail_out = destsize;
    stream.next_in = (Bytef*)update_buffer;
    stream.avail_in = size;

    // call the actual process
    if (deflate(&stream, Z_NO_FLUSH) != Z_OK ||
        stream.avail_in != 0)
    {
        sLogger.failure("deflate failed.");
        return false;
    }

    // finish the deflate
    if (deflate(&stream, Z_FINISH) != Z_STREAM_END)
    {
        sLogger.failure("deflate failed: did not end stream");
        return false;
    }

    // finish up
    if (deflateEnd(&stream) != Z_OK)
    {
        sLogger.failure("deflateEnd failed.");
        return false;
    }

    // fill in the full size of the compressed stream
    *(uint32_t*)&buffer[0] = size;

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        m_session->OutPacket(SMSG_COMPRESSED_UPDATE_OBJECT, static_cast<uint16_t>(stream.total_out) + 4, buffer.get());
    else
        m_session->OutPacket(SMSG_UPDATE_OBJECT, static_cast<uint16_t>(stream.total_out) + 4, buffer.get());

    return true;
}

uint32_t Player::buildCreateUpdateBlockForPlayer(ByteBuffer* data, Player* target)
{
    uint32_t count = 0;
    if (target == this)
        count += getItemInterface()->m_CreateForPlayer(data);

    count += Unit::buildCreateUpdateBlockForPlayer(data, target);

    return count;
}

UpdateMask Player::m_visibleUpdateMask;

void Player::initVisibleUpdateBits()
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        Player::m_visibleUpdateMask.SetCount(Version::layouts().player.valueCount());

        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Guid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Guid) + 1);
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Data));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Data) + 1);
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::FieldType));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Entry));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::DynamicField));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::ScaleX));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::CharmGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::CharmGuid) + 1);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::SummonGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::SummonGuid) + 1);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::CharmedByGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::CharmedByGuid) + 1);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::TargetGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::TargetGuid) + 1);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ChannelObjectGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ChannelObjectGuid) + 1);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Health));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power1));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power2));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power3));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power4));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power5));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxHealth));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower1));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower2));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower3));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower4));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower5));

        // every value of the visible item slots, 6.x+ carries two per slot
        for (uint16_t i = 0; i < Version::fieldCount(UnitField::VirtualItemSlotDisplay); ++i)
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::VirtualItemSlotDisplay, i));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Level));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::FactionTemplate));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::FieldBytes0));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::UnitFlags));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::UnitFlags2));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::BaseAttackTime, 0));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::BaseAttackTime, 1));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::BoundingRadius));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::CombatReach));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::DisplayId));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::NativeDisplayId));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MountDisplayId));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::FieldBytes1));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::PetNumber));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::PetNameTimestamp));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ChannelObjectGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ChannelObjectGuid) + 1);
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ChannelSpell));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ModCastSpeed));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::NpcFlags));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::HoverHeight));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::PlayerFlags));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::PlayerBytes));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::PlayerBytes2));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::PlayerBytes3));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::GuildTimestamp));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::DuelTeam));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::DuelArbiter));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::DuelArbiter) + 1);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::GuildRank));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::GuildLevel));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::BaseMana));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::FieldBytes2));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::AuraState));

        for (uint16_t i = 0; i < EQUIPMENT_SLOT_END; ++i)
        {
            uint32_t offset = i * 2;

            Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::VisibleItems) + offset);
            Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::VisibleItems) + 1 + offset);
        }

        uint16_t questIdOffset = 15;
        for (uint32_t i = Version::layouts().player.index(PlayerField::Quests); i < Version::layouts().player.index(PlayerField::VisibleItems); i += questIdOffset)
            Player::m_visibleUpdateMask.SetBit(i);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::ChosenTitle));
    }
    else
    {
        Player::m_visibleUpdateMask.SetCount(Version::layouts().player.valueCount());
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Guid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Guid) + 1);
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Type));
        else
            Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::FieldType));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::Entry));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().object.index(ObjectField::ScaleX));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::SummonGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::SummonGuid) + 1);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::TargetGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::TargetGuid) + 1);

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Health));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power1));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power2));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power3));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power4));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power5));
        if (WoW::isServerExpansion(WoW::Expansion::_WotLK))
        {
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power6));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Power7));
        }

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxHealth));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower1));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower2));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower3));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower4));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower5));
        if (WoW::isServerExpansion(WoW::Expansion::_WotLK))
        {
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower6));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MaxPower7));
        }

        // every value of the visible item slots, 6.x+ carries two per slot
        for (uint16_t i = 0; i < Version::fieldCount(UnitField::VirtualItemSlotDisplay); ++i)
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::VirtualItemSlotDisplay, i));

        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        {
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::VirtualItemInfo, 0));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::VirtualItemInfo, 0) + 1);
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::VirtualItemInfo, 1));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::VirtualItemInfo, 1) + 1);
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::VirtualItemInfo, 2));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::VirtualItemInfo, 2) + 1);
        }

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::Level));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::FactionTemplate));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::FieldBytes0));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::UnitFlags));
        if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::UnitFlags2));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::BaseAttackTime, 0));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::BaseAttackTime, 1) + 1);
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::BoundingRadius));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::CombatReach));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::DisplayId));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::NativeDisplayId));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::MountDisplayId));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::FieldBytes1));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::PetNumber));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::PetNameTimestamp));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ChannelObjectGuid));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ChannelObjectGuid) + 1);
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::ChannelSpell));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::DynamicFlags));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::NpcFlags));
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
            Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::HoverHeight));

        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::PlayerFlags));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::PlayerBytes));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::PlayerBytes2));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::PlayerBytes3));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::GuildTimestamp));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::DuelTeam));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::DuelArbiter));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::DuelArbiter) + 1);
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::GuildId));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::GuildRank));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::BaseMana));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::FieldBytes2));
        Player::m_visibleUpdateMask.SetBit(Version::layouts().unit.index(UnitField::AuraState));

        if (WoW::isServerExpansion(WoW::Expansion::_TBC))
        {
            Player::m_visibleUpdateMask.SetBit(Version::layouts().gameObject.index(GameObjectField::DisplayId));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().gameObject.index(GameObjectField::Flags));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().gameObject.index(GameObjectField::State));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().gameObject.index(GameObjectField::Level));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().gameObject.index(GameObjectField::ArtKit));
            Player::m_visibleUpdateMask.SetBit(Version::layouts().gameObject.index(GameObjectField::AnimationProgress));
        }

        for (uint16_t i = 0; i < EQUIPMENT_SLOT_END; ++i)
        {
            // the entry and the first enchantment, the clients before 3.x have the creator in front of them
            const uint32_t entryIndex = Version::layouts().player.index(PlayerField::VisibleItemsEntry, i);
            Player::m_visibleUpdateMask.SetBit(entryIndex);
            Player::m_visibleUpdateMask.SetBit(entryIndex + 1);
        }

        // values per quest slot
        uint16_t questIdOffset = 5;
        if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
            questIdOffset = 3;
        else if (WoW::isServerExpansion(WoW::Expansion::_TBC))
            questIdOffset = 4;

        for (uint32_t i = Version::layouts().player.index(PlayerField::Quests); i < Version::layouts().player.index(PlayerField::VisibleItems); i += questIdOffset)
            Player::m_visibleUpdateMask.SetBit(i);

        if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
            Player::m_visibleUpdateMask.SetBit(Version::layouts().player.index(PlayerField::ChosenTitle));

        // from the inventory on the values are for the player only, older clients do not even read them from another player
        for (uint32_t i = Version::layouts().player.index(PlayerField::InventorySlot); i < Version::layouts().player.valueCount(); ++i)
            Player::m_visibleUpdateMask.UnsetBit(i);
    }
}

void Player::copyAndSendDelayedPacket(WorldPacket* data) { m_updateMgr.queueDelayedPacket(std::make_unique<WorldPacket>(*data)); }

void Player::setEnteringToWorld() { m_enteringWorld = true; }

UpdateManager& Player::getUpdateMgr() { return m_updateMgr; }

void Player::setCreateBits(UpdateMask* updateMask, Player* target) const
{
    if (target == this)
    {
        Object::setCreateBits(updateMask, target);
    }
    else
    {
        for (uint32_t index = 0; index < m_valuesCount; index++)
        {
            if (m_uint32Values[index] != 0 && Player::m_visibleUpdateMask.GetBit(index))
                updateMask->SetBit(index);
        }
    }
}

void Player::setUpdateBits(UpdateMask* updateMask, Player* target) const
{
    if (target == this)
    {
        Object::setUpdateBits(updateMask, target);
    }
    else
    {
        Object::setUpdateBits(updateMask, target);
        *updateMask &= Player::m_visibleUpdateMask;
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Stats
void Player::setInitialPlayerData()
{
    if (m_levelInfo != nullptr)
    {
        setBaseHealth(m_levelInfo->HP);
        setBaseMana(m_levelInfo->Mana);
    }
    else
    {
        sLogger.failure("Major error in Player::setInitialPlayerData : No LevelInfo for player (level {}, race {}, class {})!", getLevel(), getRace(), getClass());

        setBaseHealth(1);
        setBaseMana(1);
    }

    // Set max health and powers
    setMaxHealth(getBaseHealth());

    // First initialize all power fields to 0
    for (uint8_t power = POWER_TYPE_MANA; power < TOTAL_PLAYER_POWER_TYPES; ++power)
        setMaxPower(static_cast<PowerType>(power), 0);

    // Next set correct power for each class
    switch (getClass())
    {
        case WARRIOR:
        {
            setMaxPower(POWER_TYPE_RAGE, 1000);
        } break;
        case HUNTER:
        {
            // focus since 4.x, mana before
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
                setMaxPower(POWER_TYPE_FOCUS, 100);
            else
                setMaxPower(POWER_TYPE_MANA, getBaseMana());
        } break;
        case ROGUE:
        {
            setMaxPower(POWER_TYPE_ENERGY, 100);
        } break;
        case DEATHKNIGHT:
        {
            setMaxPower(POWER_TYPE_RUNES, 8);
            setMaxPower(POWER_TYPE_RUNIC_POWER, 1000);
        } break;
        default:
        {
            // Another switch case to set secondary powers
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            {
                switch (getClass())
                {
                    case PALADIN:
                        setMaxPower(POWER_TYPE_HOLY_POWER, 3);
                        break;
                    case WARLOCK:
                        setMaxPower(POWER_TYPE_SOUL_SHARDS, 3);
                        break;
                    case DRUID:
                        setMaxPower(POWER_TYPE_ECLIPSE, 100);
                        break;
                    default:
                        break;
                }
            }
            setMaxPower(POWER_TYPE_MANA, getBaseMana());
        } break;
    }

    setMinDamage(0.0f);
    setMaxDamage(0.0f);
    setMinOffhandDamage(0.0f);
    setMaxOffhandDamage(0.0f);
    setMinRangedDamage(0.0f);
    setMaxRangedDamage(0.0f);

    setBaseAttackTime(MELEE, 2000);
    setBaseAttackTime(OFFHAND, 2000);
    setBaseAttackTime(RANGED, 2000);

    setAttackPower(0);
    setAttackPowerMods(0);
    setAttackPowerMultiplier(0.0f);
    setRangedAttackPower(0);
    setRangedAttackPowerMods(0);
    setRangedAttackPowerMultiplier(0.0f);

    setBlockPercentage(0.0f);
    setDodgePercentage(0.0f);
    setParryPercentage(0.0f);
    setMeleeCritPercentage(0.0f);
    setRangedCritPercentage(0.0f);
    setExpertise(0);
    setOffHandExpertise(0);
    setOffHandCritPercentage(0.0f);
    setShieldBlock(0);
    setShieldBlockCritPercentage(0.0f);

    setModHealingDone(0);

    setModTargetResistance(0);
    setModTargetPhysicalResistance(0);

    setModCastSpeed(1.0f);

    for (uint8_t i = 0; i < TOTAL_SPELL_SCHOOLS; ++i)
    {
        setModDamageDonePositive(i, 0);
        setModDamageDoneNegative(i, 0);
        setModDamageDonePct(1.0f, i);

        setSpellCritPercentage(i, 0.0f);
        setResistance(i, 0);

        setPowerCostModifier(i, 0);
        setPowerCostMultiplier(i, 0.0f);
    }

    for (uint8_t i = 0; i < Version::fieldCount(PlayerField::NoReagentCost); ++i)
    {
        setNoReagentCost(i, 0);
    }

    for (uint8_t i = 0; i < getMaxPlayerCombatRatings(); ++i)
        setCombatRating(i, 0);

    for (uint8_t i = 0; i < STAT_COUNT; ++i)
    {
        m_baseStats[i] = m_levelInfo->Stat[i];
        calcStat(i);
    }

    updateStats();

    setMaxLevel(worldConfig.player.playerLevelCap);

    addUnitFlags(UNIT_FLAG_PVP_ATTACKABLE);
    if (WoW::isServerExpansion(WoW::Expansion::_TBC))
        setPositiveAuraLimit(POS_AURA_LIMIT_PVP_ATTACKABLE);
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        addUnitFlags2(UNIT_FLAG2_ENABLE_POWER_REGEN);

    // Set current health and power after stats are loaded
    setHealth(getMaxHealth());
    setPower(POWER_TYPE_MANA, getMaxPower(POWER_TYPE_MANA));
    setPower(POWER_TYPE_RAGE, 0);
    setPower(POWER_TYPE_FOCUS, getMaxPower(POWER_TYPE_FOCUS));
    setPower(POWER_TYPE_ENERGY, getMaxPower(POWER_TYPE_ENERGY));
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        setPower(POWER_TYPE_RUNES, getMaxPower(POWER_TYPE_RUNES));
        setPower(POWER_TYPE_RUNIC_POWER, 0);
    }
}

void Player::regeneratePlayerPowers(uint16_t diff)
{
    // Rage
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        m_rageRegenerateTimer += diff;
        if (m_rageRegenerateTimer >= REGENERATION_INTERVAL_RAGE)
        {
            regeneratePower(POWER_TYPE_RAGE, m_rageRegenerateTimer);
            m_rageRegenerateTimer = 0;
        }
    }

    // Holy Power
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && isClassPaladin())
    {
        m_holyPowerRegenerateTimer += diff;
        if (m_holyPowerRegenerateTimer >= REGENERATION_INTERVAL_HOLY_POWER)
        {
            regeneratePower(POWER_TYPE_HOLY_POWER, m_holyPowerRegenerateTimer);
            m_holyPowerRegenerateTimer = 0;
        }
    }

    // Food/Drink visual effect
    // Confirmed from sniffs that the timer keeps going on even when there is no food/drink aura
    if (diff >= m_foodDrinkSpellVisualTimer)
    {
        // Find food/drink aura
        const auto findFoodOrDrinkAura = [this](AuraEffect auraEffect) -> bool
        {
            for (const auto& aurEff : getAuraEffectList(auraEffect))
            {
                if (aurEff->getAura()->isPassive() || aurEff->getAura()->isNegative())
                    continue;
                if (aurEff->getAura()->getSpellInfo()->getAuraInterruptFlags() & AURA_INTERRUPT_ON_STAND_UP)
                    return true;
            }
            return false;
        };

        // Food takes priority over drink
        if (findFoodOrDrinkAura(SPELL_AURA_MOD_HEALTH_REGEN) || findFoodOrDrinkAura(SPELL_AURA_PERIODIC_HEAL_PCT))
            playSpellVisual(SPELL_VISUAL_FOOD, 0);
        else if (findFoodOrDrinkAura(SPELL_AURA_MOD_POWER_REGEN) || findFoodOrDrinkAura(SPELL_AURA_PERIODIC_POWER_PCT))
            playSpellVisual(SPELL_VISUAL_DRINK, 0);

        m_foodDrinkSpellVisualTimer = 5000;
    }
    else
    {
        m_foodDrinkSpellVisualTimer -= diff;
    }
}

void Player::resetHolyPowerTimer()
{
    m_holyPowerRegenerateTimer = 0;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Database stuff
bool Player::loadSpells(QueryResult* result)
{
    // Add initial spells on first login
    if (m_firstLogin)
    {
        for (const auto& spellId : m_playerCreateInfo->spell_list)
            addSpell(spellId);

        return true;
    }

    if (result == nullptr)
        return false;

    do
    {
        const auto fields = result->fetch();
        const auto spellId = fields[0].asUint32();

        // addSpell will validate spell id
        addSpell(spellId);
    } while (result->nextRow());

    return true;
}

bool Player::loadSkills(QueryResult* result)
{
    if (result == nullptr)
        return false;

    do
    {
        const auto fields = result->fetch();

        const auto skillid = fields[0].asUint16();
        const auto currval = fields[1].asUint16();
        const auto maxval = fields[2].asUint16();

        addSkillLine(skillid, currval, maxval);
    } while (result->nextRow());

    return true;
}

bool Player::loadReputations(QueryResult* result)
{
    // Add initial reputations on first login
    if (m_firstLogin)
    {
        initialiseReputation();
        return true;
    }

    if (result == nullptr)
        return false;

    do
    {
        const auto field = result->fetch();

        const auto id = field[0].asUint32();
        const auto flag = field[1].asUint8();
        const auto basestanding = field[2].asInt32();
        const auto standing = field[3].asInt32();

        const auto faction = sFactionStore.lookupEntry(id);
        if (faction == nullptr || faction->reputationIndex < 0 || faction->reputationIndex >= getPlayerReputationCount())
            continue;

        const auto [repItr, _] = m_reputation.insert_or_assign(id, std::make_unique<FactionReputation>(standing, flag, basestanding));
        m_reputationByListId[faction->reputationIndex] = repItr->second.get();
    } while (result->nextRow());

    return true;
}

uint32_t Player::getCurrency(uint32_t id, bool usePrecision/* = true*/) const
{
    const auto itr = m_currencies.find(id);
    if (itr == m_currencies.end())
        return 0;

    const auto* const currency = sCurrencyTypesStore.lookupEntry(id);
    const uint32_t precision = (usePrecision && currency != nullptr && (currency->Flags & CURRENCY_FLAG_USES_PRECISION)) ? CURRENCY_PRECISION : 1;

    return itr->second.quantity / precision;
}

uint32_t Player::getTrackedCurrency(uint32_t id) const
{
    const auto itr = m_currencies.find(id);
    return itr != m_currencies.end() ? itr->second.trackedQuantity : 0;
}

bool Player::hasCurrency(uint32_t id, uint32_t count) const
{
    const auto itr = m_currencies.find(id);
    return itr != m_currencies.end() && itr->second.quantity >= count;
}

bool Player::loadCurrencies(QueryResult* result)
{
    if (result == nullptr)
        return true;

    do
    {
        const auto field = result->fetch();

        const auto id = field[0].asUint32();
        const auto quantity = field[1].asUint32();
        const auto weeklyQuantity = field[2].asUint32();
        const auto trackedQuantity = field[3].asUint32();
        const auto flags = field[4].asUint8();

        if (sCurrencyTypesStore.lookupEntry(id) == nullptr)
            continue;

        PlayerCurrency currency;
        currency.state = PlayerCurrency::State::Unchanged;
        currency.quantity = quantity;
        currency.weeklyQuantity = weeklyQuantity;
        currency.trackedQuantity = trackedQuantity;
        currency.flags = flags;

        m_currencies.insert_or_assign(id, currency);
    } while (result->nextRow());

    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Spells and skills
bool Player::hasSpell(uint32_t spellId) const
{
    return m_spellSet.find(spellId) != m_spellSet.cend();
}

bool Player::hasDeletedSpell(uint32_t spellId) const
{
    return m_deletedSpellSet.find(spellId) != m_deletedSpellSet.cend();
}

void Player::addSpell(uint32_t spellId, uint16_t fromSkill/* = 0*/)
{
    _addSpell(spellId, fromSkill, false, false);
}

void Player::addDeletedSpell(uint32_t spellId)
{
    m_deletedSpellSet.emplace(spellId);
}

bool Player::removeSpell(uint32_t spellId, bool moveToDeleted)
{
    return _removeSpell(spellId, moveToDeleted, false, false, false);
}

bool Player::removeDeletedSpell(uint32_t spellId)
{
    const auto itr = std::as_const(m_deletedSpellSet).find(spellId);
    if (itr == m_deletedSpellSet.cend())
        return false;

    m_deletedSpellSet.erase(itr);
    return true;
}

SpellSet const& Player::getSpellSet() const
{
    return m_spellSet;
}

SpellSet const& Player::getDeletedSpellSet() const
{
    return m_deletedSpellSet;
}

void Player::sendSmsgInitialSpells()
{
    auto smsgInitialSpells = SmsgSendKnownSpells();

    uint32_t mstime = Util::getMSTime();

    for (const auto& spellId : m_spellSet)
    {
        smsgInitialSpells.addSpellIds(spellId);
    }

    for (auto itr = m_cooldownMap[COOLDOWN_TYPE_SPELL].begin(); itr != m_cooldownMap[COOLDOWN_TYPE_SPELL].end();)
    {
        auto itr2 = itr++;

        if (itr2->second.ExpireTime < mstime || (itr2->second.ExpireTime - mstime) < 10000)
        {
            m_cooldownMap[COOLDOWN_TYPE_SPELL].erase(itr2);
            continue;
        }

        sLogger.debug("InitialSpells sending spell cooldown for spell {} to {} ms", itr2->first, itr2->second.ExpireTime - mstime);

        smsgInitialSpells.addSpellCooldown(itr2->first, itr2->second.ItemId, 0, itr2->second.ExpireTime - mstime, 0);
    }

    for (auto itr = m_cooldownMap[COOLDOWN_TYPE_CATEGORY].begin(); itr != m_cooldownMap[COOLDOWN_TYPE_CATEGORY].end();)
    {
        PlayerCooldownMap::iterator itr2 = itr++;

        if (itr2->second.ExpireTime < mstime || (itr2->second.ExpireTime - mstime) < 10000)
        {
            m_cooldownMap[COOLDOWN_TYPE_CATEGORY].erase(itr2);
            continue;
        }

        sLogger.debug("InitialSpells sending category cooldown for cat {} to {} ms", itr2->first, itr2->second.ExpireTime - mstime);

        smsgInitialSpells.addSpellCooldown(itr2->first, itr2->second.ItemId, static_cast<uint16_t>(itr2->first), 0, itr2->second.ExpireTime - mstime);
    }

    getSession()->sendManagedPacket(smsgInitialSpells);
}

void Player::sendPreventSchoolCast(uint32_t spellSchool, uint32_t timeMs)
{
    std::vector<SmsgSpellCooldownMap> spellCoodlownMap;

    for (const auto& SpellId : m_spellSet)
    {
        if (const auto* spellInfo = sSpellMgr.getSpellInfo(SpellId))
        {
            // Not send cooldown for this spells
            if (spellInfo->getAttributes() & ATTRIBUTES_TRIGGER_COOLDOWN)
                continue;

            if (spellInfo->getFirstSchoolFromSchoolMask() == spellSchool)
            {
                SmsgSpellCooldownMap smsgSpellCooldownMap;
                smsgSpellCooldownMap.spellId = SpellId;
                smsgSpellCooldownMap.duration = timeMs;

                spellCoodlownMap.push_back(smsgSpellCooldownMap);
            }
        }
    }
    SmsgSpellCooldown managedPacket(getGuid(), 0x0, spellCoodlownMap);
    getSession()->sendManagedPacket(managedPacket);
}

void Player::resetSpells()
{
    if (PlayerCreateInfo const* playerCreateInfo = sMySQLStore.getPlayerCreateInfo(getRace(), getClass()))
    {
        std::list<uint32_t> spelllist;

        for (const auto& spellId : m_spellSet)
            spelllist.push_back(spellId);

        for (std::list<uint32_t>::iterator itr = spelllist.begin(); itr != spelllist.end(); ++itr)
            removeSpell((*itr), false);

        m_deletedSpellSet.clear();

        for (std::set<uint32_t>::iterator sp = playerCreateInfo->spell_list.begin(); sp != playerCreateInfo->spell_list.end(); ++sp)
        {
            if (*sp)
                addSpell(*sp);
        }
    }
}

void Player::addShapeShiftSpell(uint32_t spellId)
{
    SpellInfo const* spellInfo = sSpellMgr.getSpellInfo(spellId);
    m_shapeshiftSpells.emplace(spellId);

    if (spellInfo->getRequiredShapeShift() && getShapeShiftMask() & spellInfo->getRequiredShapeShift())
    {
        Spell* spell = sSpellMgr.newSpell(this, spellInfo, true, nullptr);
        SpellCastTargets spellCastTargets(this->getGuid());
        spell->prepare(&spellCastTargets);
    }
}

void Player::removeShapeShiftSpell(uint32_t spellId)
{
    m_shapeshiftSpells.erase(spellId);
    removeAllAurasById(spellId);
}

SpellSet const& Player::getShapeshiftSpells() const
{
    return m_shapeshiftSpells;
}

void Player::addPetAuraSpell(uint32_t spellId, bool castedByPet/* = false*/, bool isTemporary/* = false*/)
{
    if (spellId == 0)
        return;

    m_petAuraSpells.try_emplace(spellId, castedByPet, isTemporary);

    // If pet is already active and alive, cast it right away
    if (auto* const pet = getPet(); pet != nullptr && pet->isAlive() && pet->isPermanentSummon())
    {
        if (castedByPet)
            pet->castSpell(pet->getGuid(), spellId, true);
        else
            castSpell(pet->getGuid(), spellId, true);
    }
}

void Player::removePetAuraSpell(uint32_t spellId)
{
    const auto itr = std::as_const(m_petAuraSpells).find(spellId);
    if (itr == m_petAuraSpells.cend())
        return;

    const auto wasCastedByPet = itr->second.castedByPet;
    m_petAuraSpells.erase(itr);

    if (wasCastedByPet)
    {
        if (const auto* pet = getPet())
            pet->removeAllAurasById(spellId, pet->getGuid());
    }
    else
    {
        removeAllAurasById(spellId, getGuid());
    }
}

void Player::castPetAuraSpells()
{
    auto* const pet = getPet();
    if (pet == nullptr || !pet->isAlive() || !pet->isPermanentSummon())
        return;

    for (const auto& [spellId, data] : m_petAuraSpells)
    {
        if (data.castedByPet)
            pet->castSpell(pet->getGuid(), spellId, true);
        else
            castSpell(pet->getGuid(), spellId, true);
    }
}

void Player::removePetAuraSpells()
{
    for (auto itr = m_petAuraSpells.cbegin(); itr != m_petAuraSpells.cend();)
    {
        const auto& [spellId, data] = (*itr);
        if (data.castedByPet)
        {
            if (const auto* pet = getPet())
                pet->removeAllAurasById(spellId, pet->getGuid());
        }
        else
        {
            removeAllAurasById(spellId, getGuid());
        }

        if (data.temporary)
            itr = m_petAuraSpells.erase(itr);
        else
            ++itr;
    }
}

void Player::sendAvailSpells(WDB::Structures::SpellShapeshiftFormEntry const* shapeshiftFormEntry, bool active)
{
    if (active)
    {
        if (!shapeshiftFormEntry)
            return;

        // Send the spells
        SmsgPetActionsArray actions{};
        for (uint8_t i = 0; i < 8; ++i)
        {
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
                actions[i] = packPetActionButtonData(shapeshiftFormEntry->spells[i], PET_SPELL_STATE_DEFAULT);
            else
                actions[i] = 0;
        }
        actions[8] = 0;
        actions[9] = 0;

        SmsgPetSpells managedPacket(getGuid(), 0, 0, 0, 0, 0, std::move(actions), SmsgPetSpellsVector());
        getSession()->sendManagedPacket(managedPacket);
    }
    else
    {
        sendEmptyPetSpellList();
    }
}

bool Player::isInFeralForm()
{
    //\todo shapeshiftform is never negative.
    int s = getShapeShiftForm();
    if (s <= 0)
        return false;

    // Fight forms that do not use player's weapon
    return (s == FORM_BEAR || s == FORM_DIREBEAR || s == FORM_CAT);     //Shady: actually ghostwolf form doesn't use weapon too.
}

bool Player::isInDisallowedMountForm() const
{
    // 1.x: a fixed list of forms
    if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
    {
        const auto form = UnitBytes_ShapeshiftForm(getShapeShiftForm());
        return form != FORM_NORMAL && form != FORM_BATTLESTANCE && form != FORM_BERSERKERSTANCE && form != FORM_DEFENSIVESTANCE &&
            form != FORM_SHADOW && form != FORM_STEALTH;
    }

    if (auto form = UnitBytes_ShapeshiftForm(getShapeShiftForm()))
    {
        WDB::Structures::SpellShapeshiftFormEntry const* shapeshift = sSpellShapeshiftFormStore.lookupEntry(form);
        if (!shapeshift)
            return true;

        if (!(shapeshift->flags & 0x1))
            return true;
    }

    if (getDisplayId() == getNativeDisplayId())
        return false;

    WDB::Structures::CreatureDisplayInfoEntry const* display = sCreatureDisplayInfoStore.lookupEntry(getDisplayId());
    if (!display)
        return true;

    WDB::Structures::CreatureDisplayInfoExtraEntry const* displayExtra = sCreatureDisplayInfoExtraStore.lookupEntry(display->extendedDisplayInfoId);
    if (!displayExtra)
        return true;

    WDB::Structures::CreatureModelDataEntry const* model = sCreatureModelDataStore.lookupEntry(display->modelId);
    WDB::Structures::ChrRacesEntry const* race = sChrRacesStore.lookupEntry(displayExtra->race);

    if (model && !(model->flags & 0x80))
        if (race && !(race->flags & 0x4))
            return true;

    return false;
}

void Player::updateAutoRepeatSpell()
{
    // Get the autorepeat spell
    const auto autoRepeatSpell = getCurrentSpell(CURRENT_AUTOREPEAT_SPELL);

    // If player is moving or casting a spell, interrupt wand casting and delay auto shot
    const auto isAutoShot = autoRepeatSpell->getSpellInfo()->getId() == 75;
    if (m_isMoving || isCastingSpell(false, true, isAutoShot))
    {
        if (!isAutoShot)
        {
            interruptSpellWithSpellType(CURRENT_AUTOREPEAT_SPELL);
        }
        m_FirstCastAutoRepeat = true;
        return;
    }

    // Apply delay to wand shooting
    if (m_FirstCastAutoRepeat && (getAttackTimer(RANGED) - Util::getMSTime() < 500) && !isAutoShot)
    {
        setAttackTimer(RANGED, 500);
    }
    m_FirstCastAutoRepeat = false;

    if (isAttackReady(RANGED))
    {
        const auto canCastAutoRepeatSpell = autoRepeatSpell->canCast(true, 0, 0);
        if (canCastAutoRepeatSpell != SPELL_CAST_SUCCESS)
        {
            if (!isAutoShot)
                interruptSpellWithSpellType(CURRENT_AUTOREPEAT_SPELL);
            else if (isPlayer())
                autoRepeatSpell->sendCastResult(canCastAutoRepeatSpell);
            return;
        }

        // Cast the spell with triggered flag
        const auto newAutoRepeatSpell = sSpellMgr.newSpell(this, autoRepeatSpell->getSpellInfo(), true, nullptr);
        newAutoRepeatSpell->prepare(&autoRepeatSpell->m_targets);

        setAttackTimer(RANGED, getBaseAttackTime(RANGED));
    }
}

bool Player::canUseFlyingMountHere()
{
    if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        return false;

    auto areaEntry = GetArea();
    if (areaEntry == nullptr)
        // If area is null, try finding any area from the zone with zone id
        areaEntry = MapManagement::AreaManagement::AreaStorage::getAreaById(getZoneId());
    if (areaEntry == nullptr)
        return false;

    // Not flyable areas (such as Dalaran in wotlk)
    if (areaEntry->flags & MapManagement::AreaManagement::AreaFlags::AREA_FLAG_NO_FLY_ZONE)
        return false;

    // Get continent map id
    auto mapId = GetMapId();
    if (mapId == 530 || mapId == 571)
    {
        const auto worldMapEntry = sWorldMapAreaStore.lookupEntry(getZoneId());
        if (worldMapEntry != nullptr)
            mapId = worldMapEntry->continentMapId >= 0 ? worldMapEntry->continentMapId : worldMapEntry->mapId;
    }

    switch (mapId)
    {
        // Eastern Kingdoms
        case 0:
        // Kalimdor
        case 1:
            // Flight Master's License
            if (!hasSpell(90267))
                return false;
            break;
        // Outland
        case 530:
            return true;
        // Northrend
        case 571:
            // Cold Weather Flying
            if (!hasSpell(54197))
                return false;
            break;
        default:
            return false;
    }
    return true;
}

bool Player::canDualWield2H() const
{
    return m_canDualWield2H;
}

void Player::setDualWield2H(bool enable)
{
    m_canDualWield2H = enable;
}

bool Player::isSpellFitByClassAndRace(uint32_t spell_id) const
{
    const auto spellSkillRange = sSpellMgr.getSkillEntryRangeForSpell(spell_id);

    // If spell does not exist in sSkillLineAbilityStore assume it fits for player
    if (spellSkillRange.empty())
        return true;

    const auto raceMask = getRaceMask();
    const auto classMask = getClassMask();

    for (const auto& [_, skillEntry] : spellSkillRange)
    {
        // skip wrong race skills
        if (skillEntry->race_mask > 0 && !(skillEntry->race_mask & raceMask))
            continue;

        // skip wrong class skills
        if (skillEntry->class_mask > 0 && !(skillEntry->class_mask & classMask))
            continue;

        return true;
    }

    return false;
}

bool Player::hasSpellOnCooldown(SpellInfo const* spellInfo)
{
    const auto curTime = Util::getMSTime();

    // Check category cooldown
    if (spellInfo->getCategory() > 0)
    {
        const auto itr = m_cooldownMap[COOLDOWN_TYPE_CATEGORY].find(spellInfo->getCategory());
        if (itr != m_cooldownMap[COOLDOWN_TYPE_CATEGORY].end())
        {
            if (curTime < itr->second.ExpireTime)
                return true;

            // Cooldown has expired
            m_cooldownMap[COOLDOWN_TYPE_CATEGORY].erase(itr);
        }
    }

    // Check spell cooldown
    const auto itr = m_cooldownMap[COOLDOWN_TYPE_SPELL].find(spellInfo->getId());
    if (itr != m_cooldownMap[COOLDOWN_TYPE_SPELL].end())
    {
        if (curTime < itr->second.ExpireTime)
            return true;

        // Cooldown has expired
        m_cooldownMap[COOLDOWN_TYPE_SPELL].erase(itr);
    }

    return false;
}

bool Player::hasSpellGlobalCooldown(SpellInfo const* spellInfo)
{
    const auto curTime = Util::getMSTime();

    // Check for cooldown cheat as well
    if (spellInfo->getStartRecoveryTime() > 0 && m_globalCooldown > 0 && !m_cheats.hasCooldownCheat)
    {
        if (curTime < m_globalCooldown)
            return true;

        // Global cooldown has expired
        m_globalCooldown = 0;
    }

    return false;
}

void Player::addSpellCooldown(SpellInfo const* spellInfo, Item const* itemCaster, Spell* castingSpell/* = nullptr*/, int32_t cooldownTime/* = 0*/)
{
    const auto curTime = Util::getMSTime();
    const auto spellId = spellInfo->getId();

    // SPELL_AURA_MOD_SPELL_CATEGORY_COOLDOWN: sum of all active auras reducing this spell's category.
    // Applies to both the category cooldown and the plain cooldown of any spell that has a category.
    int32_t categoryCooldownMod = 0;
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && spellInfo->getCategory() > 0)
    {
        for (auto const* aurEff : getAuraEffectList(SPELL_AURA_MOD_CATEGORY_COOLDOWN))
        {
            if (static_cast<uint32_t>(aurEff->getEffectMiscValue()) == spellInfo->getCategory())
                categoryCooldownMod += aurEff->getEffectDamage();
        }
    }

    // Set category cooldown
    int32_t spellCategoryCooldown = static_cast<int32_t>(spellInfo->getCategoryRecoveryTime());
    if (spellCategoryCooldown > 0 && spellInfo->getCategory() > 0)
    {
        // Add cooldown modifiers
        if (castingSpell != nullptr)
            applySpellModifiers(SPELLMOD_COOLDOWN_DECREASE, &spellCategoryCooldown, spellInfo, castingSpell);

        spellCategoryCooldown = std::max(spellCategoryCooldown + categoryCooldownMod, 0);

        _addCategoryCooldown(spellInfo->getCategory(), spellCategoryCooldown + curTime, spellId, itemCaster != nullptr ? itemCaster->getEntry() : 0);
    }

    // Set spell cooldown
    int32_t spellCooldown = cooldownTime == 0 ? static_cast<int32_t>(spellInfo->getRecoveryTime()) : cooldownTime;
    if (spellCooldown > 0)
    {
        // Add cooldown modifers
        if (castingSpell != nullptr)
            applySpellModifiers(SPELLMOD_COOLDOWN_DECREASE, &spellCooldown, spellInfo, castingSpell);

        if (spellInfo->getCategory() > 0)
            spellCooldown = std::max(spellCooldown + categoryCooldownMod, 0);

        _addCooldown(COOLDOWN_TYPE_SPELL, spellId, spellCooldown + curTime, spellId, itemCaster != nullptr ? itemCaster->getEntry() : 0);
    }

    // Send cooldown packet - pass the category through so sibling spells sharing it (e.g. potions,
    // "Elemental Shock"-style spell groups) are also reported as on cooldown to the client.
    sendSpellCooldownPacket(spellInfo, spellCooldown > spellCategoryCooldown ? spellCooldown : spellCategoryCooldown, false,
        spellCategoryCooldown > 0 ? spellInfo->getCategory() : 0);
}

void Player::addGlobalCooldown(SpellInfo const* spellInfo, Spell* castingSpell, const bool sendPacket/* = false*/)
{
    if (spellInfo->getStartRecoveryTime() == 0 && spellInfo->getStartRecoveryCategory() == 0)
        return;

    const auto curTime = Util::getMSTime();
    auto gcdDuration = static_cast<int32_t>(spellInfo->getStartRecoveryTime());

    // Apply global cooldown modifiers
    applySpellModifiers(SPELLMOD_GLOBAL_COOLDOWN, &gcdDuration, spellInfo, castingSpell);

    // Apply haste modifier only to magic spells
    if (spellInfo->getStartRecoveryCategory() == 133 && spellInfo->getDmgClass() == SPELL_DMG_TYPE_MAGIC &&
        !(spellInfo->getAttributes() & ATTRIBUTES_RANGED) && !(spellInfo->getAttributes() & ATTRIBUTES_ABILITY))
    {
        gcdDuration = static_cast<int32_t>(gcdDuration * getModCastSpeed());

        // Global cooldown cannot be shorter than 1 second or longer than 1.5 seconds
        gcdDuration = std::max(gcdDuration, 1000);
        gcdDuration = std::min(gcdDuration, 1500);
    }

    if (gcdDuration <= 0)
        return;

    m_globalCooldown = curTime + gcdDuration;

    if (sendPacket)
        sendSpellCooldownPacket(spellInfo, 0, true);
}

void Player::sendSpellCooldownPacket(SpellInfo const* spellInfo, const uint32_t duration, const bool isGcd, uint32_t sharedCategory/* = 0*/)
{
    std::vector<SmsgSpellCooldownMap> spellMap;

    SmsgSpellCooldownMap mapMembers;
    mapMembers.spellId = spellInfo->getId();
    mapMembers.duration = duration;

    spellMap.push_back(mapMembers);

    // Every other known spell sharing this category needs to be reported on cooldown too, otherwise
    // the client never greys out their action-bar icons - Player::hasSpellOnCooldown() already
    // rejects casting them server-side (it checks by category), but the client was never told, so
    // this was purely a missing-notification bug, not a missing-enforcement one.
    if (sharedCategory > 0)
    {
        for (const auto& knownSpellId : m_spellSet)
        {
            if (knownSpellId == spellInfo->getId())
                continue;

            SpellInfo const* siblingInfo = sSpellMgr.getSpellInfo(knownSpellId);
            if (siblingInfo == nullptr || siblingInfo->getCategory() != sharedCategory)
                continue;

            SmsgSpellCooldownMap siblingEntry;
            siblingEntry.spellId = knownSpellId;
            siblingEntry.duration = duration;
            spellMap.push_back(siblingEntry);
        }
    }

    SmsgSpellCooldown managedPacket(GetNewGUID(), isGcd, spellMap);
    PacketBroadcast::sendToSet(*this, managedPacket, true);
}

void Player::sendSpellCategoryCooldowns() const
{
    std::vector<SpellCategoryCooldownEntry> entries;

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        for (auto const* aurEff : getAuraEffectList(SPELL_AURA_MOD_CATEGORY_COOLDOWN))
        {
            const uint32_t category = static_cast<uint32_t>(aurEff->getEffectMiscValue());

            const auto itr = std::find_if(entries.begin(), entries.end(), [category](SpellCategoryCooldownEntry const& entry)
                {
                    return entry.category == category;
                });

            if (itr == entries.end())
                entries.push_back({ category, -aurEff->getEffectDamage() });
            else
                itr->modCooldown -= aurEff->getEffectDamage();
        }
    }

    if (m_session == nullptr)
        return;

    SmsgSpellCategoryCooldown managedPacket(std::move(entries));
    m_session->sendManagedPacket(managedPacket);
}

void Player::clearCooldownForSpell(uint32_t spellId)
{
    const auto spellInfo = sSpellMgr.getSpellInfo(spellId);
    if (spellInfo == nullptr)
        return;

    // Send cooldown clear packet
    SmsgClearCooldown managedPacket(spellId, getGuid());
    getSession()->sendManagedPacket(managedPacket);

    for (uint8_t i = 0; i < NUM_COOLDOWN_TYPES; ++i)
    {
        for (auto itr = m_cooldownMap[i].begin(); itr != m_cooldownMap[i].end();)
        {
            auto cooldown = (*itr);
            if ((i == COOLDOWN_TYPE_CATEGORY && cooldown.first == spellInfo->getCategory()) ||
                (i == COOLDOWN_TYPE_SPELL && cooldown.first == spellInfo->getId()))
            {
                itr = m_cooldownMap[i].erase(itr);
            }
            else
            {
                ++itr;
            }
        }
    }
}

void Player::clearGlobalCooldown()
{
    m_globalCooldown = Util::getMSTime();
}

void Player::resetAllCooldowns()
{
    // Clear spell cooldowns
    for (const auto& spell : m_spellSet)
        clearCooldownForSpell(spell);

    // Clear global cooldown
    clearGlobalCooldown();

    // Clear other cooldowns, like items
    for (uint8_t i = 0; i < NUM_COOLDOWN_TYPES; ++i)
    {
        for (auto itr = m_cooldownMap[i].begin(); itr != m_cooldownMap[i].end();)
        {
            auto spellId = (*itr).second.SpellId;
            SmsgClearCooldown managedPacket(spellId, getGuid());
            getSession()->sendManagedPacket(managedPacket);
            itr = m_cooldownMap[i].erase(itr);
        }
    }

    // Clear proc cooldowns
    clearProcCooldowns();
}

void Player::cooldownAddItem(ItemProperties const* itemProp, uint32_t spellIndex)
{
    if (itemProp->Spells[spellIndex].CategoryCooldown <= 0 && itemProp->Spells[spellIndex].Cooldown <= 0)
        return;

    if (m_cheats.hasCooldownCheat)
        return;

    ItemSpell const* itemSpell = &itemProp->Spells[spellIndex];
    uint32_t mstime = Util::getMSTime();

    uint32_t itemSpellId = itemSpell->Id;

    uint32_t categoryId = itemSpell->Category;
    int32_t categoryCooldownTime = itemSpell->CategoryCooldown;

    if (itemSpell->CategoryCooldown > 0)
        _addCategoryCooldown(categoryId, categoryCooldownTime + mstime, itemSpellId, itemProp->ItemId);

    int32_t cooldownTime = itemSpell->Cooldown;
    if (cooldownTime > 0)
        _addCooldown(COOLDOWN_TYPE_SPELL, itemSpellId, cooldownTime + mstime, itemSpellId, itemProp->ItemId);
}

bool Player::cooldownCanCast(ItemProperties const* itemProp, uint32_t spellIndex)
{
    PlayerCooldownMap::iterator cooldownMapItr;
    ItemSpell const* itemSpell = &itemProp->Spells[spellIndex];
    uint32_t mstime = Util::getMSTime();

    if (itemSpell->Category)
    {
        cooldownMapItr = m_cooldownMap[COOLDOWN_TYPE_CATEGORY].find(itemSpell->Category);
        if (cooldownMapItr != m_cooldownMap[COOLDOWN_TYPE_CATEGORY].end())
        {
            if (mstime < cooldownMapItr->second.ExpireTime)
                return false;

            m_cooldownMap[COOLDOWN_TYPE_CATEGORY].erase(cooldownMapItr);
        }
    }

    cooldownMapItr = m_cooldownMap[COOLDOWN_TYPE_SPELL].find(itemSpell->Id);
    if (cooldownMapItr != m_cooldownMap[COOLDOWN_TYPE_SPELL].end())
    {
        if (mstime < cooldownMapItr->second.ExpireTime)
            return false;

        m_cooldownMap[COOLDOWN_TYPE_SPELL].erase(cooldownMapItr);
    }

    return true;
}

void Player::updatePotionCooldown()
{
    if (m_lastPotionId == 0 || getCombatHandler().isInCombat())
        return;

    if (const auto itemProperties = sMySQLStore.getItemProperties(m_lastPotionId))
    {
        for (uint8_t spellIndex = 0; spellIndex < MAX_ITEM_PROTO_SPELLS; ++spellIndex)
        {
            if (itemProperties->Spells[spellIndex].Id != 0 && itemProperties->Spells[spellIndex].Trigger == USE)
            {
                if (const auto* const spellInfo = sSpellMgr.getSpellInfo(itemProperties->Spells[spellIndex].Id))
                {
                    cooldownAddItem(itemProperties, spellIndex);
                    sendSpellCooldownEventPacket(spellInfo->getId());
                }
            }
        }
    }

    m_lastPotionId = 0;
}

bool Player::hasSpellWithAuraNameAndBasePoints(uint32_t auraName, uint32_t basePoints)
{
    for (const auto& spellId : m_spellSet)
    {
        SpellInfo const* spellInfo = sSpellMgr.getSpellInfo(spellId);

        for (uint8_t effectIndex = 0; effectIndex < 3; ++effectIndex)
        {
            if (spellInfo->getEffect(effectIndex) == SPELL_EFFECT_APPLY_AURA)
            {
                if (spellInfo->getEffectApplyAuraName(effectIndex) == auraName && spellInfo->getEffectBasePoints(effectIndex) == static_cast<int32_t>(basePoints - 1))
                    return true;
            }
        }
    }

    return false;
}

void Player::_addCategoryCooldown(uint32_t categoryId, uint32_t time, uint32_t SpellId, uint32_t ItemId)
{
    PlayerCooldownMap::iterator cooldownItr = m_cooldownMap[COOLDOWN_TYPE_CATEGORY].find(categoryId);
    if (cooldownItr != m_cooldownMap[COOLDOWN_TYPE_CATEGORY].end())
    {
        auto& playerCooldown = cooldownItr->second;
        if (playerCooldown.ExpireTime < time)
        {
            playerCooldown.ExpireTime = time;
            playerCooldown.ItemId = ItemId;
            playerCooldown.SpellId = SpellId;
        }
    }
    else
    {
        PlayerCooldown playerCooldown;
        playerCooldown.ExpireTime = time;
        playerCooldown.ItemId = ItemId;
        playerCooldown.SpellId = SpellId;

        m_cooldownMap[COOLDOWN_TYPE_CATEGORY].insert(std::make_pair(categoryId, playerCooldown));
    }

    sLogger.debug("Player::_addCategoryCooldown added cooldown for COOLDOWN_TYPE_CATEGORY category_type {} time {} item {} spell {}", categoryId, time - Util::getMSTime(), ItemId, SpellId);
}

void Player::_addCooldown(uint32_t type, uint32_t mis, uint32_t time, uint32_t SpellId, uint32_t ItemId)
{
    PlayerCooldownMap::iterator cooldownItr = m_cooldownMap[type].find(mis);
    if (cooldownItr != m_cooldownMap[type].end())
    {
        auto& playerCooldown = cooldownItr->second;
        if (playerCooldown.ExpireTime < time)
        {
            playerCooldown.ExpireTime = time;
            playerCooldown.ItemId = ItemId;
            playerCooldown.SpellId = SpellId;
        }
    }
    else
    {
        PlayerCooldown playerCooldown;
        playerCooldown.ExpireTime = time;
        playerCooldown.ItemId = ItemId;
        playerCooldown.SpellId = SpellId;

        m_cooldownMap[type].insert(std::make_pair(mis, playerCooldown));
    }

    sLogger.debug("Player::_addCooldown added cooldown for type {} misc {} time {} item {} spell {}", type, mis, time - Util::getMSTime(), ItemId, SpellId);
}

void Player::_loadPlayerCooldowns(QueryResult* result)
{
    if (result == nullptr)
        return;

    uint32_t mstime = Util::getMSTime();

    do
    {
        uint32_t type = result->fetch()[0].asUint32();
        uint32_t misc = result->fetch()[1].asUint32();
        uint32_t rtime = result->fetch()[2].asUint32();
        uint32_t spellid = result->fetch()[3].asUint32();
        uint32_t itemid = result->fetch()[4].asUint32();

        if (type >= NUM_COOLDOWN_TYPES)
            continue;

        if ((uint32_t)UNIXTIME > rtime)
            continue;

        rtime -= (uint32_t)UNIXTIME;

        if (rtime < 10)
            continue;

        uint32_t realtime = mstime + ((rtime) * 1000);

        // apply it back into cooldown map
        PlayerCooldown playerCooldown;
        playerCooldown.ExpireTime = realtime;
        playerCooldown.ItemId = itemid;
        playerCooldown.SpellId = spellid;
        m_cooldownMap[type].insert(std::make_pair(misc, playerCooldown));
    } while (result->nextRow());
}

void Player::_savePlayerCooldowns(QueryBuffer* buf)
{
    uint32_t mstime = Util::getMSTime();

    if (buf != nullptr)
        buf->addQuery("DELETE FROM playercooldowns WHERE player_guid = %u", getGuidLow());
    else
        CharacterDatabase.execute("DELETE FROM playercooldowns WHERE player_guid = %u", getGuidLow());

    for (uint32_t index = 0; index < NUM_COOLDOWN_TYPES; ++index)
    {
        for (PlayerCooldownMap::iterator cooldownItr = m_cooldownMap[index].begin(); cooldownItr != m_cooldownMap[index].end();)
        {
            PlayerCooldownMap::iterator nextCooldownItr = cooldownItr++;

            if (mstime >= nextCooldownItr->second.ExpireTime)
            {
                m_cooldownMap[index].erase(nextCooldownItr);
                continue;
            }

            if ((nextCooldownItr->second.ExpireTime - mstime) < COOLDOWN_SKIP_SAVE_IF_MS_LESS_THAN)
                continue;

            uint32_t seconds = (nextCooldownItr->second.ExpireTime - mstime) / 1000;

            if (buf != nullptr)
            {
                buf->addQuery("INSERT INTO playercooldowns VALUES(%u, %u, %u, %u, %u, %u)", getGuidLow(),
                    index, nextCooldownItr->first, seconds + (uint32_t)UNIXTIME, nextCooldownItr->second.SpellId, nextCooldownItr->second.ItemId);
            }
            else
            {
                CharacterDatabase.execute("INSERT INTO playercooldowns VALUES(%u, %u, %u, %u, %u, %u)", getGuidLow(),
                    index, nextCooldownItr->first, seconds + (uint32_t)UNIXTIME, nextCooldownItr->second.SpellId, nextCooldownItr->second.ItemId);
            }
        }
    }
}

void Player::advanceAllSkills(uint16_t amount/* = 1*/)
{
    for (const auto& itr : m_skills)
    {
        advanceSkillLine(itr.first, amount);
    }
}

void Player::advanceSkillLine(uint16_t skillLine, uint16_t amount/* = 1*/)
{
    if (skillLine == 0)
        return;

    auto itr = m_skills.find(skillLine);
    if (itr == m_skills.end() || itr->second.CurrentValue == 0)
    {
        // Add the skill line to player
        // addSkillLine will set correct maximum value
        addSkillLine(skillLine, amount, 0);
        sHookInterface.OnAdvanceSkillLine(this, skillLine, amount);
        return;
    }

    uint16_t skillStep = 0;
    const auto currentValue = itr->second.CurrentValue;

    const uint16_t newValue = currentValue + amount;
    itr->second.CurrentValue = std::min(newValue, itr->second.MaximumValue);

    // Skill value did not change
    if (itr->second.CurrentValue == currentValue)
        return;

    // Get skill step
    if (itr->second.Skill->type == SKILL_TYPE_PROFESSION || itr->second.Skill->type == SKILL_TYPE_SECONDARY)
        skillStep = itr->second.MaximumValue / 75U;

    // Update skill fields
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) || itr->second.Skill->type != SKILL_TYPE_WEAPON)
    {
        _updateSkillFieldOnValueChange(itr->second.FieldPosition, skillStep, itr->second.CurrentValue, itr->second.MaximumValue);
    }

    sHookInterface.OnAdvanceSkillLine(this, skillLine, itr->second.CurrentValue);

    updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LEVEL, skillLine, skillStep);
    updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL, skillLine, itr->second.CurrentValue);

    learnSkillSpells(skillLine, itr->second.CurrentValue);
}

void Player::addSkillLine(uint16_t skillLine, uint16_t currentValue, uint16_t maxValue, bool noSpellLearning/* = false*/, bool initializeProfession/* = false*/)
{
    if (skillLine == 0)
        return;

    const auto skillEntry = sSkillLineStore.lookupEntry(skillLine);
    if (skillEntry == nullptr)
        return;

    uint16_t skillStep = 0;
    const uint16_t maxPlayerSkill = getMaxPlayerSkill();
    currentValue = std::min(currentValue, maxPlayerSkill);
    maxValue = std::min(maxValue, maxPlayerSkill);

    if (!initializeProfession)
        currentValue = currentValue < 1 ? 1U : currentValue;

    const auto onLearnedNewSkill = [&](uint16_t curVal, [[maybe_unused]] uint16_t skillStep, bool isPrimaryProfession) -> void
    {
        // Profession skill line
        if (isPrimaryProfession)
        {
            if (getProfessionSkillLine(0) == 0 && getProfessionSkillLine(1) != skillLine)
                setProfessionSkillLine(0, skillLine);
            else if (getProfessionSkillLine(1) == 0 && getProfessionSkillLine(0) != skillLine)
                setProfessionSkillLine(1, skillLine);
        }
        // Set profession points
        if (isPrimaryProfession)
            modFreePrimaryProfessionPoints(-1);

        // Reapply skill passive auras
        for (const auto& aura : getAuraList())
        {
            if (aura == nullptr)
                continue;

            for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
            {
                const auto aurEff = aura->getAuraEffect(i);
                if (aurEff->getAuraEffectType() == SPELL_AURA_NONE)
                    continue;

                if (aurEff->getAuraEffectType() != SPELL_AURA_MOD_SKILL &&
                    aurEff->getAuraEffectType() != SPELL_AURA_MOD_SKILL_TALENT &&
                    (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC) || aurEff->getAuraEffectType() != SPELL_AURA_MOD_ALL_WEAPON_SKILLS))
                    continue;

                const auto effType = aurEff->getAuraEffectType();
                if (aurEff->getEffectMiscValue() == skillLine)
                    aura->applyModifiers(true, effType);
            }
        }

        if (!noSpellLearning)
            learnSkillSpells(skillLine, curVal);

        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LEVEL, skillLine, skillStep, 0);
        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL, skillLine, currentValue, 0);
    };

    auto itr = m_skills.find(skillLine);
    if (itr != m_skills.end())
    {
        _verifySkillValues(skillEntry, &currentValue, &maxValue, &skillStep);

        if (!((currentValue > itr->second.CurrentValue && maxValue >= itr->second.MaximumValue) || (currentValue == itr->second.CurrentValue && maxValue > itr->second.MaximumValue)))
            return;

        itr->second.CurrentValue = currentValue;
        itr->second.MaximumValue = maxValue;

        // Update skill fields
        _updateSkillFieldOnValueChange(itr->second.FieldPosition, skillStep, itr->second.CurrentValue, itr->second.MaximumValue);

        if (itr->second.CurrentValue > 0)
            onLearnedNewSkill(itr->second.CurrentValue, skillStep, itr->second.Skill->type == SKILL_TYPE_PROFESSION);
    }
    else
    {
        // Find a skill field position for skill
        auto foundPosition = false;
        PlayerSkillFieldPosition fieldPosition;
        for (uint16_t i = 0; i < getSkillFieldPositionCount(); ++i)
        {
            if (getSkillInfoId(i) == 0)
            {
                fieldPosition.index = i;
                foundPosition = true;
                break;
            }
        }

        if (!foundPosition)
        {
            sLogger.failure("Player::addSkillLine : Could not add skill line {} to player (guid {}), skill fields are full!", skillLine, getGuidLow());
            return;
        }

        PlayerSkill newSkill;
        newSkill.Skill = skillEntry;
        newSkill.CurrentValue = currentValue;
        newSkill.MaximumValue = maxValue;
        newSkill.FieldPosition = fieldPosition;

        if (!initializeProfession)
            _verifySkillValues(skillEntry, &newSkill.CurrentValue, &newSkill.MaximumValue, &skillStep);

        m_skills.insert(std::make_pair(skillLine, newSkill));

        // Update skill fields
        // field 0
        setSkillInfoId(fieldPosition.index, skillLine);
        setSkillInfoStep(fieldPosition.index, skillStep);
        // field 1
        setSkillInfoCurrentValue(fieldPosition.index, newSkill.CurrentValue);
        setSkillInfoMaxValue(fieldPosition.index, newSkill.MaximumValue);
        // field 2
        _updateSkillBonusFields(fieldPosition, 0, 0);

        if (newSkill.CurrentValue > 0)
            onLearnedNewSkill(newSkill.CurrentValue, skillStep, newSkill.Skill->type == SKILL_TYPE_PROFESSION);
    }
}

bool Player::hasSkillLine(uint16_t skillLine, bool strict/* = false*/) const
{
    if (skillLine == 0)
        return false;

    const auto itr = m_skills.find(skillLine);
    if (itr == m_skills.end())
        return false;

    // Skip initialized only skills
    if (itr->second.CurrentValue == 0 && !strict)
        return false;

    return true;
}

uint16_t Player::getSkillLineCurrent(uint16_t skillLine, bool includeBonus/* = true*/) const
{
    if (skillLine == 0)
        return 0;

    const auto itr = m_skills.find(skillLine);
    if (itr == m_skills.end())
        return 0;

    if (!includeBonus)
        return itr->second.CurrentValue;

    const auto result = static_cast<int32_t>(itr->second.CurrentValue) + itr->second.PermanentBonusValue + itr->second.TemporaryBonusValue;
    return result < 0 ? 0U : static_cast<uint16_t>(result);
}

uint16_t Player::getSkillLineMax(uint16_t skillLine) const
{
    if (skillLine == 0)
        return 0;

    const auto itr = m_skills.find(skillLine);
    if (itr == m_skills.end())
        return 0;

    return itr->second.MaximumValue;
}

void Player::learnInitialSkills()
{
    for (const auto& skill : m_playerCreateInfo->skills)
    {
        if (skill.skillid == 0)
            continue;

        const auto skillLine = sSkillLineStore.lookupEntry(skill.skillid);
        if (skillLine == nullptr || hasSkillLine(skill.skillid, true))
            continue;

        // Set current skill values for Death Knight's weapon skills
        auto curVal = skill.currentval;
        if (isClassDeathKnight() && skillLine->type == SKILL_TYPE_WEAPON && skillLine->id != SKILL_DUAL_WIELD)
            curVal = static_cast<uint16_t>((std::min(55U, getLevel()) - 1) * 5);

        addSkillLine(skill.skillid, curVal, 0);
    }
}

void Player::learnSkillSpells(uint16_t skillLine, uint16_t currentValue)
{
    const auto raceMask = getRaceMask();
    const auto classMask = getClassMask();

    const auto skillRange = sSpellMgr.getSkillEntryRangeForSkill(skillLine);
    for (const auto& [_, skillEntry] : skillRange)
    {
        // 1 = with the skill rank, 2 = with the skill, 4 = with the skill unless a player condition of the spell says otherwise (no conditions here)
        if (skillEntry->acquireMethod != 1 && skillEntry->acquireMethod != 2 && skillEntry->acquireMethod != 4)
            continue;

        // Check race mask
        if (skillEntry->race_mask != 0 && !(skillEntry->race_mask & raceMask))
            continue;

        // Check class mask
        if (skillEntry->class_mask != 0 && !(skillEntry->class_mask & classMask))
            continue;

        // Check skill value
        if (currentValue < skillEntry->minSkillLineRank)
            continue;

        // Add automatically acquired spells
        addSpell(skillEntry->spell, skillLine);
    }
}

void Player::modifySkillBonus(uint16_t skillLine, int16_t amount, bool permanentBonus)
{
    if (skillLine == 0)
        return;

    auto itr = m_skills.find(skillLine);
    if (itr == m_skills.end() || itr->second.CurrentValue == 0)
        return;

    if (permanentBonus)
        itr->second.PermanentBonusValue += amount;
    else
        itr->second.TemporaryBonusValue += amount;

    // Bonuses can be negative but client still wants them in unsigned
    _updateSkillBonusFields(itr->second.FieldPosition, static_cast<uint16_t>(itr->second.TemporaryBonusValue), static_cast<uint16_t>(itr->second.PermanentBonusValue));
}

void Player::applySkillStep(uint16_t skillLine, uint16_t step)
{
    const auto skillEntry = sSkillLineStore.lookupEntry(skillLine);
    if (skillEntry == nullptr)
        return;

    // Set new skill maximum value for professions only
    // Other types will be handled on skill apply
    uint16_t max = 0;
    if (skillEntry->type == SKILL_TYPE_PROFESSION || skillEntry->type == SKILL_TYPE_SECONDARY)
        max = static_cast<uint16_t>(step * 75);

    if (hasSkillLine(skillLine))
        modifySkillMaximum(skillLine, max);
    else
        addSkillLine(skillLine, 1, max);
}

void Player::modifySkillMaximum(uint16_t skillLine, uint16_t maxValue)
{
    if (skillLine == 0)
        return;

    auto itr = m_skills.find(skillLine);
    if (itr == m_skills.end())
        return;

    const auto oldCurValue = itr->second.CurrentValue;
    const auto oldMaxValue = itr->second.MaximumValue;
    itr->second.MaximumValue = maxValue;

    auto valuesChanged = false;
    uint16_t skillStep = 0;

    _verifySkillValues(itr->second.Skill, &itr->second.CurrentValue, &itr->second.MaximumValue, &skillStep, &valuesChanged);

    if (oldMaxValue != itr->second.MaximumValue || valuesChanged)
    {
        // Update skill fields
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) || itr->second.Skill->type != SKILL_TYPE_WEAPON)
        {
            _updateSkillFieldOnValueChange(itr->second.FieldPosition, skillStep, itr->second.CurrentValue, itr->second.MaximumValue);
        }

        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LEVEL, skillLine, skillStep, 0);

        // Current skill value did not change
        if (oldCurValue == itr->second.CurrentValue)
            return;

        sHookInterface.OnAdvanceSkillLine(this, skillLine, itr->second.CurrentValue);

        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL, skillLine, itr->second.CurrentValue, 0);

        learnSkillSpells(skillLine, itr->second.CurrentValue);
    }
}

void Player::removeSkillLine(uint16_t skillLine)
{
    if (skillLine == 0)
        return;

    auto itr = m_skills.find(skillLine);
    if (itr == m_skills.end())
        return;

    const auto fieldPosition = itr->second.FieldPosition;

    if (itr->second.Skill->type == SKILL_TYPE_PROFESSION)
        modFreePrimaryProfessionPoints(1);

    // Clear profession skill line
    if (getProfessionSkillLine(0) == itr->second.Skill->id)
        setProfessionSkillLine(0, 0);
    else if (getProfessionSkillLine(1) == itr->second.Skill->id)
        setProfessionSkillLine(1, 0);

    // Since cata, profession skills are never actually removed, they are only "deactivated"
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && (itr->second.Skill->type == SKILL_TYPE_PROFESSION || itr->second.Skill->type == SKILL_TYPE_SECONDARY))
    {
        itr->second.MaximumValue = 75;
        itr->second.CurrentValue = 0;
        itr->second.TemporaryBonusValue = 0;
        itr->second.PermanentBonusValue = 0;
    }
    else
    {
        m_skills.erase(itr);
    }

    // Update skill fields
    // field 0
    setSkillInfoId(fieldPosition.index, 0);
    setSkillInfoStep(fieldPosition.index, 0);
    // field 1
    setSkillInfoCurrentValue(fieldPosition.index, 0);
    setSkillInfoMaxValue(fieldPosition.index, 0);
    // field 2
    _updateSkillBonusFields(fieldPosition, 0, 0);

    // Deactivate passive skill bonus auras
    for (const auto& aurEff : getAuraEffectList(SPELL_AURA_MOD_SKILL))
    {
        if (aurEff->getEffectMiscValue() == skillLine)
        {
            auto modifiableAurEff = aurEff->getAura()->getModifiableAuraEffect(aurEff->getEffectIndex());
            modifiableAurEff->setEffectActive(false);
        }
    }

    // Deactivate passive skill bonus auras
    for (const auto& aurEff : getAuraEffectList(SPELL_AURA_MOD_SKILL_TALENT))
    {
        if (aurEff->getEffectMiscValue() == skillLine)
        {
            auto modifiableAurEff = aurEff->getAura()->getModifiableAuraEffect(aurEff->getEffectIndex());
            modifiableAurEff->setEffectActive(false);
        }
    }

    // Remove skill spells
    removeSkillSpells(skillLine);
}

void Player::removeSkillSpells(uint16_t skillLine)
{
    const auto skillRange = sSpellMgr.getSkillEntryRangeForSkill(skillLine);
    for (const auto& [_, skillEntry] : skillRange)
    {
        // Check also from deleted spells
        if (!removeSpell(skillEntry->spell, false))
            removeDeletedSpell(skillEntry->spell);
    }
}

void Player::removeAllSkills()
{
    for (auto itr = m_skills.cbegin(); itr != m_skills.cend();)
    {
        const auto itr2 = itr;
        ++itr;

        // Skill is not necessarily erased from skill map
        removeSkillLine(itr2->first);
    }
}

void Player::updateSkillMaximumValues()
{
    for (auto& itr : m_skills)
    {
        // Skip initialized only values
        if (itr.second.CurrentValue == 0)
            continue;

        auto valuesChanged = false;
        uint16_t skillStep = 0;

        _verifySkillValues(itr.second.Skill, &itr.second.CurrentValue, &itr.second.MaximumValue, &skillStep, &valuesChanged);

        // Update skill fields
        if (valuesChanged && (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) || itr.second.Skill->type != SKILL_TYPE_WEAPON))
            _updateSkillFieldOnValueChange(itr.second.FieldPosition, skillStep, itr.second.CurrentValue, itr.second.MaximumValue);
    }
}

float Player::getSkillUpChance(uint16_t id)
{
    SkillMap::iterator itr = m_skills.find(id);
    if (itr == m_skills.end())
        return 0.0f;

    return itr->second.GetSkillUpChance();
}

void Player::setInitialPlayerProfessions()
{
    // expansion lines known (own client data or the skill_line table): every profession line incl. the expansion lines and the secondary professions, the trainer frame looks all of them up
    if (WoW::hasOwnClientData(WoW::getServerExpansion()) || !sSkillLineChildren.empty())
    {
        std::vector<uint32_t> secondaryLines = {SKILL_FIRST_AID, SKILL_COOKING, SKILL_FISHING, SKILL_ARCHAEOLOGY};
        for (const auto parent : {SKILL_FIRST_AID, SKILL_COOKING, SKILL_FISHING, SKILL_ARCHAEOLOGY})
            if (const auto children = sSkillLineChildren.find(static_cast<uint32_t>(parent)); children != sSkillLineChildren.end())
                secondaryLines.insert(secondaryLines.end(), children->second.begin(), children->second.end());

        // the ids are no dense range: the lines come from the rows and get their slots in id order
        std::vector<uint32_t> professionLines;
        for (auto const& [skillId, skillLine] : sSkillLineStore)
        {
            if (skillLine.type == SKILL_TYPE_PROFESSION || std::find(secondaryLines.begin(), secondaryLines.end(), skillId) != secondaryLines.end())
                professionLines.push_back(skillId);
        }
        std::sort(professionLines.begin(), professionLines.end());

        for (const auto skillId : professionLines)
        {
            if (!hasSkillLine(static_cast<uint16_t>(skillId), true))
                addSkillLine(static_cast<uint16_t>(skillId), 0, 0, false, true);
        }
        return;
    }

    // Since cata player must have profession skills initialized even if the player does not have them
    const bool cataSkillRange = WoW::isServerExpansion(WoW::Expansion::_Cata);
    const uint16_t firstSkill = cataSkillRange ? SKILL_FROST : SKILL_SWORDS;
    const uint16_t lastSkill = cataSkillRange ? SKILL_PET_HYDRA : SKILL_DIREHORN;
    for (uint16_t skillId = firstSkill; skillId != lastSkill; ++skillId)
    {
        const auto skillLine = sSkillLineStore.lookupEntry(skillId);
        if (skillLine == nullptr)
            continue;

        if (skillLine->type != SKILL_TYPE_PROFESSION && skillLine->type != SKILL_TYPE_SECONDARY)
            continue;

        if (!hasSkillLine(skillId, true))
            addSkillLine(skillId, 0, 0, false, true);
    }
}

uint32_t Player::getArmorProficiency() const
{
    return armorProficiency;
}

void Player::addArmorProficiency(uint32_t proficiency)
{
    armorProficiency |= proficiency;
}

void Player::removeArmorProficiency(uint32_t proficiency)
{
    armorProficiency &= ~proficiency;
}

uint32_t Player::getWeaponProficiency() const
{
    return weaponProficiency;
}

void Player::addWeaponProficiency(uint32_t proficiency)
{
    weaponProficiency |= proficiency;
}

void Player::removeWeaponProficiency(uint32_t proficiency)
{
    weaponProficiency &= ~proficiency;
}

void Player::applyItemProficienciesFromSpell(SpellInfo const* spellInfo, bool apply)
{
    if (spellInfo == nullptr)
        return;

    uint16_t skillId = 0;
    const auto skill_line_ability = sSpellMgr.getFirstSkillEntryForSpell(spellInfo->getId());
    if (skill_line_ability != nullptr)
        skillId = static_cast<uint16_t>(skill_line_ability->skilline);

    const auto skill_line = sSkillLineStore.lookupEntry(skillId);
    if (skill_line == nullptr)
        return;

    const auto subclass = spellInfo->getEquippedItemSubClass();
    if (apply)
    {
        // Add the skill to player if player does not have it
        // addSkillLine will set correct maximum skill value
        if (!hasSkillLine(skillId))
            addSkillLine(skillId, 1, 0);

        if (spellInfo->getEquippedItemClass() == ITEM_CLASS_ARMOR && !(getArmorProficiency() & subclass))
        {
            addArmorProficiency(subclass);
            sendSetProficiencyPacket(ITEM_CLASS_ARMOR, getArmorProficiency());
        }
        else if (spellInfo->getEquippedItemClass() == ITEM_CLASS_WEAPON && !(getWeaponProficiency() & subclass))
        {
            addWeaponProficiency(subclass);
            sendSetProficiencyPacket(ITEM_CLASS_WEAPON, getWeaponProficiency());
        }
    }
    else
    {
        if (hasSkillLine(skillId))
            removeSkillLine(skillId);

        if (spellInfo->getEquippedItemClass() == ITEM_CLASS_ARMOR && getArmorProficiency() & subclass)
        {
            removeArmorProficiency(subclass);
            sendSetProficiencyPacket(ITEM_CLASS_ARMOR, getArmorProficiency());
        }
        else if (spellInfo->getEquippedItemClass() == ITEM_CLASS_WEAPON && getWeaponProficiency() & subclass)
        {
            removeWeaponProficiency(subclass);
            sendSetProficiencyPacket(ITEM_CLASS_WEAPON, getWeaponProficiency());
        }
    }
}

void Player::updateGlyphs()
{
    // glyphs came with 3.x
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return;

    if (WoW::isServerExpansion(WoW::Expansion::_WotLK))
    {
        for (uint32_t i = 0; i < sGlyphSlotStore.getNumRows(); ++i)
        {
            const auto glyphSlot = sGlyphSlotStore.lookupEntry(i);
            if (glyphSlot == nullptr)
                continue;

            if (glyphSlot->Slot > 0)
                setGlyphSlot(static_cast<uint16_t>(glyphSlot->Slot - 1), glyphSlot->Id);
        }
    }
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        uint16_t slot = 0;
        for (uint32_t i = 0; i < sGlyphSlotStore.getNumRows() && slot < Version::fieldCount(PlayerField::FieldGlyphSlots); ++i)
        {
            const auto glyphSlot = sGlyphSlotStore.lookupEntry(i);
            if (glyphSlot != nullptr)
                setGlyphSlot(slot++, glyphSlot->Id);
        }
    }
    else
    {
        uint16_t slot = 0;
        for (uint32_t i = 0; i < sGlyphSlotStore.getNumRows(); ++i)
        {
            const auto glyphSlot = sGlyphSlotStore.lookupEntry(i);
            if (glyphSlot != nullptr)
                setGlyphSlot(slot++, glyphSlot->Id);
        }
    }

    uint32_t slotMask = 0;

    const auto level = getLevel();
    if (WoW::isServerExpansion(WoW::Expansion::_WotLK))
    {
        if (level >= 15)
            slotMask |= (GS_MASK_1 | GS_MASK_2);
        if (level >= 30)
            slotMask |= GS_MASK_3;
        if (level >= 50)
            slotMask |= GS_MASK_4;
        if (level >= 70)
            slotMask |= GS_MASK_5;
        if (level >= 80)
            slotMask |= GS_MASK_6;
    }
    else if (WoW::isServerExpansion(WoW::Expansion::_Cata))
    {
        if (level >= 25)
            slotMask |= GS_MASK_CATA_LEVEL_25;
        if (level >= 50)
            slotMask |= GS_MASK_CATA_LEVEL_50;
        if (level >= 75)
            slotMask |= GS_MASK_CATA_LEVEL_75;
    }
    else
    {
        if (level >= 25)
            slotMask |= GS_MASK_MOP_LEVEL_25;
        if (level >= 50)
            slotMask |= GS_MASK_MOP_LEVEL_50;
        if (level >= 75)
            slotMask |= GS_MASK_MOP_LEVEL_75;
    }

    setGlyphsEnabled(slotMask);
}

uint64_t Player::getComboPointTarget() const
{
    return m_comboTarget;
}

int8_t Player::getComboPoints() const
{
    return m_comboPoints;
}

void Player::addComboPoints(uint64_t targetGuid, int8_t points)
{
    // Remove combo point retain auras
    // This will not clear points created by retain aura, remove code checks for duration
    if (points > 0)
        removeAllAurasByAuraEffect(SPELL_AURA_RETAIN_COMBO_POINTS);

    if (getComboPointTarget() == targetGuid)
    {
        m_comboPoints += points;
    }
    else
    {
        // Clear points when switching combo target
        m_comboTarget = targetGuid;
        m_comboPoints = points;
    }

    updateComboPoints();
}

void Player::updateComboPoints()
{
    if (getComboPoints() > 5)
        m_comboPoints = 5;

    if (getComboPoints() < 0)
        m_comboPoints = 0;

    // todo: I think there should be a better way to do this, copypasting from legacy method now -Appled
    unsigned char buffer[10];
    uint16_t length = 2;

    if (getComboPointTarget() != 0)
    {
        const auto* const target = getWorldMapUnit(getComboPointTarget());
        if (target == nullptr || target->isDead() || getTargetGuid() != getComboPointTarget())
        {
            buffer[0] = buffer[1] = 0;
        }
        else
        {
            length = static_cast<uint16_t>(FastGUIDPack(getComboPointTarget(), buffer, 0));
            buffer[length++] = getComboPoints();
        }
    }
    else
    {
        buffer[0] = buffer[1] = 0;
    }

    m_session->OutPacket(SMSG_UPDATE_COMBO_POINTS, length, buffer);
}

void Player::clearComboPoints()
{
    m_comboTarget = 0;
    m_comboPoints = 0;

    // Remove combo point retain auras when combo points have been used
    removeAllAurasByAuraEffect(SPELL_AURA_RETAIN_COMBO_POINTS);

    updateComboPoints();
}

void Player::_addSpell(uint32_t spellId, uint16_t fromSkill/* = 0*/, bool learningPreviousRanks/* = false*/, bool ignorePreviousRanks/* = false*/)
{
    const auto* spellInfo = sSpellMgr.getSpellInfo(spellId);
    if (spellInfo == nullptr)
        return;

    if (sSpellMgr.isSpellDisabled(spellId))
        return;

    // Check if player already knows this spell
    if (hasSpell(spellId))
        return;

    if (spellInfo->hasSpellRanks())
    {
        if (!learningPreviousRanks)
        {
            // Check if player has at one point known a higher rank of this spell
            const auto* higherRankInfo = spellInfo->getRankInfo()->getLastSpell();
            const auto isSingleRankAbility = spellInfo->canKnowOnlySingleRank();
            do
            {
                // If player can know only one rank of this spell rank chain, try find a existing higher rank
                // Possible lower ranks are removed when a higher rank is added to spell map
                if (isSingleRankAbility && hasSpell(higherRankInfo->getId()))
                    return;

                if (removeDeletedSpell(higherRankInfo->getId()))
                {
                    // Possibly found a deleted higher rank, add it to player instead
                    break;
                }

                if (higherRankInfo->getId() == spellId)
                    break;

                higherRankInfo = higherRankInfo->getRankInfo()->getPreviousSpell();
            } while (higherRankInfo != nullptr);

            if (higherRankInfo != nullptr)
                spellInfo = higherRankInfo;
        }
        else
        {
            // When learning previous ranks or talents make sure they are also deleted from deleted spells
            removeDeletedSpell(spellInfo->getId());
        }

        if (!ignorePreviousRanks && !spellInfo->isTalent() && !spellInfo->canKnowOnlySingleRank())
        {
            // Add all previous ranks to player
            if (const auto* const previousSpell = spellInfo->getRankInfo()->getPreviousSpell())
                _addSpell(previousSpell->getId(), fromSkill, true);
        }
    }
    else
    {
        // Check if spell was deleted from player
        removeDeletedSpell(spellId);
    }

    uint32_t supercededSpellId = 0;
    if (spellInfo->hasSpellRanks() && (spellInfo->canKnowOnlySingleRank() || spellInfo->isTalent()))
    {
        // If spell can have only one rank known move all previous ranks to deleted spells
        const auto* previousRank = spellInfo->getRankInfo()->getPreviousSpell();
        const auto moveToDeleted = !spellInfo->isTalent();
        const auto silently = !spellInfo->isTalent();
        while (previousRank != nullptr)
        {
            if (_removeSpell(previousRank->getId(), moveToDeleted, silently, true))
            {
                if (!spellInfo->isTalent())
                    supercededSpellId = previousRank->getId();
                break;
            }

            previousRank = previousRank->getRankInfo()->getPreviousSpell();
        }
    }

    m_spellSet.emplace(spellInfo->getId());

    if (IsInWorld())
    {
        if (!ignorePreviousRanks)
        {
            // If previous rank was found overwrite it in client with smsg_superceded packet
            if (supercededSpellId > 0)
            {
                SmsgSupercededSpell managedPacket(supercededSpellId, spellInfo->getId());
                getSession()->sendManagedPacket(managedPacket);
            }
            else
            {
                SmsgLearnedSpell managedPacket(spellInfo->getId());
                getSession()->sendManagedPacket(managedPacket);
            }
        }

        // Cast talents and auto castable spells with learn spell effect
        if ((spellInfo->isTalent() || spellInfo->getAttributesEx() & ATTRIBUTESEX_AUTOCASTED_AT_SPELL_LEARN) && spellInfo->hasEffect(SPELL_EFFECT_LEARN_SPELL))
        {
            castSpell(getGuid(), spellInfo, true);
        }
        // Cast passive spells only if player has proper shapeshift form
        else if (spellInfo->isPassive())
        {
            if (spellInfo->getRequiredShapeShift() == 0 ||
                (getShapeShiftMask() != 0 && (spellInfo->getRequiredShapeShift() & getShapeShiftMask())) ||
                (getShapeShiftMask() == 0 && (spellInfo->getAttributesExB() & ATTRIBUTESEXB_NOT_NEED_SHAPESHIFT)))
            {
                castSpell(getGuid(), spellInfo, true);
            }
        }
    }

    // Add spell's skill line to player
    if (fromSkill == 0)
    {
        const auto teachesProfession = spellInfo->hasEffect(SPELL_EFFECT_SKILL) || spellInfo->hasEffect(SPELL_EFFECT_TRADE_SKILL);
        const auto raceMask = getRaceMask();
        const auto classMask = getClassMask();

        const auto spellSkillRange = sSpellMgr.getSkillEntryRangeForSpell(spellId);
        for (const auto& [_, skillEntry] : spellSkillRange)
        {
            if (skillEntry->race_mask > 0 && !(skillEntry->race_mask & raceMask))
                continue;

            if (skillEntry->class_mask > 0 && !(skillEntry->class_mask & classMask))
                continue;

            const auto skillLine = static_cast<uint16_t>(skillEntry->skilline);
            if (hasSkillLine(skillLine))
                continue;

            // Do not learn skill default spells if spell does not teach profession skills
            // This allows to make starting spells fully customizable
            // If skill default spells would be taught, then all default starting spells from DBC files are taught on first login
            addSkillLine(skillLine, 1, 0, !teachesProfession);
        }
    }

    if (!IsInWorld())
        return;

    updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SPELL, spellId, 1, 0);
    if (spellInfo->getMechanicsType() == MECHANIC_MOUNTED) // Mounts
    {
        // miscvalue1==777 for mounts, 778 for pets
        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_NUMBER_OF_MOUNTS, 777, 0, 0);
    }
    else if (spellInfo->getEffect(0) == SPELL_EFFECT_SUMMON) // Companion pet?
    {
        // miscvalue1==777 for mounts, 778 for pets
        // make sure it's a companion pet, not some other summon-type spell
        if (const auto summonProperties = sSummonPropertiesStore.lookupEntry(spellInfo->getEffectMiscValueB(0)))
        {
            if (summonProperties->Slot == 5 || (summonProperties->Type == SUMMON_TYPE_COMPANION && summonProperties->Slot != 6))
                updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_NUMBER_OF_MOUNTS, 778, 0, 0);
        }
    }
}

bool Player::_removeSpell(uint32_t spellId, bool moveToDeleted, bool silently/* = false*/, bool removingPreviousRank/* = false*/, bool forceRemoveHigherRanks/* = false*/)
{
    const auto itr = std::as_const(m_spellSet).find(spellId);
    if (itr == m_spellSet.cend())
    {
        // When resetting talents if player can know single rank of this spell and the first rank is a talent,
        // other ranks are never removed since player does not have first rank active anymore
        if (forceRemoveHigherRanks)
        {
            const auto* const spellInfo = sSpellMgr.getSpellInfo(spellId);
            if (spellInfo == nullptr || !spellInfo->hasSpellRanks() || !spellInfo->canKnowOnlySingleRank())
                return false;

            const auto* higherRankInfo = spellInfo->getRankInfo()->getNextSpell();
            while (higherRankInfo != nullptr)
            {
                if (_removeSpell(higherRankInfo->getId(), true, silently, true))
                {
                    // Removed a higher ranked spell from single rank chain, safe to exit
                    return true;
                }

                higherRankInfo = higherRankInfo->getRankInfo()->getNextSpell();
            }
        }

        return false;
    }

    m_spellSet.erase(itr);
    removeAllAurasById(spellId, getGuid());

    if (moveToDeleted)
        m_deletedSpellSet.emplace(spellId);

    const auto* const spellInfo = sSpellMgr.getSpellInfo(spellId);
    auto activatedPreviousRank = false;
    if (spellInfo->hasSpellRanks())
    {
        // If player can know single rank of this spell rank chain, activate previous rank in spell map
        if (!removingPreviousRank && spellInfo->canKnowOnlySingleRank())
        {
            const auto* previousSpell = spellInfo->getRankInfo()->getPreviousSpell();
            while (previousSpell != nullptr)
            {
                if (hasDeletedSpell(previousSpell->getId()))
                {
                    _addSpell(previousSpell->getId(), 0, true, true);
                    activatedPreviousRank = true;
                    break;
                }
                previousSpell = previousSpell->getRankInfo()->getPreviousSpell();
            }

            if (IsInWorld() && !silently && activatedPreviousRank)
            {
                SmsgSupercededSpell managedPacket(spellId, previousSpell->getId());
                getSession()->sendManagedPacket(managedPacket);
            }
        }
    }

    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        const auto spellEff = spellInfo->getEffect(i);
        if (spellEff == SPELL_EFFECT_NULL)
            continue;

        switch (spellEff)
        {
            case SPELL_EFFECT_LEARN_SPELL:
                // If spell teaches another spell, remove it recursively as well
                if (const auto taughtSpellId = spellInfo->getEffectTriggerSpell(i))
                    _removeSpell(taughtSpellId, false, false, true);
                break;
            case SPELL_EFFECT_DUAL_WIELD:
                setDualWield(false);
                break;
            case SPELL_EFFECT_PROFICIENCY:
                applyItemProficienciesFromSpell(spellInfo, false);
                break;
            case SPELL_EFFECT_TRIGGER_SPELL:
                if (const auto triggerSpellId = spellInfo->getEffectTriggerSpell(i))
                    removeAllAurasById(triggerSpellId, getGuid());
                break;
            case SPELL_EFFECT_DUAL_WIELD_2H:
                setDualWield2H(false);
                break;
            default:
                break;
        }
    }

    if (IsInWorld() && !silently && !activatedPreviousRank)
    {
        SmsgRemovedSpell managedPacket(spellId);
        getSession()->sendManagedPacket(managedPacket);
    }

    if (spellInfo->hasSpellRanks())
    {
        // Remove higher ranks from spell map as well
        if (const auto* const nextSpell = spellInfo->getRankInfo()->getNextSpell())
            _removeSpell(nextSpell->getId(), true, false, true);
    }

    return true;
}


void Player::_verifySkillValues(WDB::Structures::SkillLineEntry const* skillEntry, uint16_t* currentValue, uint16_t* maxValue, uint16_t* skillStep, bool* requireUpdate)
{
    auto levelBoundSkill = skillEntry->type == SKILL_TYPE_WEAPON && skillEntry->id != SKILL_DUAL_WIELD;

    // Lockpicking is a level bound skill in classic, tbc and wotlk
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && skillEntry->id == SKILL_LOCKPICKING)
        levelBoundSkill = true;

    // Poisons is a level bound skill in classic and tbc
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && skillEntry->id == SKILL_POISONS)
        levelBoundSkill = true;

    uint16_t newMaximum = 0;
    auto isCurrentValueMaxed = false;
    *requireUpdate = false;

    if (levelBoundSkill)
    {
        newMaximum = static_cast<uint16_t>(5 * getLevel());

        // In cata all weapon skills are always maxed
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            isCurrentValueMaxed = true;
    }
    else if (skillEntry->type == SKILL_TYPE_LANGUAGE)
    {
        newMaximum = 300;
        isCurrentValueMaxed = true;
    }
    else if (skillEntry->type == SKILL_TYPE_PROFESSION || skillEntry->type == SKILL_TYPE_SECONDARY)
    {
        newMaximum = *maxValue;
        const uint16_t maxPlayerSkill = getMaxPlayerSkill();

        if (newMaximum == 0)
        {
            newMaximum = 75;
            while (newMaximum < *currentValue && newMaximum < maxPlayerSkill)
            {
                newMaximum += 75;
            }
        }

        if (skillEntry->id == SKILL_RIDING)
            isCurrentValueMaxed = true;
    }
    else
    {
        newMaximum = 1;
        isCurrentValueMaxed = true;
    }

    // Force to be within limits
    const uint16_t maxPlayerSkill = getMaxPlayerSkill();
    newMaximum = std::min(newMaximum, maxPlayerSkill);

    if (*maxValue != newMaximum)
    {
        *requireUpdate = true;
        *maxValue = newMaximum;
    }
    if (*currentValue > newMaximum)
    {
        *requireUpdate = true;
        *currentValue = newMaximum;
    }

    // These are at max value all the time
    if (isCurrentValueMaxed && *currentValue != newMaximum)
    {
        *requireUpdate = true;
        *currentValue = newMaximum;
    }

    if (skillEntry->type == SKILL_TYPE_PROFESSION || skillEntry->type == SKILL_TYPE_SECONDARY)
        *skillStep = *maxValue / 75U;
    else
        *skillStep = 0;
}

void Player::_verifySkillValues(WDB::Structures::SkillLineEntry const* skillEntry, uint16_t* currentValue, uint16_t* maxValue, uint16_t* skillStep)
{
    auto requireUpdate = false;
    _verifySkillValues(skillEntry, currentValue, maxValue, skillStep, &requireUpdate);
}

void Player::_updateSkillFieldOnValueChange(const PlayerSkillFieldPosition fieldPosition, uint16_t skillStep, uint16_t currentValue, uint16_t maxValue)
{
    // field 0
    setSkillInfoStep(fieldPosition.index, skillStep);
    // field 1
    setSkillInfoCurrentValue(fieldPosition.index, currentValue);
    setSkillInfoMaxValue(fieldPosition.index, maxValue);
}

void Player::_updateSkillBonusFields(const PlayerSkillFieldPosition fieldPosition, uint16_t tempBonus, uint16_t permBonus)
{
    // field 2
    setSkillInfoBonusTemporary(fieldPosition.index, tempBonus);
    setSkillInfoBonusPermanent(fieldPosition.index, permBonus);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Talents
void Player::learnTalent(uint32_t talentId, uint32_t talentRank)
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        auto talentInfo = sTalentStore.lookupEntry(talentId);
        if (talentInfo == nullptr)
            return;

        uint32_t maxTalentRow = getField<uint32_t>(PlayerField::MaxTalentTiers);

        if (talentInfo->playerClass != getClass())
            return;

        if (talentInfo->row > maxTalentRow)
            return;

        // Check if player has already a spell in column
        for (auto const& talent : sTalentStore | std::views::values)
        {
            if (talentInfo->row == talent.row && hasSpell(talent.spellId))
                return;
        }

        uint32_t spellId = talentInfo->spellId;
        if (spellId == 0)
            return;

        // Check if player already has the talent spell
        if (hasSpell(spellId))
            return;

        const auto spellInfo = sSpellMgr.getSpellInfo(spellId);
        if (spellInfo == nullptr)
            return;

        _addSpell(spellId, 0, false);

        // Add the new talent to player talent map
        getActiveSpec().addTalent(talentId, static_cast<uint8_t>(talentRank));
        return;
    }

    auto curTalentPoints = getActiveSpec().getTalentPoints();
    if (curTalentPoints == 0)
        return;

    if (talentRank > 4)
        return;

    auto talentInfo = sTalentStore.lookupEntry(talentId);
    if (talentInfo == nullptr)
        return;

    if (sSpellMgr.isSpellDisabled(talentInfo->rankId[talentRank]))
    {
        if (IsInWorld())
            sendCastFailedPacket(talentInfo->rankId[talentRank], SPELL_FAILED_SPELL_UNAVAILABLE, 0, 0);
        return;
    }

    // Check if player already has the talent with same or higher rank
    for (auto i = talentRank; i <= 4; ++i)
    {
        if (talentInfo->rankId[i] != 0 && hasSpell(talentInfo->rankId[i]))
            return;
    }

    // Check if talent tree is for player's class
    auto talentTreeInfo = sTalentTabStore.lookupEntry(talentInfo->talentTree);
    if (talentTreeInfo == nullptr || !(getClassMask() & talentTreeInfo->ClassMask))
        return;

    // Check if enough talent points are spent in the primary talent tree before unlocking other trees
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && talentInfo->talentTree != m_FirstTalentTreeLock && m_FirstTalentTreeLock != 0)
    {
        auto pointsUsed = 0;
        for (const auto& rank : getActiveSpec().getTalents() | std::views::values)
        {
            pointsUsed += rank + 1;
        }

        // You need to spent 31 points in the primary tree before you're able to unlock other trees
        if (pointsUsed < 31)
            return;
    }

    // Check if talent requires another talent
    if (talentInfo->dependsOn > 0)
    {
        auto dependsOnTalent = sTalentStore.lookupEntry(talentInfo->dependsOn);
        if (dependsOnTalent != nullptr)
        {
            auto hasEnoughRank = false;
            for (auto i = 0; i <= 4; ++i)
            {
                if (dependsOnTalent->rankId[i] != 0)
                {
                    if (hasSpell(dependsOnTalent->rankId[i]))
                    {
                        hasEnoughRank = true;
                        break;
                    }
                }
            }
            if (!hasEnoughRank)
                return;
        }
    }

    auto spellId = talentInfo->rankId[talentRank];
    if (spellId == 0)
    {
        sLogger.info("Player::learnTalent: Player tried to learn talent {} (rank {}) but talent's spell id is 0.", talentId, talentRank);
        return;
    }

    // Check can player yet access this talent
    uint32_t spentPoints = 0;
    if (talentInfo->row > 0)
    {
        // Loop through player's talents
        for (const auto& [talent, rank] : getActiveSpec().getTalents())
        {
            auto tmpTalent = sTalentStore.lookupEntry(talent);
            if (tmpTalent == nullptr)
                continue;
            // Skip talents from other trees
            if (tmpTalent->talentTree != talentInfo->talentTree)
                continue;
            spentPoints += rank + 1;
        }
    }

    if (spentPoints < (talentInfo->row * 5))
        return;

    // Get current talent rank
    uint8_t curTalentRank = 0;
    auto isMultiRankTalent = false;
    for (int8_t _talentRank = 4; _talentRank >= 0; --_talentRank)
    {
        if (talentInfo->rankId[_talentRank] != 0)
        {
            if (_talentRank > 0)
                isMultiRankTalent = true;

            if (hasSpell(talentInfo->rankId[_talentRank]))
            {
                curTalentRank = _talentRank + 1;
                break;
            }
        }
    }

    // Check does player have enough talent points
    auto requiredTalentPoints = (talentRank + 1) - curTalentRank;
    if (curTalentPoints < requiredTalentPoints)
        return;

    // Check if player already knows this or higher rank
    if (curTalentRank >= (talentRank + 1))
        return;

    // Check if player already has the talent spell
    if (hasSpell(spellId))
        return;

    const auto spellInfo = sSpellMgr.getSpellInfo(spellId);
    if (spellInfo == nullptr)
        return;

    _addSpell(spellId, 0, isMultiRankTalent);

    // Set primary talent tree and lock others
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && m_FirstTalentTreeLock == 0)
    {
        m_FirstTalentTreeLock = talentInfo->talentTree;
        // TODO: learning Mastery and spec spells
        // also need to handle them in talent reset
    }

    // Add the new talent to player talent map
    getActiveSpec().addTalent(talentId, static_cast<uint8_t>(talentRank));
    setTalentPoints(curTalentPoints - requiredTalentPoints, false);
}

// 10.x and 11.x: every class has an initial specialization (ChrSpecialization order index 4) a character carries until
// a specialization is chosen; the client shows no talents and fails its spec checks without one
static uint32_t getInitialSpecialization(uint8_t playerClass)
{
    switch (playerClass)
    {
        case 1:  return 1446;   // warrior
        case 2:  return 1451;   // paladin
        case 3:  return 1448;   // hunter
        case 4:  return 1453;   // rogue
        case 5:  return 1452;   // priest
        case 6:  return 1455;   // death knight
        case 7:  return 1444;   // shaman
        case 8:  return 1449;   // mage
        case 9:  return 1454;   // warlock
        case 10: return 1450;   // monk
        case 11: return 1447;   // druid
        case 12: return 1456;   // demon hunter
        case 13: return 1465;   // evoker
        default: return 0;
    }
}

PlayerTraits& Player::getTraits() { return *m_traits; }

uint32_t Player::getCurrentSpecId() const { return getField<uint32_t>(PlayerField::CurrentSpecId); }
void Player::setCurrentSpecId(uint32_t specializationId) { setField<uint32_t>(PlayerField::CurrentSpecId, specializationId); }

void Player::setPrimaryTalentSpecialization(uint32_t specializationTabId)
{
    if (specializationTabId >= 4)
        return;

    // Player already chose a specialization for the currently active spec slot - this opcode only
    // covers the initial choice, switching specs later happens through activateTalentSpec()
    if (getActiveSpec().getSpecializationId() != 0)
        return;

    const auto specializationTabs = getClassSpecializations(static_cast<uint8_t>(getClass()));
    const uint32_t specializationId = specializationTabs[specializationTabId];
    if (specializationId == 0)
        return;

    getActiveSpec().setSpecializationId(specializationId);
    setCurrentSpecId(specializationId);

    sendTalentsInfo();
    saveToDB(false);
}

void Player::resetTalents()
{
    // 1.60: the talents are the ranks of the combat trait config
    if (WoW::isServerExpansion(WoW::Expansion::_WoWForever))
        m_traits->resetCombatConfig();

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        return;

    // Loop through player's talents
    for (const auto& [talentId, rank] : getActiveSpec().getTalents())
    {
        if (const auto* tmpTalent = sTalentStore.lookupEntry(talentId))
            _removeSpell(tmpTalent->rankId[rank], false, false, true, true);
    }

    // Unsummon current pet or set temporarily unsummoned pet offline
    if (getPet() != nullptr)
        getPet()->unSummon();
    else
        setTemporarilyUnsummonedPetsOffline();

    // Check offhand
    unEquipOffHandIfRequired();

    // Clear talents
    getActiveSpec().clearTalents();
    m_FirstTalentTreeLock = 0;

    // Reset talent point amount
    setInitialTalentPoints(true);
}

void Player::resetAllTalents()
{
    if (m_talentSpecsCount == 1)
    {
        resetTalents();
        return;
    }

    const auto activeSpec = m_talentActiveSpec;
    resetTalents();

    if (activeSpec == SPEC_PRIMARY)
        activateTalentSpec(SPEC_SECONDARY);
    else
        activateTalentSpec(SPEC_PRIMARY);

    resetTalents();
    // Change back to the original spec
    activateTalentSpec(activeSpec);
}

void Player::setTalentPoints(uint32_t talentPoints, bool forBothSpecs /*= true*/)
{
    if (!forBothSpecs || !WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        getActiveSpec().setTalentPoints(talentPoints);
    }
    else
    {
        m_specs[SPEC_PRIMARY].setTalentPoints(talentPoints);
        m_specs[SPEC_SECONDARY].setTalentPoints(talentPoints);
    }

    // Send talent points also to client
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        setFreeTalentPoints(talentPoints);
}

void Player::addTalentPoints(uint32_t talentPoints, bool forBothSpecs /*= true*/)
{
    if (!forBothSpecs || !WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        setTalentPoints(getActiveSpec().getTalentPoints() + talentPoints);
    }
    else
    {
        m_specs[SPEC_PRIMARY].setTalentPoints(m_specs[SPEC_PRIMARY].getTalentPoints() + talentPoints);
        m_specs[SPEC_SECONDARY].setTalentPoints(m_specs[SPEC_SECONDARY].getTalentPoints() + talentPoints);

        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            setFreeTalentPoints(getFreeTalentPoints() + talentPoints);
    }
}

void Player::setInitialTalentPoints(bool talentsResetted /*= false*/)
{
    if (getLevel() < 10)
    {
        setTalentPoints(0);
        return;
    }

    // Calculate initial talent points based on level
    uint32_t talentPoints = 0;
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        auto talentPointsAtLevel = sNumTalentsAtLevel.lookupEntry(getLevel());
        if (talentPointsAtLevel != nullptr)
            talentPoints = static_cast<uint32_t>(talentPointsAtLevel->talentPoints);
    }
    else
    {
        talentPoints = getLevel() - 9;
    }

    if (getClass() == DEATHKNIGHT)
    {
        if (GetMapId() == 609)
        {
            // If Death Knight is in the instanced Ebon Hold (map 609), talent points are calculated differently,
            // because Death Knights receive their talent points from their starting quest chain.
            // However, if Death Knight is not in the instanced Ebon Hold, it is safe to assume that
            // the player has completed the DK starting quest chain and normal calculation can be used.
            uint32_t dkTalentPoints = 0;
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            {
                auto dkBaseTalentPoints = sNumTalentsAtLevel.lookupEntry(55);
                if (dkBaseTalentPoints != nullptr)
                    dkTalentPoints = getLevel() < 55 ? 0 : talentPoints - static_cast<uint32_t>(dkBaseTalentPoints->talentPoints);
            }
            else
            {
                dkTalentPoints = getLevel() < 55 ? 0 : getLevel() - 55;
            }
            // Add talent points from quests
            dkTalentPoints += m_talentPointsFromQuests;

            talentPoints = std::min(dkTalentPoints, talentPoints);
        }

        // Add extra talent points if any is set in config files
        talentPoints += worldConfig.player.deathKnightStartTalentPoints;
    }

    // If player's level is increased, player's already spent talent points must be subtracted from initial talent points
    uint32_t usedTalentPoints = 0;
    if (!talentsResetted)
    {
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && m_talentSpecsCount == 2)
        {
            const auto inactiveSpec = (m_talentActiveSpec == SPEC_PRIMARY) ? SPEC_SECONDARY : SPEC_PRIMARY;
            if (!m_specs[inactiveSpec].getTalents().empty())
            {
                uint32_t usedTalentPoints2 = 0;
                for (const auto& [talentId, rank] : m_specs[inactiveSpec].getTalents())
                {
                    usedTalentPoints2 += rank + 1;
                }

                usedTalentPoints2 = std::min(usedTalentPoints2, talentPoints);

                m_specs[inactiveSpec].setTalentPoints(talentPoints - usedTalentPoints2);
            }
        }

        if (!getActiveSpec().getTalents().empty())
        {
            for (const auto& [talentId, rank] : getActiveSpec().getTalents())
            {
                usedTalentPoints += rank + 1;
            }

            usedTalentPoints = std::min(usedTalentPoints, talentPoints);
        }
    }

    setTalentPoints(talentPoints - usedTalentPoints, false);
    sendTalentsInfo();
}

uint32_t Player::getTalentPointsFromQuests() const
{
    return m_talentPointsFromQuests;
}

void Player::setTalentPointsFromQuests(uint32_t talentPoints)
{
    m_talentPointsFromQuests = talentPoints;
}

void Player::sendTalentsInfo()
{
    // TODO: classic and tbc
    const uint8_t maxSpecs = WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) ? MAX_SPEC_COUNT : 1;
    m_talentSpecsCount = std::min(m_talentSpecsCount, maxSpecs);

    if (m_talentActiveSpec >= m_talentSpecsCount)
        m_talentActiveSpec = SPEC_PRIMARY;

    std::vector<TalentSpecEntry> specs;
    for (uint8_t specId = 0; specId < m_talentSpecsCount; ++specId)
    {
        const PlayerSpec& spec = m_specs[specId];

        TalentSpecEntry entry;
        entry.primaryTalentTree = m_FirstTalentTreeLock;
        entry.talents.assign(spec.getTalents().begin(), spec.getTalents().end());
        entry.glyphs.assign(spec.getGlyphs().begin(), spec.getGlyphs().end());
        entry.specializationId = spec.getSpecializationId();
        specs.push_back(std::move(entry));
    }

    SmsgUpdateTalentData managedPacket(getActiveSpec().getTalentPoints(), m_talentActiveSpec, std::move(specs));
    getSession()->sendManagedPacket(managedPacket);
}

void Player::activateTalentSpec([[maybe_unused]]uint8_t specId)
{
    // Legacy dual-spec switching applies only to WotLK (3.x) and Cata (4.x)
    if (!WoW::isServerExpansionBetween(WoW::Expansion::_WotLK, WoW::Expansion::_Cata))
        return;

    if (specId >= MAX_SPEC_COUNT || m_talentActiveSpec >= MAX_SPEC_COUNT || m_talentActiveSpec == specId)
        return;

    // Dismiss current pet or set temporarily unsummoned pet offline
    if (getPet() != nullptr)
        getPet()->unSummon();
    else
        setTemporarilyUnsummonedPetsOffline();

    // Reset action buttons on client
    sendActionBars(2);

    // Remove old glyphs
    for (uint8_t i = 0; i < getGlyphsCount(); ++i)
    {
        const auto glyphProperties = sGlyphPropertiesStore.lookupEntry(m_specs[m_talentActiveSpec].getGlyph(i));
        if (glyphProperties != nullptr)
            removeAllAurasById(glyphProperties->SpellID);
    }

    // Remove old talents and move them to deleted spells
    for (const auto& [talentId, rank] : m_specs[m_talentActiveSpec].getTalents())
    {
        const auto talentInfo = sTalentStore.lookupEntry(talentId);
        if (talentInfo != nullptr)
            _removeSpell(talentInfo->rankId[rank], true, false, true, true);
    }

    m_talentActiveSpec = specId;

    // Add new glyphs
    for (uint8_t i = 0; i < getGlyphsCount(); ++i)
    {
        const auto glyphProperties = sGlyphPropertiesStore.lookupEntry(m_specs[m_talentActiveSpec].getGlyph(i));
        if (glyphProperties != nullptr)
            castSpell(this, glyphProperties->SpellID, true);
    }

    // Add new talents
    for (const auto& [talentId, rank] : m_specs[m_talentActiveSpec].getTalents())
    {
        const auto talentInfo = sTalentStore.lookupEntry(talentId);
        if (talentInfo == nullptr)
            continue;
        auto isSingleRankTalent = rank == 0;
        if (isSingleRankTalent)
        {
            for (uint8_t talentRank = 1; talentRank < 5; ++talentRank)
            {
                if (talentInfo->rankId[talentRank] != 0)
                {
                    isSingleRankTalent = false;
                    break;
                }
            }
        }
        _addSpell(talentInfo->rankId[rank], 0, !isSingleRankTalent);
    }

    // Set action buttons from new spec
    sendActionBars(1);

    // Reset power
    setPower(getPowerType(), 0);
    sendPowerUpdate(false);

    // Check offhand
    unEquipOffHandIfRequired();

    // Send talent points
    setInitialTalentPoints();
}

uint32_t Player::getTalentResetsCount() const { return m_talentResetsCount; }
void Player::setTalentResetsCount(uint32_t value) { m_talentResetsCount = value; }

uint32_t Player::calcTalentResetCost(uint32_t resetnum) const
{
    if (resetnum == 0)
        return 10000;

    if (resetnum > 10)
        return 500000;

    return resetnum * 50000;
}

/////////////////////////////////////////////////////////////////////////////////////////
// Tutorials
uint32_t Player::getTutorialValueById(uint8_t id)
{
    if (id < 8)
        return m_tutorials[id];
    return 0;
}

void Player::setTutorialValueForId(uint8_t id, uint32_t value)
{
    if (id < 8)
    {
        m_tutorials[id] = value;
        m_tutorialsDirty = true;
    }
}

void Player::loadTutorials()
{
    if (auto result = CharacterDatabase.query("SELECT * FROM tutorials WHERE playerId = %u", getGuidLow()))
    {
        auto* const fields = result->fetch();
        for (uint8_t id = 0; id < 8; ++id)
            m_tutorials[id] = fields[id + 1].asUint32();
    }
    m_tutorialsDirty = false;
}

void Player::saveTutorials()
{
    if (m_tutorialsDirty)
    {
        CharacterDatabase.execute(
            "REPLACE INTO tutorials VALUES('%u','%u','%u','%u','%u','%u','%u','%u','%u');",
            getGuidLow(),
            m_tutorials[0], m_tutorials[1], m_tutorials[2], m_tutorials[3],
            m_tutorials[4], m_tutorials[5], m_tutorials[6], m_tutorials[7]
        );

        m_tutorialsDirty = false;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////
// Actionbar
void Player::setActionButton(uint8_t button, uint32_t action, uint32_t type, uint8_t misc)
{
    if (button >= PLAYER_ACTION_BUTTON_COUNT)
        return;

    getActiveSpec().getActionButton(button).Action = action;
    getActiveSpec().getActionButton(button).Misc = misc;
    getActiveSpec().getActionButton(button).Type = type;
}

void Player::sendActionBars([[maybe_unused]] uint8_t action)
{
    std::array<ActionButtonEntry, PLAYER_ACTION_BUTTON_COUNT> buttons{};
    for (uint8_t i = 0; i < PLAYER_ACTION_BUTTON_COUNT; ++i)
    {
        const ActionButton& button = getActiveSpec().getActionButton(i);
        buttons[i].action = button.Action;
        buttons[i].type = button.Type;
        buttons[i].misc = button.Misc;
    }

    SmsgUpdateActionButtons managedPacket(buttons, action);
    getSession()->sendManagedPacket(managedPacket);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Auction
void Player::sendAuctionCommandResult(Auction* auction, uint32_t action, uint32_t errorCode, uint32_t bidError)
{
    const auto auctionId = auction ? auction->Id : 0;

    uint64_t outBid = 0;
    uint64_t highestBid = 0;
    uint64_t highestBidderGuid = 0;

    if (auction)
    {
        outBid = auction->highestBid ? auction->getAuctionOutBid() : 0;
        highestBid = auction->highestBid;
        highestBidderGuid = auction->highestBidderGuid;
    }

    SmsgAuctionCommandResult managedPacket(auctionId, action, errorCode, outBid, highestBid, bidError, highestBidderGuid);
    getSession()->sendManagedPacket(managedPacket);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Trade
Player* Player::getTradeTarget() const
{
    return m_TradeData != nullptr ? m_TradeData->getTradeTarget() : nullptr;
}

TradeData* Player::getTradeData() const
{
    return m_TradeData.get();
}

void Player::cancelTrade(bool sendToSelfAlso, bool silently /*= false*/)
{
    // TODO: for some reason client sends multiple trade cancel packets which at some point leads to nullptr trade data
    // investigate why client sends so many packets but use mutex for now to prevent crashes -Appled
    std::scoped_lock<std::mutex> guard(m_tradeMutex);

    if (m_TradeData != nullptr)
    {
        if (sendToSelfAlso)
            getSession()->sendTradeResult(TRADE_STATUS_CANCELLED);

        if (auto* tradeTarget = m_TradeData->getTradeTarget())
        {
            std::scoped_lock<std::mutex> targetGuard(tradeTarget->m_tradeMutex);
            if (!silently)
                tradeTarget->getSession()->sendTradeResult(TRADE_STATUS_CANCELLED);

            tradeTarget->m_TradeData = nullptr;
        }

        m_TradeData = nullptr;
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Messages
void Player::sendReportToGmMessage(std::string playerName, std::string damageLog)
{
    std::string gm_ann(MSG_COLOR_GREEN);

    gm_ann += "|HPlayer:";
    gm_ann += playerName;
    gm_ann += "|h[";
    gm_ann += playerName;
    gm_ann += "]|h: ";
    gm_ann += MSG_COLOR_YELLOW;
    gm_ann += damageLog;

    sWorld.sendMessageToOnlineGms(gm_ann);
}

void Player::broadcastMessage(std::string_view message)
{
    SmsgMessageChat messagePacket(SystemMessagePacket{std::string(message)});
    m_session->sendManagedPacket(messagePacket);
}

void Player::sendAreaTriggerMessage(std::string_view message)
{
    SmsgAreaTriggerMessage managedPacket(0, std::string(message), 0);
    getSession()->sendManagedPacket(managedPacket);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Items
void Player::unEquipOffHandIfRequired()
{
    auto offHandWeapon = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);
    if (offHandWeapon == nullptr)
        return;

    auto needToRemove = true;
    // Check if player has a two-handed weapon in offhand
    if (offHandWeapon->getItemProperties()->InventoryType == INVTYPE_2HWEAPON)
    {
        needToRemove = !canDualWield2H();
    }
    else
    {
        // Player has something in offhand, check if main hand is a two-handed weapon
        const auto mainHandWeapon = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND);
        if (mainHandWeapon != nullptr && mainHandWeapon->getItemProperties()->InventoryType == INVTYPE_2HWEAPON)
            needToRemove = !canDualWield2H();
        else
        {
            // Main hand nor offhand is a two-handed weapon, check if player can dual wield one-handed weapons
            if (offHandWeapon->isWeapon())
                needToRemove = !canDualWield();
            else
                needToRemove = false; // Offhand is not a weapon
        }
    }

    if (!needToRemove)
        return;

    // Unequip offhand and find a bag slot for it
    auto offHandWeaponHolder = getItemInterface()->SafeRemoveAndRetreiveItemFromSlot(INVENTORY_SLOT_NOT_SET, EQUIPMENT_SLOT_OFFHAND, false);
    auto result = getItemInterface()->FindFreeInventorySlot(offHandWeapon->getItemProperties());
    if (!result.Result)
    {
        // Player has no free slots in inventory, send it by mail
        offHandWeapon->removeFromWorld();
        offHandWeapon->setOwner(nullptr);
        offHandWeapon->saveToDB(INVENTORY_SLOT_NOT_SET, 0, true, nullptr);
        sMailSystem.SendAutomatedMessage(MAIL_TYPE_NORMAL, getGuid(), getGuid(), "There were troubles with your item.", "There were troubles storing your item into your inventory.", 0, 0, offHandWeapon->getGuidLow(), MAIL_STATIONERY_GM);
    }
    else
    {
        auto [addResult, returnedItem] = getItemInterface()->SafeAddItem(std::move(offHandWeaponHolder), result.ContainerSlot, result.Slot);
        if (!addResult)
        {
            // TODO: if add fails, should item be sent in mail? now it's destroyed
            getItemInterface()->AddItemToFreeSlot(std::move(returnedItem));
        }
    }
}

bool Player::hasOffHandWeapon() const
{
    if (!canDualWield())
        return false;

    const auto offHandItem = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);
    if (offHandItem == nullptr)
        return false;

    return offHandItem->isWeapon();
}

bool Player::hasItem(uint32_t itemId, uint32_t amount /*= 1*/, bool checkBankAlso /*= false*/) const
{
    return getItemInterface()->GetItemCount(itemId, checkBankAlso) >= amount;
}

void Player::calculateHeirloomBonus(ItemProperties const* proto, int16_t slot, bool apply)
{
    // Todo CATA/MOP
    if (!WoW::isServerExpansion(WoW::Expansion::_WotLK))
        return;

    WDB::Structures::ScalingStatDistributionEntry const* ssd = getScalingStatDistributionFor(*proto);
    WDB::Structures::ScalingStatValuesEntry const* ssvrow = getScalingStatValuesFor(*proto);

    if (!ssd || !ssvrow)
        return;

    std::map<uint32_t, int32_t> tempStats;

    // Loop through 10 proto stats and try to find matching scaling stats
    for (uint32_t id = 0; id < MAX_ITEM_PROTO_STATS; ++id)
    {
        uint32_t statType = 0;
        int32_t  val = 0;

        if (ssd && ssvrow)
        {
            if (ssd->stat[id] < 0)
                continue;
            statType = ssd->stat[id];
            val = (ssvrow->getScalingStatDistributionMultiplier(proto->ScalingStatsFlag) * ssd->statmodifier[id]) / 10000;

            tempStats[statType] = val;
        }
    }

    // Loop through general stats from db and add all types not found
    for (auto generalStats : proto->generalStatsMap)
    {
        if (tempStats.size() < MAX_ITEM_PROTO_STATS)
        {
            if (tempStats.find(generalStats.first) == tempStats.end())
                tempStats[generalStats.first] = generalStats.second;
        }
    }

    // Loop through all collected stats and apply them
    auto it = tempStats.begin();
    for (uint32_t id = 0; id < MAX_ITEM_PROTO_STATS; ++id)
    {
        uint32_t statType = it->first;
        int32_t val = it->second;

        if (val == 0)
        {
            ++it;
            continue;
        }

        switch (statType)
        {
            case ITEM_MOD_MANA:
                modifyBonuses(ITEM_MOD_MANA, val, apply);
                break;
            case ITEM_MOD_HEALTH:                           // modify HP
                modifyBonuses(ITEM_MOD_HEALTH, val, apply);
                break;
            case ITEM_MOD_AGILITY:                          // modify agility
                modifyBonuses(ITEM_MOD_AGILITY, val, apply);
                break;
            case ITEM_MOD_STRENGTH:                         //modify strength
                modifyBonuses(ITEM_MOD_STRENGTH, val, apply);
                break;
            case ITEM_MOD_INTELLECT:                        //modify intellect
                modifyBonuses(ITEM_MOD_INTELLECT, val, apply);
                break;
            case ITEM_MOD_SPIRIT:                           //modify spirit
                modifyBonuses(ITEM_MOD_SPIRIT, val, apply);
                break;
            case ITEM_MOD_STAMINA:                          //modify stamina
                modifyBonuses(ITEM_MOD_STAMINA, val, apply);
                break;
            case ITEM_MOD_DEFENSE_RATING:
                modifyBonuses(ITEM_MOD_DEFENSE_RATING, val, apply);
                break;
            case ITEM_MOD_DODGE_RATING:
                modifyBonuses(ITEM_MOD_DODGE_RATING, val, apply);
                break;
            case ITEM_MOD_PARRY_RATING:
                modifyBonuses(ITEM_MOD_PARRY_RATING, val, apply);
                break;
            case ITEM_MOD_SHIELD_BLOCK_RATING:
                modifyBonuses(ITEM_MOD_SHIELD_BLOCK_RATING, val, apply);
                break;
            case ITEM_MOD_MELEE_HIT_RATING:
                modifyBonuses(ITEM_MOD_MELEE_HIT_RATING, val, apply);
                break;
            case ITEM_MOD_RANGED_HIT_RATING:
                modifyBonuses(ITEM_MOD_RANGED_HIT_RATING, val, apply);
                break;
            case ITEM_MOD_SPELL_HIT_RATING:
                modifyBonuses(ITEM_MOD_SPELL_HIT_RATING, val, apply);
                break;
            case ITEM_MOD_MELEE_CRITICAL_STRIKE_RATING:
                modifyBonuses(ITEM_MOD_MELEE_CRITICAL_STRIKE_RATING, val, apply);
                break;
            case ITEM_MOD_RANGED_CRITICAL_STRIKE_RATING:
                modifyBonuses(ITEM_MOD_RANGED_CRITICAL_STRIKE_RATING, val, apply);
                break;
            case ITEM_MOD_SPELL_CRITICAL_STRIKE_RATING:
                modifyBonuses(ITEM_MOD_SPELL_CRITICAL_STRIKE_RATING, val, apply);
                break;
            case ITEM_MOD_MELEE_HIT_AVOIDANCE_RATING:
                modifyBonuses(ITEM_MOD_MELEE_HIT_AVOIDANCE_RATING, val, apply);
                break;
            case ITEM_MOD_RANGED_HIT_AVOIDANCE_RATING:
                modifyBonuses(ITEM_MOD_RANGED_HIT_AVOIDANCE_RATING, val, apply);
                break;
            case ITEM_MOD_SPELL_HIT_AVOIDANCE_RATING:
                modifyBonuses(ITEM_MOD_SPELL_HIT_AVOIDANCE_RATING, val, apply);
                break;
            case ITEM_MOD_MELEE_CRITICAL_AVOIDANCE_RATING:
                modifyBonuses(ITEM_MOD_MELEE_CRITICAL_AVOIDANCE_RATING, val, apply);
                break;
            case ITEM_MOD_RANGED_CRITICAL_AVOIDANCE_RATING:
                modifyBonuses(ITEM_MOD_RANGED_CRITICAL_AVOIDANCE_RATING, val, apply);
                break;
            case ITEM_MOD_SPELL_CRITICAL_AVOIDANCE_RATING:
                modifyBonuses(ITEM_MOD_SPELL_CRITICAL_AVOIDANCE_RATING, val, apply);
                break;
            case ITEM_MOD_MELEE_HASTE_RATING:
                modifyBonuses(ITEM_MOD_MELEE_HASTE_RATING, val, apply);
                break;
            case ITEM_MOD_RANGED_HASTE_RATING:
                modifyBonuses(ITEM_MOD_RANGED_HASTE_RATING, val, apply);
                break;
            case ITEM_MOD_SPELL_HASTE_RATING:
                modifyBonuses(ITEM_MOD_SPELL_HASTE_RATING, val, apply);
                break;
            case ITEM_MOD_HIT_RATING:
                modifyBonuses(ITEM_MOD_HIT_RATING, val, apply);
                break;
            case ITEM_MOD_CRITICAL_STRIKE_RATING:
                modifyBonuses(ITEM_MOD_CRITICAL_STRIKE_RATING, val, apply);
                break;
            case ITEM_MOD_HIT_AVOIDANCE_RATING:
                modifyBonuses(ITEM_MOD_HIT_AVOIDANCE_RATING, val, apply);
                break;
            case ITEM_MOD_CRITICAL_AVOIDANCE_RATING:
                modifyBonuses(ITEM_MOD_CRITICAL_AVOIDANCE_RATING, val, apply);
                break;
            case ITEM_MOD_RESILIENCE_RATING:
                modifyBonuses(ITEM_MOD_RESILIENCE_RATING, val, apply);
                break;
            case ITEM_MOD_HASTE_RATING:
                modifyBonuses(ITEM_MOD_HASTE_RATING, val, apply);
                break;
            case ITEM_MOD_EXPERTISE_RATING:
                modifyBonuses(ITEM_MOD_EXPERTISE_RATING, val, apply);
                break;
            case ITEM_MOD_ATTACK_POWER:
                modifyBonuses(ITEM_MOD_ATTACK_POWER, val, apply);
                break;
            case ITEM_MOD_RANGED_ATTACK_POWER:
                modifyBonuses(ITEM_MOD_RANGED_ATTACK_POWER, val, apply);
                break;
            case ITEM_MOD_MANA_REGENERATION:
                modifyBonuses(ITEM_MOD_MANA_REGENERATION, val, apply);
                break;
            case ITEM_MOD_ARMOR_PENETRATION_RATING:
                modifyBonuses(ITEM_MOD_ARMOR_PENETRATION_RATING, val, apply);
                break;
            case ITEM_MOD_SPELL_POWER:
                modifyBonuses(ITEM_MOD_SPELL_POWER, val, apply);
                break;
            case ITEM_MOD_HEALTH_REGEN:
                modifyBonuses(ITEM_MOD_HEALTH_REGEN, val, apply);
                break;
            case ITEM_MOD_SPELL_PENETRATION:
                modifyBonuses(ITEM_MOD_SPELL_PENETRATION, val, apply);
                break;
            case ITEM_MOD_BLOCK_VALUE:
                modifyBonuses(ITEM_MOD_BLOCK_VALUE, val, apply);
                break;
                // deprecated item mods
            case ITEM_MOD_SPELL_HEALING_DONE:
            case ITEM_MOD_SPELL_DAMAGE_DONE:
                modifyBonuses(ITEM_MOD_SPELL_HEALING_DONE, val, apply);
                modifyBonuses(ITEM_MOD_SPELL_DAMAGE_DONE, val, apply);
                break;
            default:
                break;
        }

        ++it;
    }

    // Apply Spell Power from ScalingStatValue if set
    if (ssvrow)
        if (int32_t spellbonus = ssvrow->getSpellBonus(proto->ScalingStatsEntry))
            modifyBonuses(ITEM_MOD_SPELL_POWER, spellbonus, apply);

    // If set ScalingStatValue armor get it or use item armor
    uint32_t armor = proto->Armor;
    if (ssvrow)
    {
        if (uint32_t ssvarmor = ssvrow->getArmorMod(proto->ScalingStatsEntry))
            armor = ssvarmor;
    }
    else if (armor && proto->ArmorDamageModifier)
    {
        armor -= uint32_t(proto->ArmorDamageModifier);
    }

    if (armor)
    {
        if (apply)
            m_baseResistance[0] += armor;
        else
            m_baseResistance[0] -= armor;
    }

    /* Calculating the damages correct for our level and applying it */
    if (ssvrow)
    {
        for (uint8_t i = 0; i < MAX_ITEM_PROTO_DAMAGES; ++i)
        {
            float minDamage = proto->Damage[i].Min;
            float maxDamage = proto->Damage[i].Max;

            // If set dpsMod in ScalingStatValue use it for min (70% from average), max (130% from average) damage
            if (i == 0) // scaling stats only for first damage
            {
                int32_t extraDPS = ssvrow->getDPSMod(proto->ScalingStatsFlag);
                if (extraDPS)
                {
                    float average = extraDPS * proto->Delay / 1000.0f;
                    minDamage = 0.7f * average;
                    maxDamage = 1.3f * average;
                }

                if (proto->InventoryType == INVTYPE_RANGED || proto->InventoryType == INVTYPE_RANGEDRIGHT || proto->InventoryType == INVTYPE_THROWN)
                {
                    m_baseRangedDamage[0] += apply ? minDamage : -minDamage;
                    m_baseRangedDamage[1] += apply ? maxDamage : -maxDamage;
                }
                else
                {
                    if (slot == EQUIPMENT_SLOT_OFFHAND)
                    {
                        m_baseOffhandDamage[0] = apply ? minDamage : 0;
                        m_baseOffhandDamage[1] = apply ? maxDamage : 0;
                    }
                    else
                    {
                        m_baseDamage[0] = apply ? minDamage : 0;
                        m_baseDamage[1] = apply ? maxDamage : 0;
                    }
                }
            }
        }
    }
}

WDB::Structures::ScalingStatDistributionEntry const* Player::getScalingStatDistributionFor(ItemProperties const& itemProto) const
{
    if (!itemProto.ScalingStatsEntry)
        return nullptr;

    return sScalingStatDistributionStore.lookupEntry(itemProto.ScalingStatsEntry);
}

WDB::Structures::ScalingStatValuesEntry const* Player::getScalingStatValuesFor(ItemProperties const& itemProto) const
{
    if (!itemProto.ScalingStatsFlag)
        return nullptr;

    WDB::Structures::ScalingStatDistributionEntry const* ssd = getScalingStatDistributionFor(itemProto);
    if (!ssd)
        return nullptr;

    // req. check at equip, but allow use for extended range if range limit max level, set proper level
    uint32_t const ssd_level = std::min(uint32_t(getLevel()), ssd->maxlevel);
    return sScalingStatValuesStore.lookupEntry(ssd_level);
}

ItemInterface* Player::getItemInterface() const
{
    return m_itemInterface.get();
}

void Player::removeTempItemEnchantsOnArena()
{
    ItemInterface* itemInterface = getItemInterface();

    for (uint32_t x = EQUIPMENT_SLOT_START; x < EQUIPMENT_SLOT_END; ++x)
        if (Item* item = itemInterface->GetInventoryItem(static_cast<int16_t>(x)))
            item->removeAllEnchantments(true);

    for (uint32_t x = INVENTORY_SLOT_BAG_START; x < INVENTORY_SLOT_BAG_END; ++x)
    {
        if (Item* item = itemInterface->GetInventoryItem(static_cast<int16_t>(x)))
        {
            if (item->isContainer())
            {
                Container* bag = static_cast<Container*>(item);
                for (uint32_t ci = 0; ci < bag->getItemProperties()->ContainerSlots; ++ci)
                {
                    if (auto* const bagItem = bag->getItem(static_cast<int16_t>(ci)))
                        bagItem->removeAllEnchantments(true);
                }
            }
        }
    }

    for (uint32_t x = INVENTORY_SLOT_ITEM_START; x < INVENTORY_SLOT_ITEM_END; ++x)
        if (Item* item = itemInterface->GetInventoryItem(static_cast<int16_t>(x)))
            item->removeAllEnchantments(true);
}

void Player::addGarbageItem(std::unique_ptr<Item> item) { m_GarbageItems.push_back(std::move(item)); }

void Player::removeGarbageItems() { m_GarbageItems.clear(); }

void Player::applyItemMods(Item* item, int16_t slot, bool apply, bool justBrokedown /* = false */, bool skipStatApply /* = false  */)
{
    if (slot >= INVENTORY_SLOT_BAG_END)
        return;

    if (!item)
        return;

    ItemProperties const* itemProperties = item->getItemProperties();
    if (!itemProperties)
        return;

    if (!item->isContainer() && !item->getDurability() && item->getMaxDurability() && justBrokedown == false)
        return;

    item->applyRandomProperties(true);

    int32_t setId = 0;
    if (itemProperties->ItemSet < 0)
    {
        if (sMySQLStore.getItemSetLinkedBonus(itemProperties->ItemSet) != 0)
            setId = sMySQLStore.getItemSetLinkedBonus(itemProperties->ItemSet);
    }
    else
    {
        setId = itemProperties->ItemSet;
    }

    if (setId != 0)
    {
        if (auto itemSetEntry = sItemSetStore.lookupEntry(setId))
        {
            auto itemSetListMember = std::find_if(m_itemSets.begin(), m_itemSets.end(),
                [setId](ItemSet const& itemset) { return itemset.setid == setId; });

            if (apply)
            {
                ItemSet* itemSet = nullptr;

                // create new itemset if item has itemsetentry but not generated set stats
                if (itemSetListMember == m_itemSets.cend())
                {
                    // push to m_itemSets if it was not available before.
                    auto& newItemSet = m_itemSets.emplace_back(setId, 1);
                    itemSet = &newItemSet;
                }
                else
                {
                    itemSet = &(*itemSetListMember);
                    itemSet->itemscount++;
                }

                // apply spells from dbc for set
                if (!itemSetEntry->requiredSkillId || (getSkillLineCurrent(static_cast<uint16_t>(itemSetEntry->requiredSkillId), true) >= itemSetEntry->requiredSkillAmt))
                {
                    for (uint8_t itemIndex = 0; itemIndex < 8; ++itemIndex)
                    {
                        if (itemSet->itemscount == itemSetEntry->itemsCount[itemIndex])
                        {
                            const auto spellInfo = sSpellMgr.getSpellInfo(itemSetEntry->spellId[itemIndex]);
                            Spell* spell = sSpellMgr.newSpell(this, spellInfo, true, nullptr);
                            SpellCastTargets targets(getGuid());
                            spell->prepare(&targets);
                        }
                    }
                }
            }
            else
            {
                if (itemSetListMember != m_itemSets.cend())
                {
                    auto* itemSet = &(*itemSetListMember);
                    for (uint8_t itemIndex = 0; itemIndex < 8; ++itemIndex)
                        if (itemSet->itemscount == itemSetEntry->itemsCount[itemIndex])
                            removeAllAurasById(itemSetEntry->spellId[itemIndex], getGuid());

                    if (!(--itemSet->itemscount))
                        m_itemSets.erase(itemSetListMember);
                }
            }
        }
        else
        {
            sLogger.failure("Item {} has wrong ItemSet {}", itemProperties->ItemId, setId);
        }
    }

    for (auto resistanceStat : itemProperties->resistanceStatsMap)
    {
        uint8_t spellSchool = SCHOOL_NORMAL;
        switch (resistanceStat.first)
        {
            case ITEM_MOD_HOLY_RESISTANCE:
                spellSchool = SCHOOL_HOLY;
                break;
            case ITEM_MOD_FIRE_RESISTANCE:
                spellSchool = SCHOOL_FIRE;
                break;
            case ITEM_MOD_NATURE_RESISTANCE:
                spellSchool = SCHOOL_NATURE;
                break;
            case ITEM_MOD_FROST_RESISTANCE:
                spellSchool = SCHOOL_FROST;
                break;
            case ITEM_MOD_SHADOW_RESISTANCE:
                spellSchool = SCHOOL_SHADOW;
                break;
            case ITEM_MOD_ARCANE_RESISTANCE:
                spellSchool = SCHOOL_ARCANE;
                break;
            default:
                continue;
        }

        if (apply)
            m_flatResistanceModifierPos[spellSchool] += resistanceStat.second;
        else
            m_flatResistanceModifierPos[spellSchool] -= resistanceStat.second;

        calcResistance(spellSchool);
    }

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && itemProperties->ScalingStatsEntry != 0)
    {
        calculateHeirloomBonus(itemProperties, slot, apply);
    }
    else
    {
        // apply general stat mods
        for (auto stats : itemProperties->generalStatsMap)
            modifyBonuses(stats.first, stats.second, apply);

        if (itemProperties->Armor)
        {
            if (apply)
                m_baseResistance[0] += itemProperties->Armor;
            else
                m_baseResistance[0] -= itemProperties->Armor;
            calcResistance(0);
        }

        if (itemProperties->Damage[0].Min)
        {
            if (itemProperties->InventoryType == INVTYPE_RANGED || itemProperties->InventoryType == INVTYPE_RANGEDRIGHT || itemProperties->InventoryType == INVTYPE_THROWN)
            {
                m_baseRangedDamage[0] += apply ? itemProperties->Damage[0].Min : -itemProperties->Damage[0].Min;
                m_baseRangedDamage[1] += apply ? itemProperties->Damage[0].Max : -itemProperties->Damage[0].Max;
            }
            else
            {
                if (slot == EQUIPMENT_SLOT_OFFHAND)
                {
                    m_baseOffhandDamage[0] = apply ? itemProperties->Damage[0].Min : 0;
                    m_baseOffhandDamage[1] = apply ? itemProperties->Damage[0].Max : 0;
                }
                else
                {
                    m_baseDamage[0] = apply ? itemProperties->Damage[0].Min : 0;
                    m_baseDamage[1] = apply ? itemProperties->Damage[0].Max : 0;
                }
            }
        }
    }

    if (this->getClass() == DRUID && slot == EQUIPMENT_SLOT_MAINHAND)
    {
        uint8_t shapeShiftForm = getShapeShiftForm();
        if (shapeShiftForm == FORM_MOONKIN || shapeShiftForm == FORM_CAT || shapeShiftForm == FORM_BEAR || shapeShiftForm == FORM_DIREBEAR)
            this->applyFeralAttackPower(apply, item);
    }

    if (apply)
    {
        item->applyAllEnchantmentBonuses();

        for (auto itemSpell : item->getItemProperties()->Spells)
        {
            if (itemSpell.Id == 0)
                continue;

            if (auto spellInfo = sSpellMgr.getSpellInfo(itemSpell.Id))
            {
                if (itemSpell.Trigger == ON_EQUIP)
                {
                    if (spellInfo->getRequiredShapeShift())
                    {
                        addShapeShiftSpell(spellInfo->getId());
                        continue;
                    }

                    Spell* spell = sSpellMgr.newSpell(this, spellInfo, true, nullptr);
                    SpellCastTargets targets(getGuid());
                    spell->castedItemId = item->getEntry();
                    spell->prepare(&targets);
                }
                else if (itemSpell.Trigger == CHANCE_ON_HIT)
                {
                    // Calculate proc chance equivalent of 1 PPM
                    // On average 'chance on hit' effects on items seem to have 1 proc-per-minute
                    const auto procChance = Util::float2int32((item->getItemProperties()->Delay * 0.001f / 60.0f) * 100.0f);
                    switch (slot)
                    {
                        // 'Chance on hit' in main hand should only proc from main hand hits
                        case EQUIPMENT_SLOT_MAINHAND:
                            addProcTriggerSpell(spellInfo, nullptr, getGuid(), procChance, SpellProcFlags(PROC_ON_DONE_MELEE_HIT | PROC_ON_DONE_MELEE_SPELL_HIT), EXTRA_PROC_ON_MAIN_HAND_HIT_ONLY, nullptr, nullptr, nullptr, this);
                            break;
                        // 'Chance on hit' in off hand should only proc from off hand hits
                        case EQUIPMENT_SLOT_OFFHAND:
                            addProcTriggerSpell(spellInfo, nullptr, getGuid(), procChance, SpellProcFlags(PROC_ON_DONE_MELEE_HIT | PROC_ON_DONE_MELEE_SPELL_HIT | PROC_ON_DONE_OFFHAND_ATTACK), EXTRA_PROC_ON_OFF_HAND_HIT_ONLY, nullptr, nullptr, nullptr, this);
                            break;
                        // 'Chance on hit' in ranged slot should only proc from ranged attacks
                        case EQUIPMENT_SLOT_RANGED:
                            addProcTriggerSpell(spellInfo, nullptr, getGuid(), procChance, SpellProcFlags(PROC_ON_DONE_RANGED_HIT | PROC_ON_DONE_RANGED_SPELL_HIT), EXTRA_PROC_NULL, nullptr, nullptr, nullptr, this);
                            break;
                        // In any other slot, proc on any melee or ranged hit
                        default:
                            addProcTriggerSpell(spellInfo, nullptr, getGuid(), procChance, SpellProcFlags(PROC_ON_DONE_MELEE_HIT | PROC_ON_DONE_MELEE_SPELL_HIT | PROC_ON_DONE_RANGED_HIT | PROC_ON_DONE_RANGED_SPELL_HIT), EXTRA_PROC_NULL, nullptr, nullptr, nullptr, this);
                            break;
                    }
                }
            }
        }
    }
    else
    {
        item->removeAllEnchantmentBonuses();
        for (auto itemSpell : item->getItemProperties()->Spells)
        {
            if (itemSpell.Trigger == ON_EQUIP)
            {
                if (auto spellInfo = sSpellMgr.getSpellInfo(itemSpell.Id))
                {
                    if (spellInfo->getRequiredShapeShift())
                        removeShapeShiftSpell(spellInfo->getId());
                    else
                        removeAllAurasById(itemSpell.Id);
                }
            }
            else if (itemSpell.Trigger == CHANCE_ON_HIT)
            {
                this->removeProcTriggerSpell(itemSpell.Id);
            }
        }
    }

    if (!apply)
    {
        for (const auto& m_aura : getPositiveAuraRange())
        {
            if (m_aura != nullptr)
                if (m_aura->getCastedItemId() && m_aura->getCastedItemId() == itemProperties->ItemId)
                    m_aura->removeAura();
        }
    }

    if (!skipStatApply)
        updateStats();
}

//////////////////////////////////////////////////////////////////////////////////////////
// Difficulty
void Player::setDungeonDifficulty(uint8_t diff)
{
    m_dungeonDifficulty = diff;
}

uint8_t Player::getDungeonDifficulty()
{
    return m_dungeonDifficulty;
}

void Player::setRaidDifficulty(uint8_t diff)
{
    m_raidDifficulty = diff;
}

uint8_t Player::getRaidDifficulty()
{
    return m_raidDifficulty;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Die, Corpse & Repop
void Player::die(Unit* unitAttacker, uint32_t /*damage*/, uint32_t /*spellId*/)
{
    if (getDeathState() != ALIVE)
        return;

    callExitVehicle();

    if (unitAttacker != nullptr)
    {
        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_DEATH, 1, 0, 0);
        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_DEATH_AT_MAP, GetMapId(), 1, 0);

        if (unitAttacker->isPlayer())
            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_KILLED_BY_PLAYER, 1, 0, 0, unitAttacker);
        else if (unitAttacker->isCreature())
            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_KILLED_BY_CREATURE, 1, 0, 0, unitAttacker);
    }
    failAchievementCriteria(Achievements::FailDeath, 0);

    if (unitAttacker != nullptr && !sHookInterface.OnPreUnitDie(unitAttacker, this))
        return;

    resetPossessionBeforeRelocation();

    if (unitAttacker != nullptr && !unitAttacker->isPlayer())
        calcDeathDurabilityLoss(0.10);

    setDeathState(JUST_DIED);
    eventDeath();

    if (getChannelObjectGuid() != 0)
    {
        if (const auto spell = getCurrentSpell(CURRENT_CHANNELED_SPELL))
        {
            for (uint8_t i = 0; i < 3; i++)
            {
                if (spell->getSpellInfo()->getEffect(i) == SPELL_EFFECT_PERSISTENT_AREA_AURA)
                {
                    DynamicObject* dynamicObject = getWorldMapDynamicObject(getChannelObjectGuid());
                    if (!dynamicObject)
                        continue;

                    dynamicObject->remove();
                }
            }

            if (spell->getSpellInfo()->getChannelInterruptFlags() == 48140)
                interruptSpell(spell->getSpellInfo()->getId());
        }
    }

    for (const auto& inRangePlayer : getInRangePlayersSet())
    {
        Unit* attacker = dynamic_cast<Unit*>(inRangePlayer);
        if (attacker && attacker->isCastingSpell())
        {
            for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
            {
                if (attacker->getCurrentSpell(static_cast<CurrentSpellType>(i)) == nullptr)
                    continue;

                if (attacker->getCurrentSpell(static_cast<CurrentSpellType>(i))->m_targets.getUnitTargetGuid() == getGuid())
                    attacker->interruptSpellWithSpellType(static_cast<CurrentSpellType>(i));
            }
        }
    }

    smsg_AttackStop(unitAttacker);
    eventAttackStop();

    addUnitFlags(UNIT_FLAG_PVP_ATTACKABLE);
    setDynamicFlags(0);

    SmsgCancelCombat managedPacket;
    m_session->sendManagedPacket(managedPacket);

    SmsgCancelAutoRepeat repeatPacket(GetNewGUID());
    PacketBroadcast::sendToSet(*this, repeatPacket, false);

    if (unitAttacker != nullptr && m_WorldMap && m_WorldMap->getScript())
        m_WorldMap->getScript()->OnPlayerDeath(this, unitAttacker);

    uint32_t selfResSpellId = 0;
    if (!m_bg || (m_bg && !m_bg->isArena()))
    {
        selfResSpellId = getSelfResurrectSpell();

        if (selfResSpellId == 0 && m_reincarnation)
        {
            SpellInfo const* m_reincarnSpellInfo = sSpellMgr.getSpellInfo(20608);
            if (!hasSpellOnCooldown(m_reincarnSpellInfo))
            {
                uint32_t ankhCount = getItemInterface()->GetItemCount(17030);
                if (ankhCount)
                    selfResSpellId = 21169;
            }
        }
    }

    setSelfResurrectSpell(selfResSpellId);
    setMountDisplayId(0);

    if (unitAttacker != nullptr)
    {
        if (unitAttacker->IsInWorld() && unitAttacker->isCreature() && static_cast<Creature*>(unitAttacker)->GetScript())
            static_cast<Creature*>(unitAttacker)->GetScript()->OnTargetDied(this);

        unitAttacker->getAIInterface()->eventOnTargetDied(this);
        unitAttacker->smsg_AttackStop(this);
    }

    getCombatHandler().clearCombat();

    m_underwaterTime = 0;
    m_underwaterState = 0;

    setMoveRoot(true);
    sendStopMirrorTimerPacket(MIRROR_TYPE_FATIGUE);
    sendStopMirrorTimerPacket(MIRROR_TYPE_BREATH);
    sendStopMirrorTimerPacket(MIRROR_TYPE_FIRE);

    getSummonInterface()->removeAllSummons();

    // On player death set all pets offline
    // If player was i.e. mounted with pet inactive when they died its possible to get pet stuck in weird state
    setTemporarilyUnsummonedPetsOffline();

    setHealth(0);

    //check for spirit of Redemption
    if (hasSpell(20711))
    {
        SpellInfo const* sorInfo = sSpellMgr.getSpellInfo(27827);
        if (sorInfo != nullptr)
        {
            Spell* sor = sSpellMgr.newSpell(this, sorInfo, true, nullptr);
            SpellCastTargets targets(getGuid());
            sor->prepare(&targets);
        }
    }

    clearHealthBatch();

    if (getClass() == WARRIOR)
        setPower(POWER_TYPE_RAGE, 0);
    else if (WoW::isServerExpansion(WoW::Expansion::_WotLK) && getClass() == DEATHKNIGHT)
        setPower(POWER_TYPE_RUNIC_POWER, 0);

    if (m_bg)
    {
        m_bg->HookOnUnitDied(this);
        m_bg->HookOnPlayerDeath(this);
    }

    sHookInterface.OnDeath(this);
}

void Player::setCorpseData(LocationVector position, uint32_t mapId)
{
    m_corpseData.location = position;
    m_corpseData.mapId = mapId;
    m_corpseData.valid = true;
}

void Player::clearCorpseData()
{
    m_corpseData = CorpseData{};
}

bool Player::hasCorpseData() const
{
    return m_corpseData.valid;
}

LocationVector Player::getCorpseLocation() const
{
    return m_corpseData.location;
}

uint32_t Player::getCorpseMapId() const
{
    return m_corpseData.mapId;
}

bool Player::loadCorpseDataFromDB()
{
    auto result = CharacterDatabase.query(
        "SELECT positionx, positiony, positionz, orientation, mapId FROM corpses "
        "WHERE data REGEXP '^([^ ]+ ){4}%llu( |$)' LIMIT 1",
        static_cast<unsigned long long>(getGuid()));

    if (!result)
        return false;

    Field* fields = result->fetch();
    setCorpseData(
        LocationVector(fields[0].asFloat(), fields[1].asFloat(), fields[2].asFloat(), fields[3].asFloat()),
        fields[4].asUint32());
    return true;
}

void Player::setAllowedToCreateCorpse(bool allowed)
{
    m_isCorpseCreationAllowed = allowed;
}

bool Player::isAllowedToCreateCorpse() const
{
    return m_isCorpseCreationAllowed;
}

void Player::createCorpse()
{
    sObjectMgr.delinkCorpseForPlayer(this);
    sObjectMgr.deleteCorpseRecordsForPlayer(getGuid());

    if (!isAllowedToCreateCorpse())
    {
        setAllowedToCreateCorpse(true);
        return;
    }

    if (!m_WorldMap)
        return;

    const auto corpse = m_WorldMap->getObjectFactory().createCorpse();
    if (!corpse)
        return;

    corpse->SetInstanceID(GetInstanceID());
    corpse->create(this, GetMapId(), GetPosition());

    corpse->setZoneId(getZoneId());

    corpse->setRace(getRace());
    corpse->setSkinColor(getSkinColor());

    corpse->setFace(getFace());
    corpse->setHairStyle(getHairStyle());
    corpse->setHairColor(getHairColor());
    corpse->setFacialFeatures(getFacialFeatures());

    corpse->setFlags(CORPSE_FLAG_UNK1);

    corpse->setDisplayId(getDisplayId());

    if (m_bg)
    {
        removeDynamicFlags(U_DYN_FLAG_LOOTABLE);
        removeUnitFlags(UNIT_FLAG_SKINNABLE);

        loot.gold = 0;

        corpse->generateLoot();
        if (m_lootableOnCorpse)
            corpse->setDynamicFlags(1);
        else
            corpse->setFlags(CORPSE_FLAG_UNK1 | CORPSE_FLAG_HIDDEN_HELM | CORPSE_FLAG_HIDDEN_CLOAK | CORPSE_FLAG_LOOT);

        m_lootableOnCorpse = false;
    }
    else
    {
        corpse->loot.gold = 0;
    }

    for (uint8_t slot = 0; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        if (Item* item = getItemInterface()->GetInventoryItem(slot))
        {
            const uint32_t displayId = item->getItemProperties()->DisplayInfoID;
            const auto inventoryType = static_cast<uint16_t>(item->getItemProperties()->InventoryType);

            const uint32_t itemId = static_cast<uint16_t>(displayId) | inventoryType << 24;
            corpse->setItem(slot, itemId);
        }
    }

    corpse->saveToDB();

    // Corpse routing only needs the map. The concrete instance is resolved through
    // the player's/group's InstanceSaved binding when entering the dungeon.
    setCorpseData(corpse->GetPosition(), corpse->GetMapId());

    // createCorpse() only allocates the object. The corpse enters the
    // WorldObjectRegistry/SpatialIndex/VisibilitySystem exactly once here
    m_WorldMap->getObjectFactory().attachToWorld(corpse);
}

void Player::spawnCorpseBody()
{
    if (const auto corpse = (m_WorldMap ? m_WorldMap->getRegistry().getCorpseByOwner(this->getGuidLow()) : nullptr))
    {
        if (m_lootableOnCorpse && corpse->getDynamicFlags() != 1)
            corpse->setDynamicFlags(1);

        if (!corpse->IsInWorld() && m_WorldMap != nullptr)
            m_WorldMap->getObjectFactory().attachToWorld(corpse);

        corpse->setOwnerNotifyMap(getGuid());

        // Persistent corpse data is authoritative for routing. Do not overwrite
        // it with a runtime corpse from the player's current map.
        if (!hasCorpseData())
            setCorpseData(corpse->GetPosition(), corpse->GetMapId());
    }
}

void Player::spawnCorpseBones()
{
    Corpse* corpse = nullptr;

    if (m_WorldMap)
    {
        corpse = m_WorldMap->getRegistry().getCorpseByOwner(getGuidLow());

        // Corpse ownership is stored as the full player GUID. Keep a direct
        // fallback here so reclaim is not dependent on the registry helper's
        // low-guid conversion. This is especially important for corpses loaded
        // together with an unloaded instance.
        if (!corpse)
        {
            std::vector<Corpse*> corpses;
            m_WorldMap->getRegistry().snapshotCorpses(corpses);

            for (Corpse* candidate : corpses)
            {
                if (candidate && candidate->getOwnerGuid() == getGuid())
                {
                    corpse = candidate;
                    break;
                }
            }
        }
    }

    if (corpse && corpse->getCorpseState() == CORPSE_STATE_BODY)
    {
        // Convert the runtime corpse even when it has only just been restored
        // with the instance. spawnBones() clears owner/equipment and removes the
        // persistent body from the database.
        corpse->spawnBones();

        if (corpse->IsInWorld())
        {
            sObjectMgr.addCorpseDespawnTime(corpse);

            // The entering player may already have received the corpse create
            // packet before onWorldPortAck() performs the resurrection. Refresh
            // visibility after the conversion so clients immediately see bones
            // instead of the previously dressed body.
            if (WorldMap* corpseMap = corpse->getWorldMap())
                corpseMap->refreshVisibilityForObject(corpse);
        }
    }
    else if (!corpse && hasCorpseData() && m_WorldMap &&
             getCorpseMapId() == m_WorldMap->getBaseMap()->getMapId())
    {
        // The corpse belongs to this map, but no body exists in the destination
        // WorldMap. This is the expected case when the old instance save expired:
        // startup keeps the corpse row as an orphan (instanceId = 0) so the ghost
        // can still route back to the correct map. Once the player successfully
        // enters that map and is resurrected, the old body no longer has a world
        // in which it can exist, so remove the persistent orphan now.
        sObjectMgr.deleteCorpseRecordsForPlayer(getGuid());
    }

    clearCorpseData();
}

void Player::repopRequest()
{
    sEventMgr.RemoveEvents(this, EVENT_PLAYER_CHECKFORCHEATS);
    sEventMgr.RemoveEvents(this, EVENT_PLAYER_FORCED_RESURRECT);

    if (hasCorpseData())
    {
        const auto corpseMap = sMapMgr.findBaseMap(getCorpseMapId());
        if (corpseMap && corpseMap->isInstanceableMap())
        {
            if (const auto corpse = (m_WorldMap ? m_WorldMap->getRegistry().getCorpseByOwner(getGuidLow()) : nullptr))
                corpse->resetDeathClock();

            resurrect();
            repopAtGraveyard(GetPositionX(), GetPositionY(), GetPositionZ(), GetMapId());
            return;
        }
    }

    if (auto transport = this->GetTransport())
    {
        transport->RemovePassenger(this);
        this->obj_movement_info.clearTransportData();

        repopAtGraveyard(GetPositionX(), GetPositionY(), GetPositionZ(), GetMapId());
        return;
    }

    setDeathState(CORPSE);

    if (IsInWorld())
        getWorldMap()->refreshVisibilityForObject(this);

    removeUnitFlags(UNIT_FLAG_SKINNABLE);

    const bool hasCorpse = m_bg ? m_bg->CreateCorpse(this) : true;
    if (hasCorpse)
        createCorpse();

    buildRepop();

    if (!m_bg || (m_bg && m_bg->hasStarted()))
    {
        if (const auto mapInfo = sMySQLStore.getWorldMapInfo(GetMapId()))
        {
            if (mapInfo->isWorldMap() || mapInfo->isBattlegroundOrArena())
                repopAtGraveyard(GetPositionX(), GetPositionY(), GetPositionZ(), GetMapId());
            else
                repopAtGraveyard(mapInfo->repopx, mapInfo->repopy, mapInfo->repopz, mapInfo->repopmapid);

            switch (mapInfo->mapid)
            {
                case 533: // Naxx
                case 550: // The Eye
                case 552: // The Arcatraz
                case 553: // The Botanica
                case 554: // The Mechanar
                    resurrect();
                    return;
                default:
                    break;
            }
        }
        else
        {
            repopAtGraveyard(getBindPosition().x, getBindPosition().y, getBindPosition().z, getBindMapId());
        }
    }

    if (hasCorpse)
    {
        spawnCorpseBody();

        if (hasCorpseData())
            if (const auto corpse = (m_WorldMap ? m_WorldMap->getRegistry().getCorpseByOwner(getGuidLow()) : nullptr))
                corpse->resetDeathClock();

        SmsgDeathReleaseLoc managedPacket(m_mapId, m_position);
        getSession()->sendManagedPacket(managedPacket);

        SmsgCorpseReclaimDelay managedReclaimPacket(CORPSE_RECLAIM_TIME_MS);
        getSession()->sendManagedPacket(managedReclaimPacket);
    }
}

void Player::repopAtGraveyard(float ox, float oy, float oz, uint32_t mapId)
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && hasAuraWithAuraEffect(SPELL_AURA_PREVENT_RESURRECTION))
        return;

    bool first = true;

    LocationVector currentLocation(ox, oy, oz);
    LocationVector finalDestination;
    LocationVector temp;

    if (!m_bg || !m_bg->HookHandleRepop(this))
    {
        float closestDistance = 999999.0f;

        MySQLStructure::Graveyards const* graveyard = nullptr;
        for (const auto& graveyardStore : *sMySQLStore.getGraveyardsStore())
        {
            graveyard = sMySQLStore.getGraveyard(graveyardStore.second.id);
            if (graveyard->mapId == mapId && (graveyard->factionId == getTeam() || graveyard->factionId == 3))
            {
                temp.changeCoords({ graveyard->position_x, graveyard->position_y, graveyard->position_z });
                const float distance = currentLocation.distanceSquare(temp);
                if (first || distance < closestDistance)
                {
                    first = false;
                    closestDistance = distance;
                    finalDestination = temp;
                }
            }
        }

        if (first && graveyard)
        {
            finalDestination.changeCoords({ graveyard->position_x, graveyard->position_y, graveyard->position_z });
            first = false;
        }
    }
    else
    {
        return;
    }

    if (sHookInterface.OnRepop(this) && !first)
        safeTeleport(mapId, 0, finalDestination);
}

void Player::resurrect()
{
    if (!sHookInterface.OnResurrect(this))
        return;

    sEventMgr.RemoveEvents(this, EVENT_PLAYER_FORCED_RESURRECT);

    if (m_resurrectHealth)
        setHealth(std::min(m_resurrectHealth, getMaxHealth()));

    if (m_resurrectMana)
        setPower(POWER_TYPE_MANA, m_resurrectMana);

    m_resurrectHealth = m_resurrectMana = 0;

    spawnCorpseBones();

    removeAllNegativeAuras();

    uint32_t AuraIds[] = { 20584, 9036, 8326, 55164, 0 };
    removeAllAurasById(AuraIds);

    removePlayerFlags(PLAYER_FLAG_DEATH_WORLD_ENABLE);
    setDeathState(ALIVE);

    if (IsInWorld())
        getWorldMap()->refreshVisibilityForObject(this);

    if (m_resurrecter && IsInWorld() && m_resurrectInstanceID == static_cast<uint32_t>(GetInstanceID()))
        safeTeleport(m_resurrectMapId, m_resurrectInstanceID, m_resurrectPosition);

    m_resurrecter = 0;
    setMoveLandWalk();

    // Recast passive spells that were not death persistent
    for (const auto& spellId : m_spellSet)
    {
        const auto* spellInfo = sSpellMgr.getSpellInfo(spellId);
        if (spellInfo != nullptr && spellInfo->isPassive() && !spellInfo->isDeathPersistent())
            castSpell(this, spellInfo, true);
    }

    for (uint8_t i = 0; i < 7; ++i)
        m_schoolImmunityList[i] = 0;

    if (m_bg)
        m_bg->HookOnPlayerResurrect(this);
}

void Player::buildRepop()
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        SmsgPreResurrect managedPacket(getGuid());
        getSession()->sendManagedPacket(managedPacket);
    }

    uint32_t AuraIds[] = { 20584, 9036, 8326, 0 };
    removeAllAurasById(AuraIds);

    setHealth(1);

    SpellCastTargets target(getGuid());

    // the wisp form of the night elves comes on top of the ghost aura
    if (getRace() == RACE_NIGHTELF)
    {
        SpellInfo const* spellInfo = sSpellMgr.getSpellInfo(20584);
        Spell* spell = sSpellMgr.newSpell(this, spellInfo, true, nullptr);
        spell->prepare(&target);
    }

    SpellInfo const* spellInfo = sSpellMgr.getSpellInfo(8326);
    Spell* spell = sSpellMgr.newSpell(this, spellInfo, true, nullptr);
    spell->prepare(&target);

    sendStopMirrorTimerPacket(MIRROR_TYPE_FATIGUE);
    sendStopMirrorTimerPacket(MIRROR_TYPE_BREATH);
    sendStopMirrorTimerPacket(MIRROR_TYPE_FIRE);

    addPlayerFlags(PLAYER_FLAG_DEATH_WORLD_ENABLE);

    setMoveRoot(false);
    setMoveWaterWalk();
}

void Player::calcDeathDurabilityLoss(double percent)
{
    SmsgDurabilityDamageDeath managedPacket(static_cast<uint32_t>(percent));
    getSession()->sendManagedPacket(managedPacket);

    for (uint8_t i = 0; i < EQUIPMENT_SLOT_END; ++i)
    {
        if (Item* item = getItemInterface()->GetInventoryItem(i))
        {
            const uint32_t maxDurability = item->getMaxDurability();
            const uint32_t durability = item->getDurability();
            if (durability)
            {
                int32_t newDurability = static_cast<uint32_t>(maxDurability * percent);
                newDurability = durability - newDurability;
                if (newDurability < 0)
                    newDurability = 0;

                if (newDurability <= 0)
                    applyItemMods(item, i, false, true);

                item->setDurability(static_cast<uint32_t>(newDurability));
                item->m_isDirty = true;
            }
        }
    }
}

void Player::setResurrecterGuid(uint64_t guid) { m_resurrecter = guid; }
void Player::setResurrectHealth(uint32_t health) { m_resurrectHealth = health; }
void Player::setResurrectMana(uint32_t mana) { m_resurrectMana = mana; }
void Player::setResurrectInstanceId(uint32_t id) { m_resurrectInstanceID = id; }
void Player::setResurrectMapId(uint32_t id) { m_resurrectMapId = id; }
void Player::setResurrectPosition(LocationVector position) { m_resurrectPosition = position; }

uint64_t Player::getAreaSpiritHealerGuid() const { return m_areaSpiritHealerGuid; }
void Player::setAreaSpiritHealerGuid(uint64_t guid) { m_areaSpiritHealerGuid = guid; }

void Player::setFullHealthMana()
{
    if (isDead())
        resurrect();

    setHealth(getMaxHealth());
    setPower(POWER_TYPE_MANA, getMaxPower(POWER_TYPE_MANA));
    setPower(POWER_TYPE_ENERGY, getMaxPower(POWER_TYPE_ENERGY));
    setPower(POWER_TYPE_FOCUS, getMaxPower(POWER_TYPE_FOCUS));
}

void Player::setResurrect()
{
    resurrect();

    setMoveRoot(false);
    setSpeedRate(TYPE_RUN, getSpeedRate(TYPE_RUN, false), true);
    setSpeedRate(TYPE_SWIM, getSpeedRate(TYPE_SWIM, false), true);
    setMoveLandWalk();

    setFullHealthMana();
}

//////////////////////////////////////////////////////////////////////////////////////////
// Bind
void Player::setBindPoint(float x, float y, float z, float o, uint32_t mapId, uint32_t zoneId)
{
    m_bindData.location = { x, y, z, o };
    m_bindData.mapId = mapId;
    m_bindData.zoneId = zoneId;
}

LocationVector Player::getBindPosition() const { return m_bindData.location; }
uint32_t Player::getBindMapId() const { return m_bindData.mapId; }
uint32_t Player::getBindZoneId() const { return m_bindData.zoneId; }

//////////////////////////////////////////////////////////////////////////////////////////
// Battleground Entry
void Player::setBGEntryPoint(float x, float y, float z, float o, uint32_t mapId, int32_t instanceId)
{
    // a queue joined from inside a battleground keeps the point the player came from
    if (const auto* baseMap = sMapMgr.findBaseMap(mapId); baseMap && baseMap->isBattlegroundOrArena() && hasValidBGEntryPoint())
        return;

    m_bgEntryData.location = { x, y, z, o };
    m_bgEntryData.mapId = mapId;
    m_bgEntryData.instanceId = instanceId;
}

LocationVector Player::getBGEntryPosition() const { return m_bgEntryData.location; }
uint32_t Player::getBGEntryMapId() const { return m_bgEntryData.mapId; }
int32_t Player::getBGEntryInstanceId() const { return m_bgEntryData.instanceId; }

bool Player::hasValidBGEntryPoint() const
{
    const auto& location = m_bgEntryData.location;
    return location.x != 0.0f || location.y != 0.0f || location.z != 0.0f || location.o != 0.0f;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Charter
void Player::unsetCharter(uint8_t charterType) { m_charters[charterType] = nullptr; }
Charter const* Player::getCharter(uint8_t charterType) { return m_charters[charterType]; }

bool Player::canSignCharter(Charter const* charter, Player* requester)
{
    if (charter == nullptr || requester == nullptr)
        return false;

    if (charter->getCharterType() >= CHARTER_TYPE_ARENA_2V2 && getArenaTeam(charter->getCharterType() - 1U) != nullptr)
        return false;

    if (charter->getCharterType() == CHARTER_TYPE_GUILD && isInGuild())
        return false;

    if (m_charters[charter->getCharterType()] || requester->getTeam() != getTeam() || this == requester)
        return false;

    return true;
}

void Player::initialiseCharters()
{
    for (uint8_t i = 0; i < NUM_CHARTER_TYPES; ++i)
        m_charters[i] = sObjectMgr.getCharterByGuid(GetNewGUID(), static_cast<CharterTypes>(i));
}

//////////////////////////////////////////////////////////////////////////////////////////
// Guild
void Player::setInvitedByGuildId(uint32_t GuildId) { m_invitedByGuildId = GuildId; }
uint32_t Player::getInvitedByGuildId() const { return m_invitedByGuildId; }
Guild* Player::getGuild() const { return getGuildId() ? sGuildMgr.getGuildById(getGuildId()) : nullptr; }
bool Player::isInGuild() { return getGuild() != nullptr; }

uint32_t Player::getGuildRankFromDB()
{
    if (auto result = CharacterDatabase.query("SELECT playerid, guildRank FROM guild_members WHERE playerid = %u", WoWGuid::getLowGuidFromRaw(getGuid())))
    {
        Field* fields = result->fetch();
        return fields[1].asUint32();
    }

    return 0;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Group
void Player::setGroupInviterId(uint32_t inviterId) { m_grouIdpInviterId = inviterId; }
uint32_t Player::getGroupInviterId() const { return m_grouIdpInviterId; }
bool Player::isAlreadyInvitedToGroup() const { return m_grouIdpInviterId != 0; }

bool Player::isInGroup() const { return m_playerInfo && m_playerInfo->m_Group; }

Group* Player::getGroup() const { return m_playerInfo ? m_playerInfo->m_Group : nullptr; }

bool Player::isGroupLeader() const
{
    if (m_playerInfo->m_Group != nullptr)
    {
        if (m_playerInfo->m_Group->GetLeader() == m_playerInfo)
            return true;
    }
    return false;
}

int8_t Player::getSubGroupSlot() const { return m_playerInfo->subGroup; }

uint32_t Player::getGroupUpdateFlags() const { return m_groupUpdateFlags; }

void Player::setGroupUpdateFlags(uint32_t flags)
{
    if (getGroup())
        m_groupUpdateFlags = flags;
}

void Player::addGroupUpdateFlag(uint32_t flag)
{
    if (getGroup())
        m_groupUpdateFlags |= flag;
}

uint16_t Player::getGroupStatus()
{
    uint16_t status = MEMBER_STATUS_ONLINE;
    if (isPvpFlagSet())
        status |= MEMBER_STATUS_PVP;
    if (getDeathState() == CORPSE)
        status |= MEMBER_STATUS_DEAD;
    else if (isDead())
        status |= MEMBER_STATUS_GHOST;
    if (isFfaPvpFlagSet())
        status |= MEMBER_STATUS_PVP_FFA;
    if (hasPlayerFlags(PLAYER_FLAG_AFK))
        status |= MEMBER_STATUS_AFK;
    if (hasPlayerFlags(PLAYER_FLAG_DND))
        status |= MEMBER_STATUS_DND;

    return status;
}

void Player::sendUpdateToOutOfRangeGroupMembers()
{
    if (m_groupUpdateFlags == GROUP_UPDATE_FLAG_NONE)
        return;

    if (auto group = getGroup())
        group->UpdateOutOfRangePlayer(this, true);

    m_groupUpdateFlags = GROUP_UPDATE_FLAG_NONE;

    if (Pet* pet = getPet())
        pet->resetAuraUpdateMaskForRaid();
}

void Player::eventGroupFullUpdate()
{
    if (m_playerInfo->m_Group)
        m_playerInfo->m_Group->UpdateAllOutOfRangePlayersFor(this);
}

bool Player::isSendOnlyRaidgroupSet() const { return m_sendOnlyRaidgroup; }
void Player::setSendOnlyRaidgroup(bool set) { m_sendOnlyRaidgroup = set; }

LocationVector Player::getLastGroupPosition() const { return m_lastGroupPosition; }

//////////////////////////////////////////////////////////////////////////////////////////
// Channels
void Player::joinedChannel(Channel* channel)
{
    if (channel == nullptr)
        return;

    std::lock_guard<std::mutex> guard(m_mutexChannel);
    m_channels.insert(channel);
}

void Player::leftChannel(Channel* channel)
{
    if (channel == nullptr)
        return;

    std::lock_guard<std::mutex> guard(m_mutexChannel);
    m_channels.erase(channel);
}

void Player::updateChannels()
{
    auto areaEntry = MapManagement::AreaManagement::AreaStorage::getAreaById(getZoneId());

    // TODO: verify if this is needed anymore in < wotlk
    // Correct zone for Hall of Legends
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        if (GetMapId() == 450)
            areaEntry = MapManagement::AreaManagement::AreaStorage::getAreaById(2917);
        // Correct zone for Champions' Hall
        else if (GetMapId() == 449)
            areaEntry = MapManagement::AreaManagement::AreaStorage::getAreaById(2918);
    }

    // Update only default channels
    for (auto const& channelDbc : sChatChannelsStore | std::views::values)
    {
        Channel* oldChannel = nullptr;

        {
            std::scoped_lock lock(m_mutexChannel);
            for (auto* channel : m_channels)
            {
                if (channel->getChannelId() == channelDbc.id)
                {
                    // Found same channel
                    oldChannel = channel;
                    break;
                }
            }
        }

        if (sChannelMgr.canPlayerJoinDefaultChannel(this, areaEntry, &channelDbc))
        {
            auto channelName = sChannelMgr.generateChannelName(&channelDbc, areaEntry);

            auto newChannel = sChannelMgr.getOrCreateChannel(channelName, this, channelDbc.id);
            if (newChannel == nullptr)
            {
                // should not happen
                sLogger.failure("Player::updateChannels : Could not create new channel {} with name {}", channelDbc.id, channelName);
                continue;
            }

            if (newChannel != oldChannel && !newChannel->hasMember(this))
            {
                // Join new channel
                newChannel->attemptJoin(this, "", true);
                // Leave old channel if it exists
                if (oldChannel != nullptr)
                    oldChannel->leaveChannel(this, false);
            }
        }
        else
        {
            // Leave old channel if it exists
            if (oldChannel != nullptr)
                oldChannel->leaveChannel(this);
        }
    }
}

void Player::removeAllChannels()
{
    std::set<Channel*> removeList;
    m_mutexChannel.lock();

    for (const auto& channel : m_channels)
        removeList.insert(channel);

    m_mutexChannel.unlock();

    auto itr = removeList.begin();
    while (itr != removeList.end())
    {
        (*itr)->leaveChannel(this);
        itr = removeList.erase(itr);
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// ArenaTeam
void Player::setArenaTeam(uint8_t type, ArenaTeam* arenaTeam)
{
    m_arenaTeams[type] = arenaTeam;

    if (arenaTeam)
        getSession()->systemMessage("You are now a member of the arena team '{}'.", arenaTeam->m_name);
}

ArenaTeam* Player::getArenaTeam(uint8_t type)
{
    if (type >= std::size(m_arenaTeams))
        return nullptr;

    return m_arenaTeams[type];
}

bool Player::isInArenaTeam(uint8_t type) const
{
    return type < std::size(m_arenaTeams) && m_arenaTeams[type] != nullptr;
}

void Player::initialiseArenaTeam()
{
    for (uint8_t i = 0; i < NUM_ARENA_TEAM_TYPES; ++i)
    {
        m_arenaTeams[i] = sObjectMgr.getArenaTeamByGuid(getGuidLow(), i);
        if (m_arenaTeams[i] != nullptr)
        {
            setArenaTeamId(i, m_arenaTeams[i]->m_id);

            if (m_arenaTeams[i]->m_leader == getGuidLow())
                setArenaTeamMemberRank(i, 0);
            else
                setArenaTeamMemberRank(i, 1);
        }
    }
}

void Player::addArenaPoints(uint32_t arenaPoints, bool sendUpdate)
{
    this->m_arenaPoints += arenaPoints;
    if (this->m_arenaPoints > worldConfig.limit.maxArenaPoints)
        this->m_arenaPoints = worldConfig.limit.maxArenaPoints;

    if (sendUpdate)
        this->updateArenaPoints();
}

uint32_t Player::getArenaPoints() const { return m_arenaPoints; }

void Player::removeArenaPoints(uint32_t arenaPoints, bool sendUpdate)
{
    int32_t newPoints = this->m_arenaPoints;
    newPoints -= arenaPoints;
    if (newPoints < 0)
        newPoints = 0;

    this->m_arenaPoints = newPoints;

    if (sendUpdate)
        this->updateArenaPoints();
}

void Player::updateArenaPoints()
{
    this->setArenaCurrency(this->m_arenaPoints);

    this->updateKnownCurrencies(43307, true);
}

void Player::setInviteArenaTeamId(uint32_t id) { m_inviteArenaTeamId = id; }
uint32_t Player::getInviteArenaTeamId() const { return m_inviteArenaTeamId; }

//////////////////////////////////////////////////////////////////////////////////////////
// Honor
void Player::addHonor(uint32_t honorPoints, bool sendUpdate)
{
    if (this->GetMapId() == 559 || this->GetMapId() == 562 || this->GetMapId() == 572)
        return;

    this->m_honorPoints += honorPoints;
    this->m_honorToday += honorPoints;
    if (this->m_honorPoints > worldConfig.limit.maxHonorPoints)
        this->m_honorPoints = worldConfig.limit.maxHonorPoints;

    if (sendUpdate)
        this->updateHonor();
}

uint32_t Player::getHonor() const { return m_honorPoints; }

void Player::removeHonor(uint32_t honorPoints, bool sendUpdate)
{
    int32_t newPoints = this->m_honorPoints;
    newPoints -= honorPoints;
    if (newPoints < 0)
        newPoints = 0;

    this->m_honorPoints = newPoints;

    if (sendUpdate)
        this->updateHonor();
}

void Player::updateHonor()
{
    this->setFieldKills((this->m_killsToday | this->m_killsYesterday << 16));
    this->setContributionToday(this->m_honorToday);
    this->setContributionYesterday(this->m_honorYesterday);

    this->setHonorCurrency(this->m_honorPoints);
    this->setLifetimeHonorableKills(this->m_killsLifetime);

    // 1.12 has its own values for kills and honor, dishonorable kills are the high half
    if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
    {
        setField<uint32_t>(PlayerField::FieldSessionKills, m_killsToday & 0xFFFF);
        setField<uint32_t>(PlayerField::FieldYesterdayKills, m_killsYesterday & 0xFFFF);
        setField<uint32_t>(PlayerField::FieldYersterdayContribution, m_honorYesterday);
    }

    this->updateKnownCurrencies(43308, true);
}

void Player::rolloverHonor()
{
    uint32_t current_val = (g_localTime.tm_year << 16) | g_localTime.tm_yday;
    if (current_val != m_honorRolloverTime)
    {
        m_honorRolloverTime = current_val;
        m_honorYesterday = m_honorToday;
        m_killsYesterday = m_killsToday;
        m_honorToday = m_killsToday = 0;
    }
}

uint32_t Player::getHonorToday() const { return m_honorToday; }
uint32_t Player::getHonorYesterday() const { return m_honorYesterday; }
uint32_t Player::getHonorless() const { return m_honorless; }
void Player::incrementHonorless() { m_honorless++; }
void Player::decrementHonorless() { m_honorless > 0 ? m_honorless-- : m_honorless = 0; }

void Player::incrementKills(uint32_t count)
{
    if (count)
    {
        m_killsToday += count;
        m_killsLifetime += count;
        return;
    }

    m_killsToday++;
    m_killsLifetime++;
}

uint32_t Player::getKillsToday() const { return m_killsToday; }
uint32_t Player::getKillsLifetime() const { return m_killsLifetime; }
uint32_t Player::getKillsYesterday() const { return m_killsYesterday; }

//////////////////////////////////////////////////////////////////////////////////////////
// PvP
void Player::resetPvPTimer() { m_pvpTimer = worldConfig.getIntRate(INTRATE_PVPTIMER); }
void Player::stopPvPTimer() { m_pvpTimer = 0; }

void Player::setupPvPOnLogin()
{
    eventExploration();

    const auto areaTableEntry = this->GetArea();

    if (areaTableEntry != nullptr && isAlive() &&
        (areaTableEntry->team == AREAC_CONTESTED ||
            (isTeamAlliance() && areaTableEntry->team == AREAC_HORDE_TERRITORY) ||
            (isTeamHorde() && areaTableEntry->team == AREAC_ALLIANCE_TERRITORY)))
        castSpell(this, PLAYER_HONORLESS_TARGET_SPELL, true);
}

void Player::updatePvPArea()
{
    auto areaTableEntry = this->GetArea();
    if (areaTableEntry == nullptr)
        return;

    if (hasPlayerFlags(PLAYER_FLAG_GM))
    {
        if (isPvpFlagSet())
            removePvpFlag();
        else
            stopPvPTimer();

        removeFfaPvpFlag();
        return;
    }

    if ((areaTableEntry->team == AREAC_ALLIANCE_TERRITORY && isTeamAlliance()) || (areaTableEntry->team == AREAC_HORDE_TERRITORY && isTeamHorde()))
    {
        if (!hasPlayerFlags(PLAYER_FLAG_PVP_TOGGLE) && !m_pvpTimer)
            resetPvPTimer();
    }
    else
    {
        if (areaTableEntry->flags & MapManagement::AreaManagement::AREA_FLAG_CAPITAL)
        {
            if ((areaTableEntry->team == AREAC_ALLIANCE_TERRITORY && isTeamHorde()) || (areaTableEntry->team == AREAC_HORDE_TERRITORY && isTeamAlliance()))
            {
                if (!isPvpFlagSet())
                    setPvpFlag();
                else
                    stopPvPTimer();
                return;
            }
        }

        if (areaTableEntry->zone)
        {
            if (auto at2 = AreaStorage::getAreaById(areaTableEntry->zone))
            {
                if ((at2->team == AREAC_ALLIANCE_TERRITORY && isTeamAlliance()) || (at2->team == AREAC_HORDE_TERRITORY && isTeamHorde()))
                {
                    if (!hasPlayerFlags(PLAYER_FLAG_PVP_TOGGLE) && !m_pvpTimer)
                        resetPvPTimer();

                    return;
                }

                if (at2->flags & MapManagement::AreaManagement::AREA_FLAG_CAPITAL)
                {
                    if ((at2->team == AREAC_ALLIANCE_TERRITORY && isTeamHorde()) || (at2->team == AREAC_HORDE_TERRITORY && isTeamAlliance()))
                    {
                        if (!isPvpFlagSet())
                            setPvpFlag();
                        else
                            stopPvPTimer();
                        return;
                    }
                }
            }
        }

        if (areaTableEntry->team == AREAC_SANCTUARY || areaTableEntry->flags & AREA_FLAG_SANCTUARY)
        {
            if (isPvpFlagSet())
                removePvpFlag();
            else
                stopPvPTimer();

            removeFfaPvpFlag();
            setSanctuaryFlag();
        }
        else
        {
            removeSanctuaryFlag();

            if (sLogonCommHandler.getRealmType() == REALMTYPE_PVP || sLogonCommHandler.getRealmType() == REALMTYPE_RPPVP)
            {
                if (!isPvpFlagSet())
                    setPvpFlag();
                else
                    stopPvPTimer();
            }

            if (sLogonCommHandler.getRealmType() == REALMTYPE_NORMAL || sLogonCommHandler.getRealmType() == REALMTYPE_RP)
            {
                if (hasPlayerFlags(PLAYER_FLAG_PVP_TOGGLE))
                {
                    if (!isPvpFlagSet())
                        setPvpFlag();
                }
                else if (!hasPlayerFlags(PLAYER_FLAG_PVP_TOGGLE) && isPvpFlagSet() && !m_pvpTimer)
                {
                    resetPvPTimer();
                }
            }

            if (areaTableEntry->flags & AREA_FLAG_ARENA)
            {
                if (!isPvpFlagSet())
                    setPvpFlag();

                setFfaPvpFlag();
            }
            else
            {
                removeFfaPvpFlag();
            }
        }
    }
}

void Player::togglePvP()
{
    if (sLogonCommHandler.getRealmType() == REALMTYPE_NORMAL || sLogonCommHandler.getRealmType() == REALMTYPE_RP)
    {
        if (m_pvpTimer > 0)
        {
            stopPvPTimer();

            addPlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                removePlayerFlags(PLAYER_FLAG_PVP_TIMER);

            if (!isPvpFlagSet())
                setPvpFlag();
        }
        else
        {
            if (isPvpFlagSet())
            {
                auto areaTableEntry = this->GetArea();
                if (areaTableEntry && (areaTableEntry->flags & MapManagement::AreaManagement::AREA_FLAG_CAPITAL))
                {
                    if ((areaTableEntry->team == AREAC_ALLIANCE_TERRITORY && isTeamHorde()) || (areaTableEntry->team == AREAC_HORDE_TERRITORY && isTeamAlliance()))
                    {
                    }
                    else
                    {
                        resetPvPTimer();
                    }
                }
                else
                {
                    resetPvPTimer();
                }

                removePlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                    addPlayerFlags(PLAYER_FLAG_PVP_TIMER);
            }
            else
            {
                addPlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                    removePlayerFlags(PLAYER_FLAG_PVP_TIMER);

                stopPvPTimer();
                setPvpFlag();
            }
        }
    }
    else if (sLogonCommHandler.getRealmType() == REALMTYPE_PVP || sLogonCommHandler.getRealmType() == REALMTYPE_RPPVP)
    {
        auto at = this->GetArea();
        if (at == nullptr)
            return;

        // This is where all the magic happens :P
        if ((at->team == AREAC_ALLIANCE_TERRITORY && isTeamAlliance()) || (at->team == AREAC_HORDE_TERRITORY && isTeamHorde()))
        {
            if (m_pvpTimer > 0)
            {
                // Means that we typed /pvp while we were "cooling down". Stop the timer.
                stopPvPTimer();

                addPlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                    removePlayerFlags(PLAYER_FLAG_PVP_TIMER);

                if (!isPvpFlagSet())
                    setPvpFlag();
            }
            else
            {
                if (isPvpFlagSet())
                {
                    // Start the "cooldown" timer.
                    resetPvPTimer();

                    removePlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                        addPlayerFlags(PLAYER_FLAG_PVP_TIMER);
                }
                else
                {
                    // Move into PvP state.
                    addPlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                        removePlayerFlags(PLAYER_FLAG_PVP_TIMER);

                    stopPvPTimer();
                    setPvpFlag();
                }
            }
        }
        else
        {
            if (at->zone)
            {
                auto at2 = MapManagement::AreaManagement::AreaStorage::getAreaById(at->zone);
                if (at2 && ((at2->team == AREAC_ALLIANCE_TERRITORY && isTeamAlliance()) || (at2->team == AREAC_HORDE_TERRITORY && isTeamHorde())))
                {
                    if (m_pvpTimer > 0)
                    {
                        // Means that we typed /pvp while we were "cooling down". Stop the timer.
                        stopPvPTimer();

                        addPlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                            removePlayerFlags(PLAYER_FLAG_PVP_TIMER);

                        if (!isPvpFlagSet())
                            setPvpFlag();
                    }
                    else
                    {
                        if (isPvpFlagSet())
                        {
                            // Start the "cooldown" timer.
                            resetPvPTimer();

                            removePlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                                addPlayerFlags(PLAYER_FLAG_PVP_TIMER);
                        }
                        else
                        {
                            // Move into PvP state.
                            addPlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                                removePlayerFlags(PLAYER_FLAG_PVP_TIMER);

                            stopPvPTimer();
                            setPvpFlag();
                        }
                    }
                    return;
                }
            }

            if (!hasPlayerFlags(PLAYER_FLAG_PVP_TOGGLE))
            {
                addPlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                    removePlayerFlags(PLAYER_FLAG_PVP_TIMER);
            }
            else
            {
                removePlayerFlags(PLAYER_FLAG_PVP_TOGGLE);
                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                    addPlayerFlags(PLAYER_FLAG_PVP_TIMER);
            }
        }
    }
}

void Player::updatePvPCurrencies()
{
    this->updateHonor();
    this->updateArenaPoints();
}

bool Player::hasPvPTitle(RankTitles title)
{
    if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
    {
        const auto index = static_cast<uint8_t>(title / 32);

        return (getKnownTitles(index) & 1ULL << static_cast<uint64_t>((title % 32))) != 0;
    }

    return false;
}

void Player::setKnownPvPTitle(RankTitles title, bool set)
{
    if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        return;

    if (!set && !hasPvPTitle(title))
        return;

    const auto index = static_cast<uint8_t>(title / 32);
    const uint64_t current = getKnownTitles(index);

    if (set)
        setKnownTitles(index, current | 1ULL << static_cast<uint64_t>((title % 32)));
    else
        setKnownTitles(index, current & ~1 << (title % 32));

    SmsgTitleEarned managedPacket(title, set ? 1 : 0);
    getSession()->sendManagedPacket(managedPacket);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Battleground
Battleground* Player::getBattleground() const { return m_bg; }
void Player::setBattleground(Battleground* bg) { m_bg = bg; }

Battleground* Player::getPendingBattleground() const { return m_pendingBattleground; }
void Player::setPendingBattleground(Battleground* bg) { m_pendingBattleground = bg; }

bool Player::isQueuedForBg() const { return m_isQueuedForBg; }
void Player::setIsQueuedForBg(bool set) { m_isQueuedForBg = set; }

bool Player::hasQueuedBgInstanceId() const { return m_queuedBgInstanceId != 0; }
uint32_t Player::getQueuedBgInstanceId() const { return m_queuedBgInstanceId; }
void Player::setQueuedBgInstanceId(uint32_t id) { m_queuedBgInstanceId = id; }

bool Player::isQueuedForRbg() const { return this->m_isQueuedForRbg; }
void Player::setIsQueuedForRbg(bool value) { this->m_isQueuedForRbg = value; }

void Player::removeFromBgQueue()
{
    if (!m_pendingBattleground)
        return;

    m_pendingBattleground->removePendingPlayer(this);
    m_session->systemMessage(getSession()->localizedWorldSrv(ServerString::SS_BG_REMOVE_QUEUE_INF));
}

bool Player::hasWonRbgToday() const { return this->m_hasWonRbgToday; }
void Player::setHasWonRbgToday(bool value) { this->m_hasWonRbgToday = value; }

void Player::setBgQueueType(uint32_t type) { this->m_bgQueueType = type; }
uint32_t Player::getBgQueueType() const { return this->m_bgQueueType; }

void Player::setBgQueueJoinTime(uint32_t time) { m_bgQueueJoinTime = time; }
uint32_t Player::getBgQueueJoinTime() const { return m_bgQueueJoinTime; }

bool Player::hasBgFlag() const { return m_bgHasFlag; }
void Player::setHasBgFlag(bool set) { m_bgHasFlag = set; }

void Player::setRoles(uint8_t role) { m_roles = role; }
uint8_t Player::retRoles() const { return m_roles; }

void Player::fillRandomBattlegroundReward(bool wonBattleground, uint32_t& honorPoints, uint32_t& arenaPoints)
{
    auto honorForSingleKill = HonorHandler::CalculateHonorPointsForKill(this->getLevel(), this->getLevel());

    if (wonBattleground)
    {
        if (this->m_hasWonRbgToday)
        {
            honorPoints = worldConfig.bg.honorableKillsRbg * honorForSingleKill;
            arenaPoints = worldConfig.bg.honorableArenaWinRbg;
        }
        else
        {
            honorPoints = worldConfig.bg.firstRbgHonorValueToday * honorForSingleKill;
            arenaPoints = worldConfig.bg.firstRbgArenaHonorValueToday;
        }
    }
    else
    {
        honorPoints = worldConfig.bg.honorByLosingRbg * honorForSingleKill;
        arenaPoints = worldConfig.bg.honorByLosingArenaRbg;
    }
}

void Player::applyRandomBattlegroundReward(bool wonBattleground)
{
    uint32_t honorPoints, arenaPoints;
    this->fillRandomBattlegroundReward(wonBattleground, honorPoints, arenaPoints);
    this->addHonor(honorPoints, false);
    this->addArenaPoints(arenaPoints, false);
    this->updatePvPCurrencies();

    // the bonus honor is configured in honorable kills, experience follows the same amount
    if (wonBattleground)
        HonorHandler::AddBattlegroundObjectiveXp(this, m_hasWonRbgToday ? worldConfig.bg.honorableKillsRbg : worldConfig.bg.firstRbgHonorValueToday);
    else
        HonorHandler::AddBattlegroundObjectiveXp(this, worldConfig.bg.honorByLosingRbg);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        this->modifyCurrency(CURRENCY_TYPE_HONOR_POINTS, static_cast<int32_t>(honorPoints));
        this->modifyCurrency(CURRENCY_TYPE_CONQUEST_POINTS, static_cast<int32_t>(arenaPoints));
    }
}

uint32_t Player::getLevelGrouping(uint32_t level) noexcept
{
    return std::min<uint32_t>(level / 10, BattlegroundDef::MAX_LEVEL_GROUP - 1);
}

uint32_t Player::getLevelGrouping() const noexcept
{
    return getLevelGrouping(getLevel());
}

//////////////////////////////////////////////////////////////////////////////////////////
// Quests
void Player::acceptQuest(uint64_t guid, uint32_t quest_id)
{
    bool bValid = false;
    bool hasquest = true;
    bool bSkipLevelCheck = false;

    QuestProperties const* questProperties = nullptr;

    Object* qst_giver = nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    if (wowGuid.isUnit() || wowGuid.isVehicle())
    {
        Creature* quest_giver = getWorldMapCreature(guid);
        if (quest_giver)
            qst_giver = quest_giver;
        else
            return;

        hasquest = quest_giver->HasQuest(quest_id, 1);
        if (quest_giver->isQuestGiver())
        {
            bValid = true;
            questProperties = sMySQLStore.getQuestProperties(quest_id);
        }
    }
    else if (wowGuid.isGameObject())
    {
        GameObject* quest_giver = getWorldMapGameObject(guid);
        if (quest_giver)
            qst_giver = quest_giver;
        else
            return;

        bValid = true;
        questProperties = sMySQLStore.getQuestProperties(quest_id);
    }
    else if (wowGuid.isItem())
    {
        Item* quest_giver = getItemInterface()->GetItemByGUID(guid);
        if (quest_giver)
            qst_giver = quest_giver;
        else
            return;

        bValid = true;
        bSkipLevelCheck = true;
        questProperties = sMySQLStore.getQuestProperties(quest_id);
    }
    else if (wowGuid.isPlayer())
    {
        Player* quest_giver = getWorldMapPlayer(guid);
        if (quest_giver)
            qst_giver = quest_giver;
        else
            return;

        bValid = true;
        questProperties = sMySQLStore.getQuestProperties(quest_id);
    }

    if (!qst_giver)
    {
        sLogger.debug("WORLD: Invalid questgiver GUID.");
        return;
    }

    if (!bValid || questProperties == nullptr)
    {
        sLogger.debug("WORLD: Creature is not a questgiver.");
        return;
    }

    if (hasQuestInQuestLog(questProperties->id))
        return;

    if (qst_giver->isCreature() && dynamic_cast<Creature*>(qst_giver)->m_escorter != nullptr)
    {
        m_session->systemMessage("You cannot accept this quest at this time.");
        return;
    }

    // Check the player hasn't already taken this quest, or it isn't available.
    const uint32_t status = sQuestMgr.CalcQuestStatus(qst_giver, this, questProperties, 3, bSkipLevelCheck);

    if ((!sQuestMgr.IsQuestRepeatable(questProperties) && hasQuestFinished(questProperties->id))
        || (status != QuestStatus::Available && status != QuestStatus::Repeatable && status != QuestStatus::AvailableChat)
        || !hasquest)
    {
        return;
    }

    const uint8_t log_slot = getFreeQuestSlot();
    if (log_slot >= getMaxQuestSlots())
    {
        sQuestMgr.SendQuestLogFull(this);
        return;
    }

    if ((questProperties->time != 0) && hasTimedQuestInQuestSlot())
    {
        sQuestMgr.SendQuestInvalid(INVALID_REASON_HAVE_TIMED_QUEST, this);
        return;
    }

    if (questProperties->count_receiveitems || questProperties->srcitem)
    {
        const uint32_t slots_required = questProperties->count_receiveitems;

        if (getItemInterface()->CalculateFreeSlots(nullptr) < slots_required)
        {
            getItemInterface()->buildInventoryChangeError(nullptr, nullptr, INV_ERR_BAG_FULL);
            sQuestMgr.SendQuestFailed(FAILED_REASON_INV_FULL, questProperties, this);
            return;
        }
    }

    auto* questLogEntry = createQuestLogInSlot(questProperties, log_slot);
    questLogEntry->updatePlayerFields();

    // If the quest should give any items on begin, give them the items.
    for (uint32_t receive_item : questProperties->receive_items)
    {
        if (receive_item)
        {
            if (auto itemHolder = sObjectMgr.createItem(receive_item, this))
            {
                auto* item = itemHolder.get();
                const auto [addResult, _] = getItemInterface()->AddItemToFreeSlot(std::move(itemHolder));
                if (addResult == ADD_ITEM_RESULT_OK)
                {
                    sendItemPushResultPacket(false, true, false,
                        getItemInterface()->LastSearchItemBagSlot(), getItemInterface()->LastSearchItemSlot(),
                        1, item->getEntry(), item->getPropertySeed(), item->getRandomPropertiesId(), getItemInterface()->GetItemCount(item->getEntry()), item->getGuid());
                }
            }
        }
    }

    if (questProperties->srcitem && questProperties->srcitem != questProperties->receive_items[0])
    {
        if (!qst_giver->isItem() || (qst_giver->getEntry() != questProperties->srcitem))
        {
            if (auto item = sObjectMgr.createItem(questProperties->srcitem, this))
            {
                item->setStackCount(questProperties->srcitemcount ? questProperties->srcitemcount : 1);
                getItemInterface()->AddItemToFreeSlot(std::move(item));
            }
        }
    }

    updateNearbyQuestGameObjects();

    const SpellAreaForQuestMapBounds saBounds = { sSpellMgr.mSpellAreaForQuestMap.lower_bound(quest_id), sSpellMgr.mSpellAreaForQuestMap.upper_bound(quest_id) };
    if (saBounds.first != saBounds.second)
    {
        for (auto itr = saBounds.first; itr != saBounds.second; ++itr)
        {
            if (itr->second->autoCast && itr->second->fitsToRequirements(this, getZoneId(), getAreaId()))
                if (!hasAurasWithId(itr->second->spellId))
                    castSpell(this, itr->second->spellId, true);
        }
    }

    sQuestMgr.OnQuestAccepted(this, questProperties, qst_giver);

    // Hook to Creature Script
    if (qst_giver->ToCreature() && qst_giver->ToCreature()->GetScript())
        qst_giver->ToCreature()->GetScript()->onQuestAccept(this, questProperties);

    sLogger.debug("WORLD: Added new QLE.");
    sHookInterface.OnQuestAccept(this, questProperties, qst_giver);

    // close the quest frame of the accepted quest; without it the client kept the frame open and carried it along to the next NPC
    if (getSession() != nullptr)
    {
        AscEmu::Packets::SmsgGossipComplete closePacket;
        getSession()->sendManagedPacket(closePacket);
    }
}

QuestLogEntry* Player::createQuestLogInSlot(QuestProperties const* questProperties, uint8_t slotId)
{
    if (slotId >= MAX_QUEST_LOG_SIZE)
        return nullptr;

    if (questProperties == nullptr)
    {
        m_questlog[slotId] = nullptr;
        return nullptr;
    }

    m_questlog[slotId] = std::make_unique<QuestLogEntry>(questProperties, this, slotId);
    return m_questlog[slotId].get();
}

bool Player::hasAnyQuestInQuestSlot() const
{
    for (auto& questlogSlot : m_questlog)
        if (questlogSlot != nullptr)
            return true;

    return false;
}

bool Player::hasQuestInQuestLog(uint32_t questId) const
{
    if (getQuestLogByQuestId(questId))
        return true;

    return false;
}

uint8_t Player::getFreeQuestSlot() const
{
    const uint32_t maxSlots = getMaxQuestSlots();
    for (uint8_t slotId = 0; slotId < maxSlots; ++slotId)
        if (m_questlog[slotId] == nullptr)
            return slotId;

    return static_cast<uint8_t>(maxSlots);
}

uint32_t Player::getMaxQuestSlots() const
{
    return WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC) ? MAX_QUEST_SLOT : 20;
}

QuestLogEntry* Player::getQuestLogByQuestId(uint32_t questId) const
{
    for (auto& questlogSlot : m_questlog)
        if (questlogSlot != nullptr)
            if (questlogSlot->getQuestProperties()->id == questId)
                return questlogSlot.get();

    return nullptr;
}

QuestLogEntry* Player::getQuestLogBySlotId(uint32_t slotId) const
{
    if (slotId < MAX_QUEST_LOG_SIZE)
        return m_questlog[slotId].get();

    return nullptr;
}

void Player::addQuestIdToFinishedDailies(uint32_t questId)
{
    {
        std::lock_guard<std::mutex> lock(m_mutextDailies);
        m_finishedDailies.insert(questId);
    }
    startAchievementCriteria(Achievements::StartCompleteDailyQuest, 0);
}

std::set<uint32_t> Player::getFinishedDailies() const
{
    std::lock_guard<std::mutex> lock(m_mutextDailies);
    return m_finishedDailies;
}

bool Player::hasQuestInFinishedDailies(uint32_t questId) const
{
    std::lock_guard<std::mutex> lock(m_mutextDailies);
    return m_finishedDailies.find(questId) != m_finishedDailies.end();
}

void Player::resetFinishedDailies()
{
    {
        std::lock_guard<std::mutex> lock(m_mutextDailies);
        m_finishedDailies.clear();
    }
    failAchievementCriteria(Achievements::FailDailyQuestsCleared, 0);
}

bool Player::hasTimedQuestInQuestSlot() const
{
    for (auto& questlogSlot : m_questlog)
        if (questlogSlot != nullptr && questlogSlot->getQuestProperties()->time != 0)
            return true;

    return false;
}

void Player::eventTimedQuestExpire(uint32_t questId)
{
    if (QuestLogEntry* questLogEntry = this->getQuestLogByQuestId(questId))
    {
        QuestProperties const* qst = questLogEntry->getQuestProperties();

        sQuestMgr.SendQuestUpdateFailedTimer(qst, this);

        if (const auto questScript = questLogEntry->getQuestScript())
            questScript->OnQuestCancel(this);

        questLogEntry->sendQuestFailed(true);
    }
}

uint32_t Player::getQuestSharerByDbId() const { return m_questSharer; }
void Player::setQuestSharerDbId(uint32_t id) { m_questSharer = id; }

void Player::addQuestToRemove(uint32_t questId) { m_removequests.insert(questId); }

void Player::addQuestToFinished(uint32_t questId)
{
    if (m_finishedQuests.find(questId) != m_finishedQuests.end())
        return;

    m_finishedQuests.insert(questId);
}

bool Player::hasQuestFinished(uint32_t questId) const
{
    return m_finishedQuests.find(questId) != m_finishedQuests.cend();
}

void Player::areaExploredQuestEvent(uint32_t questId)
{
    sQuestMgr.AreaExplored(this, questId);
}

void Player::clearQuest(uint32_t questId)
{
    m_finishedQuests.erase(questId);
    m_finishedDailies.erase(questId);
}

bool Player::hasQuestForItem(uint32_t itemId) const
{
    for (const auto& questLogEntry : m_questlog)
    {
        if (questLogEntry != nullptr)
        {
            QuestProperties const* questProperties = questLogEntry->getQuestProperties();

            // Check the item_quest_association table for an entry related to this item
            if (const auto* tempList = sQuestMgr.GetQuestAssociationListForItemId(itemId))
            {
                for (auto questAssiciation = tempList->cbegin(); questAssiciation != tempList->cend(); ++questAssiciation)
                    if ((*questAssiciation)->qst == questProperties && (getItemInterface()->GetItemCount(itemId) < (*questAssiciation)->item_count))
                        return true;
            }

            // No item_quest association found, check the quest requirements
            if (!questProperties->count_required_item)
                continue;

            for (uint8_t j = 0; j < MAX_REQUIRED_QUEST_ITEM; ++j)
                if (questProperties->required_item[j] == itemId && getItemInterface()->GetItemCount(itemId) < questProperties->required_itemcount[j])
                    return true;
        }
    }
    return false;
}

void Player::addQuestSpell(uint32_t spellId) { quest_spells.insert(spellId); }

//Only for Cast Quests
bool Player::hasQuestSpell(uint32_t spellId)
{
    if (!quest_spells.empty() && quest_spells.find(spellId) != quest_spells.end())
        return true;

    return false;
}

//Only for Cast Quests
void Player::removeQuestSpell(uint32_t spellId)
{
    if (!quest_spells.empty())
        quest_spells.erase(spellId);
}

void Player::addQuestMob(uint32_t entry) { quest_mobs.insert(entry); }

//Only for Kill Quests
bool Player::hasQuestMob(uint32_t entry)
{
    if (!quest_mobs.empty() && quest_mobs.find(entry) != quest_mobs.end())
        return true;

    return false;
}

//Only for Kill Quests
void Player::removeQuestMob(uint32_t entry)
{
    if (!quest_mobs.empty())
        quest_mobs.erase(entry);
}

void Player::addQuestKill(uint32_t questId, uint8_t reqId, uint32_t delay)
{
    if (!hasQuestInQuestLog(questId))
        return;

    if (delay)
    {
        sEventMgr.AddEvent(this, &Player::addQuestKill, questId, reqId, static_cast<uint32_t>(0), EVENT_PLAYER_UPDATE, delay, 1, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
        return;
    }

    if (QuestLogEntry* questLogEntry = getQuestLogByQuestId(questId))
    {
        if (QuestProperties const* quest = questLogEntry->getQuestProperties())
        {
            if (questLogEntry->getMobCountByIndex(reqId) >= quest->required_mob_or_go_count[reqId])
                return;

            questLogEntry->incrementMobCountForIndex(reqId);
            questLogEntry->sendUpdateAddKill(reqId);
            questLogEntry->updatePlayerFields();

            if (questLogEntry->canBeFinished())
                questLogEntry->sendQuestComplete();
        }
    }
}

void Player::updateNearbyQuestGameObjects()
{
    for (const auto& itr : getInRangeObjectsSet())
    {
        auto* obj = itr;
        if (obj == nullptr || !obj->isGameObject() || obj->isTransporter())
            continue;

        if (const auto gameobject = dynamic_cast<GameObject*>(obj))
        {
            const auto gobProperties = gameobject->GetGameObjectProperties();

            // Update dynamic flags for gameobjects with quests or item loot
            if (gameobject->isQuestGiver() || !gobProperties->itemMap.empty() || !gobProperties->goMap.empty())
            {
                gameobject->forceBuildUpdateValueForField(Version::gameObjectDynamicFlagsIndex(), this);
            }
        }
    }
}

std::set<uint32_t> Player::getFinishedQuests() const { return m_finishedQuests; }

//////////////////////////////////////////////////////////////////////////////////////////
// Social
void Player::loadFriendList()
{
    if (auto result = CharacterDatabase.query("SELECT * FROM social_friends WHERE character_guid = %u", getGuidLow()))
    {
        do
        {
            SocialFriends socialFriend;

            auto* const socialField = result->fetch();
            socialFriend.friendGuid = socialField[1].asUint32();
            socialFriend.note = socialField[2].asCString();

            m_socialIFriends.push_back(socialFriend);
        } while (result->nextRow());
    }
}

void Player::loadFriendedByOthersList()
{
    if (auto result = CharacterDatabase.query("SELECT character_guid FROM social_friends WHERE friend_guid = %u", getGuidLow()))
    {
        do
        {
            auto* const socialField = result->fetch();
            uint32_t friendedByGuid= socialField[0].asUint32();

            m_socialFriendedByGuids.push_back(friendedByGuid);
        } while (result->nextRow());
    }
}

void Player::loadIgnoreList()
{
    if (auto result = CharacterDatabase.query("SELECT * FROM social_ignores WHERE character_guid = %u", getGuidLow()))
    {
        do
        {
            auto* const ignoreField = result->fetch();
            uint32_t ignoreGuid = ignoreField[1].asUint32();

            m_socialIgnoring.push_back(ignoreGuid);
        } while (result->nextRow());
    }
}

void Player::addToFriendList(std::string name, std::string note)
{
    if (auto* targetPlayer = sObjectMgr.getPlayer(name.c_str()))
    {
        // we can not add us ;)
        if (targetPlayer->getGuidLow() == getGuidLow())
        {
            SmsgFriendStatus managedPacket(FRIEND_SELF, getGuid());
            getSession()->sendManagedPacket(managedPacket);
            return;
        }

        if (targetPlayer->isGMFlagSet())
        {
            SmsgFriendStatus managedPacket(FRIEND_NOT_FOUND);
            getSession()->sendManagedPacket(managedPacket);
            return;
        }

        if (isFriended(targetPlayer->getGuidLow()))
        {
            SmsgFriendStatus managedPacket(FRIEND_ALREADY, targetPlayer->getGuidLow());
            getSession()->sendManagedPacket(managedPacket);
            return;
        }

        if (targetPlayer->getPlayerInfo()->team != getInitialTeam() && !m_session->hasPermissions() && !worldConfig.player.isInterfactionFriendsEnabled)
        {
            SmsgFriendStatus managedPacket(FRIEND_ENEMY, targetPlayer->getGuidLow());
            getSession()->sendManagedPacket(managedPacket);
            return;
        }

        if (targetPlayer->getSession())
        {
            SmsgFriendStatus managedPacket(FRIEND_ADDED_ONLINE, targetPlayer->getGuidLow(), note, 1,
                targetPlayer->getZoneId(), targetPlayer->getLevel(), targetPlayer->getClass());
            getSession()->sendManagedPacket(managedPacket);
        }
        else
        {
            SmsgFriendStatus managedPacket(FRIEND_ADDED_OFFLINE, targetPlayer->getGuidLow());
            getSession()->sendManagedPacket(managedPacket);
        }

        // todo: missing FRIEND_LIST_FULL when friend list is full

        CharacterDatabase.execute("INSERT INTO social_friends VALUES(%u, %u, \'%s\')",
            getGuidLow(), targetPlayer->getGuidLow(), !note.empty() ? CharacterDatabase.escapeString(std::string(note)).c_str() : "");

        SocialFriends socialFriend;
        socialFriend.friendGuid = targetPlayer->getGuidLow();
        socialFriend.note = note;

        std::lock_guard<std::mutex> guard(m_mutexFriendList);
        m_socialIFriends.push_back(socialFriend);
    }
    else
    {
        SmsgFriendStatus managedPacket(FRIEND_NOT_FOUND);
        getSession()->sendManagedPacket(managedPacket);
    }
}

void Player::removeFromFriendList(uint32_t guid)
{
    if (isFriended(guid))
    {
        SmsgFriendStatus managedPacket(FRIEND_REMOVED, guid);
        getSession()->sendManagedPacket(managedPacket);

        CharacterDatabase.execute("DELETE FROM social_friends WHERE character_guid = %u AND friend_guid = %u", getGuidLow(), guid);

        std::lock_guard<std::mutex> guard(m_mutexFriendList);
        m_socialIFriends.erase(std::remove_if(m_socialIFriends.begin(), m_socialIFriends.end(), [&](SocialFriends const& friends) {
                return friends.friendGuid == guid;
            }),
            m_socialIFriends.end());
    }
    else
    {
        SmsgFriendStatus managedPacket(FRIEND_NOT_FOUND);
        getSession()->sendManagedPacket(managedPacket);
    }
}

void Player::addNoteToFriend(uint32_t guid, std::string note)
{
    std::lock_guard<std::mutex> guard(m_mutexFriendList);
    for (const auto& friends : m_socialIFriends)
    {
        if (friends.friendGuid == guid)
        {
            friends.note = note;
            CharacterDatabase.execute("UPDATE social_friends SET note = \'%s\' WHERE character_guid = %u AND friend_guid = %u",
                                      !note.empty() ? CharacterDatabase.escapeString(note).c_str() : "", getGuidLow(), guid);
        }
    }
}

bool Player::isFriended(uint32_t guid) const
{
    std::lock_guard<std::mutex> guard(m_mutexFriendList);
    return std::ranges::any_of(m_socialIFriends, [guid](auto const& entry) {
        return entry.friendGuid == guid;
    });
}

void Player::sendFriendStatus(bool comesOnline)
{
    std::lock_guard<std::mutex> guard(m_mutexFriendedBy);
    if (!m_socialFriendedByGuids.empty())
    {
        for (auto friendedGuids : m_socialFriendedByGuids)
        {
            if (auto* targetPlayer = sObjectMgr.getPlayer(friendedGuids))
            {
                if (targetPlayer->getSession())
                {
                    if (comesOnline)
                    {
                        SmsgFriendStatus managedPacket(FRIEND_ONLINE, getGuid(), "", 1, getAreaId(), getLevel(), getClass());
                        targetPlayer->getSession()->sendManagedPacket(managedPacket);
                    }
                    else
                    {
                        SmsgFriendStatus managedPacket(FRIEND_OFFLINE, getGuid());
                        targetPlayer->getSession()->sendManagedPacket(managedPacket);
                    }
                }
            }
        }
    }
}

void Player::sendFriendLists(uint32_t flags)
{
    if ((flags & 0x02) && m_session->getClientProtocol().isClassic())
    {
        SmsgIgnoreList ignoreListPacket;
        {
            std::lock_guard<std::mutex> guard(m_mutexIgnoreList);
            for (const auto ignoredGuid : m_socialIgnoring)
            {
                if (ignoreListPacket.guids.size() >= 50)
                    break;

                ignoreListPacket.guids.push_back(ignoredGuid);
            }
        }

        m_session->sendManagedPacket(ignoreListPacket);
        flags &= ~0x02u;
    }

    std::vector<SmsgContactListMember> contactMemberList;

    if (flags & 0x01)    // friend
    {
        uint32_t maxCount = 0;

        std::lock_guard<std::mutex> guard(m_mutexFriendList);
        for (auto friends : m_socialIFriends)
        {
            SmsgContactListMember friendListMember;
            friendListMember.guid = friends.friendGuid;
            friendListMember.flag = 0x01;
            friendListMember.note = friends.note;

            if (auto* plr = sObjectMgr.getPlayer(friends.friendGuid))
            {
                friendListMember.isOnline = 1;
                friendListMember.zoneId = plr->getZoneId();
                friendListMember.level = plr->getLevel();
                friendListMember.playerClass = plr->getClass();
            }
            else
            {
                friendListMember.isOnline = 0;
            }

            contactMemberList.push_back(friendListMember);
            ++maxCount;

            if (maxCount >= 50)
                break;
        }
    }

    if (flags & 0x02)    // ignore
    {
        uint32_t maxCount = 0;

        std::lock_guard<std::mutex> guard(m_mutexIgnoreList);
        for (auto ignoredGuid : m_socialIgnoring)
        {
            SmsgContactListMember ignoreListMember;
            ignoreListMember.guid = ignoredGuid;
            ignoreListMember.flag = 0x02;
            ignoreListMember.note = "";

            contactMemberList.push_back(ignoreListMember);
            ++maxCount;

            if (maxCount >= 50)
                break;
        }
    }

    SmsgContactList contactListPacket(flags, contactMemberList);
    m_session->sendManagedPacket(contactListPacket);
}

void Player::addToIgnoreList(std::string name)
{
    if (auto* targetPlayer = sObjectMgr.getPlayer(name.c_str()))
    {
        // we can not add us ;)
        if (targetPlayer->getGuidLow() == getGuidLow())
        {
            SmsgFriendStatus managedPacket(FRIEND_IGNORE_SELF, getGuid());
            m_session->sendManagedPacket(managedPacket);
            return;
        }

        if (targetPlayer->isGMFlagSet())
        {
            SmsgFriendStatus managedPacket(FRIEND_IGNORE_NOT_FOUND);
            m_session->sendManagedPacket(managedPacket);
            return;
        }

        if (isIgnored(targetPlayer->getGuidLow()))
        {
            SmsgFriendStatus managedPacket(FRIEND_IGNORE_ALREADY, targetPlayer->getGuidLow());
            m_session->sendManagedPacket(managedPacket);
            return;
        }

        // todo: missing FRIEND_IGNORE_FULL when ignore list is full

        CharacterDatabase.execute("INSERT INTO social_ignores VALUES(%u, %u)", getGuidLow(), targetPlayer->getGuidLow());

        std::lock_guard<std::mutex> guard(m_mutexIgnoreList);
        m_socialIgnoring.push_back(targetPlayer->getGuidLow());

        SmsgFriendStatus managedPacket(FRIEND_IGNORE_ADDED, targetPlayer->getGuidLow());
        m_session->sendManagedPacket(managedPacket);
    }
    else
    {
        SmsgFriendStatus managedPacket(FRIEND_IGNORE_NOT_FOUND);
        m_session->sendManagedPacket(managedPacket);
    }
}

void Player::removeFromIgnoreList(uint32_t guid)
{
    if (isIgnored(guid))
    {
        CharacterDatabase.execute("DELETE FROM social_ignores WHERE character_guid = %u AND ignore_guid = %u", getGuidLow(), guid);

        std::lock_guard<std::mutex> guard(m_mutexIgnoreList);
        m_socialIgnoring.erase(std::remove(m_socialIgnoring.begin(), m_socialIgnoring.end(), guid), m_socialIgnoring.end());

        SmsgFriendStatus managedPacket(FRIEND_IGNORE_REMOVED, guid);
        m_session->sendManagedPacket(managedPacket);
    }
    else
    {
        SmsgFriendStatus managedPacket(FRIEND_IGNORE_NOT_FOUND);
        m_session->sendManagedPacket(managedPacket);
    }
}

bool Player::isIgnored(uint32_t guid) const
{
    std::lock_guard<std::mutex> guard(m_mutexIgnoreList);
    if (std::find(m_socialIgnoring.begin(), m_socialIgnoring.end(), guid) != m_socialIgnoring.end())
        return true;

    return false;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Hack/Cheat Detection
void Player::speedCheatDelay(uint32_t delay)
{
    m_speedCheatDetector->SkipSamplingUntil(Util::getMSTime() + delay + getSession()->GetLatency() * 2 + 2000);
}

void Player::speedCheatReset()
{
    m_speedCheatDetector->EventSpeedChange();
}

//////////////////////////////////////////////////////////////////////////////////////////
// Misc
bool Player::isGMFlagSet() const
{
    return hasPlayerFlags(PLAYER_FLAG_GM);
}

void Player::sendMovie([[maybe_unused]]uint32_t movieId)
{
    SmsgTriggerMovie managedPacket(movieId);
    m_session->sendManagedPacket(managedPacket);
}

PlayerSpec& Player::getActiveSpec()
{
    return m_specs[m_talentActiveSpec];
}

void Player::logIntoBattleground()
{
    BaseMap* baseMap = sMapMgr.findBaseMap(GetMapId());

    // This login recovery only applies when the character is actually stored
    // on a battleground/arena map. Normal world and dungeon logins must keep
    // their saved destination untouched.
    if (!baseMap || !baseMap->isBattlegroundOrArena())
        return;

    const auto mapMgr = sMapMgr.findWorldMap(GetMapId(), GetInstanceID());

    // Battlegrounds are runtime-only. A relog may return to the exact existing
    // battleground while it is still active.
    if (mapMgr)
    {
        const auto battleground = reinterpret_cast<BattlegroundMap*>(mapMgr)->getBattleground();

        if (battleground && !battleground->hasEnded())
            return;
    }

    // The stored battleground no longer exists (for example after a server
    // restart), has ended, or has no valid battleground object. Return to the
    // saved entry point, otherwise to the character bind position.
    if (hasValidBGEntryPoint() && !isInstance(getBGEntryMapId()))
    {
        m_position.changeCoords(getBGEntryPosition());
        m_mapId = getBGEntryMapId();
        m_instanceId = getBGEntryInstanceId();
    }
    else
    {
        m_position.changeCoords(getBindPosition());
        m_mapId = getBindMapId();
        m_instanceId = 0;
    }

    obj_movement_info.clearTransportData();
}

bool Player::logOntoTransport()
{
    bool success = true;
    if (!obj_movement_info.transport_guid.isEmpty())
    {
        const auto transporter = sTransportHandler.getTransporter(obj_movement_info.transport_guid);
        if (transporter)
        {
            if (isDead())
            {
                resurrect();
                setHealth(getMaxHealth());
                setPower(POWER_TYPE_MANA, getMaxPower(POWER_TYPE_MANA));
            }

            const float c_tposx = transporter->GetPositionX() + GetTransOffsetX();
            const float c_tposy = transporter->GetPositionY() + GetTransOffsetY();
            const float c_tposz = transporter->GetPositionZ() + GetTransOffsetZ();

            const LocationVector positionOnTransport = LocationVector(c_tposx, c_tposy, c_tposz, GetOrientation());

            if (GetMapId() != transporter->GetMapId())
            {
                SetMapId(transporter->GetMapId());
                SmsgNewWorld managedPacket(transporter->GetMapId(), positionOnTransport);
                getSession()->sendManagedPacket(managedPacket);

                success = false;
            }

            SetPosition(positionOnTransport.x, positionOnTransport.y, positionOnTransport.z, positionOnTransport.o, false);
            transporter->AddPassenger(this, obj_movement_info.transport_position);
        }
    }

    return success;
}

void Player::setLoginPosition()
{
    if (m_session->HasGMPermissions() && m_firstLogin && sWorld.settings.gm.isStartOnGmIslandEnabled)
    {
        // Set position to GM Island for GMs logging in for the first time if enabled in config
        m_mapId = 1;
        m_position.changeCoords({ 16222.6f, 16265.9f, 14.2085f, 0.0f });

        setBindPoint(GetPositionX(), GetPositionY(), GetPositionZ(), GetOrientation(), GetMapId(), getZoneId());
    }

    sendLoginVerifyWorldPacket();
}

void Player::setPlayerInfoIfNeeded()
{
    m_playerInfo = sObjectMgr.getCachedCharacterInfo(getGuidLow());
    if (m_playerInfo == nullptr)
    {
        auto playerInfo = std::make_unique<CachedCharacterInfo>();
        playerInfo->cl = getClass();
        playerInfo->gender = getGender();
        playerInfo->guid = getGuidLow();
        std::string name = getName();
        AscEmu::Util::Strings::capitalize(name);
        playerInfo->name = name;
        playerInfo->lastLevel = getLevel();
        playerInfo->lastOnline = UNIXTIME;
        playerInfo->lastZone = getZoneId();
        playerInfo->race = getRace();
        playerInfo->team = getTeam();
        playerInfo->guildRank = GUILD_RANK_NONE;
        playerInfo->m_Group = nullptr;
        playerInfo->subGroup = 0;

        m_playerInfo = sObjectMgr.addCachedCharacterInfo(std::move(playerInfo));
    }
}

void Player::setGuildAndGroupInfo()
{
    if (getPlayerInfo()->m_guild)
    {
        if (const auto guild = sGuildMgr.getGuildById(getPlayerInfo()->m_guild))
        {
            setGuildId(getPlayerInfo()->m_guild);
            setGuildRank(getPlayerInfo()->guildRank);
            guild->sendLoginInfo(getSession());
            setGuildLevel(guild->getLevel());
        }
    }

    if (getPlayerInfo()->m_Group)
        getPlayerInfo()->m_Group->Update();
}

void Player::sendCinematicOnFirstLogin()
{
    if (m_firstLogin && !worldConfig.player.skipCinematics)
    {
        uint32_t cinematicId = 0;
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        {
            if (const auto charEntry = sChrClassesStore.lookupEntry(getClass()))
            {
                if (charEntry->cinematicSequenceId != 0)
                    cinematicId = charEntry->cinematicSequenceId;
                else if (const auto raceEntry = sChrRacesStore.lookupEntry(getRace()))
                    cinematicId = raceEntry->cinematicId;
            }
        }
        else
        {
            if (const auto raceEntry = sChrRacesStore.lookupEntry(getRace()))
                cinematicId = raceEntry->cinematicId;
        }

        SmsgTriggerCinematic managedPacket(cinematicId);
        m_session->sendManagedPacket(managedPacket);
    }
}

void Player::sendTalentResetConfirmPacket()
{
    MsgTalentWipeConfirm managedPacket(getGuid(), calcTalentResetCost(getTalentResetsCount()));
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendPetUnlearnConfirmPacket()
{
    if (getPet() == nullptr)
        return;

    SmsgPetUnlearnConfirm managedPacket(getPet()->getGuid(), getPet()->getUntrainCost());
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendDungeonDifficultyPacket()
{
    MsgSetDungeonDifficulty managedPacket(m_dungeonDifficulty, 1, isInGroup());
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendRaidDifficultyPacket()
{
    MsgSetRaidDifficulty managedPacket(m_raidDifficulty, 1, isInGroup());
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendResetFailedNotify(uint32_t mapid)
{
    SmsgResetFailedNotify managedPacket(mapid);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendInstanceDifficultyPacket([[maybe_unused]] uint8_t difficulty)
{
    SmsgInstanceDifficulty managedPacket(difficulty);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendNewDrunkStatePacket(uint32_t state, uint32_t itemId)
{
    SmsgCrossedInebriationThreshold managedPacket(getGuid(), state, itemId);
    PacketBroadcast::sendToSet(*this, managedPacket, true);
}

void Player::sendSetProficiencyPacket(uint8_t itemClass, uint32_t proficiency)
{
    SmsgSetProficiency managedPacket(itemClass, proficiency);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendPartyKillLogPacket(uint64_t killedGuid)
{
    SmsgPartyKillLog managedPacket(getGuid(), killedGuid);
    PacketBroadcast::sendToSet(*this, managedPacket, true);
}

void Player::sendDestroyObjectPacket(uint64_t destroyedGuid)
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
    {
        // 6.x and 7.x have no destroy packet, the object leaves the range with the next object update
        getUpdateMgr().pushOutOfRangeGuid(WoWGuid(destroyedGuid));
    }
    else
    {
        SmsgDestroyObject managedPacket(destroyedGuid);
        m_session->sendManagedPacket(managedPacket);
    }
}

void Player::sendEquipmentSetUseResultPacket(uint8_t result)
{
    SmsgEquipmentSetUseResult managedPacket(result);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendTotemCreatedPacket(uint8_t slot, uint64_t guid, uint32_t duration, uint32_t spellId)
{
    SmsgTotemCreated managedPacket(slot, guid, duration, spellId);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendPetTameFailure(uint8_t result) const
{
    SmsgPetTameFailure managedPacket(result);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendGossipPoiPacket(float posX, float posY, uint32_t icon, uint32_t flags, uint32_t data, std::string name)
{
    SmsgGossipPoi managedPacket(flags, posX, posY, icon, data, name);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendPoiById(uint32_t id)
{
    if (const auto pPoi = sMySQLStore.getPointOfInterest(id))
    {
        const auto loc = (m_session->language > 0) ? sMySQLStore.getLocalizedPointsOfInterest(id, m_session->language) : nullptr;
        const auto name = loc ? loc->iconName : pPoi->iconName;

        sendGossipPoiPacket(pPoi->x, pPoi->y, pPoi->icon, pPoi->flags, pPoi->data, name);
    }
}

void Player::sendStopMirrorTimerPacket(MirrorTimerTypes type)
{
    SmsgStopMirrorTimer managedPacket(type);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendMeetingStoneSetQueuePacket(uint32_t dungeonId, uint8_t status)
{
    SmsgMeetingstoneSetQueue managedPacket(dungeonId, status);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendPlayObjectSoundPacket(uint64_t objectGuid, uint32_t soundId)
{
    SmsgPlayObjectSound managedPacket(soundId, objectGuid);
    managedPacket.x = GetPositionX();
    managedPacket.y = GetPositionY();
    managedPacket.z = GetPositionZ();
    PacketBroadcast::sendToSet(*this, managedPacket, true);
}

void Player::sendPlaySoundPacket(uint32_t soundId)
{
    SmsgPlaySound managedPacket(soundId, getGuid());
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendExploreExperiencePacket(uint32_t areaId, uint32_t experience)
{
    SmsgExplorationExperience managedPacket(areaId, experience);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendSpellCooldownEventPacket(uint32_t spellId)
{
    SmsgCooldownEvent managedPacket(spellId, getGuid());
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendSpellModifierPacket(uint8_t spellGroup, uint8_t spellType, int32_t modifier, bool isPct)
{
    if (isPct)
    {
        SmsgSetPctSpellModifier managedPacket(spellGroup, spellType, modifier);
        getSession()->sendManagedPacket(managedPacket);
    }
    else
    {
        SmsgSetFlatSpellModifier managedPacket(spellGroup, spellType, modifier);
        getSession()->sendManagedPacket(managedPacket);
    }
}

void Player::sendSpellModifierPacket(uint8_t spellType, std::vector<std::pair<uint8_t, float>> modValues, bool isPct)
{
    if (isPct)
    {
        SmsgSetPctSpellModifier managedPacket(spellType, modValues);
        getSession()->sendManagedPacket(managedPacket);
    }
    else
    {
        SmsgSetFlatSpellModifier managedPacket(spellType, modValues);
        getSession()->sendManagedPacket(managedPacket);
    }
}

void Player::sendLoginVerifyWorldPacket()
{
    SmsgLoginVerifyWorld managedPacket(this);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendMountResultPacket(uint32_t result)
{
    SmsgMountResult managedPacket(result);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendDismountResultPacket(uint32_t result)
{
    SmsgDismountResult managedPacket(result);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendCastFailedPacket(uint32_t spellId, uint16_t errorMessage, uint8_t multiCast, uint32_t extra1, uint32_t extra2 /*= 0*/)
{
    SmsgCastFailed managedPacket(multiCast, spellId, errorMessage, extra1, extra2);
    managedPacket.casterGuid = getGuid();
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendLevelupInfoPacket(uint32_t level, uint32_t hp, uint32_t mana, uint32_t stat0, uint32_t stat1, uint32_t stat2, uint32_t stat3, uint32_t stat4)
{
    SmsgLevelupInfo managedPacket(level, hp, mana, stat0, stat1, stat2, stat3, stat4);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendItemPushResultPacket(bool created, bool recieved, bool sendtoset, uint8_t destbagslot, uint32_t destslot, uint32_t count, uint32_t entry, uint32_t suffix, uint32_t randomprop, uint32_t stack, WoWGuid itemGuid)
{
    SmsgItemPushResult managedPacket(getGuid(), itemGuid, recieved, created, destbagslot, destslot, entry, suffix, randomprop, count, stack);

    if (sendtoset && isInGroup())
        PacketBroadcast::sendFromGroup(*getGroup(), managedPacket);
    else
        getSession()->sendManagedPacket(managedPacket);
}

void Player::sendClientControlPacket(Unit* target, uint8_t allowMove)
{
    SmsgClientControlUpdate managedPacket(target->GetNewGUID(), allowMove);
    m_session->sendManagedPacket(managedPacket);

    if (target == this)
        setMover(this);
}

void Player::sendGuildMotd()
{
    if (!getGuild())
        return;

    SmsgGuildEvent managedPacket(GE_MOTD, { getGuild()->getMOTD() }, 0);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendEquipmentSetList()
{
    SmsgEquipmentSetList managedPacket(getItemInterface()->m_EquipmentSets.getEquipmentSets());
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendEquipmentSetSaved(uint32_t setId, uint32_t setGuid)
{
    SmsgEquipmentSetSaved managedPacket(setId, setGuid);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendEmptyPetSpellList()
{
    SmsgPetSpells managedPacket(0);
    m_session->sendManagedPacket(managedPacket);
}

void Player::sendInitialWorldstates()
{
    SmsgInitWorldStates managedPacket(m_mapId, m_zoneId, m_areaId);
    managedPacket.zoneWorldStates = m_WorldMap->getWorldStatesHandler().getWorldStatesForZone(m_zoneId);
    managedPacket.arenaSeason = worldConfig.arena.arenaSeason;
    managedPacket.arenaProgress = worldConfig.arena.arenaProgress;

    m_session->sendManagedPacket(managedPacket);
}

bool Player::isPvpFlagSet() const
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return getPvpFlags() & PVP_STATE_FLAG_PVP;
    else
        return getUnitFlags() & UNIT_FLAG_PVP;
}

void Player::setPvpFlag()
{
    stopPvPTimer();
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        addPvpFlags(PVP_STATE_FLAG_PVP);
        addPlayerFlags(PLAYER_FLAG_PVP_TIMER);
    }
    else
    {
        addUnitFlags(UNIT_FLAG_PVP);
    }

    getSummonInterface()->setPvPFlags(true);

    if (getCombatHandler().isInCombat())
        addPlayerFlags(PLAYER_FLAG_PVP_GUARD_ATTACKABLE);
}

void Player::removePvpFlag()
{
    stopPvPTimer();
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        removePvpFlags(PVP_STATE_FLAG_PVP);
        removePlayerFlags(PLAYER_FLAG_PVP_TIMER);
    }
    else
    {
        removeUnitFlags(UNIT_FLAG_PVP);
    }

    getSummonInterface()->setPvPFlags(false);
}

bool Player::isFfaPvpFlagSet() const
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return getPvpFlags() & PVP_STATE_FLAG_FFA_PVP;
    else
        return hasPlayerFlags(PLAYER_FLAG_FREE_FOR_ALL_PVP);
}

void Player::setFfaPvpFlag()
{
    stopPvPTimer();
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        addPvpFlags(PVP_STATE_FLAG_FFA_PVP);
    else
        addPlayerFlags(PLAYER_FLAG_FREE_FOR_ALL_PVP);

    getSummonInterface()->setFFAPvPFlags(true);
}

void Player::removeFfaPvpFlag()
{
    stopPvPTimer();
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        removePvpFlags(PVP_STATE_FLAG_FFA_PVP);
    else
        removePlayerFlags(PLAYER_FLAG_FREE_FOR_ALL_PVP);

    getSummonInterface()->setFFAPvPFlags(false);
}

bool Player::isSanctuaryFlagSet() const
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return getPvpFlags() & PVP_STATE_FLAG_SANCTUARY;
    else if (WoW::isServerExpansion(WoW::Expansion::_TBC))
        return hasPlayerFlags(PLAYER_FLAG_SANCTUARY);
    else
        return false;
}

void Player::setSanctuaryFlag()
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        addPvpFlags(PVP_STATE_FLAG_SANCTUARY);
    else if (WoW::isServerExpansion(WoW::Expansion::_TBC))
        addPlayerFlags(PLAYER_FLAG_SANCTUARY);

    getSummonInterface()->setSanctuaryFlags(true);
}

void Player::removeSanctuaryFlag()
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        removePvpFlags(PVP_STATE_FLAG_SANCTUARY);
    else if (WoW::isServerExpansion(WoW::Expansion::_TBC))
        removePlayerFlags(PLAYER_FLAG_SANCTUARY);

    getSummonInterface()->setSanctuaryFlags(false);
}

void Player::sendPvpCredit(uint32_t honor, uint64_t victimGuid, uint32_t victimRank)
{
    SmsgPvpCredit managedPacket(honor, victimGuid, victimRank);
    getSession()->sendManagedPacket(managedPacket);
}

void Player::sendRaidGroupOnly(uint32_t timeInMs, uint32_t type)
{
    SmsgRaidGroupOnly managedPacket(timeInMs, type);
    getSession()->sendManagedPacket(managedPacket);
}

void Player::setVisibleItemFields(uint32_t slot, Item* item)
{
    if (item)
    {
        setVisibleItemEntry(slot, item->getVisibleEntry());
        if (hasField(PlayerField::VisibleItemsEnchantment))
        {
            setVisibleItemEnchantment(slot, PERM_ENCHANTMENT_SLOT, item->getEnchantmentId(PERM_ENCHANTMENT_SLOT));
            setVisibleItemEnchantment(slot, TEMP_ENCHANTMENT_SLOT, item->getEnchantmentId(TEMP_ENCHANTMENT_SLOT));
        }
        else
        {
            for (uint8_t i = 0; i < MAX_INSPECTED_ENCHANTMENT_SLOT; ++i)
                setVisibleItemEnchantment(slot, i, item->getEnchantmentId(i));
        }
    }
    else
    {
        setVisibleItemEntry(slot, 0);
        if (hasField(PlayerField::VisibleItemsEnchantment))
        {
            setVisibleItemEnchantment(slot, PERM_ENCHANTMENT_SLOT, 0);
            setVisibleItemEnchantment(slot, TEMP_ENCHANTMENT_SLOT, 0);
        }
        else
        {
            for (uint8_t i = 0; i < MAX_INSPECTED_ENCHANTMENT_SLOT; ++i)
                setVisibleItemEnchantment(slot, i, 0);
        }
    }
}

void Player::applyReforgeEnchantment(Item* item, bool apply)
{
    // Reforge is only available in Cataclysm and later expansions
    if (!WoW::isServerExpansion(WoW::Expansion::_Cata) || item == nullptr) // TODO: Add MoP
        return;

    const auto* reforge = sItemReforgeStore.lookupEntry(item->getEnchantmentId(REFORGE_ENCHANTMENT_SLOT));
    if (reforge == nullptr)
        return;

    auto removeValue = static_cast<int32_t>(item->getReforgableStat(ItemModType(reforge->sourceStat)) * reforge->sourceMultiplier);
    auto addValue = static_cast<int32_t>(removeValue * reforge->finalMultiplier);

    auto applyStatModifier = [this, apply](uint32_t stat, int32_t value)
    {
        switch (stat)
        {
            case ITEM_MOD_MANA:
            case ITEM_MOD_HEALTH:
            case ITEM_MOD_AGILITY:
            case ITEM_MOD_STRENGTH:
            case ITEM_MOD_INTELLECT:
            case ITEM_MOD_SPIRIT:
            case ITEM_MOD_STAMINA:
            case ITEM_MOD_DEFENSE_RATING:
            case ITEM_MOD_DODGE_RATING:
            case ITEM_MOD_PARRY_RATING:
            case ITEM_MOD_SHIELD_BLOCK_RATING:
            case ITEM_MOD_MELEE_HIT_RATING:
            case ITEM_MOD_RANGED_HIT_RATING:
            case ITEM_MOD_SPELL_HIT_RATING:
            case ITEM_MOD_MELEE_CRITICAL_STRIKE_RATING:
            case ITEM_MOD_RANGED_CRITICAL_STRIKE_RATING:
            case ITEM_MOD_SPELL_CRITICAL_STRIKE_RATING:
            case ITEM_MOD_SPELL_HASTE_RATING:
            case ITEM_MOD_HIT_RATING:
            case ITEM_MOD_CRITICAL_STRIKE_RATING:
            case ITEM_MOD_RESILIENCE_RATING:
            case ITEM_MOD_HASTE_RATING:
            case ITEM_MOD_EXPERTISE_RATING:
            case ITEM_MOD_ATTACK_POWER:
            case ITEM_MOD_RANGED_ATTACK_POWER:
            case ITEM_MOD_MANA_REGENERATION:
            case ITEM_MOD_ARMOR_PENETRATION_RATING:
            case ITEM_MOD_SPELL_POWER:
                modifyBonuses(static_cast<ItemModType>(stat), value, apply);
                break;
            default:
                break;
        }
    };

    // TODO: Handle other stats like health regen, spell penetration, block value, etc. if needed
    // Check: ITEM_MOD_HEALTH_REGEN, ITEM_MOD_SPELL_PENETRATION, ITEM_MOD_BLOCK_VALUE:

    applyStatModifier(reforge->sourceStat, -removeValue);
    applyStatModifier(reforge->finalStat, addValue);

    updateStats();
}

bool Player::isAtGroupRewardDistance(Object* pRewardSource)
{
    if (!pRewardSource)
        return false;

    Object* player = nullptr;
    const auto corpse = (m_WorldMap ? m_WorldMap->getRegistry().getCorpseByOwner(getGuidLow()) : nullptr);
    if (corpse)
        player = sObjectMgr.getPlayer(static_cast<uint32_t>(corpse->getOwnerGuid()));

    if (!player || isAlive())
        player = this;

    if (player->GetMapId() != pRewardSource->GetMapId() || player->GetInstanceID() != pRewardSource->GetInstanceID())
        return false;

    return pRewardSource->getDistance(player) <= 75.0f;
}

void Player::tagUnit(Object* object)
{
    if (object->isCreatureOrPlayer())
    {
        object->forceBuildUpdateValueForField(Version::unitDynamicFlagsIndex(), this);
    }
}

AchievementMgr* Player::getAchievementMgr() { return m_achievementMgr.get(); }

void Player::sendUpdateDataToSet(ByteBuffer* groupBuf, ByteBuffer* nonGroupBuf, bool sendToSelf)
{
    if (!IsInWorld())
        return;

    thread_local std::vector<Player*> s_recipients;
    m_WorldMap->collectVisibilityRecipientsForObject(GetNewGUID(), s_recipients);

    for (Player* player : s_recipients)
    {
        if (!player || player == this)
            continue;

        const bool sameGroup = player->getGroup() && getGroup() && player->getGroup()->GetID() == getGroup()->GetID();

        if (sameGroup)
        {
            if (groupBuf)
                player->getUpdateMgr().pushUpdateData(groupBuf, 1);
        }
        else if (nonGroupBuf)
        {
            player->getUpdateMgr().pushUpdateData(nonGroupBuf, 1);
        }
    }

    if (sendToSelf && groupBuf)
        getUpdateMgr().pushUpdateData(groupBuf, 1);
}

void Player::sendWorldStateUpdate(uint32_t worldState, uint32_t value)
{
    SmsgUpdateWorldState managedPacket(worldState, value);
    getSession()->sendManagedPacket(managedPacket);
}

bool Player::canBuyAt(MySQLStructure::VendorRestrictions const* vendor)
{
    if (vendor == nullptr)
        return true;

    if (vendor->flags == RESTRICTION_CHECK_ALL)
    {
        if ((vendor->racemask > 0) && !(getRaceMask() & vendor->racemask))
            return false;

        if ((vendor->classmask > 0) && !(getClassMask() & vendor->classmask))
            return false;

        if (vendor->reqrepfaction)
        {
            const auto plrep = getFactionStanding(vendor->reqrepfaction);
            if (!plrep.has_value() || plrep.value() < static_cast<int32_t>(vendor->reqrepvalue))
                return false;
        }
    }
    else if (vendor->flags == RESTRICTION_CHECK_MOUNT_VENDOR)
    {
        if ((vendor->racemask > 0) && (vendor->reqrepfaction))
        {
            const auto plrep = getFactionStanding(vendor->reqrepfaction);
            if (!(getRaceMask() & vendor->racemask) && (!plrep.has_value() || plrep.value() < static_cast<int32_t>(vendor->reqrepvalue)))
                return false;
        }
        else
        {
            sLogger.failure("VendorRestrictions: Mount vendor specified, but not enough m_playerCreateInfo for creature {}", vendor->entry);
        }
    }

    return true;
}

bool Player::canTrainAt(Trainer const* trainer)
{
    if (!trainer)
        return false;

    if ((trainer->RequiredClass && this->getClass() != trainer->RequiredClass) ||
        ((trainer->RequiredRace && this->getRace() != trainer->RequiredRace) &&
            ((trainer->RequiredRepFaction && trainer->RequiredRepValue) &&
                this->getFactionStanding(trainer->RequiredRepFaction) != static_cast<int32_t>(trainer->RequiredRepValue))) ||
        (trainer->RequiredSkill && !this->hasSkillLine(trainer->RequiredSkill)) ||
        (trainer->RequiredSkillLine && this->getSkillLineCurrent(trainer->RequiredSkill) < trainer->RequiredSkillLine))
    {
        return false;
    }

    return true;
}

void Player::sendCinematicCamera(uint32_t id)
{
    m_WorldMap->onObjectMoved(this);
    SetPosition(float(GetPositionX() + 0.01), float(GetPositionY() + 0.01), float(GetPositionZ() + 0.01), GetOrientation());

    SmsgTriggerCinematic managedPacket(id);
    getSession()->sendManagedPacket(managedPacket);
}

void Player::setMover(Unit* target)
{
    m_session->m_MoverWoWGuid.init(target->getGuid());
    m_controledUnit = target;

    SmsgSetActiveMover moverPacket(target->getGuid());
    getSession()->sendManagedPacket(moverPacket);
}

void Player::resetTimeSync()
{
    m_timeSyncCounter = 0;
    m_timeSyncTimer = 0;
    m_timeSyncClient = 0;
    m_timeSyncServer = Util::getMSTime();
}

void Player::sendTimeSync()
{
    SmsgTimeSyncRequest managedPacket(m_timeSyncCounter++);
    getSession()->sendManagedPacket(managedPacket);

    // Schedule next sync in 10 sec
    m_timeSyncTimer = 10000;
    m_timeSyncServer = Util::getMSTime();
}

void Player::handleTimeSyncResponse(uint32_t counter, uint32_t clientTicks)
{
    // Only the most recently sent request is tracked (sendTimeSync() post-increments
    // m_timeSyncCounter, so the counter it last sent is m_timeSyncCounter - 1) - a response
    // to a stale/mismatched counter (e.g. arriving late after a reset) is ignored rather than
    // silently overwriting m_timeSyncClient with data that doesn't correspond to m_timeSyncServer.
    if (m_timeSyncCounter == 0 || counter != m_timeSyncCounter - 1)
        return;

    m_timeSyncClient = clientTicks;
}

void Player::handleInitActiveMoverComplete(uint32_t clientTicks)
{
    m_timeSyncClient = clientTicks;
    m_timeSyncServer = Util::getMSTime();
}

/////////////////////////////////////////////////////////////////////////////////////////
// Void Storage
void Player::loadVoidStorage()
{
    auto result = CharacterDatabase.query("SELECT itemid, itemEntry, slot, creatorGuid, randomProperty, suffixFactor FROM character_void_storage WHERE playerGuid = %u", getGuidLow());
    if (!result)
        return;

    do
    {
        Field* fields = result->fetch();

        uint64_t itemId = fields[0].asUint64();
        uint32_t itemEntry = fields[1].asUint32();
        uint8_t slot = fields[2].asUint8();
        uint32_t creatorGuid = fields[3].asUint32();
        uint32_t randomProperty = fields[4].asUint32();
        uint32_t suffixFactor = fields[5].asUint32();

        if (!itemId)
        {
            sLogger.debug("Player::loadVoidStorage - Player (GUID: {}, name: {}) has an item with an invalid id (item id: %I64u, entry: {}).", getGuidLow(), getName(), itemId, itemEntry);
            continue;
        }

        if (!sMySQLStore.getItemProperties(itemEntry))
        {
            sLogger.debug("Player::loadVoidStorage - Player (GUID: {}, name: {}) has an item with an invalid entry (item id: %I64u, entry: {}).", getGuidLow(), getName(), itemId, itemEntry);
            continue;
        }

        if (slot >= VOID_STORAGE_MAX_SLOT)
        {
            sLogger.debug("Player::loadVoidStorage - Player (GUID: {}, name: {}) has an item with an invalid slot (item id: %I64u, entry: {}, slot: {}).", getGuidLow(), getName(), itemId, itemEntry, slot);
            continue;
        }

        if (!sObjectMgr.getPlayer(creatorGuid))
        {
            sLogger.debug("Player::loadVoidStorage - Player (GUID: {}, name: {}) has an item with an invalid creator guid, set to 0 (item id: %I64u, entry: {}, creatorGuid: {}).", getGuidLow(), getName(), itemId, itemEntry, creatorGuid);
            creatorGuid = 0;
        }

        _voidStorageItems[slot] = std::make_unique<VoidStorageItem>(itemId, itemEntry, creatorGuid, randomProperty, suffixFactor);
    } while (result->nextRow());
}

void Player::saveVoidStorage()
{
    uint32_t lowGuid = getGuidLow();

    for (uint8_t slot = 0; slot < VOID_STORAGE_MAX_SLOT; ++slot)
    {
        if (!_voidStorageItems[slot]) // unused item
        {
            // DELETE FROM void_storage WHERE slot = ? AND playerGuid = ?
            CharacterDatabase.execute("DELETE FROM character_void_storage WHERE playerGuid = %u AND slot = %u ", lowGuid, slot);
        }
        else
        {
            std::stringstream ss;
            ss << "REPLACE INTO character_void_storage VALUES(";
            ss << _voidStorageItems[slot]->itemId << ",";
            ss << lowGuid << ",";
            ss << uint32_t(_voidStorageItems[slot]->itemEntry) << ",";
            ss << int(slot) << ",";
            ss << _voidStorageItems[slot]->creatorGuid << ",";
            ss << _voidStorageItems[slot]->itemRandomPropertyId << ",";
            ss << _voidStorageItems[slot]->itemSuffixFactor;
            ss << ")";
            CharacterDatabase.execute(ss.str().c_str());
        }
    }
}

bool Player::isVoidStorageUnlocked() const { return hasPlayerFlags(PLAYER_FLAG_VOID_STORAGE_UNLOCKED); }
void Player::unlockVoidStorage() { addPlayerFlags(PLAYER_FLAG_VOID_STORAGE_UNLOCKED); }
void Player::lockVoidStorage() { removePlayerFlags(PLAYER_FLAG_VOID_STORAGE_UNLOCKED); }

uint8_t Player::getNextVoidStorageFreeSlot() const
{
    for (uint8_t i = 0; i < VOID_STORAGE_MAX_SLOT; ++i)
        if (!_voidStorageItems[i]) // unused item
            return i;

    return VOID_STORAGE_MAX_SLOT;
}

uint8_t Player::getNumOfVoidStorageFreeSlots() const
{
    uint8_t count = 0;

    for (uint8_t i = 0; i < VOID_STORAGE_MAX_SLOT; ++i)
        if (!_voidStorageItems[i])
            count++;

    return count;
}

uint8_t Player::addVoidStorageItem(const VoidStorageItem& item)
{
    int8_t slot = getNextVoidStorageFreeSlot();

    if (slot >= VOID_STORAGE_MAX_SLOT)
    {
        getSession()->sendVoidStorageTransferResult(VOID_TRANSFER_ERROR_FULL);
        return 255;
    }

    _voidStorageItems[slot] = std::make_unique<VoidStorageItem>(item.itemId, item.itemEntry,
        item.creatorGuid, item.itemRandomPropertyId, item.itemSuffixFactor);
    return slot;
}

void Player::addVoidStorageItemAtSlot(uint8_t slot, const VoidStorageItem& item)
{
    if (slot >= VOID_STORAGE_MAX_SLOT)
    {
        getSession()->sendVoidStorageTransferResult(VOID_TRANSFER_ERROR_FULL);
        return;
    }

    if (_voidStorageItems[slot])
    {
        sLogger.debug("Player::addVoidStorageItemAtSlot - Player (GUID: {}, name: {}) tried to add an item to an used slot (item id: {}, entry: {}, slot: {}).", getGuidLow(), getName(), _voidStorageItems[slot]->itemId, _voidStorageItems[slot]->itemEntry, slot);
        getSession()->sendVoidStorageTransferResult(VOID_TRANSFER_ERROR_INTERNAL_ERROR_1);
        return;
    }

    _voidStorageItems[slot] = std::make_unique<VoidStorageItem>(item.itemId, item.itemEntry,
        item.creatorGuid, item.itemRandomPropertyId, item.itemSuffixFactor);
}

void Player::deleteVoidStorageItem(uint8_t slot)
{
    if (slot >= VOID_STORAGE_MAX_SLOT)
    {
        getSession()->sendVoidStorageTransferResult(VOID_TRANSFER_ERROR_INTERNAL_ERROR_1);
        return;
    }

    _voidStorageItems[slot] = nullptr;
}

bool Player::swapVoidStorageItem(uint8_t oldSlot, uint8_t newSlot)
{
    if (oldSlot >= VOID_STORAGE_MAX_SLOT || newSlot >= VOID_STORAGE_MAX_SLOT || oldSlot == newSlot)
        return false;

    std::swap(_voidStorageItems[newSlot], _voidStorageItems[oldSlot]);
    return true;
}

VoidStorageItem* Player::getVoidStorageItem(uint8_t slot) const
{
    if (slot >= VOID_STORAGE_MAX_SLOT)
    {
        getSession()->sendVoidStorageTransferResult(VOID_TRANSFER_ERROR_INTERNAL_ERROR_1);
        return nullptr;
    }

    return _voidStorageItems[slot] != nullptr ? _voidStorageItems[slot].get() : nullptr;
}

VoidStorageItem* Player::getVoidStorageItem(uint64_t id, uint8_t& slot) const
{
    for (uint8_t i = 0; i < VOID_STORAGE_MAX_SLOT; ++i)
    {
        if (_voidStorageItems[i] && _voidStorageItems[i]->itemId == id)
        {
            slot = i;
            return _voidStorageItems[i].get();
        }
    }

    return nullptr;
}

/////////////////////////////////////////////////////////////////////////////////////////
// Taxi
bool Player::activateTaxiPathTo(std::vector<uint32_t> const& nodes, Creature* npc /*= nullptr*/, uint32_t spellid /*= 0*/)
{
    if (nodes.size() < 2)
        return false;

    // not let cheating with start flight in time of logout process || while in combat || has type state: stunned || has type state: root
    if (getSession()->IsLoggingOut() || isInCombat() || hasUnitStateFlag(UNIT_STATE_STUNNED) || hasUnitStateFlag(UNIT_STATE_ROOTED))
    {
        getSession()->sendActivateTaxiReply(TaxiNodeError::ERR_TaxiPlayerBusy);
        return false;
    }

    if (hasUnitFlags(UNIT_FLAG_LOCK_PLAYER))
        return false;

    // taximaster case
    if (npc)
    {
        // not let cheating with start flight mounted
        if (isMounted())
        {
            getSession()->sendActivateTaxiReply(TaxiNodeError::ERR_TaxiPlayerAlreadyMounted);
            return false;
        }

        if (isInDisallowedMountForm())
        {
            getSession()->sendActivateTaxiReply(TaxiNodeError::ERR_TaxiPlayerShapeshifted);
            return false;
        }
    }
    // cast case or scripted call case
    else
    {
        removeAllAurasByAuraEffect(SPELL_AURA_MOUNTED);

        if (isInDisallowedMountForm())
            removeAllAurasByAuraEffect(SPELL_AURA_MOD_SHAPESHIFT);

        if (Spell* spell = getCurrentSpell(CURRENT_GENERIC_SPELL))
            if (spell->getSpellInfo()->getId() != spellid)
                interruptSpell(CURRENT_GENERIC_SPELL, false);

        interruptSpell(CURRENT_AUTOREPEAT_SPELL, false);

        if (Spell* spell = getCurrentSpell(CURRENT_CHANNELED_SPELL))
            if (spell->getSpellInfo()->getId() != spellid)
                interruptSpell(CURRENT_CHANNELED_SPELL, true);
    }

    uint32_t sourcenode = nodes[0];

    // starting node too far away (cheat?)
    WDB::Structures::TaxiNodesEntry const* node = sTaxiNodesStore.lookupEntry(sourcenode);
    if (!node)
    {
        getSession()->sendActivateTaxiReply(TaxiNodeError::ERR_NoDirectPath);
        return false;
    }

    // Prepare to flight start now
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        exitVehicle();

    // stop trade (client cancel trade at taxi map open but cheating tools can be used for reopen it)
    cancelTrade(true);

    // clean not finished taxi path if any
    m_taxi->clearTaxiDestinations();

    // 0 element current node
    m_taxi->addTaxiDestination(sourcenode);

    // fill destinations path tail
    uint32_t sourcepath = 0;
    uint32_t totalcost = 0;
    uint32_t firstcost = 0;

    uint32_t prevnode = sourcenode;
    uint32_t lastnode;

    for (uint32_t i = 1; i < nodes.size(); ++i)
    {
        uint32_t path, cost;

        lastnode = nodes[i];
        sTaxiMgr.getTaxiPath(prevnode, lastnode, path, cost);

        if (!path)
        {
            m_taxi->clearTaxiDestinations();
            return false;
        }

        totalcost += cost;
        if (i == 1)
            firstcost = cost;

        if (prevnode == sourcenode)
            sourcepath = path;

        m_taxi->addTaxiDestination(lastnode);

        prevnode = lastnode;
    }

    // get mount model (in case non taximaster (npc == nullptr) allow more wide lookup)
    uint32_t mount_display_id = sTaxiMgr.getTaxiMountDisplayId(sourcenode, GetTeam(), npc == nullptr || (sourcenode == 315 && getClass() == DEATHKNIGHT));

    // in spell case allow 0 model
    if ((mount_display_id == 0 && spellid == 0) || sourcepath == 0)
    {
        getSession()->sendActivateTaxiReply(TaxiNodeError::ERR_UnspecificError);
        m_taxi->clearTaxiDestinations();
        return false;
    }

    uint64_t money = getCoinage();

    if (npc)
    {
        // Disocunting todo
        float discount = 1.0f;
        totalcost = uint32_t(ceil(totalcost * discount));
        firstcost = uint32_t(round(firstcost * discount));
    }

    if (money < totalcost)
    {
        getSession()->sendActivateTaxiReply(TaxiNodeError::ERR_NotEnoughMoney);
        m_taxi->clearTaxiDestinations();
        return false;
    }

    //Checks and preparations done, DO FLIGHT
    updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_FLIGHT_PATHS_TAKEN, 1);

    // prevent stealth flight
    modCoinage(-(int64_t)firstcost);
    updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GOLD_SPENT_FOR_TRAVELLING, firstcost);
    getSession()->sendActivateTaxiReply(TaxiNodeError::ERR_Ok);
    getSession()->sendDoFlight(mount_display_id, sourcepath);
    return true;
}

bool Player::activateTaxiPathTo(uint32_t taxi_path_id, uint32_t spellid /*= 0*/)
{
    WDB::Structures::TaxiPathEntry const* entry = sTaxiPathStore.lookupEntry(taxi_path_id);
    if (!entry)
        return false;

    std::vector<uint32_t> nodes;

    nodes.resize(2);
    nodes[0] = entry->from;
    nodes[1] = entry->to;

    return activateTaxiPathTo(nodes, nullptr, spellid);
}

bool Player::activateTaxiPathTo(uint32_t taxi_path_id, Creature* npc)
{
    WDB::Structures::TaxiPathEntry const* entry = sTaxiPathStore.lookupEntry(taxi_path_id);
    if (!entry)
        return false;

    std::vector<uint32_t> nodes;

    nodes.resize(2);
    nodes[0] = entry->from;
    nodes[1] = entry->to;

    return activateTaxiPathTo(nodes, npc);
}

void Player::cleanupAfterTaxiFlight()
{
    m_taxi->clearTaxiDestinations(); // not destinations, clear source node
    dismount();
    removeUnitFlags(UNIT_FLAG_LOCK_PLAYER | UNIT_FLAG_MOUNTED_TAXI);
}

void Player::continueTaxiFlight() const
{
    uint32_t sourceNode = m_taxi->getTaxiSource();
    if (!sourceNode)
        return;

    uint32_t mountDisplayId = sTaxiMgr.getTaxiMountDisplayId(sourceNode, getTeam(), true);
    if (!mountDisplayId)
        return;

    uint32_t path = m_taxi->getCurrentTaxiPath();

    // search appropriate start path node
    uint32_t startNode = m_taxi->nodeAfterTeleport;

    TaxiPathNodeList const& nodeList = sTaxiPathNodesByPath[path];

    float distNext = getExactDistSq(nodeList[0]->x, nodeList[0]->y, nodeList[0]->z);

    for (uint32_t i = 1; i < nodeList.size(); ++i)
    {
        WDB::Structures::TaxiPathNodeEntry const* node = nodeList[i];
        WDB::Structures::TaxiPathNodeEntry const* prevNode = nodeList[i - 1];

        // skip nodes at another map
        if (node->mapId != GetMapId())
            continue;

        float distPrev = distNext;

        distNext = getExactDistSq(node->x, node->y, node->z);

        float distNodes =
            (node->x - prevNode->x) * (node->x - prevNode->x) +
            (node->y - prevNode->y) * (node->y - prevNode->y) +
            (node->z - prevNode->z) * (node->z - prevNode->z);

        if (distNext + distPrev < distNodes)
        {
            startNode = i;
            break;
        }
    }

    getSession()->sendDoFlight(mountDisplayId, path, startNode);
}

void Player::sendTaxiNodeStatusMultiple()
{
    for (const auto& itr : getInRangeObjectsSet())
    {
        if (!itr->isCreature())
            continue;

        Creature* creature = itr->ToCreature();
        if (!creature || creature->isHostileTo(this))
            continue;

        if (!creature->isTaxi())
            continue;

        const auto nearestNode = sTaxiMgr.getNearestTaxiNode(creature->GetPosition(), creature->GetMapId(), GetTeam());
        if (nearestNode == 0)
            continue;

        SmsgTaxinodeStatus managedPacket(creature->getGuid(), m_taxi->isTaximaskNodeKnown(nearestNode));
        getSession()->sendManagedPacket(managedPacket);
    }
}

bool Player::isInFlight() const
{
    return hasUnitStateFlag(UNIT_STATE_IN_FLIGHT);
}

bool Player::isOnTaxi() const
{
    return !m_taxi->empty();
}

void Player::initTaxiNodesForLevel()
{
    m_taxi->initTaxiNodesForLevel(getRace(), getClass(), static_cast<uint8_t>(getLevel()));
}

/////////////////////////////////////////////////////////////////////////////////////////
// Loot
const uint64_t& Player::getLootGuid() const { return m_lootGuid; }
void Player::setLootGuid(const uint64_t& guid) { m_lootGuid = guid; }

//\note: Types 1 corpse/go; 2 skinning/herbalism/minning; 3 fishing
void Player::sendLoot(uint64_t guid, uint8_t loot_type, uint32_t mapId)
{
    if (!IsInWorld())
        return;

    Loot* pLoot = nullptr;

    WoWGuid wowGuid;
    wowGuid.init(guid);

    if (wowGuid.isUnit())
    {
        Creature* pCreature = getWorldMapCreature(guid);
        if (!pCreature)return;
        pLoot = &pCreature->loot;
        m_currentLoot = pCreature->getGuid();
    }
    else if (wowGuid.isGameObject())
    {
        GameObject* go = getWorldMapGameObject(guid);

        if (!go)
        {
            SmsgLootReleaseResponse(guid, 1);
            return;
        }

        if (loot_type == LOOT_SKINNING)
        {
            // Disarm Trap
            if (!go->IsWithinDistInMap(this, 20.f))
            {
                SmsgLootReleaseResponse(guid, 1);
                return;
            }
        }
        else
        {
            if (loot_type != LOOT_FISHINGHOLE && ((loot_type != LOOT_FISHING && loot_type != LOOT_FISHING_JUNK) || go->getCreatedByGuid() != getGuid()) && !go->IsWithinDistInMap(this, 30.0f))
            {
                SmsgLootReleaseResponse(guid, 1);
                return;
            }
        }

        GameObject_Lootable* pLGO = static_cast<GameObject_Lootable*>(go);
        pLoot = &pLGO->loot;

        // loot was generated and respawntime has passed since then, allow to recreate loot
        // to avoid bugs, this rule covers spawned gameobjects only
        // Don't allow to regenerate chest loot inside instances and raids
        if (!go->hasNoRespawn() && go->getLootState() == GO_ACTIVATED && !pLGO->loot.isLooted() && !go->getWorldMap()->getBaseMap()->isInstanceableMap() && pLGO->getLootGenerationTime() + go->getRespawnDelay() < Util::getTimeNow())
            go->setLootState(GO_READY);

        if (go->getLootState() == GO_READY)
        {
            uint32_t lootid = go->GetGameObjectProperties()->getLootId();
            if (lootid)
            {
                pLoot->clear();

                auto group = getGroup();
                bool groupRules = (group && go->GetGameObjectProperties()->type == GAMEOBJECT_TYPE_CHEST && go->GetGameObjectProperties()->chest.group_loot_rules);

                // check current RR player and get next if necessary
                if (groupRules)
                    group->updateLooterGuid(go);

                pLoot->fillLoot(lootid, sLootMgr.getGameobjectLoot(), this, false, static_cast<uint8_t>(pLGO->getLootMode()));
                pLGO->setLootGenerationTime();

                // get next RR player (for next loot)
                if (groupRules && !pLoot->empty())
                    group->updateLooterGuid(go);
            }

            if (loot_type == LOOT_FISHING || loot_type == LOOT_FISHING_JUNK)
                pLGO->getFishLoot(this, loot_type == LOOT_FISHING_JUNK);

            go->setLootState(GO_ACTIVATED, this);

            // set Current Looter
            m_currentLoot = pLGO->getGuid();
        }
    }
    else if (wowGuid.isPlayer())
    {
        Player* p = getWorldMapPlayer(guid);
        if (!p)
            return;

        pLoot = &p->loot;
        m_currentLoot = p->getGuid();
    }
    else if (wowGuid.isCorpse())
    {
        if (const auto corpse = (m_WorldMap ? m_WorldMap->getRegistry().getCorpse(wowGuid) : nullptr))
        {
            pLoot = &corpse->loot;
            m_currentLoot = corpse->getGuid();
        }
    }
    else if (wowGuid.isItem())
    {
        Item* pItem = getItemInterface()->GetItemByGUID(guid);
        if (!pItem)
            return;
        pLoot = pItem->m_loot.get();
        m_currentLoot = pItem->getGuid();
    }

    if (!pLoot)
    {
        // something whack happened.. damn cheaters..
        return;
    }

    // add to looter set
    pLoot->addLooter(getGuidLow());

    // Group case
    PartyLootMethod loot_method;

    // Send Roll packets
    // what is inside an item in the bags belongs to its owner, the group does not roll for it
    if (getGroup() && !wowGuid.isItem())
    {
        loot_method = PartyLootMethod(getGroup()->GetMethod());

        switch (loot_method)
        {
        case PARTY_LOOT_GROUP:
            // a roll needs the looted object for its guid and its map
            if (Object* lootSource = getWorldMapObject(m_currentLoot))
                getGroup()->sendGroupLoot(pLoot, lootSource, this, mapId);
            break;
        case PARTY_LOOT_NEED_BEFORE_GREED:
        case PARTY_LOOT_MASTER_LOOTER:
        case PARTY_LOOT_FREE_FOR_ALL:
        case PARTY_LOOT_ROUND_ROBIN:
            break;
        }
    }
    else
    {
        loot_method = PARTY_LOOT_FREE_FOR_ALL;
    }

    m_lootGuid = guid;

    std::vector<LootSlotEntry> lootSlots;
    uint32_t maxItemsCount = 0;

    // Non Personal Items
    auto item = pLoot->items.begin();
    for (uint32_t nonpersonalItemsCount = 0; item != pLoot->items.end(); ++item, nonpersonalItemsCount++)
    {
        if (item->is_looted)
            continue;

        if (item->is_ffa)
            continue;

        uint8_t slottype = LOOT_SLOT_TYPE_ALLOW_LOOT;
        if (loot_type < 2)
        {
            switch (loot_method)
            {
            case PARTY_LOOT_MASTER_LOOTER:
            {
                if (!item->is_looted && !item->is_ffa && item->isAllowedForPlayer(this))
                    slottype = LOOT_SLOT_TYPE_MASTER;
                else
                    // dont show item
                    continue;
            }
            break;
            case PARTY_LOOT_NEED_BEFORE_GREED:
            case PARTY_LOOT_GROUP:
            {
                if (item->is_blocked)
                    slottype = LOOT_SLOT_TYPE_ROLL_ONGOING;
                else if (pLoot->roundRobinPlayer == 0 || !item->is_underthreshold || getGuid() == pLoot->roundRobinPlayer)
                    slottype = LOOT_SLOT_TYPE_ALLOW_LOOT;
                else
                    // dont show Item.
                    continue;
            }
            break;
            case PARTY_LOOT_ROUND_ROBIN:
            {
                if (!item->is_looted && !item->is_ffa && item->isAllowedForPlayer(this))
                {
                    if (pLoot->roundRobinPlayer != 0 && getGuid() != pLoot->roundRobinPlayer)
                        // dont show Item.
                        continue;
                }
            }
            break;
            default:
                slottype = LOOT_SLOT_TYPE_ALLOW_LOOT;
                break;
            }
        }

        LootSlotEntry entry;
        entry.slotIndex = static_cast<uint8_t>(nonpersonalItemsCount);
        entry.itemId = item->itemproto->ItemId;
        entry.count = item->count;  //nr of items of this type
        entry.displayId = item->itemproto->DisplayInfoID;

        if (item->iRandomSuffix)
        {
            entry.randomField1 = Item::generateRandomSuffixFactor(item->itemproto);
            entry.randomField2 = uint32_t(-int32_t(item->iRandomSuffix->id));
        }
        else if (item->iRandomProperty)
        {
            entry.randomField2 = item->iRandomProperty->ID;
        }

        entry.slotType = slottype;   // "still being rolled for" flag
        lootSlots.push_back(entry);

        maxItemsCount++;
    }

    uint32_t personalItemsCount = maxItemsCount;

    // Quest Loot
    PersonaltemMap const& lootPlayerQuestItems = pLoot->getPlayerQuestItems();
    PersonaltemMap::const_iterator q_itr = lootPlayerQuestItems.find(getGuidLow());
    if (q_itr != lootPlayerQuestItems.end())
    {
        const auto& q_list = q_itr->second;
        for (auto qi = q_list->cbegin(); qi != q_list->cend(); ++qi, personalItemsCount++)
        {
            uint8_t slottype = LOOT_SLOT_TYPE_ALLOW_LOOT;

            LootItem& questItem = pLoot->quest_items[qi->index];
            if (!qi->is_looted && !questItem.is_looted && questItem.isAllowedForPlayer(this))
            {
                LootSlotEntry entry;
                entry.slotIndex = static_cast<uint8_t>(pLoot->items.size() + (qi - q_list->cbegin()));
                entry.itemId = questItem.itemproto->ItemId;
                entry.count = questItem.count;  //nr of items of this type
                entry.displayId = questItem.itemproto->DisplayInfoID;

                if (questItem.iRandomSuffix)
                {
                    entry.randomField1 = Item::generateRandomSuffixFactor(questItem.itemproto);
                    entry.randomField2 = uint32_t(-int32_t(questItem.iRandomSuffix->id));
                }
                else if (questItem.iRandomProperty)
                {
                    entry.randomField2 = questItem.iRandomProperty->ID;
                }

                entry.slotType = slottype;   // "still being rolled for" flag
                lootSlots.push_back(entry);

                // only a slot that is written is counted: the client reads as many slots as
                // the count says
                maxItemsCount++;
            }
        }
    }

    uint32_t ffaItemsCount = maxItemsCount;

    // Free for All
    PersonaltemMap const& lootPlayerFFAItems = pLoot->getPlayerFFAItems();
    PersonaltemMap::const_iterator ffa_itr = lootPlayerFFAItems.find(getGuidLow());
    if (ffa_itr != lootPlayerFFAItems.end())
    {
        const auto& ffa_list = ffa_itr->second;
        for (auto fi = ffa_list->cbegin(); fi != ffa_list->cend(); ++fi, ffaItemsCount++)
        {
            uint8_t slottype = LOOT_SLOT_TYPE_ALLOW_LOOT;

            LootItem& ffaItem = pLoot->items[fi->index];
            if (!fi->is_looted && !ffaItem.is_looted && ffaItem.isAllowedForPlayer(this))
            {
                LootSlotEntry entry;
                entry.slotIndex = static_cast<uint8_t>(fi->index);
                entry.itemId = ffaItem.itemproto->ItemId;
                entry.count = ffaItem.count;  //nr of items of this type
                entry.displayId = ffaItem.itemproto->DisplayInfoID;

                if (ffaItem.iRandomSuffix)
                {
                    entry.randomField1 = Item::generateRandomSuffixFactor(ffaItem.itemproto);
                    entry.randomField2 = uint32_t(-int32_t(ffaItem.iRandomSuffix->id));
                }
                else if (ffaItem.iRandomProperty)
                {
                    entry.randomField2 = ffaItem.iRandomProperty->ID;
                }

                entry.slotType = slottype;   // "still being rolled for" flag
                lootSlots.push_back(entry);

                // only a slot that is written is counted: the client reads as many slots as
                // the count says
                maxItemsCount++;
            }
        }
    }

    std::vector<LootCurrencyEntry> lootCurrencies;
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        lootCurrencies.reserve(pLoot->currencies.size());
        for (uint8_t currencySlot = 0; currencySlot < pLoot->currencies.size(); ++currencySlot)
        {
            const auto& currency = pLoot->currencies[currencySlot];
            if (currency.is_looted)
                continue;

            LootCurrencyEntry entry;
            entry.slotIndex = currencySlot;
            entry.currencyId = currency.currencyId;
            entry.count = currency.count;
            lootCurrencies.push_back(entry);
        }
    }

    SmsgLootResponse lootResponsePacket(guid, loot_type, pLoot->gold, std::move(lootSlots), std::move(lootCurrencies), maxItemsCount, guid);
    m_session->sendManagedPacket(lootResponsePacket);

    addUnitFlags(UNIT_FLAG_LOOTING);
}

void Player::sendLootUpdate(Object* object)
{
    if (!seesGuid(object->GetNewGUID()))
        return;

    if (object->isCreatureOrPlayer())
    {
        // Build the actual update.
        ByteBuffer buffer(500);

        uint32_t flags = dynamic_cast<Unit*>(object)->getDynamicFlags();

        flags |= U_DYN_FLAG_LOOTABLE;
        flags |= U_DYN_FLAG_TAPPED_BY_PLAYER;

        object->BuildFieldUpdatePacket(&buffer, Version::unitDynamicFlagsIndex(), flags);

        getUpdateMgr().pushUpdateData(&buffer, 1);
    }
}

void Player::sendLooter(Creature* creature)
{
    SmsgLootList managedPacket(creature->getGuid());
    PacketBroadcast::sendToSet(*this, managedPacket, true);
}

Item* Player::storeNewLootItem(uint8_t slot, Loot* _loot)
{
    Personaltem* questItem = nullptr;
    Personaltem* ffaItem = nullptr;

    // Pick our loot from Loot Store
    LootItem* item = _loot->lootItemInSlot(slot, this, &questItem, &ffaItem);

    if (!item)
    {
        getItemInterface()->buildInventoryChangeError(nullptr, nullptr, INV_ERR_ALREADY_LOOTED);
        return nullptr;
    }

    // questitems use the blocked field for other purposes
    if (!questItem && item->is_blocked)
    {
        SmsgLootReleaseResponse managedPacket(getLootGuid(), 1, getGuid());
        getSession()->sendManagedPacket(managedPacket);
        return nullptr;
    }

    // Add our Item
    Item* newItem = storeItem(item);
    if (!newItem)
        return nullptr;

    if (questItem)
    {
        questItem->is_looted = true;
        //freeforall is 1 if everyone's supposed to get the quest item.
        if (item->is_ffa || _loot->getPlayerQuestItems().size() == 1)
        {
            SmsgLootRemoved managedPacket(slot, getLootGuid(), getGuid());
            getSession()->sendManagedPacket(managedPacket);
        }
        else
        {
            _loot->itemRemoved(questItem->index);
        }
    }
    else
    {
        if (ffaItem)
        {
            //freeforall case, notify only one player of the removal
            ffaItem->is_looted = true;
            SmsgLootRemoved managedPacket(slot, getLootGuid(), getGuid());
            getSession()->sendManagedPacket(managedPacket);
        }
        else
        {
            _loot->itemRemoved(slot);
        }
    }

    //if only one person is supposed to loot the item, then set it to looted
    if (!item->is_ffa)
        item->is_looted = true;

    --_loot->unlootedCount;

    return newItem;
}

Item* Player::storeItem(LootItem const* lootItem)
{
    auto add = getItemInterface()->FindItemLessMax(lootItem->itemId, lootItem->count, false);

    // Can we Store our New item?
    const uint8_t error = getItemInterface()->CanReceiveItem(lootItem->itemproto, lootItem->count);
    if (error != INV_ERR_OK && !add)
    {
        getItemInterface()->buildInventoryChangeError(nullptr, nullptr, error, lootItem->itemId);
        return nullptr;
    }

    const auto slotResult = getItemInterface()->FindFreeInventorySlot(lootItem->itemproto);
    if (!slotResult.Result && !add)
    {
        getItemInterface()->buildInventoryChangeError(nullptr, nullptr, INV_ERR_INVENTORY_FULL);
        return nullptr;
    }

    // Players which should be able to receive the item after its looted while tradeable
    LooterSet looters = lootItem->getAllowedLooters();

    if (add == nullptr)
    {
        // Create the Item
        auto newItemHolder = sObjectMgr.createItem(lootItem->itemId, this);
        if (newItemHolder == nullptr)
            return nullptr;

        auto* newItem = newItemHolder.get();
        newItem->setStackCount(lootItem->count);
        newItem->setOwnerGuid(getGuid());

        if (lootItem->iRandomProperty != nullptr)
        {
            newItem->setRandomPropertiesId(lootItem->iRandomProperty->ID);
            newItem->applyRandomProperties(false);
        }
        else if (lootItem->iRandomSuffix != nullptr)
        {
            newItem->setRandomSuffix(lootItem->iRandomSuffix->id);
            newItem->applyRandomProperties(false);
        }

        const auto [addResult, _] = getItemInterface()->SafeAddItem(std::move(newItemHolder), slotResult.ContainerSlot, slotResult.Slot);
        if (addResult)
        {
            sendItemPushResultPacket(false, true, true, slotResult.ContainerSlot, slotResult.Slot, lootItem->count, newItem->getEntry(), newItem->getPropertySeed(), newItem->getRandomPropertiesId(), getItemInterface()->GetItemCount(newItem->getEntry()), newItem->getGuid());
            sQuestMgr.OnPlayerItemPickup(this, newItem);
            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_ITEM, newItem->getEntry(), lootItem->count, 0);
            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_TYPE, newItem->getEntry(), lootItem->count, 0);
            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_EPIC_ITEM, newItem->getEntry(), lootItem->count);
        }
        else
        {
            return nullptr;
        }

        // Soulbound Tradeable
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && looters.size() > 1 && lootItem->itemproto->MaxCount == 1 && newItem->isSoulbound())
        {
            newItem->setSoulboundTradeable(looters);

            uint32_t* played = getPlayedTime();
            newItem->setCreatePlayedTime(played[1]);
            getItemInterface()->addTradeableItem(newItem);
        }

        return newItem;
    }
    else
    {
        add->setStackCount(add->getStackCount() + lootItem->count);
        add->m_isDirty = true;
        add->setOwnerGuid(getGuid());

        sendItemPushResultPacket(false, true, true, slotResult.ContainerSlot, slotResult.Slot, lootItem->count, add->getEntry(), add->getPropertySeed(), add->getRandomPropertiesId(), getItemInterface()->GetItemCount(add->getEntry()), add->getGuid());
        sQuestMgr.OnPlayerItemPickup(this, add);
        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_ITEM, add->getEntry(), 1, 0);
        return add;
    }
}

bool Player::isLootableOnCorpse() const { return m_lootableOnCorpse; }
void Player::setLootableOnCorpse(bool lootable) { m_lootableOnCorpse = lootable; }

/////////////////////////////////////////////////////////////////////////////////////////
// Reputation

static constexpr bool hasReputationRankChanged(int32_t Standing, int32_t Change)
{
    return getReputationRankFromStanding(Standing) != getReputationRankFromStanding(Standing + Change);
}

static constexpr bool hasReputationRankChangedFlat(int32_t Standing, int32_t NewStanding)
{
    return getReputationRankFromStanding(Standing) != getReputationRankFromStanding(NewStanding);
}

void Player::setFactionStanding(uint32_t faction, int32_t value)
{
    const auto factionEntry = sFactionStore.lookupEntry(faction);
    if (factionEntry == nullptr || factionEntry->reputationIndex < 0)
        return;

    if (value < StandingValues::HATED)
        value = StandingValues::HATED;
    else if (value > StandingValues::MAX_EXALTED)
        value = StandingValues::MAX_EXALTED;

    auto reputation = std::as_const(m_reputation).find(faction);
    if (reputation == m_reputation.cend())
    {
        if (!addNewFaction(factionEntry, value, false))
            return;

        reputation = std::as_const(m_reputation).find(faction);

        if (reputation->second->standing >= StandingValues::EXALTED)
            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_EXALTED_REPUTATION, 1, 0, 0);

        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_REPUTATION, factionEntry->id, reputation->second->standing, 0);

        onModStanding(factionEntry, reputation->second.get());
    }
    else
    {
        if (hasReputationRankChangedFlat(reputation->second->standing, value))
        {
            if ((reputation->second->standing - value) >= StandingValues::EXALTED)
               updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_EXALTED_REPUTATION, -1, 0, 0);
            else if (value >= StandingValues::EXALTED)
                updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_EXALTED_REPUTATION, 1, 0, 0);

            reputation->second->standing = value;

            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_REPUTATION, factionEntry->id, value, 0);
        }
        else
        {
            reputation->second->standing = value;
        }

        onModStanding(factionEntry, reputation->second.get());
    }
}

std::optional<int32_t> Player::getFactionStanding(uint32_t faction) const
{
    const auto itr = m_reputation.find(faction);
    if (itr != m_reputation.cend())
        return itr->second->standing;
    return std::nullopt;
}

std::optional<int32_t> Player::getBaseFactionStanding(uint32_t faction) const
{
    const auto itr = m_reputation.find(faction);
    if (itr != m_reputation.cend())
        return itr->second->baseStanding;
    return std::nullopt;
}

void Player::modFactionStanding(uint32_t faction, int32_t value)
{
    if (!IsInWorld())
        return;

    const auto factionEntry = sFactionStore.lookupEntry(faction);
    if (factionEntry == nullptr || factionEntry->reputationIndex < 0)
        return;

    if ((getWorldMap()->getBaseMap()->getMapInfo()->minlevel == 80 ||
        (InstanceDifficulty::isHeroicDungeonDifficulty(getWorldMap()->getSpawnMode()) && getWorldMap()->getBaseMap()->getMapInfo()->minlevel_heroic == 80)) &&
        m_championingFactionId != 0)
        faction = m_championingFactionId;

    if (value < StandingValues::HATED)
        value = StandingValues::HATED;
    else if (value > StandingValues::MAX_EXALTED)
        value = StandingValues::MAX_EXALTED;

    auto itr = std::as_const(m_reputation).find(faction);
    if (itr == m_reputation.cend())
    {
        if (!addNewFaction(factionEntry, value, false))
            return;

        itr = std::as_const(m_reputation).find(faction);

        if (itr->second->standing >= StandingValues::EXALTED)
            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_EXALTED_REPUTATION, 1, 0, 0);

        updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_REPUTATION, factionEntry->id, itr->second->standing, 0);

        onModStanding(factionEntry, itr->second.get());
    }
    else
    {
        if (m_pctReputationMod > 0)
            value += (value * m_pctReputationMod / 100);

        const auto oldStanding = itr->second->standing;
        itr->second->standing += value;

        if (itr->second->standing < StandingValues::HATED)
            itr->second->standing = StandingValues::HATED;
        else if (itr->second->standing > StandingValues::MAX_EXALTED)
            itr->second->standing = StandingValues::MAX_EXALTED;

        if (hasReputationRankChanged(oldStanding, value))
        {
            updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_REPUTATION, factionEntry->id, itr->second->standing, 0);
            if (itr->second->standing >= StandingValues::EXALTED)
                updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_EXALTED_REPUTATION, 1, 0, 0);
            else if ((itr->second->standing - value) >= StandingValues::EXALTED)
                updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GAIN_EXALTED_REPUTATION, -1, 0, 0);
        }

        onModStanding(factionEntry, itr->second.get());
    }
}

Standing Player::getFactionStandingRank(uint32_t faction) const
{
    return getReputationRankFromStanding(getFactionStanding(faction).value_or(0));
}

void Player::applyForcedReaction(uint32_t faction_id, Standing rank, bool apply)
{
    if (apply)
        m_forcedReactions.insert_or_assign(faction_id, rank);
    else
        m_forcedReactions.erase(faction_id);
}

std::optional<Standing> Player::getForcedReputationRank(uint32_t factionId) const
{
    const auto itr = m_forcedReactions.find(factionId);
    if (itr != m_forcedReactions.cend())
        return itr->second;

    return std::nullopt;
}

std::optional<Standing> Player::getForcedReputationRank(WDB::Structures::FactionTemplateEntry const* factionTemplateEntry) const
{
    if (factionTemplateEntry == nullptr)
        return std::nullopt;

    return getForcedReputationRank(factionTemplateEntry->faction);
}

void Player::setFactionAtWar(uint32_t faction, bool set)
{
    if (faction >= getPlayerReputationCount())
        return;

    auto* const factionReputation = m_reputationByListId[faction];
    if (factionReputation == nullptr)
        return;

    if (getReputationRankFromStanding(factionReputation->standing) <= Standing::HOSTILE && !set)
        return;

    if (!factionReputation->canToggleAtWar())
        return;

    factionReputation->setAtWar(set);

    if (IsInWorld() && getWorldMap())
        getWorldMap()->queueUnitAwareness(this, UnitAwarenessSignal::ReactionChanged);
}

bool Player::isHostileBasedOnReputation(WDB::Structures::FactionEntry const* factionEntry, bool skipForcedReactions/* = false*/) const
{
    if (factionEntry == nullptr)
        return false;

    if (!factionEntry->canHaveReputation() || factionEntry->reputationIndex >= getPlayerReputationCount())
        return false;

    const auto* const factionReputation = m_reputationByListId[factionEntry->reputationIndex];
    if (factionReputation == nullptr)
        return false;

    if (!skipForcedReactions)
    {
        const auto itr = m_forcedReactions.find(factionEntry->id);
        if (itr != m_forcedReactions.cend())
            return itr->second <= Standing::HOSTILE;
    }

    return factionReputation->isAtWar() || getReputationRankFromStanding(factionReputation->standing) <= Standing::HOSTILE;
}

void Player::onKillUnitCurrency(Unit* unit, bool innerLoop)
{
    if (unit == nullptr || !unit->isCreature())
        return;

    const auto* currencies = sMySQLStore.getCurrencyCreatureOnKill(unit->getEntry());
    if (currencies == nullptr)
        return;

    if (auto* m_Group = getGroup())
    {
        if (!innerLoop)
        {
            m_Group->getLock().lock();

            for (uint32_t i = 0; i < m_Group->GetSubGroupCount(); ++i)
                for (const auto* groupMember : m_Group->GetSubGroup(i)->getGroupMembers())
                    if (auto* player = sObjectMgr.getPlayer(groupMember->guid))
                        if (player->IsInMap(this) && player->isInRange(this, 100.0f))
                            player->onKillUnitCurrency(unit, true);

            m_Group->getLock().unlock();

            return;
        }
    }

    for (const auto& currency : *currencies)
        modifyCurrency(currency.currency_id, static_cast<int32_t>(currency.currency_count));
}

void Player::onKillUnitReputation(Unit* unit, bool innerLoop)
{
    if (unit == nullptr)
        return;

    if (!unit->isCreature() || (unit->isSummon() && unit->hasUnitFlags(UNIT_FLAG_PVP_ATTACKABLE)) || unit->isCritter())
        return;

    if (auto* m_Group = getGroup())
    {
        if (!innerLoop)
        {
            m_Group->getLock().lock();

            for (uint32_t i = 0; i < m_Group->GetSubGroupCount(); ++i)
                for (const auto* groupMember : m_Group->GetSubGroup(i)->getGroupMembers())
                    if (auto* player = sObjectMgr.getPlayer(groupMember->guid))
                        if (player->IsInMap(this) && player->isInRange(this, 100.0f))
                            player->onKillUnitReputation(unit, true);

            m_Group->getLock().unlock();

            return;
        }
    }

    const auto team = getTeam();
    if (const auto modifier = sObjectMgr.getReputationModifier(unit->getEntry(), unit->getServersideFactionEntry()->id))
    {
        for (auto& mod : modifier->mods)
        {
            if (!mod->faction[team])
                continue;

            if (!isInstance(GetMapId()) || !InstanceDifficulty::isHeroicDungeonDifficulty(m_dungeonDifficulty))
                if (mod->replimit)
                    if (getFactionStanding(mod->faction[team]) >= static_cast<int32_t>(mod->replimit))
                        continue;

            modFactionStanding(mod->faction[team], Util::float2int32(mod->value * worldConfig.getFloatRate(RATE_KILLREPUTATION)));
        }
    }
    else
    {
        if (isInstance(GetMapId()) && sObjectMgr.handleInstanceReputationModifiers(this, unit))
            return;

        if (unit->getServersideFactionEntry()->reputationIndex < 0)
            return;

        const auto change = static_cast<int32_t>(-5.0f * worldConfig.getFloatRate(RATE_KILLREPUTATION));
        modFactionStanding(unit->getServersideFactionEntry()->id, change);
    }
}

void Player::onTalkReputation(WDB::Structures::FactionEntry const* factionEntry)
{
    if (factionEntry == nullptr || factionEntry->reputationIndex < 0 || factionEntry->reputationIndex >= getPlayerReputationCount())
        return;

    auto* const factionReputation = m_reputationByListId[factionEntry->reputationIndex];
    if (factionReputation == nullptr)
        return;

    if (factionReputation->setVisible(true) && IsInWorld())
    {
        SmsgSetFactionVisible managedPacket(factionEntry->reputationIndex);
        getSession()->sendManagedPacket(managedPacket);
    }
}

void Player::setFactionInactive(uint32_t faction, bool set)
{
    if (faction >= getPlayerReputationCount())
        return;

    auto* const factionReputation = m_reputationByListId[faction];
    if (factionReputation == nullptr)
        return;

    factionReputation->setInactive(set);
    // TODO: is there a packet to be sent?
}

bool Player::addNewFaction(WDB::Structures::FactionEntry const* factionEntry, int32_t standing, bool base)
{
    if (factionEntry == nullptr || factionEntry->reputationIndex < 0 || factionEntry->reputationIndex >= getPlayerReputationCount())
        return false;

    for (uint8_t i = 0; i < 4; ++i)
    {
        if (((factionEntry->reputationRaceMask[i] & getRaceMask()) != 0 || (factionEntry->reputationRaceMask[i] == 0 && factionEntry->reputationClassMask[i] != 0)) &&
            ((factionEntry->reputationClassMask[i] & getClassMask()) != 0 || factionEntry->reputationClassMask[i] == 0))
        {
            const auto flag = static_cast<uint8_t>(factionEntry->reputationFlags[i]);
            const auto baseStanding = factionEntry->reputationBase[i];
            const auto m_standing = (base) ? factionEntry->reputationBase[i] : standing;

            const auto [repItr, _] = m_reputation.insert_or_assign(factionEntry->id, std::make_unique<FactionReputation>(m_standing, flag, baseStanding));
            m_reputationByListId[factionEntry->reputationIndex] = repItr->second.get();

            return true;
        }
    }
    return false;
}

void Player::onModStanding(WDB::Structures::FactionEntry const* factionEntry, FactionReputation* reputation)
{
    if (factionEntry == nullptr || reputation == nullptr)
        return;

    if (reputation->setVisible(true) && IsInWorld())
    {
        SmsgSetFactionVisible managedPacket(factionEntry->reputationIndex);
        getSession()->sendManagedPacket(managedPacket);
    }

    reputation->setAtWar(getReputationRankFromStanding(reputation->standing) <= Standing::HOSTILE);

    if (reputation->isVisible() && IsInWorld())
    {
        SmsgSetFactionStanding managedPacket(factionEntry->reputationIndex, reputation->calcStanding());
        getSession()->sendManagedPacket(managedPacket);
    }

    if (IsInWorld() && getWorldMap())
        getWorldMap()->queueUnitAwareness(this, UnitAwarenessSignal::ReactionChanged);
}

uint32_t Player::getExaltedCount() const
{
    const auto exaltedCount = std::ranges::count_if(m_reputation, [](const auto& pair) {
        return pair.second->standing >= StandingValues::EXALTED;
    });
    return static_cast<uint32_t>(exaltedCount);
}

uint32_t Player::getFactionCountAtLeast(int32_t standing) const
{
    return static_cast<uint32_t>(std::ranges::count_if(m_reputation, [standing](const auto& pair) {
        return pair.second->standing >= standing;
    }));
}

uint32_t Player::getVisibleFactionCount() const
{
    return static_cast<uint32_t>(std::ranges::count_if(m_reputation, [](const auto& pair) {
        return (pair.second->flag & FACTION_FLAG_VISIBLE) != 0;
    }));
}

void Player::sendSmsgInitialFactions()
{
    SmsgInitializeFactions managedPacket(m_reputationByListId);
    m_session->sendManagedPacket(managedPacket);
}

void Player::initialiseReputation()
{
    for (auto const& factionEntry : sFactionStore | std::views::values)
    {
        addNewFaction(&factionEntry, 0, true);
    }
}

uint32_t Player::getInitialFactionId()
{
    if (const auto raceEntry = sChrRacesStore.lookupEntry(getRace()))
        return raceEntry->factionId;

    return 0;
}

int32_t Player::getPctReputationMod() const { return m_pctReputationMod; }
void Player::setPctReputationMod(int32_t value) { m_pctReputationMod = value; }

void Player::setChampioningFaction(uint32_t factionId) { m_championingFactionId = factionId; }

/////////////////////////////////////////////////////////////////////////////////////////
// Drunk system
uint16_t Player::getServersideDrunkValue() const { return m_serversideDrunkValue; }

void Player::setServersideDrunkValue(uint16_t newDrunkenValue, uint32_t itemId)
{
    const uint32_t oldDrunkenState = getDrunkStateByValue(m_serversideDrunkValue);

    m_serversideDrunkValue = newDrunkenValue;
    setDrunkValue(static_cast<uint8_t>(m_serversideDrunkValue));

    const uint32_t newDrunkenState = getDrunkStateByValue(m_serversideDrunkValue);

    if (newDrunkenState == oldDrunkenState)
        return;

    if (newDrunkenState >= DRUNKEN_DRUNK)
        modInvisibilityDetection(INVIS_FLAG_DRUNK, 100);
    else
        modInvisibilityDetection(INVIS_FLAG_DRUNK, -getInvisibilityDetection(INVIS_FLAG_DRUNK));

    if (IsInWorld())
        getWorldMap()->refreshVisibilityForObject(this);

    sendNewDrunkStatePacket(newDrunkenState, itemId);
}

PlayerBytes3_DrunkValue Player::getDrunkStateByValue(uint16_t value)
{
    if (value >= 23000)
        return DRUNKEN_SMASHED;

    if (value >= 12800)
        return DRUNKEN_DRUNK;

    if (value & 0xFFFE)
        return DRUNKEN_TIPSY;

    return DRUNKEN_SOBER;
}

void Player::handleSobering()
{
    m_drunkTimer = 0;

    setDrunkValue((m_serversideDrunkValue <= 256) ? 0U : static_cast<uint8_t>(m_serversideDrunkValue - 256));
}

/////////////////////////////////////////////////////////////////////////////////////////
// Duel
Player* Player::getDuelPlayer() const { return m_duelPlayer; }

void Player::requestDuel(Player* target)
{
    if (m_duelPlayer != nullptr)
        return;

    if (m_duelState != DUEL_STATE_FINISHED)
        return;

    setDuelState(DUEL_STATE_REQUESTED);

    target->m_duelPlayer = this;
    m_duelPlayer = target;

    // flag position
    const float distance = CalcDistance(target) * 0.5f;
    const float x = (GetPositionX() + target->GetPositionX() * distance) / (1 + distance) + cos(GetOrientation() + (AscEmu::Math::PiF / 2)) * 2;
    const float y = (GetPositionY() + target->GetPositionY() * distance) / (1 + distance) + sin(GetOrientation() + (AscEmu::Math::PiF / 2)) * 2;
    const float z = (GetPositionZ() + target->GetPositionZ() * distance) / (1 + distance);

    // create flag
    if (GameObject* goFlag = getWorldMap()->getSpawnManager().summonGameObject(21680, LocationVector(x, y, z, GetOrientation())))
    {
        goFlag->create(21680, m_WorldMap, GetPhase(), LocationVector(x, y, z, GetOrientation()), QuaternionData(), GO_STATE_CLOSED);

        goFlag->setCreatedByGuid(getGuid());
        goFlag->SetFaction(getFactionTemplate());
        goFlag->setLevel(getLevel());

        setDuelArbiter(goFlag->getGuid());
        target->setDuelArbiter(goFlag->getGuid());

        addGameObject(goFlag);

        SmsgDuelRequested managedPacket(goFlag->getGuid(), getGuid());
        target->getSession()->sendManagedPacket(managedPacket);
    }
}

void Player::testDuelBoundary()
{
    if (!IsInWorld())
        return;

    WoWGuid wowGuid;
    wowGuid.init(getDuelArbiter());

    if (GameObject* goFlag = getWorldMapGameObject(getDuelArbiter()))
    {
        if (CalcDistance(goFlag) > 75.0f)
        {
            if (m_duelStatus == DUEL_STATUS_OUTOFBOUNDS)
            {
                m_duelCountdownTimer -= 500;
                if (m_duelCountdownTimer == 0)
                    m_duelPlayer->endDuel(DUEL_WINNER_RETREAT);
            }
            else
            {
                m_duelCountdownTimer = 10000;

                SmsgDuelOutOfBounds managedPacket(m_duelCountdownTimer);
                getSession()->sendManagedPacket(managedPacket);
                m_duelStatus = DUEL_STATUS_OUTOFBOUNDS;
            }
        }
        else
        {
            if (m_duelStatus == DUEL_STATUS_OUTOFBOUNDS)
            {
                SmsgDuelInbounds managedPacket;
                getSession()->sendManagedPacket(managedPacket);
                m_duelStatus = DUEL_STATUS_INBOUNDS;
            }
        }
    }
    else
    {
        endDuel(DUEL_WINNER_RETREAT);
    }
}

void Player::endDuel(uint8_t condition)
{
    WoWGuid wowGuid;
    wowGuid.init(getDuelArbiter());

    if (m_duelState == DUEL_STATE_FINISHED)
    {
        if (wowGuid.getCounter())
        {
            GameObject* arbiter = getWorldMapGameObject(getDuelArbiter());
            if (arbiter)
            {
                arbiter->destroy();
            }

            m_duelPlayer->setDuelArbiter(0);
            setDuelArbiter(0);

            m_duelPlayer->setDuelTeam(0);
            setDuelTeam(0);

            sEventMgr.RemoveEvents(m_duelPlayer, EVENT_PLAYER_DUEL_BOUNDARY_CHECK);
            sEventMgr.RemoveEvents(m_duelPlayer, EVENT_PLAYER_DUEL_COUNTDOWN);

            m_duelPlayer->m_duelPlayer = nullptr;
            m_duelPlayer = nullptr;
        }

        return;
    }

    sEventMgr.RemoveEvents(this, EVENT_PLAYER_DUEL_COUNTDOWN);
    sEventMgr.RemoveEvents(this, EVENT_PLAYER_DUEL_BOUNDARY_CHECK);

    for (const auto& aur : getNegativeAuraRange())
    {
        // Do not remove self casted negative auras
        if (aur == nullptr || aur->getCasterGuid() == getGuid())
            continue;
        if (aur->wasCastedInDuel())
            aur->removeAura();
    }

    m_duelState = DUEL_STATE_FINISHED;

    if (m_duelPlayer == nullptr)
        return;

    sEventMgr.RemoveEvents(m_duelPlayer, EVENT_PLAYER_DUEL_BOUNDARY_CHECK);
    sEventMgr.RemoveEvents(m_duelPlayer, EVENT_PLAYER_DUEL_COUNTDOWN);

    for (const auto& aur : m_duelPlayer->getNegativeAuraRange())
    {
        // Do not remove self casted negative auras
        if (aur == nullptr || aur->getCasterGuid() == m_duelPlayer->getGuid())
            continue;
        if (aur->wasCastedInDuel())
            aur->removeAura();
    }

    m_duelPlayer->m_duelState = DUEL_STATE_FINISHED;

    SmsgDuelWinner winnerPacket(condition, getName(), m_duelPlayer->getName());
    PacketBroadcast::sendToSet(*this, winnerPacket, true);

    SmsgDuelComplete completedPacket(1);
    PacketBroadcast::sendToSet(*this, completedPacket, true);

    m_duelPlayer->updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WIN_DUEL, 1, 0, 0, this);
    updateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOSE_DUEL, 1, 0, 0, m_duelPlayer);

    if (condition != 0)
        sHookInterface.OnDuelFinished(m_duelPlayer, this);
    else
        sHookInterface.OnDuelFinished(this, m_duelPlayer);

    GameObject* goFlag = getWorldMapGameObject(getDuelArbiter());
    if (goFlag)
    {
        goFlag->destroy();
    }

    setDuelArbiter(0);
    m_duelPlayer->setDuelArbiter(0);

    setDuelTeam(0);
    m_duelPlayer->setDuelTeam(0);

    eventAttackStop();
    m_duelPlayer->eventAttackStop();

    for (auto& summon : getSummonInterface()->getSummons())
    {
        summon->getCombatHandler().clearCombat();
        summon->getAIInterface()->setPetOwner(this);
        summon->getAIInterface()->handleEvent(EVENT_FOLLOWOWNER, summon, 0);
        summon->getThreatManager().clearAllThreat();
        summon->getThreatManager().removeMeFromThreatLists();
    }

    for (auto& duelingWithSummon : m_duelPlayer->getSummonInterface()->getSummons())
    {
        duelingWithSummon->getCombatHandler().clearCombat();
        duelingWithSummon->getAIInterface()->setPetOwner(this);
        duelingWithSummon->getAIInterface()->handleEvent(EVENT_FOLLOWOWNER, duelingWithSummon, 0);
        duelingWithSummon->getThreatManager().clearAllThreat();
        duelingWithSummon->getThreatManager().removeMeFromThreatLists();
    }

    SmsgCancelCombat managedPacket;
    m_session->sendManagedPacket(managedPacket);
    m_duelPlayer->m_session->sendManagedPacket(managedPacket);

    smsg_AttackStop(m_duelPlayer);
    m_duelPlayer->smsg_AttackStop(this);

    m_duelPlayer->m_duelCountdownTimer = 0;
    m_duelCountdownTimer = 0;

    m_duelPlayer->m_duelPlayer = nullptr;
    m_duelPlayer = nullptr;
}

void Player::cancelDuel()
{
    WoWGuid wowGuid;
    wowGuid.init(getDuelArbiter());

    const auto goFlag = getWorldMapGameObject(getDuelArbiter());
    if (goFlag)
        goFlag->destroy();

    setDuelArbiter(0);
    m_duelPlayer->setDuelArbiter(0);

    m_duelPlayer->m_duelState = DUEL_STATE_FINISHED;
    m_duelState = DUEL_STATE_FINISHED;

    m_duelPlayer->setDuelTeam(0);
    setDuelTeam(0);

    m_duelPlayer->m_duelCountdownTimer = 0;
    m_duelCountdownTimer = 0;

    m_duelPlayer->m_duelPlayer = nullptr;
    m_duelPlayer = nullptr;
}

void Player::handleDuelCountdown()
{
    if (m_duelPlayer == nullptr)
        return;

    m_duelCountdownTimer -= 1000;

    if (static_cast<int32_t>(m_duelCountdownTimer) < 0)
        m_duelCountdownTimer = 0;

    if (m_duelCountdownTimer == 0)
    {
        setPower(POWER_TYPE_RAGE, 0);
        m_duelPlayer->setPower(POWER_TYPE_RAGE, 0);

        m_duelPlayer->setDuelTeam(1);
        setDuelTeam(2);

        setDuelState(DUEL_STATE_STARTED);
        m_duelPlayer->setDuelState(DUEL_STATE_STARTED);

        sEventMgr.AddEvent(this, &Player::testDuelBoundary, EVENT_PLAYER_DUEL_BOUNDARY_CHECK, 500, 0, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
        sEventMgr.AddEvent(m_duelPlayer, &Player::testDuelBoundary, EVENT_PLAYER_DUEL_BOUNDARY_CHECK, 500, 0, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
    }
}

void Player::setDuelStatus(uint8_t status) { m_duelStatus = status; }
uint8_t Player::getDuelStatus() const { return m_duelStatus; }

void Player::setDuelState(uint8_t state) { m_duelState = state; }
uint8_t Player::getDuelState() const { return m_duelState; }

/////////////////////////////////////////////////////////////////////////////////////////
// Resting/Experience XP
void Player::giveXp(uint32_t xp, const uint64_t& guid, bool allowBonus)
{
    if (xp < 1)
        return;

    //this is new since 403. As we gain XP we also gain XP with our guild
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && m_playerInfo && m_playerInfo->m_guild)
    {
        uint32_t guild_share = xp / 100;

        if (Guild* guild = sGuildMgr.getGuildById(m_playerInfo->m_guild))
            guild->giveXP(guild_share, this);
    }

    if (!m_isXpGainAllowed)
        return;

    if (getLevel() >= getMaxLevel())
        return;

    uint32_t restXp = xp;

    if (m_restState == RESTSTATE_RESTED && allowBonus)
    {
        restXp = subtractRestXp(xp);
        xp += restXp;
    }

    updateRestState();

    sendLogXpGainPacket(guid, xp, restXp, guid == 0 ? true : false);

    int32_t newXp = getXp() + xp;
    int32_t nextLevelXp = getNextLevelXp();
    uint32_t level = getLevel();
    bool levelup = false;

    while (newXp >= nextLevelXp && newXp > 0)
    {
        ++level;
        if (sObjectMgr.getLevelInfo(getRace(), getClass(), level))
        {
            newXp -= nextLevelXp;
            nextLevelXp = sMySQLStore.getPlayerXPForLevel(level);
            levelup = true;
            if (level >= getMaxLevel())
                break;
        }
        else
        {
            return;
        }
    }

    if (level > getMaxLevel())
        level = getMaxLevel();

    if (levelup)
        applyLevelInfo(level);

    setXp(newXp);
}

void Player::sendLogXpGainPacket([[maybe_unused]] uint64_t guid, [[maybe_unused]] uint32_t normalXp, [[maybe_unused]] uint32_t restedXp, [[maybe_unused]] bool type)
{
    SmsgLogXpGain managedPacket(guid, normalXp, restedXp, type);
    m_session->sendManagedPacket(managedPacket);
}

void Player::toggleXpGain() { m_isXpGainAllowed ? m_isXpGainAllowed = false : m_isXpGainAllowed = true; }
bool Player::canGainXp() const { return m_isXpGainAllowed; }

uint32_t Player::subtractRestXp(uint32_t amount)
{
    if (getLevel() >= getMaxLevel())
        amount = 0;

    const int32_t restAmount = m_restAmount - (amount << 1);
    if (restAmount < 0)
        m_restAmount = 0;
    else
        m_restAmount = restAmount;

    sLogger.debug("Subtracted {} rest XP to a total of {}", amount, m_restAmount);

    updateRestState();

    return amount;
}

void Player::addCalculatedRestXp(uint32_t seconds)
{
    const uint32_t nextLevelXp = getNextLevelXp();

    const float restXpRate = worldConfig.getFloatRate(RATE_RESTXP);

    auto restXp = static_cast<uint32_t>(0.05f * nextLevelXp * (seconds / (3600 * (8 / restXpRate))));

    if (m_isResting)
        restXp <<= 2;

    m_restAmount += restXp;

    if (m_restAmount > nextLevelXp + static_cast<uint32_t>(static_cast<float>(nextLevelXp >> 1) * restXpRate))
        m_restAmount = nextLevelXp + static_cast<uint32_t>(static_cast<float>(nextLevelXp >> 1) * restXpRate);

    sLogger.debug("Add {} rest XP to a total of {}, RestState {}", restXp, m_restAmount, m_isResting);

    updateRestState();
}

void Player::applyPlayerRestState(bool apply)
{
    if (apply)
    {
        m_restState = RESTSTATE_RESTED;
        m_isResting = true;
        addPlayerFlags(PLAYER_FLAG_RESTING);
    }
    else
    {
        m_isResting = false;
        removePlayerFlags(PLAYER_FLAG_RESTING);
    }

    updateRestState();
}

void Player::updateRestState()
{
    if (m_restAmount && getLevel() < getMaxLevel())
        m_restState = RESTSTATE_RESTED;
    else
        m_restState = RESTSTATE_NORMAL;

    setRestState(m_restState);
    setRestStateXp(m_restAmount >> 1);
}

/////////////////////////////////////////////////////////////////////////////////////////
// Pets/Summons

PetCache const* Player::getPetCache(uint8_t petId) const
{
    const auto itr = m_cachedPets.find(petId);
    if (itr != m_cachedPets.cend())
        return itr->second.get();

    return nullptr;
}

PetCache* Player::getModifiablePetCache(uint8_t petId) const
{
    const auto itr = m_cachedPets.find(petId);
    if (itr != m_cachedPets.cend())
        return itr->second.get();

    return nullptr;
}

PetCacheMap const& Player::getPetCacheMap() const
{
    return m_cachedPets;
}

std::map<uint8_t, uint8_t> const& Player::getPetCachedSlotMap() const
{
    return m_cachedPetSlots;
}

void Player::addPetCache(std::unique_ptr<PetCache> pet, uint8_t index)
{
    m_cachedPetSlots.emplace(pet->slot, index);
    m_cachedPets.emplace(index, std::move(pet));
}

void Player::removePetCache(uint8_t petId)
{
    const auto itr = std::as_const(m_cachedPets).find(petId);
    if (itr != m_cachedPets.cend())
    {
        std::erase_if(m_cachedPetSlots, [petId](const auto& slotItr) { return slotItr.second == petId; });
        m_cachedPets.erase(itr);
    }

    // Pet will be deleted from playerpets table when player is saved
    CharacterDatabase.execute("DELETE FROM playerpetspells WHERE ownerguid=%u AND petnumber=%u", getGuidLow(), petId);
}

uint8_t Player::getPetCount() const { return static_cast<uint8_t>(m_cachedPets.size()); }

uint8_t Player::getFreePetNumber()
{
    for (uint8_t i = 1; i < m_maxPetNumber; ++i)
        if (!m_cachedPets.contains(i))
            return i;

    m_maxPetNumber += 1;
    return m_maxPetNumber;
}

std::optional<uint8_t> Player::getPetIdFromSlot(uint8_t slot) const
{
    const auto itr = m_cachedPetSlots.find(slot);
    if (itr != m_cachedPetSlots.cend())
        return itr->second;

    return std::nullopt;
}

bool Player::hasPetInSlot(uint8_t slot) const
{
    return m_cachedPetSlots.contains(slot);
}

std::optional<uint8_t> Player::findFreeActivePetSlot() const
{
    std::optional<uint8_t> foundSlot = std::nullopt;
    for (uint8_t i = PET_SLOT_FIRST_ACTIVE_SLOT; i < PET_SLOT_MAX_ACTIVE_SLOT; ++i)
    {
        if (!hasPetInSlot(i))
        {
            foundSlot = i;
            break;
        }
    }
    return foundSlot;
}

std::optional<uint8_t> Player::findFreeStablePetSlot() const
{
    std::optional<uint8_t> foundSlot = std::nullopt;
    for (uint8_t i = PET_SLOT_FIRST_STABLE_SLOT; i < PET_SLOT_LAST_STABLE_SLOT; ++i)
    {
        if (m_stableSlotCount <= (i - PET_SLOT_FIRST_STABLE_SLOT))
            break;

        if (!hasPetInSlot(i))
        {
            foundSlot = i;
            break;
        }
    }
    return foundSlot;
}

bool Player::tryPutPetToSlot(uint8_t petId, uint8_t newSlot, bool sendErrors/* = true*/)
{
    const auto petItr = std::as_const(m_cachedPets).find(petId);
    if (petItr == m_cachedPets.cend())
    {
        if (sendErrors)
        {
            SmsgStableResult managedPacket(PetStableResult::Error);
            getSession()->sendManagedPacket(managedPacket);
        }

        return false;
    }

    // Check if pet is being tried to move to same slot where it is already
    if (petItr->second->slot == newSlot)
    {
        if (sendErrors)
        {
            SmsgStableResult managedPacket(PetStableResult::Error);
            getSession()->sendManagedPacket(managedPacket);
        }

        return false;
    }

    auto* oldSlotPet = petItr->second.get();
    // Pet that possibly exists in new slot
    PetCache* newSlotPet = nullptr;

    const auto slotItr = std::as_const(m_cachedPetSlots).find(newSlot);
    if (slotItr != m_cachedPetSlots.cend())
    {
        const auto existingPetItr = std::as_const(m_cachedPets).find(slotItr->second);
        if (existingPetItr != m_cachedPets.cend())
            newSlotPet = existingPetItr->second.get();
    }

    const auto isOldSlotActiveSlot = oldSlotPet->slot < PET_SLOT_MAX_ACTIVE_SLOT;
    const auto isNewSlotActiveSlot = newSlot < PET_SLOT_MAX_ACTIVE_SLOT;

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        if (isNewSlotActiveSlot)
        {
            // Check if player can have exotic pets when taking pet from stables
            if (const auto creatureProperties = sMySQLStore.getCreatureProperties(oldSlotPet->entry))
            {
                if (creatureProperties->isExotic() && !hasAuraWithAuraEffect(SPELL_AURA_ALLOW_TAME_PET_TYPE))
                {
                    if (sendErrors)
                    {
                        SmsgStableResult managedPacket(PetStableResult::ExoticNotAvailable);
                        getSession()->sendManagedPacket(managedPacket);
                    }

                    return false;
                }
            }
        }

        if (isOldSlotActiveSlot && !isNewSlotActiveSlot && newSlotPet != nullptr)
        {
            // Check also if pet in new slot is exotic if player is swapping pet slots
            if (const auto creatureProperties = sMySQLStore.getCreatureProperties(newSlotPet->entry))
            {
                if (creatureProperties->isExotic() && !hasAuraWithAuraEffect(SPELL_AURA_ALLOW_TAME_PET_TYPE))
                {
                    if (sendErrors)
                    {
                        SmsgStableResult managedPacket(PetStableResult::ExoticNotAvailable);
                        getSession()->sendManagedPacket(managedPacket);
                    }

                    return false;
                }
            }
        }
    }

    if (!isNewSlotActiveSlot)
    {
        // Must be hunter pet
        if (oldSlotPet->type != PET_TYPE_HUNTER)
        {
            if (sendErrors)
            {
                SmsgStableResult managedPacket(PetStableResult::Error);
                getSession()->sendManagedPacket(managedPacket);
            }

            return false;
        }
    }

    m_cachedPetSlots.insert_or_assign(newSlot, petId);
    if (newSlotPet != nullptr)
        m_cachedPetSlots.insert_or_assign(oldSlotPet->slot, newSlotPet->number);
    else
        m_cachedPetSlots.erase(oldSlotPet->slot);

    // Update only slot in pet cache, full update is done in possible summon/unsummon
    if (newSlotPet != nullptr)
        newSlotPet->slot = oldSlotPet->slot;
    oldSlotPet->slot = newSlot;

    auto requiresPetSave = false;
    if (isOldSlotActiveSlot && !isNewSlotActiveSlot)
    {
        // Active pet is put to stables
        auto* const currentPet = getPet();
        if (currentPet != nullptr && currentPet->getPetId() == petId)
        {
            currentPet->unSummon();
            if (newSlotPet != nullptr && !isPetRequiringTemporaryUnsummon() && newSlotPet->alive)
                _spawnPet(newSlotPet);
        }
        else
        {
            // If this pet was temporary unsummoned make the other pet active as well
            if (newSlotPet != nullptr)
                newSlotPet->active = oldSlotPet->active;
            oldSlotPet->active = false;
            requiresPetSave = true;
        }
    }
    else if (!isOldSlotActiveSlot && isNewSlotActiveSlot)
    {
        // Pet is taken from stables
        if (newSlotPet != nullptr)
        {
            auto* const currentPet = getPet();
            // Only summon it if it's put to same slot as current summoned pet
            if (currentPet != nullptr && currentPet->getPetId() == newSlotPet->number)
            {
                currentPet->unSummon();
                if (!isPetRequiringTemporaryUnsummon() && oldSlotPet->alive)
                    _spawnPet(oldSlotPet);
            }
            else
            {
                // If pet from new slot was temporary unsummoned make this pet active as well
                oldSlotPet->active = newSlotPet->active;
                newSlotPet->active = false;
                requiresPetSave = true;
            }
        }
        else
        {
            requiresPetSave = true;
        }
    }
    else if ((!isOldSlotActiveSlot && !isNewSlotActiveSlot) || (isOldSlotActiveSlot && isNewSlotActiveSlot))
    {
        // Pet is either moved inside stables or its active slot was changed
        // In either case unsummon is not required, just save pets to database
        requiresPetSave = true;
    }

    if (requiresPetSave)
    {
        // Save only slot and active fields
        CharacterDatabase.execute("UPDATE playerpets SET slot = %u, active = %u WHERE ownerguid = %u AND petnumber = %u",
            oldSlotPet->slot, oldSlotPet->active, getGuidLow(), oldSlotPet->number);
        if (newSlotPet != nullptr)
        {
            CharacterDatabase.execute("UPDATE playerpets SET slot = %u, active = %u WHERE ownerguid = %u AND petnumber = %u",
                newSlotPet->slot, newSlotPet->active, getGuidLow(), newSlotPet->number);
        }
    }

    return true;
}

void Player::spawnPet(uint8_t petId)
{
    const auto itr = m_cachedPets.find(petId);
    if (itr == m_cachedPets.cend())
    {
        sLogger.failure("Player::spawnPet : {} tried to load invalid pet {}", std::to_string(getGuid()), petId);
        return;
    }

    if (itr->second.get()->slot >= PET_SLOT_MAX_ACTIVE_SLOT)
    {
        sLogger.debug("Player::spawnPet : {} tried to spawn pet from stable slot {}", std::to_string(getGuid()), std::to_string(itr->second.get()->slot));
        return;
    }

    _spawnPet(itr->second.get());
}

void Player::summonTemporarilyUnsummonedPet()
{
    if (getPet() != nullptr)
        return;

    if (isPetRequiringTemporaryUnsummon())
        return;

    for (const auto& [slot, petId] : std::as_const(m_cachedPetSlots))
    {
        // Just check active slots
        if (slot >= PET_SLOT_MAX_ACTIVE_SLOT)
            break;

        auto* const petCache = getModifiablePetCache(petId);
        if (petCache != nullptr && petCache->active)
        {
            // If active pet is not alive it cant be summoned now
            // Player must explicitly summon and revive it
            if (petCache->alive)
                _spawnPet(petCache);
            else
                petCache->active = false;

            return;
        }
    }
}

void Player::unSummonPetTemporarily()
{
    if (getPet() == nullptr)
        return;

    getPet()->unSummonTemporarily();
}

bool Player::isPetRequiringTemporaryUnsummon() const
{
    if (!IsInWorld() || !isAlive())
        return true;

    if (isOnTaxi())
        return true;

    // In classic pets were not despawned when mounted
    // In tbc and wotlk they despawned, but this was again changed around patch 4.1
    if (WoW::isServerExpansionBetween(WoW::Expansion::_TBC, WoW::Expansion::_WotLK) && (isMounted() || isOnVehicle()))
    {
        if (const auto* const pet = getPet())
        {
            if (!pet->isAlive())
                return false;

            if (!pet->isPermanentSummon())
                return false;

            if (m_bg != nullptr && m_bg->isArena())
                return false;

            // For some reason permanent water elemental is not despawned
            if (pet->getEntry() == PET_WATER_ELEMENTAL_NEW)
                return false;
        }

        return true;
    }

    return false;
}

void Player::setTemporarilyUnsummonedPetsOffline()
{
    const auto copiedCachedSlots = m_cachedPetSlots;
    for (const auto& [slot, petId] : std::as_const(copiedCachedSlots))
    {
        // Just check active slots
        if (slot >= PET_SLOT_MAX_ACTIVE_SLOT)
            break;

        auto* const petCache = getModifiablePetCache(petId);
        if (petCache == nullptr)
            continue;

        if (petCache->active)
        {
            // Summoned pets can be completely deleted since they can be resummoned anyway
            if (petCache->type == PET_TYPE_HUNTER)
                petCache->active = false;
            else
                removePetCache(petCache->number);
        }
    }
}

void Player::setLastBattlegroundPetId(uint8_t petId) { m_battlegroundLastPetId = petId; }
uint8_t Player::getLastBattlegroundPetId() const { return m_battlegroundLastPetId; }
void Player::setLastBattlegroundPetSpell(uint32_t petSpell) { m_battlegroundLastPetSpell = petSpell; }
uint32_t Player::getLastBattlegroundPetSpell() const { return m_battlegroundLastPetSpell; }

void Player::setStableSlotCount(uint8_t count) { m_stableSlotCount = count; }
uint8_t Player::getStableSlotCount() const { return m_stableSlotCount; }

void Player::eventSummonPet(Pet* summonPet)
{
    if (summonPet)
    {
        for (const auto& spellId : m_spellSet)
        {
            if (const auto spellInfo = sSpellMgr.getSpellInfo(spellId))
            {
                if (spellInfo->custom_c_is_flags & SPELL_FLAG_IS_CASTED_ON_PET_SUMMON_ON_PET)
                {
                    this->removeAllAurasById(spellId, this->getGuid());
                    SpellCastTargets targets(summonPet->getGuid());
                    Spell* spell = sSpellMgr.newSpell(this, spellInfo, true, nullptr);
                    spell->prepare(&targets);
                }
            }
        }

        // A pet can be summoned after its owner has already boarded a transporter.
        // In that case there is no player movement packet that would attach the pet,
        // so bind it to the owner's transporter here.
        if (auto* transport = GetTransport())
        {
            if (summonPet->GetTransport() != transport)
            {
                if (summonPet->GetTransport())
                    summonPet->GetTransport()->RemovePassenger(summonPet);

                float x = summonPet->GetPositionX();
                float y = summonPet->GetPositionY();
                float z = summonPet->GetPositionZ();
                float o = summonPet->GetOrientation();

                transport->calculatePassengerOffset(x, y, z, &o);
                transport->AddPassenger(summonPet, LocationVector(x, y, z, o));
            }
        }
    }
}

Object* Player::getSummonedObject() const { return m_summonedObject; }
void Player::setSummonedObject(Object* summonedObject) { m_summonedObject = summonedObject; }

void Player::_spawnPet(PetCache const* petCache)
{
    const auto pet = sObjectMgr.createPet(petCache->entry, nullptr);
    if (!pet->loadFromDB(this, petCache))
    {
        pet->destroy();
        return;
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Misc
void Player::loadBoundInstances()
{
    for (uint8_t i = 0; i < InstanceDifficulty::MAX_BIND_DIFFICULTY; ++i)
        m_boundInstances[i].clear();

    auto group = getGroup();

    //                                             0          1    2           3            4          5
    auto result = CharacterDatabase.query("SELECT id, permanent, map, difficulty, extendState, resettime FROM character_instance LEFT JOIN instance ON instance = id WHERE guid =  %u", getGuidLow());
    if (result)
    {
        do
        {
            Field* fields = result->fetch();

            bool perm = fields[1].asBool();
            uint32_t mapId = fields[2].asUint16();
            uint32_t instanceId = fields[0].asUint32();
            uint8_t difficulty = fields[3].asUint8();
            BindExtensionState extendState = BindExtensionState(fields[4].asUint8());

            time_t resetTime = time_t(fields[5].asUint64());
            bool deleteInstance = false;

            WDB::Structures::MapEntry const* mapEntry = sMapStore.lookupEntry(mapId);
            std::string mapname = mapEntry ? mapEntry->mapName : "Unknown";

            if (!mapEntry || !mapEntry->isInstanceMap())
            {
                sLogger.failure("Player::loadBoundInstances: Player '{}' ({}) has bind to not existed or not dungeon map {} ({})",
                    getName(), getGuid(), mapId, mapname);
                deleteInstance = true;
            }
            else if (!InstanceDifficulty::isBindDifficulty(difficulty))
            {
                sLogger.failure("entities.player", "Player::loadBoundInstances: player '{}' ({}) has bind to not existed difficulty {} instance for map {} ({})",
                    getName(), getGuid(), difficulty, mapId, mapname);
                deleteInstance = true;
            }
            else
            {
                WDB::Structures::MapDifficulty const* mapDiff = getMapDifficultyData(mapId, InstanceDifficulty::Difficulties(difficulty));
                if (!mapDiff)
                {
                    sLogger.failure("entities.player", "Player::loadBoundInstances: player '{}' ({}) has bind to not existed difficulty {} instance for map {} ({})",
                        getName(), getGuid(), difficulty, mapId, mapname);
                    deleteInstance = true;
                }
                else if (!perm && group)
                {
                    sLogger.failure("entities.player", "Player::loadBoundInstances: player '{}' ({}) is in group {} but has a non-permanent character bind to map {} ({}), {}, {}",
                        getName(), getGuid(), group->GetGUID(), mapId, mapname, instanceId, difficulty);
                    deleteInstance = true;
                }
            }

            if (deleteInstance)
            {
                CharacterDatabase.execute("DELETE FROM character_instance WHERE guid = %u AND instance = %u", getGuidLow(), instanceId);
                continue;
            }

            // since non permanent binds are always solo bind, they can always be reset
            if (InstanceSaved* save = sInstanceMgr.addInstanceSave(mapId, instanceId, InstanceDifficulty::Difficulties(difficulty), resetTime, !perm, true))
                bindToInstance(save, perm, extendState, true);
        } while (result->nextRow());
    }
}

InstancePlayerBind* Player::getBoundInstance(uint32_t mapId, InstanceDifficulty::Difficulties difficulty, bool withExpired)
{
    // some instances only have one difficulty
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        auto const* mapDiff = getDownscaledMapDifficultyData(mapId, difficulty);
        if (!mapDiff)
            return nullptr;
    }

    BoundInstancesMap::iterator itr = m_boundInstances[difficulty].find(mapId);
    if (itr != m_boundInstances[difficulty].end())
        if (itr->second.extendState || withExpired)
            return &itr->second;
    return nullptr;
}

InstanceSaved* Player::getInstanceSave(uint32_t mapId, bool isRaid)
{
    InstancePlayerBind* pBind = getBoundInstance(mapId, getDifficulty(isRaid));
    InstanceSaved* pSave = pBind ? pBind->save : nullptr;
    if (!pBind || !pBind->perm)
        if (auto group = getGroup())
            if (InstanceGroupBind* groupBind = group->getBoundInstance(getDifficulty(isRaid), mapId))
                pSave = groupBind->save;

    return pSave;
}

void Player::unbindInstance(uint32_t mapid, InstanceDifficulty::Difficulties difficulty, bool unload)
{
    BoundInstancesMap::iterator itr = m_boundInstances[difficulty].find(mapid);
    unbindInstance(itr, difficulty, unload);
}

void Player::unbindInstance(BoundInstancesMap::iterator& itr, InstanceDifficulty::Difficulties difficulty, bool unload)
{
    if (itr != m_boundInstances[difficulty].end())
    {
        if (!unload)
        {
            CharacterDatabase.execute("DELETE FROM character_instance WHERE guid = %u AND instance = %u", getGuidLow(), itr->second.save->getInstanceId());
        }

        if (itr->second.perm)
            getSession()->sendCalendarRaidLockout(itr->second.save, false);
        itr->second.save->removePlayer(this);               // save can become invalid
        m_boundInstances[difficulty].erase(itr++);
    }
}

InstancePlayerBind* Player::bindToInstance(InstanceSaved* save, bool permanent, BindExtensionState extendState, bool load)
{
    if (save)
    {
        InstancePlayerBind& bind = m_boundInstances[save->getDifficulty()][save->getMapId()];
        if (extendState == EXTEND_STATE_KEEP) // special flag, keep the player's current extend state when updating for new boss down
        {
            if (save == bind.save)
                extendState = bind.extendState;
            else
                extendState = EXTEND_STATE_NORMAL;
        }
        if (!load)
        {
            if (bind.save)
            {
                // update the save when the group kills a boss
                if (permanent != bind.perm || save != bind.save || extendState != bind.extendState)
                {
                    CharacterDatabase.execute("UPDATE character_instance SET instance = %u, permanent = %u, extendState = %u WHERE guid = %u AND instance = %u", save->getInstanceId(), permanent, extendState, getGuidLow(), bind.save->getInstanceId());
                }
            }
            else
            {
                CharacterDatabase.execute("INSERT INTO character_instance (guid, instance, permanent, extendState) VALUES (%u, %u, %u, %u)", getGuidLow(), save->getInstanceId(), permanent, extendState);
            }
        }

        if (bind.save != save)
        {
            if (bind.save)
                bind.save->removePlayer(this);

            save->addPlayer(this);
        }

        if (permanent)
            save->setCanReset(false);

        bind.save = save;
        bind.perm = permanent;
        bind.extendState = extendState;
        return &bind;
    }

    return nullptr;
}

void Player::bindToInstance()
{
    InstanceSaved* mapSave = sInstanceMgr.getInstanceSave(m_pendingBindId);
    if (!mapSave)
        return;

    SmsgInstanceSaveCreated managedPacket;
    getSession()->sendManagedPacket(managedPacket);
    if (!isGMFlagSet())
    {
        bindToInstance(mapSave, true, EXTEND_STATE_KEEP);
        getSession()->sendCalendarRaidLockout(mapSave, true);
    }
}

void Player::setPendingBind(uint32_t instanceId, uint32_t bindTimer)
{
    m_pendingBindId = instanceId;
    m_pendingBindTimer = bindTimer;
}

void Player::sendRaidInfo()
{
    std::vector<SmsgRaidInstanceInfo::PermanentBind> permanentBinds;

    for (uint8_t i = 0; i < InstanceDifficulty::MAX_BIND_DIFFICULTY; ++i)
    {
        for (BoundInstancesMap::iterator itr = m_boundInstances[i].begin(); itr != m_boundInstances[i].end(); ++itr)
        {
            InstancePlayerBind const& bind = itr->second;
            if (bind.perm)
                permanentBinds.push_back({ bind.save, static_cast<uint8_t>(bind.extendState) });
        }
    }

    SmsgRaidInstanceInfo managedPacket(std::move(permanentBinds));
    getSession()->sendManagedPacket(managedPacket);
}

void Player::sendSavedInstances()
{
    bool hasBeenSaved = false;

    for (uint8_t i = 0; i < InstanceDifficulty::MAX_BIND_DIFFICULTY; ++i)
    {
        for (BoundInstancesMap::iterator itr = m_boundInstances[i].begin(); itr != m_boundInstances[i].end(); ++itr)
        {
            if (itr->second.perm)
            {
                hasBeenSaved = true;
                break;
            }
        }
    }

    // true or false means, whether you have current raid/heroic instances
    SmsgUpdateInstanceOwnership ownershipPacket(hasBeenSaved);
    getSession()->sendManagedPacket(ownershipPacket);

    if (!hasBeenSaved)
        return;

    for (uint8_t i = 0; i < InstanceDifficulty::MAX_BIND_DIFFICULTY; ++i)
    {
        for (BoundInstancesMap::iterator itr = m_boundInstances[i].begin(); itr != m_boundInstances[i].end(); ++itr)
        {
            if (itr->second.perm)
            {
                SmsgUpdateLastInstance lastInstancePacket(itr->second.save->getMapId());
                getSession()->sendManagedPacket(lastInstancePacket);
            }
        }
    }
}

void Player::sendInstanceResetWarning(uint32_t mapid, InstanceDifficulty::Difficulties difficulty, uint32_t time, bool welcome)
{
    // type of warning, based on the time remaining until reset
    uint32_t type;
    if (welcome)
        type = RAID_INSTANCE_WELCOME;
    else if (time > 21600)
        type = RAID_INSTANCE_WELCOME;
    else if (time > 3600)
        type = RAID_INSTANCE_WARNING_HOURS;
    else if (time > 300)
        type = RAID_INSTANCE_WARNING_MIN;
    else
        type = RAID_INSTANCE_WARNING_MIN_SOON;

    SmsgRaidInstanceMessage messagePacket(type, mapid, difficulty, time);
    getSession()->sendManagedPacket(messagePacket);
}

void Player::resetInstances(uint8_t method, bool isRaid)
{
    // method can be INSTANCE_RESET_ALL, INSTANCE_RESET_CHANGE_DIFFICULTY, INSTANCE_RESET_GROUP_JOIN

    // we assume that when the difficulty changes, all instances that can be reset will be
    InstanceDifficulty::Difficulties diff = getDifficulty(isRaid);

    for (BoundInstancesMap::iterator itr = m_boundInstances[diff].begin(); itr != m_boundInstances[diff].end();)
    {
        InstanceSaved* p = itr->second.save;
        WDB::Structures::MapEntry const* entry = sMapStore.lookupEntry(itr->first);
        if (!entry || entry->isRaid() != isRaid || !p->canReset())
        {
            ++itr;
            continue;
        }

        if (method == INSTANCE_RESET_ALL)
        {
            // the "reset all instances" method can only reset normal maps
            if (entry->mapType == WDB::Structures::MAP_RAID || InstanceDifficulty::isHeroicDungeonDifficulty(diff))
            {
                ++itr;
                continue;
            }
        }

        // if the map is loaded, reset it
        WorldMap* map = sMapMgr.findWorldMap(p->getMapId(), p->getInstanceId());
        if (map && map->getBaseMap()->isInstanceMap())
            if (!reinterpret_cast<InstanceMap*>(map)->reset(method))
            {
                ++itr;
                continue;
            }

        // since this is a solo instance there should not be any players inside
        if (method == INSTANCE_RESET_ALL || method == INSTANCE_RESET_CHANGE_DIFFICULTY)
        {
            SmsgInstanceReset managedPacket(p->getMapId());
            getSession()->sendManagedPacket(managedPacket);
        }

        p->deleteFromDB();
        m_boundInstances[diff].erase(itr++);

        // the following should remove the instance save from the manager and delete it as well
        p->removePlayer(this);
    }
}

void Player::sendResetInstanceFailed(uint32_t reason, uint32_t MapId)
{
    // reasons for instance reset failure:
    // 0: There are players inside the instance.
    // 1: There are players offline in your party.
    // 2: There are players in your party attempting to zone into an instance.

    SmsgInstanceResetFailed failedPacket(reason, MapId);
    getSession()->sendManagedPacket(failedPacket);
}

void Player::loadInstanceTimeRestrictions()
{
    auto result = CharacterDatabase.query("SELECT instanceId, releaseTime FROM account_instance_times WHERE accountId = %u", getSession()->GetAccountId());
    if (!result)
        return;

    do
    {
        Field* fields = result->fetch();
        m_instanceResetTimes.insert(InstanceTimeMap::value_type(fields[0].asUint32(), fields[1].asUint64()));
    } while (result->nextRow());
}

bool Player::checkInstanceCount(uint32_t instanceId) const
{
    //\todo: Max Instances Per Hour is per Default 5 add these to Configs
    if (m_instanceResetTimes.size() < 5)
        return true;

    return m_instanceResetTimes.find(instanceId) != m_instanceResetTimes.end();
}

void Player::addInstanceEnterTime(uint32_t instanceId, time_t enterTime)
{
    if (m_instanceResetTimes.find(instanceId) == m_instanceResetTimes.end())
        m_instanceResetTimes.insert(InstanceTimeMap::value_type(instanceId, enterTime + HOUR));
}

void Player::saveInstanceTimeRestrictions()
{
    if (m_instanceResetTimes.empty())
        return;

    CharacterDatabase.execute("DELETE FROM account_instance_times WHERE accountId = %u", getSession()->GetAccountId());

    for (InstanceTimeMap::const_iterator itr = m_instanceResetTimes.begin(); itr != m_instanceResetTimes.end(); ++itr)
    {
        // the statements run on several database threads, so the DELETE above may come after a row of this loop,
        // or of the save of another character of the account
        CharacterDatabase.execute("REPLACE INTO account_instance_times (accountId, instanceId, releaseTime) VALUES (%u, %u, %llu)", getSession()->GetAccountId(), itr->first, static_cast<unsigned long long>(itr->second));
    }
}


uint32_t Player::getMaxPersonalRating()
{
    uint32_t maxRating = 0;

    if (m_playerInfo)
    {
        for (uint8_t index = 0; index < NUM_ARENA_TEAM_TYPES; index++)
        {
            if (m_arenaTeams[index] != nullptr)
            {
                if (ArenaTeamMember* arenaTeamMember = m_arenaTeams[index]->getMemberByGuid(m_playerInfo->guid))
                {
                    if (arenaTeamMember->PersonalRating > maxRating)
                        maxRating = arenaTeamMember->PersonalRating;
                }
                else
                {
                    sLogger.failure("{}: GetMemberByGuid returned NULL for player guid = {}", __FUNCTION__, m_playerInfo->guid);
                }
            }
        }
    }
    return maxRating;
}

// Fills fields from firstField to firstField+fieldsNum-1 with integers from the string
void Player::loadFieldsFromString(const char* string, uint32_t /*firstField*/, uint32_t fieldsNum)
{
    if (string == nullptr)
        return;

    char* start = (char*)string;
    for (uint16_t Counter = 0; Counter < fieldsNum; Counter++)
    {
        char* end = strchr(start, ',');
        if (!end)
            break;

        *end = 0;
        setExploredZone(Counter, std::stoul(start));
        start = end + 1;
    }
}

void Player::calcExpertise()
{
    if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
    {
        int32_t modifier = 0;

        setExpertise(0);
        setOffHandExpertise(0);

        for (const auto& aurEff : getAuraEffectList(SPELL_AURA_EXPERTISE))
        {
            SpellInfo const* spellInfo = aurEff->getAura()->getSpellInfo();
            int32_t val = aurEff->getEffectDamage();

            if (spellInfo->getEquippedItemSubClass() != 0)
            {
                auto item_mainhand = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND);
                auto item_offhand = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);

                uint32_t reqskillMH = 0;
                uint32_t reqskillOH = 0;

                if (item_mainhand)
                    reqskillMH = spellInfo->getEquippedItemSubClass() & (((uint32_t)1) << item_mainhand->getItemProperties()->SubClass);

                if (item_offhand)
                    reqskillOH = spellInfo->getEquippedItemSubClass() & (((uint32_t)1) << item_offhand->getItemProperties()->SubClass);

                if (reqskillMH != 0 || reqskillOH != 0)
                    modifier = +val;
            }
            else
                modifier += val;
        }

        modExpertise((int32_t)calcRating(CR_EXPERTISE) + modifier);
        modOffHandExpertise((int32_t)calcRating(CR_EXPERTISE) + modifier);
    }
    updateStats();
}

void Player::updateKnownCurrencies(uint32_t itemId, bool apply)
{
    // only 3.x has the known currencies field
    if (!WoW::isServerExpansion(WoW::Expansion::_WotLK))
        return;

    if (auto const* currency_type_entry = sCurrencyTypesStore.lookupEntry(itemId))
    {
        if (apply)
        {
            uint64_t oldval = getKnownCurrencies();
            uint64_t newval = oldval | (1LL << (currency_type_entry->bit_index - 1));
            setKnownCurrencies(newval);
        }
        else
        {
            uint64_t oldval = getKnownCurrencies();
            uint64_t newval = oldval & ~(1LL << (currency_type_entry->bit_index - 1));
            setKnownCurrencies(newval);
        }
    }
}

void Player::handleSpellLoot(uint32_t itemId)
{
    Loot loot1;
    sLootMgr.fillItemLoot(this, &loot1, itemId, 0);

    for (const auto& item : loot1.items)
    {
        uint32_t looteditemid = item.itemproto->ItemId;
        uint32_t count = item.count;

        getItemInterface()->AddItemById(looteditemid, count, 0);
    }
}

void Player::displayDataStateList()
{
    if (InstanceMap* instance = sMapMgr.findInstanceMap(GetInstanceID()))
        if (instance->getScript())
            instance->getScript()->displayDataStateList(this);
}

void Player::displayTimerList()
{
    if (InstanceMap* instance = sMapMgr.findInstanceMap(GetInstanceID()))
        if (instance->getScript())
            instance->getScript()->displayTimerList(this);
}

void Player::displayCreatureSetForEntry(uint32_t _creatureEntry)
{
    if (InstanceMap* instance = sMapMgr.findInstanceMap(GetInstanceID()))
        if (instance->getScript())
            instance->getScript()->getCreatureSetForEntry(_creatureEntry, true, this);
}

uint32_t Player::checkDamageLimits(uint32_t damage, uint32_t spellId)
{
    std::string message;

    if ((spellId != 0) && (worldConfig.limit.maxSpellDamageCap > 0))
    {
        if (damage > worldConfig.limit.maxSpellDamageCap)
        {
            message = fmt::format("Dealt {} with spell {}.", damage, spellId);
            sCheatLog.writefromsession(m_session, "{}", message);

            if (worldConfig.limit.disconnectPlayerForExceedingLimits != 0)
                m_session->Disconnect();

            damage = worldConfig.limit.maxSpellDamageCap;
        }
    }
    else if ((worldConfig.limit.maxAutoAttackDamageCap > 0) && (damage > worldConfig.limit.maxAutoAttackDamageCap))
    {
        message = fmt::format("Dealt {} with auto attack.", damage);
        sCheatLog.writefromsession(m_session, "{}", message);

        if (worldConfig.limit.disconnectPlayerForExceedingLimits != 0)
            m_session->Disconnect();

        damage = worldConfig.limit.maxAutoAttackDamageCap;
    }

    if (worldConfig.limit.broadcastMessageToGmOnExceeding != 0 && !message.empty())
        sendReportToGmMessage(getName(), message);

    return damage;
}

uint32_t Player::getBlockDamageReduction()
{
    Item* item = this->getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);
    if (item == nullptr || item->getItemProperties()->InventoryType != INVTYPE_SHIELD)
        return 0;

    float block_multiplier = (100.0f + this->m_modBlockAbsorbValue) / 100.0f;
    if (block_multiplier < 1.0f)
        block_multiplier = 1.0f;

    return Util::float2int32((item->getItemProperties()->Block + this->m_modBlockValueFromSpells + this->getCombatRating(CR_BLOCK) + this->getStat(STAT_STRENGTH) / 2.0f - 1.0f) * block_multiplier);
}

void Player::applyFeralAttackPower(bool apply, Item* item)
{
    float feralAttackPower = 0.0f;

    Item* applyItem = item;
    if (applyItem == nullptr)
        applyItem = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND);

    if (applyItem)
    {
        float delay = static_cast<float>(applyItem->getItemProperties()->Delay) / 1000.0f;
        delay = std::max(1.0f, delay);
        float dps = ((applyItem->getItemProperties()->Damage[0].Min + applyItem->getItemProperties()->Damage[0].Max) / 2) / delay;
        if (dps > 54.8f)
            feralAttackPower = (dps - 54.8f) * 14;
    }
    modifyBonuses(ITEM_MOD_FERAL_ATTACK_POWER, static_cast<int32_t>(feralAttackPower), apply);
}

bool Player::saveReputations(bool newCharacter, QueryBuffer* buf)
{
    if (!newCharacter && (buf == nullptr))
        return false;

    std::stringstream ds;
    uint32_t guid = getGuidLow();

    ds << "DELETE FROM playerreputations WHERE guid = '";
    ds << guid;
    ds << "';";

    if (!newCharacter)
        buf->addQueryStr(ds.str());
    else
        CharacterDatabase.executeNA(ds.str().c_str());

    for (ReputationMap::iterator itr = m_reputation.begin(); itr != m_reputation.end(); ++itr)
    {
        std::stringstream ss;

        ss << "INSERT INTO playerreputations VALUES('";
        ss << getGuidLow() << "','";
        ss << itr->first << "','";
        ss << uint32_t(itr->second->flag) << "','";
        ss << itr->second->baseStanding << "','";
        ss << itr->second->standing << "');";

        if (!newCharacter)
            buf->addQueryStr(ss.str());
        else
            CharacterDatabase.executeNA(ss.str().c_str());
    }

    return true;
}

bool Player::saveCurrencies(bool newCharacter, QueryBuffer* buf)
{
    if (!newCharacter && (buf == nullptr))
        return false;

    std::stringstream ds;
    uint32_t guid = getGuidLow();

    ds << "DELETE FROM character_currency WHERE guid = '";
    ds << guid;
    ds << "';";

    if (!newCharacter)
        buf->addQueryStr(ds.str());
    else
        CharacterDatabase.executeNA(ds.str().c_str());

    for (CurrencyMap::iterator itr = m_currencies.begin(); itr != m_currencies.end(); ++itr)
    {
        std::stringstream ss;

        ss << "REPLACE INTO character_currency VALUES('";
        ss << guid << "','";
        ss << itr->first << "','";
        ss << itr->second.quantity << "','";
        ss << itr->second.weeklyQuantity << "','";
        ss << itr->second.trackedQuantity << "','";
        ss << uint32_t(itr->second.flags) << "');";

        if (!newCharacter)
            buf->addQueryStr(ss.str());
        else
            CharacterDatabase.executeNA(ss.str().c_str());
    }

    return true;
}

void Player::setCurrency(uint32_t id, uint32_t count)
{
    // No-op if the currency already has an entry - init-only seeding.
    if (m_currencies.find(id) != m_currencies.end())
        return;

    PlayerCurrency currency;
    currency.state = PlayerCurrency::State::New;
    currency.quantity = count;

    m_currencies.insert_or_assign(id, currency);
}

void Player::modifyCurrency(uint32_t id, int32_t count, bool printLog/* = true*/, bool ignoreMultipliers/* = false*/)
{
    if (count == 0)
        return;

    const auto* const currency = sCurrencyTypesStore.lookupEntry(id);
    if (currency == nullptr)
    {
        sLogger.debug("Player::modifyCurrency: {} attempted to modify unknown currency id {}.", getName(), id);
        return;
    }

    [[maybe_unused]] const bool isNewEntry = m_currencies.find(id) == m_currencies.end();
    auto& playerCurrency = m_currencies[id];

    const uint32_t weekCap = currency->WeekCap;
    if (!ignoreMultipliers && weekCap > 0 && count > 0 && (playerCurrency.weeklyQuantity + static_cast<uint32_t>(count)) > weekCap)
        count = static_cast<int32_t>(weekCap - playerCurrency.weeklyQuantity);

    uint32_t totalCap = currency->TotalCap;
    if (id == CURRENCY_TYPE_HONOR_POINTS && worldConfig.player.maxHonorPointsCurrency > 0)
        totalCap = worldConfig.player.maxHonorPointsCurrency * CURRENCY_PRECISION;
    else if (id == CURRENCY_TYPE_JUSTICE_POINTS && worldConfig.player.maxJusticePointsCurrency > 0)
        totalCap = worldConfig.player.maxJusticePointsCurrency * CURRENCY_PRECISION;

    if (totalCap > 0 && count > 0 && (playerCurrency.quantity + static_cast<uint32_t>(count)) > totalCap)
    {
        if (id == CURRENCY_TYPE_JUSTICE_POINTS)
        {
            const int32_t surplus = count - static_cast<int32_t>(totalCap - playerCurrency.quantity);
            if (surplus > 0)
                modCoinage(static_cast<int64_t>(surplus) * JUSTICE_POINTS_CONVERSION_MONEY / CURRENCY_PRECISION);
        }

        count = static_cast<int32_t>(totalCap - playerCurrency.quantity);
    }

    if (count < 0 && static_cast<uint32_t>(-count) > playerCurrency.quantity)
        count = -static_cast<int32_t>(playerCurrency.quantity);

    if (count == 0)
        return;

    if (playerCurrency.state != PlayerCurrency::State::New)
        playerCurrency.state = PlayerCurrency::State::Changed;

    playerCurrency.quantity += count;

    if (!ignoreMultipliers)
    {
        if (weekCap > 0)
            playerCurrency.weeklyQuantity += count;

        if (currency->Flags & CURRENCY_FLAG_TRACK_QUANTITY)
            playerCurrency.trackedQuantity += count;
    }

    if (m_session == nullptr)
        return;

    const uint32_t precision = (currency->Flags & CURRENCY_FLAG_USES_PRECISION) ? CURRENCY_PRECISION : 1;

    // Mop sends SETUP for a new currency, plus UPDATE if printLog. Cata always just sends UPDATE.
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop) && isNewEntry)
    {
        AscEmu::Packets::CurrencyRecord record;
        record.id = id;
        record.quantity = playerCurrency.quantity / precision;
        record.weeklyQuantity = playerCurrency.weeklyQuantity / precision;
        record.weekCap = weekCap / precision;
        record.trackedQuantity = playerCurrency.trackedQuantity / precision;
        record.flags = playerCurrency.flags;

        AscEmu::Packets::SmsgSetupCurrency setupPacket({ record });
        m_session->sendManagedPacket(setupPacket);

        if (!printLog)
            return;
    }

    AscEmu::Packets::SmsgUpdateCurrency updatePacket(
        id,
        static_cast<int32_t>(playerCurrency.quantity / precision),
        playerCurrency.weeklyQuantity / precision,
        playerCurrency.trackedQuantity / precision,
        playerCurrency.flags,
        !printLog);
    m_session->sendManagedPacket(updatePacket);
}

void Player::resetCurrencyWeekCap()
{
    for (auto& entry : m_currencies)
    {
        entry.second.weeklyQuantity = 0;
        if (entry.second.state != PlayerCurrency::State::New)
            entry.second.state = PlayerCurrency::State::Changed;
    }

    if (m_session == nullptr)
        return;

    AscEmu::Packets::SmsgWeeklyResetCurrency resetPacket;
    m_session->sendManagedPacket(resetPacket);
}

void Player::sendSmsgSetupCurrency()
{
    if (m_session == nullptr)
        return;

    std::vector<AscEmu::Packets::CurrencyRecord> records;
    records.reserve(m_currencies.size());

    for (auto const& [id, currency] : m_currencies)
    {
        const auto* const currencyEntry = sCurrencyTypesStore.lookupEntry(id);
        if (currencyEntry == nullptr)
            continue;

        const uint32_t precision = (currencyEntry->Flags & CURRENCY_FLAG_USES_PRECISION) ? CURRENCY_PRECISION : 1;

        AscEmu::Packets::CurrencyRecord record;
        record.id = id;
        record.quantity = currency.quantity / precision;
        record.weeklyQuantity = currency.weeklyQuantity / precision;
        record.weekCap = currencyEntry->WeekCap / precision;
        record.trackedQuantity = currency.trackedQuantity / precision;
        record.flags = currency.flags;

        records.push_back(record);
    }

    AscEmu::Packets::SmsgSetupCurrency setupPacket(std::move(records));
    m_session->sendManagedPacket(setupPacket);
}

bool Player::saveSpells(bool newCharacter, QueryBuffer* buf)
{
    if (!newCharacter && buf == nullptr)
        return false;

    std::stringstream ds;
    uint32_t guid = getGuidLow();

    ds << "DELETE FROM playerspells WHERE GUID = '";
    ds << guid;
    ds << "';";

    if (!newCharacter)
        buf->addQueryStr(ds.str());
    else
        CharacterDatabase.executeNA(ds.str().c_str());

    for (const auto& spellid : m_spellSet)
    {
        std::stringstream ss;

        ss << "INSERT INTO playerspells VALUES('";
        ss << guid << "','";
        ss << spellid << "');";

        if (!newCharacter)
            buf->addQueryStr(ss.str());
        else
            CharacterDatabase.executeNA(ss.str().c_str());
    }

    return true;
}

bool Player::loadDeletedSpells(QueryResult* result)
{
    if (result == nullptr)
        return false;

    do
    {
        Field* fields = result->fetch();
        uint32_t spellid = fields[0].asUint32();

        const auto* const spellInfo = sSpellMgr.getSpellInfo(spellid);
        if (spellInfo == nullptr)
            continue;

        if (sSpellMgr.isSpellDisabled(spellid))
            continue;

        m_deletedSpellSet.emplace(spellid);
    } while (result->nextRow());

    return true;
}

// the look bytes as the customization list, the stored form of every version
void Player::refreshCustomizationsFromLook()
{
    CharacterCustomizations::LegacyLook look;
    look.skin = getSkinColor();
    look.face = getFace();
    look.hairStyle = getHairStyle();
    look.hairColor = getHairColor();
    look.facialStyle = getFacialFeatures();
    m_customizations = CharacterCustomizations::convertLegacyLook(static_cast<uint8_t>(getRace()), static_cast<uint8_t>(getClass()), getPlayerGender(), look);
}

bool Player::saveCustomizations(bool newCharacter, QueryBuffer* buf)
{
    if (!newCharacter && buf == nullptr)
        return false;

    const auto run = [&](std::string const& query)
    {
        if (!newCharacter)
            buf->addQueryStr(query);
        else
            CharacterDatabase.executeNA(query.c_str());
    };

    // a new character has no rows, and the queued statements of a new character do not keep their order
    if (!newCharacter)
        run("DELETE FROM character_customizations WHERE guid = '" + std::to_string(getGuidLow()) + "';");
    for (const auto& choice : m_customizations)
        run("INSERT INTO character_customizations VALUES('" + std::to_string(getGuidLow()) + "','" + std::to_string(choice.optionId) + "','" + std::to_string(choice.choiceId) + "');");

    return true;
}

bool Player::saveDeletedSpells(bool newCharacter, QueryBuffer* buf)
{
    if (!newCharacter && buf == nullptr)
        return false;

    std::stringstream ds;
    uint32_t guid = getGuidLow();

    ds << "DELETE FROM playerdeletedspells WHERE GUID = '";
    ds << guid;
    ds << "';";

    if (!newCharacter)
        buf->addQueryStr(ds.str());
    else
        CharacterDatabase.executeNA(ds.str().c_str());

    for (const auto& spellid : m_deletedSpellSet)
    {
        std::stringstream ss;

        ss << "INSERT INTO playerdeletedspells VALUES('";
        ss << guid << "','";
        ss << spellid << "');";

        if (!newCharacter)
            buf->addQueryStr(ss.str());
        else
            CharacterDatabase.executeNA(ss.str().c_str());
    }

    return true;
}

bool Player::saveSkills(bool newCharacter, QueryBuffer* buf)
{
    if (!newCharacter && buf == nullptr)
        return false;

    std::stringstream ds;
    uint32_t guid = getGuidLow();

    ds << "DELETE FROM playerskills WHERE GUID = '";
    ds << guid;
    ds << "';";

    if (!newCharacter)
        buf->addQueryStr(ds.str());
    else
        CharacterDatabase.executeNA(ds.str().c_str());

    for (SkillMap::iterator itr = m_skills.begin(); itr != m_skills.end(); ++itr)
    {
        uint32_t skillid = itr->first;
        uint32_t currval = itr->second.CurrentValue;
        uint32_t maxval = itr->second.MaximumValue;

        // Skip only initialized values
        if (currval == 0)
            continue;

        std::stringstream ss;

        ss << "INSERT INTO playerskills VALUES('";
        ss << guid << "','";
        ss << skillid << "','";
        ss << currval << "','";
        ss << maxval << "');";

        if (!newCharacter)
            buf->addQueryStr(ss.str());
        else
            CharacterDatabase.executeNA(ss.str().c_str());
    }

    return true;
}

void Player::_castSpellArea()
{
    if (!IsInWorld())
        return;

    if (m_position.x > visibility::Terrain::MaxX || m_position.x < visibility::Terrain::MinX || m_position.y > visibility::Terrain::MaxY || m_position.y < visibility::Terrain::MinY)
        return;

    uint32_t AreaId = 0;
    uint32_t ZoneId = 0;

    getWorldMap()->getZoneAndAreaId(GetPhase(), ZoneId, AreaId, GetPosition());

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    // Cheks for Casting a Spell in Specified Area / Zone :D

    // Spells get Casted in specified Area
    SpellAreaForAreaMapBounds saBounds = sSpellMgr.getSpellAreaForAreaMapBounds(AreaId);
    for (SpellAreaForAreaMap::const_iterator itr = saBounds.first; itr != saBounds.second; ++itr)
        if (itr->second->autoCast && itr->second->fitsToRequirements(this, ZoneId, AreaId))
            if (!hasAurasWithId(itr->second->spellId))
                castSpell(this, itr->second->spellId, true);


    // Some spells applied at enter into zone (with subzones)
    SpellAreaForAreaMapBounds szBounds = sSpellMgr.getSpellAreaForAreaMapBounds(ZoneId);
    for (SpellAreaForAreaMap::const_iterator itr = szBounds.first; itr != szBounds.second; ++itr)
        if (itr->second->autoCast && itr->second->fitsToRequirements(this, ZoneId, AreaId))
            if (!hasAurasWithId(itr->second->spellId))
                castSpell(this, itr->second->spellId, true);


    // Remove of Spells
    for (const auto& aur : getAuraList())
    {
        if (aur != nullptr)
        {
            if (sSpellMgr.checkLocation(aur->getSpellInfo(), ZoneId, AreaId, this) == false)
            {
                SpellAreaMapBounds sab = sSpellMgr.getSpellAreaMapBounds(aur->getSpellId());
                if (sab.first != sab.second)
                    removeAllAurasById(aur->getSpellId());
            }
        }
    }
}

void Player::processPendingUpdates()
{
    m_updateMgr.processPendingUpdates();
}

void Player::eventTalentHearthOfWildChange(bool apply)
{
    if (!m_hearthOfWildPct)
        return;

    int tval;
    if (apply)
        tval = m_hearthOfWildPct;
    else
        tval = -m_hearthOfWildPct;

    uint32_t shapeShiftForm = getShapeShiftForm();

    if (shapeShiftForm == FORM_BEAR || shapeShiftForm == FORM_DIREBEAR)
    {
        m_totalStatModPctPos[STAT_STAMINA] += tval;
        calcStat(STAT_STAMINA);
        updateStats();

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
            updateChances();
    }
    else if (shapeShiftForm == FORM_CAT)
    {
        setAttackPowerMultiplier(getAttackPowerMultiplier() + tval / 200.0f);
        setRangedAttackPowerMultiplier(getRangedAttackPowerMultiplier() + tval / 200.0f);
        updateStats();
    }
}

void Player::_eventAttack(bool offhand)
{
    if (isCastingSpell())
    {
        setAttackTimer(offhand == true ? OFFHAND : MELEE, 100);
        return;
    }

    if (isFeared() || isStunned())
        return;

    Unit* pVictim = nullptr;
    if (getTargetGuid())
        pVictim = getWorldMapUnit(getTargetGuid());

    if (!pVictim)
    {
        sLogger.info("Player::Update: No valid current selection to attack, stopping attack");
        interruptHealthRegeneration(5000); //prevent clicking off creature for a quick heal
        eventAttackStop();
        return;
    }

    if (!this->isValidAttackableTarget(pVictim))
    {
        interruptHealthRegeneration(5000);
        eventAttackStop();
        return;
    }

    if (!canReachWithAttack(pVictim))
    {
        if (m_AttackMsgTimer != 1)
        {
            SmsgAttackSwingNotInRange managedPacket;
            getSession()->sendManagedPacket(managedPacket);

            m_AttackMsgTimer = 1;
        }
        setAttackTimer(offhand == true ? OFFHAND : MELEE, 300);
    }
    else if (!isInFront(pVictim))
    {
        // We still have to do this one.
        if (m_AttackMsgTimer != 2)
        {
            SmsgAttackSwingBadFacing managedPacket;
            getSession()->sendManagedPacket(managedPacket);

            m_AttackMsgTimer = 2;
        }
        setAttackTimer(offhand == true ? OFFHAND : MELEE, 300);
    }
    else
    {
        m_AttackMsgTimer = 0;

        // Set to weapon time.
        if (offhand)
            setAttackTimer(OFFHAND, getBaseAttackTime(OFFHAND));
        else
            setAttackTimer(MELEE, getBaseAttackTime(MELEE));

        //pvp timeout reset
        if (pVictim->isPlayer())
        {
            if (static_cast<Player*>(pVictim)->m_cannibalize)
            {
                sEventMgr.RemoveEvents(pVictim, EVENT_CANNIBALIZE);
                pVictim->setEmoteState(EMOTE_ONESHOT_NONE);
                static_cast<Player*>(pVictim)->m_cannibalize = false;
            }
        }

        if (this->isStealthed())
            removeAllAurasByAuraEffect(SPELL_AURA_MOD_STEALTH);

        if (getOnMeleeSpell() == 0 || offhand)
            strike(pVictim, (offhand ? OFFHAND : MELEE), nullptr, 0, 0, 0, false, false);
        else
            castOnMeleeSpell();
    }
}

void Player::eventCharmAttack()
{
    if (!getCharmGuid())
        return;

    if (!IsInWorld())
    {
        setCharmGuid(0);
        sEventMgr.RemoveEvents(this, EVENT_PLAYER_CHARM_ATTACK);
        return;
    }

    if (getTargetGuid() == 0)
    {
        sEventMgr.RemoveEvents(this, EVENT_PLAYER_CHARM_ATTACK);
        return;
    }

    Unit* pVictim = getWorldMapUnit(getTargetGuid());
    if (!pVictim)
    {
        sLogger.failure("WORLD: {} doesn't exist.", std::to_string(getTargetGuid()));
        sLogger.info("Player::Update: No valid current selection to attack, stopping attack");
        this->interruptHealthRegeneration(5000); //prevent clicking off creature for a quick heal
        // todo
        //removeUnitStateFlag(UNIT_STATE_ATTACKING);
        eventAttackStop();
    }
    else
    {
        Unit* currentCharm = getWorldMapUnit(getCharmGuid());
        if (!currentCharm)
            return;

        if (!currentCharm->canReachWithAttack(pVictim))
        {
            if (m_AttackMsgTimer == 0)
                m_AttackMsgTimer = 2000;

            sEventMgr.ModifyEventTimeLeft(this, EVENT_PLAYER_CHARM_ATTACK, 100);
        }
        else if (!currentCharm->isInFront(pVictim))
        {
            if (m_AttackMsgTimer == 0)
            {
                SmsgAttackSwingBadFacing managedPacket;
                getSession()->sendManagedPacket(managedPacket);

                m_AttackMsgTimer = 2000; // 2 sec till next msg.
            }

            sEventMgr.ModifyEventTimeLeft(this, EVENT_PLAYER_CHARM_ATTACK, 100);
        }
        else
        {
            if (!currentCharm->getOnMeleeSpell())
            {
                currentCharm->strike(pVictim, MELEE, nullptr, 0, 0, 0, false, false);
            }
            else
            {
                const auto spellInfo = sSpellMgr.getSpellInfo(currentCharm->getOnMeleeSpell());
                currentCharm->setOnMeleeSpell(0);
                Spell* spell = sSpellMgr.newSpell(currentCharm, spellInfo, true, nullptr);
                SpellCastTargets targets(getTargetGuid());
                spell->prepare(&targets);
            }
        }
    }
}

void Player::eventAttackStart()
{
    m_attacking = true;
    dismount();
}

void Player::eventAttackStop()
{
    if (getCharmGuid() != 0)
        sEventMgr.RemoveEvents(this, EVENT_PLAYER_CHARM_ATTACK);

    m_attacking = false;
}

void Player::eventDeath()
{
    if (!isInstance(GetMapId()) && !sEventMgr.HasEvent(this, EVENT_PLAYER_FORCED_RESURRECT)) //Should never be true
        sEventMgr.AddEvent(this, &Player::repopRequest, EVENT_PLAYER_FORCED_RESURRECT, forcedResurrectInterval, 1, 0); //in case he forgets to release spirit (afk or something)

    removeAllNegativeAuras();

    setServersideDrunkValue(0);
}

void Player::_savePet(QueryBuffer* buf, bool updateCurrentPetCache/* = false*/, Pet* currentPet/* = nullptr*/)
{
    // Remove any existing m_playerCreateInfo
    if (buf == nullptr)
        CharacterDatabase.execute("DELETE FROM playerpets WHERE ownerguid = %u", getGuidLow());
    else
        buf->addQuery("DELETE FROM playerpets WHERE ownerguid = %u", getGuidLow());

    const auto* summon = currentPet != nullptr ? currentPet : getPet();
    if (summon && summon->IsInWorld())    // update PlayerPets array with current pet's m_playerCreateInfo
    {
        if (updateCurrentPetCache)
        {
            const auto playerPetCache = getPetCache(summon->getPetId());
            if (playerPetCache != nullptr && playerPetCache->active)
                summon->updatePetInfo(false);
            else
                summon->updatePetInfo(true);
        }

        if (summon->isHunterPet())       // is a pet
        {
            // save pet spellz
            auto pn = summon->getPetId();
            if (buf == nullptr)
                CharacterDatabase.execute("DELETE FROM playerpetspells WHERE ownerguid=%u AND petnumber=%u", getGuidLow(), pn);
            else
                buf->addQuery("DELETE FROM playerpetspells WHERE ownerguid=%u AND petnumber=%u", getGuidLow(), pn);

            for (const auto& [spell, state] : summon->getSpellMap())
            {
                if (buf == nullptr)
                    CharacterDatabase.execute("INSERT INTO playerpetspells VALUES(%u, %u, %u, %u)", getGuidLow(), pn, spell, state);
                else
                    buf->addQuery("INSERT INTO playerpetspells VALUES(%u, %u, %u, %u)", getGuidLow(), pn, spell, state);
            }
        }
    }

    std::stringstream ss;

    ss.rdbuf()->str("");

    std::optional<uint8_t> currentPetId = std::nullopt;
    if (getPet() != nullptr && getPet()->isPermanentSummon())
        currentPetId = getPet()->getPetId();

    std::vector<uint8_t> savedPetIds;
    savedPetIds.reserve(m_cachedPets.size());

    auto foundActivePet = false;
    for (auto itr = m_cachedPets.cbegin(); itr != m_cachedPets.cend();)
    {
        auto* petCache = itr->second.get();

        // Do some clean up to pet cache before save
        if (currentPetId.has_value())
        {
            // Set all other pets expect current pet to offline
            if (petCache->active && petCache->number != currentPetId.value())
                petCache->active = false;

            // Remove all other cached pets from non-hunters expect current pet
            if (!isClassHunter() && getPetCount() > 1)
            {
                if (petCache->number != currentPetId.value())
                {
                    std::erase_if(m_cachedPetSlots, [&petCache](const auto& slotItr) { return slotItr.second == petCache->number; });
                    itr = m_cachedPets.erase(itr);
                    continue;
                }
            }
        }
        else
        {
            // There can be only one active pet
            if (petCache->active)
            {
                if (petCache->slot >= PET_SLOT_FIRST_STABLE_SLOT)
                    petCache->active = false;
                else if (foundActivePet)
                    petCache->active = false;
                else
                    foundActivePet = true;
            }

            // Only hunters can have multiple pets saved
            if (!isClassHunter() && getPetCount() > 1)
            {
                if (!petCache->active)
                {
                    std::erase_if(m_cachedPetSlots, [&petCache](const auto& slotItr) { return slotItr.second == petCache->number; });
                    itr = m_cachedPets.erase(itr);
                    continue;
                }
            }
        }

        ss.rdbuf()->str("");

        ss << "REPLACE INTO playerpets VALUES('"
            << getGuidLow() << "','"
            << std::to_string(petCache->number) << "','"
            << std::to_string(petCache->type) << "','"
            << petCache->name << "','"
            << petCache->entry << "','"
            << petCache->model << "','"
            << petCache->level << "','"
            << petCache->xp << "','"
            << std::to_string(petCache->slot) << "','"
            << petCache->active << "','"
            << petCache->alive << "','"
            << petCache->actionbar << "','"
            << static_cast<long>(petCache->reset_time) << "','"
            << petCache->reset_cost << "','"
            << petCache->spellid << "','"
            << std::to_string(petCache->petstate) << "','"
            << petCache->talentpoints << "','"
            << petCache->current_power << "','"
            << petCache->current_hp << "','"
            << petCache->current_happiness << "','"
            << petCache->renamable << "')";

        if (buf == nullptr)
            CharacterDatabase.executeNA(ss.str().c_str());
        else
            buf->addQueryStr(ss.str());

        savedPetIds.push_back(petCache->number);
        ++itr;
    }

    // Cleanup as well pet spell table by removing spells from non existant pets
    ss.rdbuf()->str("");
    ss << "DELETE FROM playerpetspells WHERE ownerguid=" << getGuidLow();
    if (!savedPetIds.empty())
    {
        ss << " AND petnumber NOT IN (";
        for (auto itr = savedPetIds.cbegin(); itr != savedPetIds.cend();)
        {
            ss << std::to_string(*itr);
            if (++itr != savedPetIds.cend())
                ss << ", ";
            else
                ss << ")";
        }
    }

    if (buf == nullptr)
        CharacterDatabase.executeNA(ss.str().c_str());
    else
        buf->addQueryStr(ss.str());
}

void Player::_savePetSpells(QueryBuffer* buf)
{
    // Remove any existing
    if (buf == nullptr)
        CharacterDatabase.execute("DELETE FROM playersummonspells WHERE ownerguid=%u", getGuidLow());
    else
        buf->addQuery("DELETE FROM playersummonspells WHERE ownerguid=%u", getGuidLow());

    // Save summon spells
    for (std::map<uint32_t, std::set<uint32_t> >::iterator itr = m_summonSpells.begin(); itr != m_summonSpells.end(); ++itr)
    {
        for (std::set<uint32_t>::iterator it = itr->second.begin(); it != itr->second.end(); ++it)
        {
            if (buf == nullptr)
                CharacterDatabase.execute("INSERT INTO playersummonspells VALUES(%u, %u, %u)", getGuidLow(), itr->first, (*it));
            else
                buf->addQuery("INSERT INTO playersummonspells VALUES(%u, %u, %u)", getGuidLow(), itr->first, (*it));
        }
    }
}

void Player::addSummonSpell(uint32_t entry, uint32_t spellId)
{
    SpellInfo const* sp = sSpellMgr.getSpellInfo(spellId);
    std::map<uint32_t, std::set<uint32_t> >::iterator itr = m_summonSpells.find(entry);
    if (itr == m_summonSpells.end())
    {
        m_summonSpells[entry].insert(spellId);
    }
    else
    {
        if (sp->hasSpellRanks())
        {
            std::set<uint32_t>::iterator it3;
            for (std::set<uint32_t>::iterator it2 = itr->second.begin(); it2 != itr->second.end();)
            {
                it3 = it2++;
                const auto se = sSpellMgr.getSpellInfo(*it3);
                if (se == nullptr || !se->hasSpellRanks())
                    continue;

                if (sp->getRankInfo()->isSpellPartOfThisSpellRankChain(se))
                    itr->second.erase(it3);
            }
        }
        itr->second.insert(spellId);
    }
}

void Player::removeSummonSpell(uint32_t entry, uint32_t spellId)
{
    std::map<uint32_t, std::set<uint32_t> >::iterator itr = m_summonSpells.find(entry);
    if (itr != m_summonSpells.end())
    {
        itr->second.erase(spellId);
        if (itr->second.size() == 0)
            m_summonSpells.erase(itr);
    }
}

std::set<uint32_t>* Player::getSummonSpells(uint32_t entry)
{
    std::map<uint32_t, std::set<uint32_t> >::iterator itr = m_summonSpells.find(entry);
    if (itr != m_summonSpells.end())
        return &itr->second;

    return nullptr;
}

void Player::_loadPet(QueryResult* result)
{
    m_maxPetNumber = 0;
    if (!result)
        return;

    do
    {
        Field* fields = result->fetch();

        auto pet = std::make_unique<PetCache>();
        pet->number = fields[1].asUint8();
        pet->type = fields[2].asUint8();
        pet->name = fields[3].asCString();
        pet->entry = fields[4].asUint32();

        // Check that creature properties exist
        const auto creatureProperties = sMySQLStore.getCreatureProperties(pet->entry);
        if (creatureProperties == nullptr)
            continue;

        pet->model = fields[5].asUint32();
        pet->level = fields[6].asUint32();
        pet->xp = fields[7].asUint32();
        pet->slot = fields[8].asUint8();
        pet->active = fields[9].asBool();
        pet->alive = fields[10].asBool();
        pet->actionbar = fields[11].asCString();
        pet->reset_time = fields[12].asUint32();
        pet->reset_cost = fields[13].asUint32();
        pet->spellid = fields[14].asUint32();
        pet->petstate = fields[15].asUint8();
        pet->talentpoints = fields[16].asUint32();
        pet->current_power = fields[17].asUint32();
        pet->current_hp = fields[18].asUint32();
        pet->current_happiness = fields[19].asUint32();
        pet->renamable = fields[20].asBool();

        // Check if there are pets using same slot
        // Also check for invalid pet slot in classic - wotlk
        // Could happen when server changes from cata to wotlk
        if (m_cachedPetSlots.contains(pet->slot)
            || (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && pet->slot >= PET_SLOT_MAX_ACTIVE_SLOT && pet->slot < PET_SLOT_FIRST_STABLE_SLOT))
        {
            if (pet->type != PET_TYPE_HUNTER)
            {
                // If other than hunter pet has invalid slot or is in duplicate slot, just remove it
                // They can be resummoned anyway
                continue;
            }

            auto foundNewSlot = false;
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && pet->slot < PET_SLOT_FIRST_STABLE_SLOT)
            {
                // Pet is in active slot, try find another active slot
                const auto freeActiveSlot = findFreeActivePetSlot();
                if (freeActiveSlot.has_value())
                {
                    pet->slot = freeActiveSlot.value();
                    foundNewSlot = true;
                }
            }

            if (!foundNewSlot)
            {
                // Next try find free stable slot
                const auto freeStableSlot = findFreeStablePetSlot();
                if (!freeStableSlot.has_value())
                {
                    // There were no free slots left, remove pet
                    continue;
                }

                pet->slot = freeStableSlot.value();
            }
        }

        if (pet->type != PET_TYPE_HUNTER)
        {
            // Skip dead or inactive summoned pets
            // They should not be saved anyway
            if (!pet->active || !pet->alive)
                continue;
        }

        // Pet in stables cannot be active
        if (pet->slot >= PET_SLOT_FIRST_STABLE_SLOT && pet->active)
            pet->active = false;

        if (pet->number > m_maxPetNumber)
            m_maxPetNumber = pet->number;

        addPetCache(std::move(pet), pet->number);
    } while (result->nextRow());
}

void Player::_loadPetSpells(QueryResult* result)
{
    if (result)
    {
        do
        {
            Field* fields = result->fetch();
            uint32_t entry = fields[1].asUint32();
            uint32_t spell = fields[2].asUint32();
            addSummonSpell(entry, spell);
        } while (result->nextRow());
    }
}

void Player::loadDeclinedNames(QueryResult* result)
{
    m_declinedNames.fill(std::string{});
    m_declinedSurnames.fill(std::string{});
    if (result == nullptr)
        return;

    Field* fields = result->fetch();
    for (size_t i = 0; i < MAX_DECLINED_NAME_CASES; ++i)
    {
        const char* name = fields[i].asCString();
        const char* surname = fields[i + MAX_DECLINED_NAME_CASES].asCString();
        m_declinedNames[i] = name != nullptr ? name : "";
        m_declinedSurnames[i] = surname != nullptr ? surname : "";
    }
}

void Player::saveToDB(bool newCharacter /* =false */)
{
    bool in_arena = false;
    std::unique_ptr<QueryBuffer> bufPtr = nullptr;
    QueryBuffer* buf = nullptr;
    if (!newCharacter)
    {
        bufPtr = std::make_unique<QueryBuffer>();
        buf = bufPtr.get();
    }

    if (m_bg != nullptr && m_bg->isArena())
        in_arena = true;

    //Calc played times
    uint32_t playedt = (uint32_t)UNIXTIME - m_playedTime[2];
    m_playedTime[0] += playedt;
    m_playedTime[1] += playedt;
    m_playedTime[2] += playedt;

    // active cheats
    uint32_t active_cheats = PLAYER_CHEAT_NONE;
    if (m_cheats.hasCooldownCheat)
        active_cheats |= PLAYER_CHEAT_COOLDOWN;
    if (m_cheats.hasCastTimeCheat)
        active_cheats |= PLAYER_CHEAT_CAST_TIME;
    if (m_cheats.hasGodModeCheat)
        active_cheats |= PLAYER_CHEAT_GOD_MODE;
    if (m_cheats.hasPowerCheat)
        active_cheats |= PLAYER_CHEAT_POWER;
    if (m_cheats.hasFlyCheat)
        active_cheats |= PLAYER_CHEAT_FLY;
    if (m_cheats.hasAuraStackCheat)
        active_cheats |= PLAYER_CHEAT_AURA_STACK;
    if (m_cheats.hasItemStackCheat)
        active_cheats |= PLAYER_CHEAT_ITEM_STACK;
    if (m_cheats.hasTriggerpassCheat)
        active_cheats |= PLAYER_CHEAT_TRIGGERPASS;
    if (m_cheats.hasTaxiCheat)
        active_cheats |= PLAYER_CHEAT_TAXI;

    std::stringstream ss;

    ss << "REPLACE INTO characters VALUES (" << getGuidLow() << ", " << getSession()->GetAccountId() << ", " << "'" << m_name << "', "
        << uint32_t(getRace()) << ", " << uint32_t(getClass()) << ", " << uint32_t(getGender()) << ", " << getFactionTemplate() << ", ";

    ss << uint32_t(getLevel()) << ", " << getXp() << ", " << active_cheats << ", ";

    // exploration data
    ss << "'";
    for (uint32_t i = 0; i < Version::fieldCount(PlayerField::ExploredZones); ++i)
        ss << getExploredZone(i) << ",";
    ss << "', ";

    saveSkills(newCharacter, buf);
    saveCustomizations(newCharacter, buf);

    // 1.x has no title fields, 2.x one known titles field
    const bool moreTitleFields = WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK);
    ss << getWatchedFaction() << ", "
        << getChosenTitle() << ", "
        << getKnownTitles(0) << ", "
        << (moreTitleFields ? getKnownTitles(1) : uint64_t(0)) << ", " << (moreTitleFields ? getKnownTitles(2) : uint64_t(0)) << ", "
        << getCoinage() << ", ";

    if (getClass() == MAGE || getClass() == PRIEST || (getClass() == WARLOCK))
        ss << uint32_t(0) << ", "; // make sure ammo slot is 0 for these classes, otherwise it can mess up wand shoot
    else
        ss << getAmmoId() << ", ";

    ss << getFreePrimaryProfessionPoints() << ", ";

    ss << m_loadHealth << ", " << m_loadMana << ", " << uint32_t(getPvpRank()) << ", " << getPlayerBytes() << ", " << getStoredPlayerBytes2() << ", ";

    // Remove un-needed and problematic player flags from being saved :p
    if (hasPlayerFlags(PLAYER_FLAG_PARTY_LEADER))
        removePlayerFlags(PLAYER_FLAG_PARTY_LEADER);

    if (hasPlayerFlags(PLAYER_FLAG_AFK))
        removePlayerFlags(PLAYER_FLAG_AFK);

    if (hasPlayerFlags(PLAYER_FLAG_DND))
        removePlayerFlags(PLAYER_FLAG_DND);

    if (hasPlayerFlags(PLAYER_FLAG_GM))
        removePlayerFlags(PLAYER_FLAG_GM);

    if (hasPlayerFlags(PLAYER_FLAG_PVP_TOGGLE))
        removePlayerFlags(PLAYER_FLAG_PVP_TOGGLE);

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && hasPlayerFlags(PLAYER_FLAG_FREE_FOR_ALL_PVP))
        removePlayerFlags(PLAYER_FLAG_FREE_FOR_ALL_PVP);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && hasPlayerFlags(PLAYER_FLAG_DEVELOPER))
        removePlayerFlags(PLAYER_FLAG_DEVELOPER);

    if (WoW::isServerExpansion(WoW::Expansion::_TBC) && hasPlayerFlags(PLAYER_FLAG_SANCTUARY))
        removePlayerFlags(PLAYER_FLAG_SANCTUARY);

    ss << getPlayerFlags() << ", " << std::to_string(getEnabledActionBars()) << ", ";

    // if its an arena, save the entry coords instead of the normal position
    if (in_arena)
        ss << getBGEntryPosition().x << ", " << getBGEntryPosition().y << ", " << getBGEntryPosition().z << ", " << getBGEntryPosition().o << ", " << getBGEntryMapId() << ", ";
    else
        ss << m_position.x << ", " << m_position.y << ", " << m_position.z << ", " << m_position.o << ", " << m_mapId << ", ";

    ss << m_zoneId << ", ";

    // taxi mask
    ss << "'";

    ss << m_taxi->saveTaximaskNodeToString();

    ss << "', ";

    ss << m_banned << ", '" << CharacterDatabase.escapeString(m_banreason) << "', " << uint32_t(UNIXTIME) << ", ";

    //online state
    if (getSession()->_loggingOut || newCharacter)
        ss << "0, ";
    else
        ss << "1, ";

    ss << getBindPosition().x << ", " << getBindPosition().y << ", " << getBindPosition().z << ", " << getBindPosition().o << ", " << getBindMapId() << ", " << getBindZoneId() << ", ";

    ss << uint32_t(m_isResting) << ", " << uint32_t(m_restState) << ", " << uint32_t(m_restAmount) << ", ";

    ss << "'" << uint32_t(m_playedTime[0]) << " " << uint32_t(m_playedTime[1]) << " " << uint32_t(playedt) << "', ";

    ss << uint32_t(m_deathState) << ", " << m_talentResetsCount << ", " << m_firstLogin << ", " << m_loginFlag << ", " << m_arenaPoints << ", " << (uint32_t)m_stableSlotCount << ", ";

    // instances
    // A continent is always stored with instance id 0: the layer of a continent is assigned
    // again at login, its id means nothing after a restart.
    const BaseMap* savedBaseMap = sMapMgr.findBaseMap(m_mapId);
    if (in_arena)
        ss << getBGEntryInstanceId() << ", ";
    else if (savedBaseMap && !savedBaseMap->isInstanceableMap())
        ss << 0 << ", ";
    else
        ss << m_instanceId << ", ";

    ss << getBGEntryMapId() << ", " << getBGEntryPosition().x << ", " << getBGEntryPosition().y << ", " << getBGEntryPosition().z << ", " << getBGEntryPosition().o << ", " << getBGEntryInstanceId() << ", ";

    // taxi destination
    ss << "'";
    ss << m_taxi->saveTaxiDestinationsToString();
    ss << "', ";

    // last node
    if (FlightPathMovementGenerator* flight = dynamic_cast<FlightPathMovementGenerator*>(getMovementManager()->getCurrentMovementGenerator()))
        ss << flight->getCurrentNode() << ", ";
    else
        ss << uint32_t(0) << ", ";

    const auto transport = this->GetTransport();
    if (!transport)
        ss << uint32_t(0) << ",'0','0','0','0'" << ", ";
    else
        ss << transport->getEntry() << ",'" << GetTransOffsetX() << "','" << GetTransOffsetY() << "','" << GetTransOffsetZ() << "','" << GetTransOffsetO() << "'" << ", ";

    saveSpells(newCharacter, buf);

    saveDeletedSpells(newCharacter, buf);

    saveReputations(newCharacter, buf);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        saveCurrencies(newCharacter, buf);

    // Add player action bars
    const bool hasDualSpec = WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK);
    const bool isMopOrLater = WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop);
    const uint8_t specCount = hasDualSpec ? MAX_SPEC_COUNT : 1;

    for (uint8_t s = 0; s < specCount; ++s)
    {
        ss << "'";
        for (uint8_t i = 0; i < PLAYER_ACTION_BUTTON_COUNT; ++i)
        {
            const auto& button = m_specs[s].getActionButton(i);
            ss << uint32_t(button.Action) << ","
                << uint32_t(button.Type) << ","
                << uint32_t(isMopOrLater ? 0 : button.Misc) << ",";
        }
        ss << "', ";
    }

    if (!hasDualSpec)
        ss << "'', ";

    if (!newCharacter)
    {
        saveAuras(ss);
        ss << ", ";
    }
    else
    {
        ss << "''" << ", ";
    }

    // Add player finished quests
    ss << "'";
    for (auto finishedQuests = m_finishedQuests.begin(); finishedQuests != m_finishedQuests.end(); ++finishedQuests)
        ss << (*finishedQuests) << ",";
    ss << "'" << ", ";

    // add finished dailies
    ss << "'";
    for (auto finishedDailies : getFinishedDailies())
        ss << finishedDailies << ",";
    ss << "'" << ", ";

    ss << m_honorRolloverTime << ", " << m_killsToday << ", " << m_killsYesterday << ", " << m_killsLifetime << ", " << m_honorToday << ", " << m_honorYesterday << ", " << m_honorPoints << ", ";

    ss << uint32_t(getDrunkValue()) << ", ";

    // TODO Remove
    for (uint8_t s = 0; s < specCount; ++s)
    {
        ss << "'";
        for (uint8_t i = 0; i < getGlyphsCount(); ++i)
            ss << uint32_t(m_specs[s].getGlyph(i)) << ",";

        ss << "', '";
        for (const auto& [talentId, rank] : m_specs[s].getTalents())
            ss << uint32_t(talentId) << "," << uint32_t(rank) << ",";

        ss << "', ";
    }

    if (!hasDualSpec)
    {
        ss << "'";
        for (uint8_t i = 0; i < getGlyphsCount(); ++i)
            ss << uint32_t(0) << ",";

        ss << "', '', ";
    }

    ss << uint32_t(m_talentSpecsCount) << ", " << uint32_t(m_talentActiveSpec) << ", ";

    ss << "'";
    ss << uint32_t(m_specs[SPEC_PRIMARY].getTalentPoints()) << " "
        << uint32_t(hasDualSpec ? m_specs[SPEC_SECONDARY].getTalentPoints() : 0);
    ss << "'" << ", ";

    ss << "'" << uint32_t(m_FirstTalentTreeLock) << "', ";

    ss << "'" << m_phase << "', ";

    uint32_t xpfield = 0;

    if (m_isXpGainAllowed)
        xpfield = 1;

    ss << "'" << xpfield << "'" << ", ";

    const bool saveData = worldConfig.server.saveExtendedCharData;
    if (saveData)
    {
        ss << "'";
        for (uint32_t offset = Version::layouts().object.valueCount(); offset < Version::layouts().player.valueCount(); offset++)
            ss << uint32_t(m_uint32Values[offset]) << ";";
        ss << "'" << ", ";
    }
    else
    {
        ss << "'', ";
    }

    if (m_resetTalents)
        ss << uint32_t(1);
    else
        ss << uint32_t(0);

    ss << ", ";

    ss << uint32_t(this->hasWonRbgToday()) << ", " << uint32_t(m_dungeonDifficulty) << ", " << uint32_t(m_raidDifficulty) << ", ";

    ss << "'";
    ss << uint32_t(m_specs[SPEC_PRIMARY].getSpecializationId()) << " "
        << uint32_t(hasDualSpec ? m_specs[SPEC_SECONDARY].getSpecializationId() : 0);
    ss << "'";

    // the build of the client the character is played with, the CharacterBuildUpdater takes it at the start
    ss << ", " << uint32_t(getSession()->GetClientBuild());
    ss << ", '" << CharacterDatabase.escapeString(m_surname) << "'";

    ss << ")";

    if (newCharacter)
        CharacterDatabase.waitExecuteNA(ss.str().c_str());
    else
        buf->addQueryNA(ss.str().c_str());

    // Save Other related player stuff

    // Inventory
    getItemInterface()->mSaveItemsToDatabase(newCharacter, buf);

    getItemInterface()->m_EquipmentSets.saveToDB(buf);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        m_cufProfiles->saveToDB(buf);

    // save quest progress
    _saveQuestLogEntry(buf);

    // Tutorials
    saveTutorials();

    // GM Ticket
    //\todo Is this really necessary? Tickets will always be saved on creation, update and so on...
    GM_Ticket* ticket = sTicketMgr.getGMTicketByPlayer(getGuid());
    if (ticket != nullptr)
        sTicketMgr.saveGMTicket(ticket, buf);

    // Cooldown Items
    _savePlayerCooldowns(buf);

    // Instance Timed Lockout
    saveInstanceTimeRestrictions();

    // Pets
    if (getClass() == HUNTER || getClass() == WARLOCK)
    {
        _savePet(buf, true);
        _savePetSpells(buf);
    }
    m_nextSave = Util::getMSTime() + worldConfig.getIntRate(INTRATE_SAVE);
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        m_achievementMgr->saveToDb(buf);
    m_traits->saveToDB(buf);

    if (buf)
        CharacterDatabase.addQueryBuffer(std::move(bufPtr));
}

void Player::_saveQuestLogEntry(QueryBuffer* buf)
{
    for (uint32_t removeableQuestId : m_removequests)
    {
        if (buf == nullptr)
            CharacterDatabase.execute("DELETE FROM questlog WHERE player_guid=%u AND quest_id=%u", getGuidLow(), removeableQuestId);
        else
            buf->addQuery("DELETE FROM questlog WHERE player_guid=%u AND quest_id=%u", getGuidLow(), removeableQuestId);
    }

    m_removequests.clear();

    for (auto& questlogEntry : m_questlog)
    {
        if (questlogEntry != nullptr)
            questlogEntry->saveToDB(buf);
    }
}

namespace PlayerQuery
{
    enum
    {
        LoginFlags = 0,
        Tutorials = 1,
        Cooldowns = 2,
        Questlog = 3,
        Items = 4,
        Pets = 5,
        SummonSpells = 6,
        Mailbox = 7,
        Friends = 8,
        FriendsFor = 9,
        Ignoring = 10,
        EquipmentSets = 11,
        Reputation = 12,
        Spells = 13,
        DeletedSpells = 14,
        Skills = 15,
        Achievements = 16,
        AchievementProgress = 17,
        DeclinedNames = 18,
        CufProfiles = 19,
        Currencies = 20,
        Customizations = 21,
        TraitConfigs = 22,
        TraitRanks = 23
    };
}

bool Player::loadFromDB(uint32_t guid)
{
    auto q = std::make_unique<AsyncQuery>(std::make_unique<SQLClassCallbackP0<Player>>(this, &Player::loadFromDBProc));

    q->addQuery("SELECT * FROM characters WHERE guid = %u AND login_flags = %u", guid, (uint32_t)LOGIN_NO_FLAG); // 0
    q->addQuery("SELECT * FROM tutorials WHERE playerId = %u", guid); // 1
    q->addQuery("SELECT cooldown_type, cooldown_misc, cooldown_expire_time, cooldown_spellid, cooldown_itemid FROM playercooldowns WHERE player_guid = %u", guid); // 2
    q->addQuery("SELECT * FROM questlog WHERE player_guid = %u", guid); // 3
    q->addQuery("SELECT * FROM playeritems WHERE ownerguid = %u ORDER BY containerslot ASC", guid); // 4
    q->addQuery("SELECT * FROM playerpets WHERE ownerguid = %u ORDER BY petnumber", guid); // 5
    q->addQuery("SELECT * FROM playersummonspells where ownerguid = %u ORDER BY entryid", guid); // 6
    q->addQuery("SELECT * FROM mailbox WHERE player_guid = %u", guid); // 7

    // social
    q->addQuery("SELECT friend_guid, note FROM social_friends WHERE character_guid = %u", guid); // 8
    q->addQuery("SELECT character_guid FROM social_friends WHERE friend_guid = %u", guid); // 9
    q->addQuery("SELECT ignore_guid FROM social_ignores WHERE character_guid = %u", guid); // 10


    q->addQuery("SELECT * FROM equipmentsets WHERE ownerguid = %u", guid); // 11
    q->addQuery("SELECT faction, flag, basestanding, standing FROM playerreputations WHERE guid = %u", guid); //12
    q->addQuery("SELECT SpellID FROM playerspells WHERE GUID = %u", guid); // 13
    q->addQuery("SELECT SpellID FROM playerdeletedspells WHERE GUID = %u", guid); // 14
    q->addQuery("SELECT SkillID, CurrentValue, MaximumValue FROM playerskills WHERE GUID = %u", guid); // 15

    //Achievements
    q->addQuery("SELECT achievement, date FROM character_achievement WHERE guid = '%u'", guid); // 16
    q->addQuery("SELECT criteria, counter, date FROM character_achievement_progress WHERE guid = '%u'", guid); // 17

    q->addQuery("SELECT genitive, dative, accusative, instrumental, prepositional, genitive_surname, dative_surname, accusative_surname, instrumental_surname, prepositional_surname FROM character_declinedname WHERE guid = %u", guid); // 18

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        q->addQuery("SELECT id, name, frameHeight, frameWidth, sortBy, healthText, boolOptions, topPoint, bottomPoint, leftPoint, topOffset, bottomOffset, leftOffset FROM character_cuf_profiles WHERE ownerguid = %u", guid); // 19
        q->addQuery("SELECT currency, quantity, weekly_quantity, tracked_quantity, flags FROM character_currency WHERE guid = %u", guid); // 20
        q->addQuery("SELECT option_id, choice_id FROM character_customizations WHERE guid = %u ORDER BY option_id", guid); // 21
        q->addQuery("SELECT config_id, kind, subject_id, flags, slot, name FROM character_traits WHERE guid = %u", guid); // 22
        q->addQuery("SELECT config_id, node_id, choice_id, ranks FROM character_trait_ranks WHERE guid = %u", guid); // 23
    }

    // queue it!
    setGuidLow(guid);
    CharacterDatabase.queueAsyncQuery(std::move(q));
    return true;
}

void Player::loadFromDBProc(QueryResultVector& results)
{
    auto startTime = Util::TimeNow();

    Field* field = validateLoginQuery(results);
    if (!field || !initBaseCharacterData(field))
        return;

    loadDeclinedNames(getQueryResult(results, PlayerQuery::DeclinedNames));

    // Load achievements before anything else so skills do not duplicate existing DB entries.
    if (WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
    {
        m_achievementMgr->loadFromDb(
            getQueryResult(results, PlayerQuery::Achievements),
            getQueryResult(results, PlayerQuery::AchievementProgress));
    }

    setInitialPlayerData();
    setXp(field[8].asUint32());
    loadCheatFlags(field[9].asUint32());

    loadFieldsFromString(
        field[10].asCString(),
        Version::layouts().player.index(PlayerField::ExploredZones),
        Version::fieldCount(PlayerField::ExploredZones));

    loadSkills(getQueryResult(results, PlayerQuery::Skills));
    loadCustomizations(getQueryResult(results, PlayerQuery::Customizations));

    // Builds before 4.x run no trait query.
    if (results.size() > PlayerQuery::TraitRanks)
    {
        m_traits->loadFromDB(
            getQueryResult(results, PlayerQuery::TraitConfigs),
            getQueryResult(results, PlayerQuery::TraitRanks));
    }

    // Default race/class skills of this build; missing ones are added on every login.
    learnInitialSkills();

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        setInitialPlayerProfessions();

    loadAppearanceAndPosition(field);
    loadWorldAndLoginState(field);
    reconcileDeathState(static_cast<DeathState>(field[47].asUint32()));

    std::string taxiNodes(field[60].asStringView());
    const uint32_t taxiCurrentNode = static_cast<uint32_t>(field[61].asInt32());
    loadTransportData(field);

    loadDeletedSpells(getQueryResult(results, PlayerQuery::DeletedSpells));
    loadSpells(getQueryResult(results, PlayerQuery::Spells));
    loadReputations(getQueryResult(results, PlayerQuery::Reputation));

    if (WoW::isServerContentAtLeast(WoW::Expansion::_Cata))
        loadCurrencies(getQueryResult(results, PlayerQuery::Currencies));

    const uint8_t specCount = WoW::isServerContentAtLeast(WoW::Expansion::_WotLK) ? MAX_SPEC_COUNT : 1;

    loadActionBars(field, specCount);
    loadLoginAuras(field[69].asStringView());
    loadFinishedQuests(field[70].asStringView(), field[71].asStringView());
    loadHonorAndDrunkState(field);
    loadSpecsAndTalents(field, specCount);
    loadMiscFlagsAndSpecs(field);

    HonorHandler::RecalculateHonorFields(this);

    updateGlyphs();
    for (uint8_t i = 0; i < getGlyphsCount(); ++i)
        setGlyph(i, m_specs[m_talentActiveSpec].getGlyph(i));

    switch (getClass())
    {
        case DEATHKNIGHT:
        case MAGE:
            // Their pets are loaded since 3.x.
            if (!WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
                break;
            [[fallthrough]];
        case WARLOCK:
        case HUNTER:
            _loadPet(getQueryResult(results, PlayerQuery::Pets));
            _loadPetSpells(getQueryResult(results, PlayerQuery::SummonSpells));
            break;
    }

    if (getGuildId())
        setGuildTimestamp(static_cast<uint32_t>(UNIXTIME));

    loadTutorials();
    _loadPlayerCooldowns(getQueryResult(results, PlayerQuery::Cooldowns));
    _loadQuestLogEntry(getQueryResult(results, PlayerQuery::Questlog));
    getItemInterface()->mLoadItemsFromDatabase(getQueryResult(results, PlayerQuery::Items));
    getItemInterface()->m_EquipmentSets.loadFromDB(getQueryResult(results, PlayerQuery::EquipmentSets));

    if (WoW::isServerContentAtLeast(WoW::Expansion::_Cata) ||
        WoW::getServerExpansion() == WoW::Expansion::_WoWForever)
    {
        m_cufProfiles->loadFromDB(getQueryResult(results, PlayerQuery::CufProfiles));
    }

    if (WoW::isServerContentAtLeast(WoW::Expansion::_Cata))
        loadVoidStorage();

    m_mailBox->Load(getQueryResult(results, PlayerQuery::Mailbox));

    // Group membership is required before instance bindings and login destination are resolved.
    setPlayerInfoIfNeeded();

    loadBoundInstances();
    loadInstanceTimeRestrictions();
    resolveLoginDestination();

    loadFriendList();
    loadFriendedByOthersList();
    loadIgnoreList();

    if (hasSkillLine(SKILL_DUAL_WIELD) && !hasSpell(674))
        removeSkillLine(SKILL_DUAL_WIELD);

    // Must run before fullLogin() adds the player to the world to avoid race conditions.
    if (WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
        m_achievementMgr->updateAllAchievementCriteria();

    auto completeLogin = [this, taxiNodes = std::move(taxiNodes), taxiCurrentNode]() {
        if (m_session == nullptr)
            return;

        m_session->fullLogin(this);
        m_session->m_loggingInPlayer = nullptr;

        if (!isAlive())
        {
            if (const auto corpse = (m_WorldMap ? m_WorldMap->getRegistry().getCorpseByOwner(getGuidLow()) : nullptr))
                setCorpseData(corpse->GetPosition(), corpse->GetMapId());
            else
                loadCorpseDataFromDB();
        }

        if (WoW::isServerContentAtLeast(WoW::Expansion::_TBC))
            deduplicateUniqueGems();

        restoreTaxiPath(taxiNodes, taxiCurrentNode);
    };

    if (WorldMap* targetMap = sMapMgr.findWorldMap(GetMapId(), GetInstanceID()))
        targetMap->queueMapTask(std::move(completeLogin));
    else
        completeLogin();

    const auto timeToNow = Util::GetTimeDifferenceToNow(startTime);
    sLogger.info("Time for playerloading: {} ms", static_cast<uint32_t>(timeToNow));
}

Field* Player::validateLoginQuery(QueryResultVector& results)
{
    if (getSession() == nullptr || results.size() < 8)
    {
        removePendingPlayer();
        return nullptr;
    }

    QueryResult* result = getQueryResult(results, PlayerQuery::LoginFlags);
    if (!result)
    {
        sLogger.failure("Player login query failed! guid = {}", getGuidLow());
        removePendingPlayer();
        return nullptr;
    }

    constexpr uint32_t expectedFieldCount = 98;
    if (result->getFieldCount() != expectedFieldCount)
    {
        sLogger.failure("Expected {} fields from the database, but received {}! You may need to update your character database.",
                        expectedFieldCount, uint32_t(result->getFieldCount()));
        removePendingPlayer();
        return nullptr;
    }

    Field* field = result->fetch();
    if (!field)
    {
        removePendingPlayer();
        return nullptr;
    }

    if (field[1].asUint32() != m_session->GetAccountId())
    {
        sCheatLog.writefromsession(m_session, "Attempted to load character not owned by account. Character GUID: {}, Account: {}.",
                                   field[0].asUint32(), field[1].asUint32());
        removePendingPlayer();
        return nullptr;
    }

    // field[33] holds the ban expiration timestamp (field[34] is banreason).
    const uint32_t banned = field[33].asUint32();
    if (banned && (banned < 100 || banned > static_cast<uint32_t>(UNIXTIME)))
    {
        removePendingPlayer();
        return nullptr;
    }

    return field;
}

bool Player::initBaseCharacterData(Field* field)
{
    m_name = field[2].asCString();
    m_surname = field[97].asCString();

    setRace(field[3].asUint8());
    setClass(field[4].asUint8());
    setGender(field[5].asUint8());

    m_dbcRace = sChrRacesStore.lookupEntry(getRace());
    m_dbcClass = sChrClassesStore.lookupEntry(getClass());
    if (!m_dbcClass || !m_dbcRace)
    {
        sLogger.failure("guid {} failed to login, no race or class dbc found. (race {} class {})",
                        getGuidLow(), static_cast<unsigned int>(getRace()), static_cast<unsigned int>(getClass()));
        removePendingPlayer();
        return false;
    }

    m_bgTeam = m_team = (m_dbcRace->teamId == 7) ? 0 : 1;

    initialiseNoseLevel();
    setPowerType(static_cast<uint8_t>(m_dbcClass->powerType));

    m_playerCreateInfo = sMySQLStore.getPlayerCreateInfo(getRace(), getClass());
    if (m_playerCreateInfo == nullptr)
    {
        sLogger.failure("player guid {} has no playerCreateInfo!", getGuidLow());
        removePendingPlayer();
        return false;
    }

    // Level was already adjusted by CharacterBuildUpdater if a level squish lies between.
    setLevel(field[7].asUint32());

    m_levelInfo = sObjectMgr.getLevelInfo(getRace(), getClass(), getLevel());
    if (!m_levelInfo)
    {
        sLogger.failure("guid {} level {} class {} race {} levelinfo not found!",
                        getGuidLow(), getLevel(), static_cast<unsigned int>(getClass()), static_cast<unsigned int>(getRace()));
        removePendingPlayer();
        return false;
    }

    return true;
}

void Player::loadCheatFlags(uint32_t activeCheats)
{
    if (activeCheats & PLAYER_CHEAT_COOLDOWN)
        m_cheats.hasCooldownCheat = true;
    if (activeCheats & PLAYER_CHEAT_CAST_TIME)
        m_cheats.hasCastTimeCheat = true;
    if (activeCheats & PLAYER_CHEAT_GOD_MODE)
        m_cheats.hasGodModeCheat = true;
    if (activeCheats & PLAYER_CHEAT_POWER)
        m_cheats.hasPowerCheat = true;
    if (activeCheats & PLAYER_CHEAT_FLY)
        m_cheats.hasFlyCheat = true;
    if (activeCheats & PLAYER_CHEAT_AURA_STACK)
        m_cheats.hasAuraStackCheat = true;
    if (activeCheats & PLAYER_CHEAT_ITEM_STACK)
        m_cheats.hasItemStackCheat = true;
    if (activeCheats & PLAYER_CHEAT_TRIGGERPASS)
        m_cheats.hasTriggerpassCheat = true;
    if (activeCheats & PLAYER_CHEAT_TAXI)
        m_cheats.hasTaxiCheat = true;
}

void Player::loadCustomizations(QueryResult* result)
{
    m_customizations.clear();
    if (!result)
        return;

    do
    {
        Field* customizationFields = result->fetch();
        m_customizations.push_back({customizationFields[0].asUint32(), customizationFields[1].asUint32()});
    } while (result->nextRow());
}

void Player::loadAppearanceAndPosition(Field* field)
{
    const uint32_t customFaction = field[6].asUint32();

    setWatchedFaction(field[11].asUint32());
    setChosenTitle(field[12].asUint32());
    setKnownTitles(0, field[13].asUint64());
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        setKnownTitles(1, field[14].asUint64());
        setKnownTitles(2, field[15].asUint64());
    }

    setCoinage(field[16].asUint32());
    setAmmoId(field[17].asUint32());
    setFreePrimaryProfessionPoints(field[18].asUint32());

    m_loadHealth = field[19].asUint32();
    m_loadMana = field[20].asUint32();
    setHealth(m_loadHealth);

    sLogger.debug("Player level {}, health {}, mana {} loaded from db!", getLevel(), m_loadHealth, m_loadMana);

    setPvpRank(field[21].asUint8());
    setPlayerBytes(field[22].asUint32());

    if (WoW::isServerExpansion(WoW::Expansion::_Legion))
    {
        // Stored bytes keep the MoP order (facial features, -, bank slots, rest state); 7.x uses separate fields.
        const uint32_t storedBytes2 = field[23].asUint32();
        setFacialFeatures(static_cast<uint8_t>(storedBytes2 & 0xFF));
        setBankSlots(static_cast<uint8_t>((storedBytes2 >> 16) & 0xFF));
        setRestState(static_cast<uint8_t>((storedBytes2 >> 24) & 0xFF));
    }
    else
    {
        setPlayerBytes2(field[23].asUint32());
    }

    setPlayerGender(getGender());

    // Characters without stored customization rows derive them from legacy look bytes.
    if (m_customizations.empty())
        refreshCustomizationsFromLook();

    setPlayerFlags(field[24].asUint32());
    setEnabledActionBars(field[25].asUint8());

    m_position.x = field[26].asFloat();
    m_position.y = field[27].asFloat();
    m_position.z = field[28].asFloat();
    m_position.o = field[29].asFloat();

    m_mapId = field[30].asUint32();
    m_zoneId = field[31].asUint32();
    setZoneId(m_zoneId);

    setScale(1.0f);
    setHoverHeight(1.0f);
    setBoundingRadius(0.388999998569489f);
    setCombatReach(1.5f);

    setInitialDisplayIds(getGender(), getRace());
    eventModelChange();

    setFaction(m_dbcRace->factionId);

    if (customFaction)
    {
        setFaction(customFaction);
        switch (customFaction)
        {
            case 1: // human
            case 3: // dwarf
            case 4: // night elf
            case 8: // gnome
            case 927: // draenei
                m_team = m_bgTeam = 0;
                break;
            case 2: // orc
            case 5: // undead
            case 6: // tauren
            case 9: // troll
            case 914: // blood elf
                m_team = m_bgTeam = 1;
                break;
        }
    }
}

void Player::loadWorldAndLoginState(Field* field)
{
    m_taxi->loadTaxiMask(field[32].asCString());
    initTaxiNodesForLevel();

    m_banned = field[33].asUint32();
    m_banreason = field[34].asCString();
    m_timeLogoff = field[35].asUint32();

    setBindPoint(field[37].asFloat(), field[38].asFloat(), field[39].asFloat(), field[40].asFloat(), field[41].asUint32(), field[42].asUint32());

    m_isResting = field[43].asUint8();
    m_restState = field[44].asUint8();
    m_restAmount = field[45].asUint32();

    uint32_t playedTime[2] = {0, 0};
    (void)parseSpaceSeparatedPair(field[46].asCString(), playedTime, false);
    m_playedTime[0] = playedTime[0];
    m_playedTime[1] = playedTime[1];

    m_talentResetsCount = field[48].asUint32();
    m_firstLogin = field[49].asBool();
    m_loginFlag = field[50].asUint32();
    m_arenaPoints = clampPointLimit(field[51].asUint32(), worldConfig.limit.maxArenaPoints, "arena");

    initialiseCharters();
    initialiseArenaTeam();

    m_stableSlotCount = static_cast<uint8_t>(field[52].asUint32());
    m_instanceId = field[53].asUint32();

    setBGEntryPoint(field[55].asFloat(), field[56].asFloat(), field[57].asFloat(), field[58].asFloat(), field[54].asUint32(), field[59].asUint32());
}

void Player::reconcileDeathState(DeathState persistedState)
{
    m_deathState = persistedState;

    // Corpse persistence is authoritative after releasing spirit; PLAYER_FLAG_DEATH_WORLD_ENABLE
    // is only the visual/runtime flag and may be stale if saving was skipped.
    clearCorpseData();
    const bool hasPersistentCorpse = loadCorpseDataFromDB();
    bool persistDeathStateRepair = false;

    if (hasPersistentCorpse)
    {
        if (m_deathState != CORPSE)
        {
            m_deathState = CORPSE;
            persistDeathStateRepair = true;
        }

        if (!hasPlayerFlags(PLAYER_FLAG_DEATH_WORLD_ENABLE))
        {
            addPlayerFlags(PLAYER_FLAG_DEATH_WORLD_ENABLE);
            persistDeathStateRepair = true;
        }
    }
    else if (m_deathState != JUST_DIED)
    {
        // JUST_DIED legitimately has no corpse until the player releases spirit.
        if (m_deathState != ALIVE)
        {
            m_deathState = ALIVE;
            persistDeathStateRepair = true;
        }

        if (hasPlayerFlags(PLAYER_FLAG_DEATH_WORLD_ENABLE))
        {
            removePlayerFlags(PLAYER_FLAG_DEATH_WORLD_ENABLE);
            persistDeathStateRepair = true;
        }
    }

    if (persistDeathStateRepair)
    {
        CharacterDatabase.execute(
            "UPDATE characters SET deathstate = %u, player_flags = %u WHERE guid = %u",
            static_cast<uint32_t>(m_deathState), getPlayerFlags(), getGuidLow());
    }
}

uint32_t Player::clampPointLimit(uint32_t value, uint32_t maxLimit, std::string_view pointName)
{
    if (value <= maxLimit)
        return value;

    const auto message = fmt::format("Has over {} {} points {}.", maxLimit, pointName, value);
    sCheatLog.writefromsession(m_session, "{}", message);

    if (worldConfig.limit.broadcastMessageToGmOnExceeding)
        sendReportToGmMessage(getName(), message);

    if (worldConfig.limit.disconnectPlayerForExceedingLimits)
        m_session->Disconnect();

    return maxLimit;
}

void Player::loadTransportData(Field* field)
{
    const uint32_t transportEntry = field[62].asUint32();
    const float transportX = field[63].asFloat();
    const float transportY = field[64].asFloat();
    const float transportZ = field[65].asFloat();
    const float transportO = field[66].asFloat();

    if (transportEntry != 0)
    {
        if (const auto transporter = sTransportHandler.getTransporterByEntry(transportEntry))
        {
            obj_movement_info.setTransportData(transporter->GetNewGUID(), transportX, transportY, transportZ, transportO, 0, 0);
            return;
        }
    }

    obj_movement_info.clearTransportData();
}

void Player::loadActionBars(Field* field, uint8_t specCount)
{
    const bool isMopOrLater = WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop);

    for (uint8_t s = 0; s < specCount; ++s)
    {
        std::string_view remaining = field[67 + s].asCString();
        uint8_t counter = 0;

        while (counter < PLAYER_ACTION_BUTTON_COUNT)
        {
            std::string_view actionToken, typeToken, miscToken;
            if (!nextTerminatedToken(remaining, ',', actionToken) ||
                !nextTerminatedToken(remaining, ',', typeToken) ||
                !nextTerminatedToken(remaining, ',', miscToken))
            {
                break;
            }

            uint32_t action = 0;
            uint32_t type = 0;
            uint32_t misc = 0;
            if (!parseUint32(actionToken, action) || !parseUint32(typeToken, type))
                break;
            if (!isMopOrLater && !parseUint32(miscToken, misc))
                break;

            auto& button = m_specs[s].getActionButton(counter);
            button.Action = action;
            button.Type = isMopOrLater ? type : static_cast<uint8_t>(type);
            if (!isMopOrLater)
                button.Misc = static_cast<uint8_t>(misc);

            ++counter;
        }
    }

    if (m_firstLogin)
    {
        for (const auto& itr : m_playerCreateInfo->actionbars)
            setActionButton(itr.button, itr.action, itr.type, itr.misc);
    }
}

void Player::loadLoginAuras(std::string_view raw)
{
    while (!raw.empty())
    {
        std::string_view idToken, durToken, positiveToken, chargesToken;
        if (!nextTokenAllowLast(raw, ',', idToken) ||
            !nextTokenAllowLast(raw, ',', durToken) ||
            !nextTokenAllowLast(raw, ',', positiveToken) ||
            !nextTokenAllowLast(raw, ',', chargesToken))
        {
            break;
        }

        uint32_t id = 0;
        uint32_t dur = 0;
        uint32_t charges = 0;
        if (!parseUint32(idToken, id) || !parseUint32(durToken, dur) || !parseUint32(chargesToken, charges))
            break;

        LoginAura la{};
        la.id = id;
        la.dur = dur;
        // Preserves legacy behavior; confirm whether saveToDB writes "" or "0" for negative auras.
        la.positive = !positiveToken.empty();
        la.charges = charges;

        m_loginAuras.push_back(la);
    }
}

void Player::loadFinishedQuests(std::string_view finishedRaw, std::string_view dailiesRaw)
{
    std::string_view token;

    while (nextTerminatedToken(finishedRaw, ',', token))
    {
        uint32_t questEntry = 0;
        if (!parseUint32(token, questEntry))
            continue;

        m_finishedQuests.insert(questEntry);

        if (const auto* questProperties = sMySQLStore.getQuestProperties(questEntry);
            questProperties != nullptr && questProperties->rewardtalents > 0)
        {
            m_talentPointsFromQuests += questProperties->rewardtalents;
        }
    }

    while (nextTerminatedToken(dailiesRaw, ',', token))
    {
        uint32_t questEntry = 0;
        if (!parseUint32(token, questEntry))
            continue;

        m_finishedDailies.insert(questEntry);
    }
}

void Player::loadHonorAndDrunkState(Field* field)
{
    m_honorRolloverTime = field[72].asUint32();
    m_killsToday = field[73].asUint32();
    m_killsYesterday = field[74].asUint32();
    m_killsLifetime = field[75].asUint32();

    m_honorToday = field[76].asUint32();
    m_honorYesterday = field[77].asUint32();
    m_honorPoints = clampPointLimit(field[78].asUint32(), worldConfig.limit.maxHonorPoints, "honor");

    rolloverHonor();

    // After 15 minutes logged out, the player is completely sober again.
    constexpr uint64_t soberTimeSeconds = 900;
    const uint64_t now = static_cast<uint64_t>(UNIXTIME);
    const uint64_t timeDiff = now > m_timeLogoff ? now - m_timeLogoff : 0;
    const double soberFactor = timeDiff >= soberTimeSeconds
                                   ? 0.0
                                   : 1.0 - (static_cast<double>(timeDiff) / static_cast<double>(soberTimeSeconds));

    const double drunkValue = std::min<double>(
        soberFactor * static_cast<double>(field[79].asUint32()),
        static_cast<double>(std::numeric_limits<uint16_t>::max()));
    setServersideDrunkValue(static_cast<uint16_t>(drunkValue));
}

void Player::loadSpecsAndTalents(Field* field, uint8_t specCount)
{
    for (uint8_t s = 0; s < specCount; ++s)
    {
        std::string_view glyphsRemaining = field[80 + 2 * s].asCString();
        uint8_t glyphId = 0;
        std::string_view glyphToken;
        while (glyphId < getGlyphsCount() && nextTerminatedToken(glyphsRemaining, ',', glyphToken))
        {
            uint32_t glyph = 0;
            if (!parseUint32(glyphToken, glyph))
                break;

            m_specs[s].setGlyph(static_cast<uint16_t>(glyph), glyphId);
            ++glyphId;
        }

        std::string_view talentsRemaining = field[81 + 2 * s].asCString();
        std::string_view talentIdToken, rankToken;
        while (nextTerminatedToken(talentsRemaining, ',', talentIdToken) &&
            nextTerminatedToken(talentsRemaining, ',', rankToken))
        {
            uint32_t talentId = 0;
            uint32_t rank = 0;
            if (!parseUint32(talentIdToken, talentId) || !parseUint32(rankToken, rank))
                break;

            m_specs[s].addTalent(talentId, static_cast<uint8_t>(rank));
        }
    }

    m_talentSpecsCount = field[84].asUint8();
    m_talentActiveSpec = field[85].asUint8();
    if (m_talentActiveSpec >= specCount)
    {
        sLogger.failure("Player guid {} has invalid active spec {} (specCount {}); clamping to 0.",
                        getGuidLow(), m_talentActiveSpec, specCount);
        m_talentActiveSpec = 0;
    }

    if (const char* talentPointsRaw = field[86].asCString())
    {
        uint32_t tps[2] = {0, 0};
        (void)parseSpaceSeparatedPair(talentPointsRaw, tps, true);

        if (WoW::isServerContentBefore(WoW::Expansion::_WotLK))
        {
            getActiveSpec().setTalentPoints(tps[0]);
        }
        else if (WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
        {
            m_specs[SPEC_PRIMARY].setTalentPoints(tps[0]);
            m_specs[SPEC_SECONDARY].setTalentPoints(tps[1]);
        }
    }

    if (WoW::isServerContentBefore(WoW::Expansion::_Cata))
        setFreeTalentPoints(getActiveSpec().getTalentPoints());
    else if (WoW::isServerContentAtLeast(WoW::Expansion::_Cata))
        m_FirstTalentTreeLock = field[87].asUint32();
}

void Player::loadMiscFlagsAndSpecs(Field* field)
{
    m_phase = field[88].asUint32();
    m_isXpGainAllowed = (field[89].asUint32() != 0);
    // field[90] is intentionally skipped.
    m_resetTalents = (field[91].asUint32() == 1);
    m_hasWonRbgToday = (field[92].asUint32() == 1);

    m_dungeonDifficulty = field[93].asUint8();
    m_raidDifficulty = field[94].asUint8();
    // Saves from another expansion can carry difficulties unknown to this build.
    if (!InstanceDifficulty::isSelectableDungeonDifficulty(m_dungeonDifficulty))
        m_dungeonDifficulty = InstanceDifficulty::defaultDungeonDifficulty();
    if (!InstanceDifficulty::isSelectableRaidDifficulty(m_raidDifficulty))
        m_raidDifficulty = InstanceDifficulty::defaultRaidDifficulty();

    if (const char* talentSpecRaw = field[95].asCString())
    {
        uint32_t specs[2] = {0, 0};
        if (parseSpaceSeparatedPair(talentSpecRaw, specs, false) >= 2)
        {
            if (WoW::isServerContentBefore(WoW::Expansion::_WotLK))
            {
                getActiveSpec().setSpecializationId(specs[0]);
            }
            else if (WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
            {
                m_specs[SPEC_PRIMARY].setSpecializationId(specs[0]);
                m_specs[SPEC_SECONDARY].setSpecializationId(specs[1]);
            }
        }
    }
}

void Player::resolveLoginDestination()
{
    // Resolve before fullLogin() sends LOGIN_VERIFY_WORLD so rejected instances never trigger a loading screen.
    BaseMap* baseMap = sMapMgr.findBaseMap(GetMapId());
    if (baseMap && !baseMap->isInstanceableMap())
    {
        // Continent: with World Layering the player is put on a layer here, without it this
        // is the continent map and the instance id is 0 as it always was.
        const WorldMap* continent = sMapMgr.resolveContinentForPlayer(GetMapId(), this);
        SetInstanceID(continent ? static_cast<int32_t>(continent->getInstanceId()) : 0);
        return;
    }

    if (!baseMap || baseMap->isBattlegroundOrArena())
        return;

    const uint32_t storedMapId = GetMapId();
    const uint32_t storedInstanceId = GetInstanceID();

    WorldMap* loginMap = nullptr;
    EnterState denyReason = sMapMgr.canPlayerEnter(storedMapId, 0, this, true, storedInstanceId);

    if (denyReason == CAN_ENTER)
        loginMap = sMapMgr.createInstanceForPlayer(storedMapId, this, storedInstanceId);

    if (loginMap && loginMap->getBaseMap()->isInstanceMap())
    {
        if (const EnterState mapDenyReason = loginMap->cannotEnter(this))
        {
            if (mapDenyReason != CANNOT_ENTER_ALREADY_IN_MAP)
            {
                denyReason = mapDenyReason;
                loginMap = nullptr;
            }
        }
    }

    if (!loginMap)
    {
        uint32_t fallbackMapId = 0;
        uint32_t fallbackInstanceId = 0;
        LocationVector fallbackPosition;

        if (hasValidBGEntryPoint() && !isInstance(getBGEntryMapId()))
        {
            fallbackMapId = getBGEntryMapId();
            fallbackInstanceId = getBGEntryInstanceId();
            fallbackPosition = getBGEntryPosition();
        }
        else if (const auto* goBack = sMySQLStore.getMapGoBackTrigger(storedMapId))
        {
            fallbackMapId = goBack->mapId;
            fallbackPosition = LocationVector(goBack->x, goBack->y, goBack->z, goBack->o);
        }
        else
        {
            fallbackMapId = getBindMapId();
            fallbackPosition = getBindPosition();
        }

        SetMapId(fallbackMapId);
        SetInstanceID(fallbackInstanceId);
        SetPosition(fallbackPosition);
        obj_movement_info.clearTransportData();

        if (const WorldMap* fallbackMap = sMapMgr.createMap(fallbackMapId, this, fallbackInstanceId))
        {
            // a continent fallback may be a layer
            fallbackInstanceId = fallbackMap->getInstanceId();
            SetInstanceID(static_cast<int32_t>(fallbackInstanceId));
        }

        sLogger.info(
            "Player '{}' ({}) cannot restore stored instance {}:{} (reason {}); login destination changed to map {}:{} before world verification.",
            getName(), getGuid(), storedMapId, storedInstanceId, static_cast<uint32_t>(denyReason),
            fallbackMapId, fallbackInstanceId);
    }
    else
    {
        SetInstanceID(loginMap->getInstanceId());

        if (storedInstanceId && loginMap->getInstanceId() != storedInstanceId)
        {
            if (const auto* entrance = sMySQLStore.getMapEntranceTrigger(storedMapId))
                SetPosition(entrance->x, entrance->y, entrance->z, entrance->o);
        }
    }
}

void Player::deduplicateUniqueGems()
{
    ItemInterface* itemInterface = getItemInterface();
    std::vector<uint32_t> uniqueGems;
    uniqueGems.reserve(16);

    for (uint8_t slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        Item* item = itemInterface->GetInventoryItem(slot);
        if (!item)
            continue;

        for (uint8_t count = 0; count < item->getSocketSlotCount(); ++count)
        {
            const auto enchantmentSlot = static_cast<EnchantmentSlot>(SOCK_ENCHANTMENT_SLOT1 + count);
            EnchantmentInstance* ei = item->getEnchantment(enchantmentSlot);
            if (!ei || !ei->Enchantment)
                continue;

            const ItemProperties* ip = sMySQLStore.getItemProperties(ei->Enchantment->gemEntry);
            if (!ip || !(ip->Flags & ITEM_FLAG_UNIQUE_EQUIP) || !itemInterface->IsEquipped(ip->ItemId))
                continue;

            if (std::find(uniqueGems.begin(), uniqueGems.end(), ip->ItemId) != uniqueGems.end())
                item->removeEnchantment(enchantmentSlot);
            else
                uniqueGems.push_back(ip->ItemId);
        }
    }
}

void Player::restoreTaxiPath(std::string_view taxiNodes, uint32_t currentNode)
{
    if (taxiNodes.empty())
        return;

    if (!m_taxi->loadTaxiDestinationsFromString(std::string(taxiNodes), GetTeam()))
    {
        WDB::Structures::TaxiNodesEntry const* nodeEntry = nullptr;
        if (const uint32_t nodeId = m_taxi->getTaxiSource())
            nodeEntry = sTaxiNodesStore.lookupEntry(nodeId);

        if (!nodeEntry)
            safeTeleport(getBindMapId(), 0, getBindPosition());
        else
            safeTeleport(nodeEntry->mapId, 0, LocationVector(nodeEntry->x, nodeEntry->y, nodeEntry->z, 0.0f));

        m_taxi->clearTaxiDestinations();
    }

    m_taxi->setNodeAfterTeleport(currentNode);
}

void Player::_loadQuestLogEntry(QueryResult* result)
{
    for (uint8_t slot = 0; slot < MAX_QUEST_SLOT; ++slot)
    {
        setQuestLogEntryBySlot(slot, 0);
        setQuestLogStateBySlot(slot, 0);
        setQuestLogRequiredMobOrGoBySlot(slot, 0);
        setQuestLogExpireTimeBySlot(slot, 0);
    }

    if (result)
    {
        do
        {
            Field* fields = result->fetch();
            uint32_t questid = fields[1].asUint32();
            uint8_t slot = fields[2].asUint8();

            QuestProperties const* questProperties = sMySQLStore.getQuestProperties(questid);
            if (!questProperties)
            {
                m_removequests.insert(questid);
                continue;
            }

            if (m_questlog[slot] != nullptr)
                continue;

            auto* questLogEntry = createQuestLogInSlot(questProperties, slot);
            questLogEntry->loadFromDB(fields);
            questLogEntry->updatePlayerFields();
        } while (result->nextRow());
    }
}

float Player::getDefenseChance(uint32_t opLevel)
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        // Defense skill was removed from the client entirely in patch 4.0.1; there is no separate
        // "defense contribution" layered on top of dodge/parry/block anymore in real Cata/Mop - those
        // are purely rating- and agility-based (see Player::getDodgeChance/getBlockChance/getParryChance
        // above). Before this fix, getSkillLineCurrent(SKILL_DEFENSE) collapsed to 0 for every Cata/Mop
        // character (the skill line no longer exists), which made this function return a large negative
        // percentage that then got added into every cached dodge/block/parry percentage in
        // updateChances() below - part of the same "removed in 4.0.1 stat" bug documented in full in
        // Unit::strike().
        return 0.0f;
    }

    float chance = getSkillLineCurrent(SKILL_DEFENSE, true) - (opLevel * 5.0f);
    chance += calcRating(CR_DEFENSE_SKILL);
    chance = floorf(chance) * 0.04f; // defense skill is treated as an integer on retail

    return chance;
}

float Player::getDodgeChance()
{
    const float crit_to_dodge[MAX_PLAYER_CLASSES] =
    {
        0.0f, // empty
        1.1f, // Warrior
        1.0f, // Paladin
        1.6f, // Hunter
        2.0f, // Rogue
        1.0f, // Priest
        1.0f, // Death Knight ?
        1.0f, // Shaman
        1.0f, // Mage
        1.0f, // Warlock
        1.0f, // Monk
        1.7f, // Druid
        1.5f, // Demon Hunter
        1.0f // Evoker
    };

    uint32_t playerClass = getClass();
    float chance = 0.0f;
    uint32_t level = getLevel();

    if (level > worldConfig.player.playerGeneratedInformationByLevelCap)
        level = worldConfig.player.playerGeneratedInformationByLevelCap;

    uint32_t agi = getStat(STAT_AGILITY);

    // 5.x+: the base table has a row per level and the agility value is a divisor, before a row per class and a multiplier
    const bool critTablesPerLevel = WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop);

    auto baseCrit = sGtChanceToMeleeCritBaseStore.lookupEntry(critTablesPerLevel ? level - 1 + (playerClass - 1) * 100 : playerClass - 1);
    if (critTablesPerLevel && baseCrit == nullptr)
        baseCrit = sGtChanceToMeleeCritBaseStore.lookupEntry(WoW::getExpansionMaxLevel(WoW::getServerExpansion()) - 1 + (playerClass - 1) * 100);

    auto critPerAgi = sGtChanceToMeleeCritStore.lookupEntry(level - 1 + (playerClass - 1) * 100);
    if (critPerAgi == nullptr)
        critPerAgi = sGtChanceToMeleeCritStore.lookupEntry(WoW::getExpansionMaxLevel(WoW::getServerExpansion()) - 1 + (playerClass - 1) * 100);

    const float baseCritVal = baseCrit ? baseCrit->val : 0.0f;
    const float critPerAgiVal = critPerAgi ? critPerAgi->val : 0.0f;

    // Base dodge + dodge from agility
    float tmp = 0.0f;
    if (critTablesPerLevel)
    {
        tmp = 100.0f * baseCritVal;
        if (critPerAgiVal != 0.0f)
            tmp += agi / critPerAgiVal;
    }
    else
    {
        tmp = 100.0f * (baseCritVal + agi * critPerAgiVal);
    }
    tmp *= crit_to_dodge[playerClass];
    chance += tmp;

    chance += calcRating(CR_DODGE);
    chance += getDodgeFromSpell();

    return std::max(chance, 0.0f); // Make sure we don't have a negative chance
}

float Player::getBlockChance()
{
    float chance = BASE_BLOCK_CHANCE;
    chance += calcRating(CR_BLOCK);
    chance += getBlockFromSpell();

    return std::max(chance, 0.0f); // Make sure we don't have a negative chance
}

float Player::getParryChance()
{
    float chance = BASE_PARRY_CHANCE;
    chance += calcRating(CR_PARRY);
    chance += getParryFromSpell();

    return std::max(chance, 0.0f); // Make sure we don't have a negative chance
}

void Player::updateChances()
{
    uint32_t playerClass = getClass();
    uint32_t playerLevel = (getLevel() > WoW::getExpansionMaxLevel(WoW::getServerExpansion())) ? WoW::getExpansionMaxLevel(WoW::getServerExpansion()) : getLevel();

    float tmp = 0;
    float defence_contribution = 0;

    // Avoidance from defense skill
    defence_contribution = getDefenseChance(playerLevel);

    // Dodge
    tmp = getDodgeChance();
    tmp += defence_contribution;
    tmp = std::min(std::max(tmp, 0.0f), 95.0f);
    setDodgePercentage(tmp);

    // Block
    Item* it = this->getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);
    if (it != nullptr && it->getItemProperties()->InventoryType == INVTYPE_SHIELD)
    {
        tmp = getBlockChance();
        tmp += defence_contribution;
        tmp = std::min(std::max(tmp, 0.0f), 95.0f);
    }
    else
    {
        tmp = 0.0f;
    }

    setBlockPercentage(tmp);

    // Parry (can only parry with something in main hand)
    it = this->getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND);
    if (it != nullptr)
    {
        tmp = getParryChance();
        tmp += defence_contribution;
        tmp = std::min(std::max(tmp, 0.0f), 95.0f);
    }
    else
    {
        tmp = 0.0f;
    }

    setParryPercentage(tmp);

    // Critical
    // 5.x+: the base tables have a row per level and the stat value is a divisor, before a row per class and a multiplier
    const bool critTablesPerLevel = WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop);

    auto baseCrit = sGtChanceToMeleeCritBaseStore.lookupEntry(critTablesPerLevel ? playerLevel - 1 + (playerClass - 1) * 100 : playerClass - 1);
    if (critTablesPerLevel && baseCrit == nullptr)
        baseCrit = sGtChanceToMeleeCritBaseStore.lookupEntry(WoW::getExpansionMaxLevel(WoW::getServerExpansion()) - 1 + (playerClass - 1) * 100);

    auto CritPerAgi = sGtChanceToMeleeCritStore.lookupEntry(playerLevel - 1 + (playerClass - 1) * 100);
    if (CritPerAgi == nullptr)
        CritPerAgi = sGtChanceToMeleeCritStore.lookupEntry(WoW::getExpansionMaxLevel(WoW::getServerExpansion()) - 1 + (playerClass - 1) * 100);

    if (critTablesPerLevel)
    {
        tmp = 100 * (baseCrit ? baseCrit->val : 0.0f);
        if (CritPerAgi != nullptr && CritPerAgi->val != 0.0f)
            tmp += getStat(STAT_AGILITY) / CritPerAgi->val;
    }
    else
    {
        tmp = 100 * ((baseCrit ? baseCrit->val : 0.0f) + getStat(STAT_AGILITY) * (CritPerAgi ? CritPerAgi->val : 0.0f));
    }

    float melee_bonus = 0;
    float ranged_bonus = 0;

    if (m_toCritChance.size() > 0)
    {
        Item* tItemMelee = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND);
        Item* tItemRanged = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_RANGED);

        //-1 = any weapon
        for (std::map< uint32_t, WeaponModifier >::iterator itr = m_toCritChance.begin(); itr != m_toCritChance.end(); ++itr)
        {
            if (itr->second.wclass == (uint32_t)-1 || (tItemMelee != nullptr && (1 << tItemMelee->getItemProperties()->SubClass & itr->second.subclass)))
                melee_bonus += itr->second.value;

            if (itr->second.wclass == (uint32_t)-1 || (tItemRanged != nullptr && (1 << tItemRanged->getItemProperties()->SubClass & itr->second.subclass)))
                ranged_bonus += itr->second.value;
        }
    }

    float cr = tmp + calcRating(CR_CRIT_MELEE) + melee_bonus;
    setMeleeCritPercentage(std::min(cr, 95.0f));

    float rcr = tmp + calcRating(CR_CRIT_RANGED) + ranged_bonus;
    setRangedCritPercentage(std::min(rcr, 95.0f));

    auto SpellCritBase = sGtChanceToSpellCritBaseStore.lookupEntry(critTablesPerLevel ? playerLevel - 1 + (playerClass - 1) * 100 : playerClass - 1);
    if (critTablesPerLevel && SpellCritBase == nullptr)
        SpellCritBase = sGtChanceToSpellCritBaseStore.lookupEntry(WoW::getExpansionMaxLevel(WoW::getServerExpansion()) - 1 + (playerClass - 1) * 100);

    auto SpellCritPerInt = sGtChanceToSpellCritStore.lookupEntry(playerLevel - 1 + (playerClass - 1) * 100);
    if (SpellCritPerInt == nullptr)
        SpellCritPerInt = sGtChanceToSpellCritStore.lookupEntry(WoW::getExpansionMaxLevel(WoW::getServerExpansion()) - 1 + (playerClass - 1) * 100);

    float spellCritFromStats = 0.0f;
    if (critTablesPerLevel)
    {
        spellCritFromStats = 100 * (SpellCritBase ? SpellCritBase->val : 0.0f);
        if (SpellCritPerInt != nullptr && SpellCritPerInt->val != 0.0f)
            spellCritFromStats += getStat(STAT_INTELLECT) / SpellCritPerInt->val;
    }
    else
    {
        spellCritFromStats = 100 * ((SpellCritBase ? SpellCritBase->val : 0.0f) + getStat(STAT_INTELLECT) * (SpellCritPerInt ? SpellCritPerInt->val : 0.0f));
    }

    m_spellCritPercentage = spellCritFromStats +
        this->getSpellCritFromSpell() +
        this->calcRating(CR_CRIT_SPELL);

    updateChanceFields();
}

void Player::updateChanceFields()
{
    // Field does not exist in classic
    if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        return;

    for (uint8_t school = SCHOOL_NORMAL; school < TOTAL_SPELL_SCHOOLS; ++school)
    {
        const uint8_t schoolMask = 1 << school;
        const auto spellCritSchool = getTotalFloatDamageForAuraEffectByMiscValueSchoolMask(SPELL_AURA_MOD_SPELL_CRIT_CHANCE_SCHOOL, schoolMask);
        setSpellCritPercentage(school, m_spellCritPercentage + spellCritSchool);
    }
}

void Player::updateAttackSpeed()
{
    uint32_t speed = 2000;

    if (getShapeShiftForm() == FORM_CAT)
        speed = 1000;
    else if (getShapeShiftForm() == FORM_BEAR || getShapeShiftForm() == FORM_DIREBEAR)
        speed = 2500;
    else if (!m_isDisarmed)
        if (const auto* itemWeapon = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND))
            speed = itemWeapon->getItemProperties()->Delay;

    setBaseAttackTime(MELEE, static_cast<uint32_t>(static_cast<float>(speed) / (getAttackSpeedModifier(MELEE) * (1.0f + calcRating(CR_HASTE_MELEE) / 100.0f))));

    const auto* offhandWeapon = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);
    if (offhandWeapon && offhandWeapon->getItemProperties()->Class == ITEM_CLASS_WEAPON)
    {
        speed = offhandWeapon->getItemProperties()->Delay;
        setBaseAttackTime(OFFHAND, static_cast<uint32_t>(static_cast<float>(speed) / (getAttackSpeedModifier(OFFHAND) * (1.0f + calcRating(CR_HASTE_MELEE) / 100.0f))));
    }

    if (const auto* rangedWeapon = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_RANGED))
    {
        speed = rangedWeapon->getItemProperties()->Delay;
        setBaseAttackTime(RANGED, static_cast<uint32_t>(static_cast<float>(speed) / (getAttackSpeedModifier(RANGED) * (1.0f + calcRating(CR_HASTE_RANGED) / 100.0f))));
    }
}

void Player::updateStats()
{
    updateAttackSpeed();

    // Formulas from wowwiki
    int32_t attackPower = 0;
    int32_t rangedAttackPower = 0;

    uint32_t str = getStat(STAT_STRENGTH);
    uint32_t agi = getStat(STAT_AGILITY);
    uint32_t lev = getLevel();

    // Attack power
    uint32_t playerClass = getClass();
    switch (playerClass)
    {
        case DRUID:
            //(Strength x 2) - 20
            attackPower = str * 2 - 20;
            //Agility - 10
            rangedAttackPower = agi - 10;

            if (getShapeShiftForm() == FORM_MOONKIN)
            {
                //(Strength x 2) + (Character Level x 1.5) - 20
                attackPower += Util::float2int32(static_cast<float>(lev) * 1.5f);
            }
            if (getShapeShiftForm() == FORM_CAT)
            {
                //(Strength x 2) + Agility + (Character Level x 2) - 20
                attackPower += agi + (lev * 2);
            }
            if (getShapeShiftForm() == FORM_BEAR || getShapeShiftForm() == FORM_DIREBEAR)
            {
                //(Strength x 2) + (Character Level x 3) - 20
                attackPower += (lev * 3);
            }
            break;

        case ROGUE:
            //Strength + Agility + (Character Level x 2) - 20
            attackPower = str + agi + (lev * 2) - 20;
            //Character Level + Agility - 10
            rangedAttackPower = lev + agi - 10;

            break;

        case HUNTER:
            //Strength + Agility + (Character Level x 2) - 20
            attackPower = str + agi + (lev * 2) - 20;
            //(Character Level x 2) + Agility - 10
            rangedAttackPower = (lev * 2) + agi - 10;

            break;

        case SHAMAN:
            //(Strength) + (Agility) + (Character Level x 2) - 20
            attackPower = str + agi + (lev * 2) - 20;
            //Agility - 10
            rangedAttackPower = agi - 10;

            break;

        case PALADIN:
            //(Strength x 2) + (Character Level x 3) - 20
            attackPower = (str * 2) + (lev * 3) - 20;
            //Agility - 10
            rangedAttackPower = agi - 10;

            break;

        case WARRIOR:
        case DEATHKNIGHT:
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
            {
                //(Strength x 2) + (Character Level x 3) - 20
                attackPower = (str * 2) + (lev * 3) - 20;
                //Character Level + Agility - 10
                rangedAttackPower = lev + agi - 10;

                break;
            }
            [[fallthrough]];
        default:    //mage,priest,warlock
            attackPower = agi - 10;
    }

    /* modifiers */
    rangedAttackPower += m_rapModPct * getStat(STAT_INTELLECT) / 100;

    if (rangedAttackPower < 0)
        rangedAttackPower = 0;

    if (attackPower < 0)
        attackPower = 0;

    setAttackPower(attackPower);
    setRangedAttackPower(rangedAttackPower);

    uint32_t hp = getBaseHealth();
    uint32_t oldmaxhp = getMaxHealth();

    uint32_t res = hp;
    // The formula follows the player_classlevelstats rows the server loads, not the client engine: a Forever server loads
    // the Vanilla rows (base health and mana without stamina and intellect) but runs on the 12.x engine
    const bool statsWithoutBase = WoW::getConfigLastInheritedExpansion() >= static_cast<uint32_t>(WoW::Expansion::_Legion);
    if (statsWithoutBase)
    {
        const auto* levelInfo = sObjectMgr.getLevelInfo(this->getRace(), this->getClass(), lev);
        int32_t stat_bonus = getPosStat(STAT_STAMINA) - getNegStat(STAT_STAMINA);
        if (stat_bonus < 0)
            stat_bonus = 0; // Avoid of having negative health

        // The clients since 7.x have no base health of their own: the health is the stamina times the health per stamina
        // point of the level (a game table of the client). The class rows carry the class stamina times that value as base
        // health, so the stamina from items and spells (stat_bonus, the base stamina is not part of it) adds health in
        // that ratio; the mana is the class base alone, intellect gives none.
        const uint32_t baseStamina = levelInfo != nullptr ? levelInfo->Stat[2] : 0;
        if (baseStamina > 0)
            res += static_cast<uint32_t>(static_cast<uint64_t>(hp) * stat_bonus / baseStamina);
        res += m_healthFromSpell + m_healthFromItems;
    }
    else
    {
        // the class base health has no stamina: the first 20 points give one health each, every further point ten
        const int32_t stamina = static_cast<int32_t>(getStat(STAT_STAMINA));
        const int32_t baseStamina = std::min(stamina, 20);
        res = hp + baseStamina + (stamina - baseStamina) * 10 + m_healthFromSpell + m_healthFromItems;

        if (res < hp)
            res = hp;
    }

    if (worldConfig.limit.isLimitSystemEnabled && (worldConfig.limit.maxHealthCap > 0) && (res > worldConfig.limit.maxHealthCap) && !getSession()->hasPermissions())   //hacker?
    {
        const auto message = fmt::format("Has over {} health {}.",worldConfig.limit.maxHealthCap, res);
        sCheatLog.writefromsession(getSession(), "{}", message);

        if (worldConfig.limit.broadcastMessageToGmOnExceeding)
            sendReportToGmMessage(getName(), message);

        if (worldConfig.limit.disconnectPlayerForExceedingLimits)
            getSession()->Disconnect();
        else // no disconnect, set it to the cap instead
            res = worldConfig.limit.maxHealthCap;
    }
    setMaxHealth(res);

    if (getHealth() > res)
    {
        setHealth(res);
    }
    else if (playerClass == DRUID && (getShapeShiftForm() == FORM_BEAR || getShapeShiftForm() == FORM_DIREBEAR))
    {
        res = getMaxHealth() * getHealth() / oldmaxhp;
        setHealth(res);
    }

    if (playerClass != WARRIOR && playerClass != ROGUE && playerClass != DEATHKNIGHT)
    {
        // MP
        uint32_t mana = getBaseMana();
        if (statsWithoutBase)
        {
            res = mana + m_manaFromSpell + m_manaFromItems;
        }
        else
        {
            // the class base mana has no intellect: the first 20 points give one mana each, every further point fifteen
            const int32_t intellect = static_cast<int32_t>(getStat(STAT_INTELLECT));
            const int32_t baseIntellect = std::min(intellect, 20);
            res = mana + baseIntellect + (intellect - baseIntellect) * 15 + m_manaFromSpell + m_manaFromItems;
        }
        if (res < mana)
            res = mana;

        if (worldConfig.limit.isLimitSystemEnabled && (worldConfig.limit.maxManaCap > 0) && (res > worldConfig.limit.maxManaCap) && !getSession()->hasPermissions())   //hacker?
        {
            const auto message = fmt::format("Has over {} mana ({}).", worldConfig.limit.maxManaCap, res);
            sCheatLog.writefromsession(getSession(), "{}", message);

            if (worldConfig.limit.broadcastMessageToGmOnExceeding)
                sendReportToGmMessage(getName(), message);

            if (worldConfig.limit.disconnectPlayerForExceedingLimits)
                getSession()->Disconnect();
            else // no disconnect, set it to the cap instead
                res = worldConfig.limit.maxManaCap;
        }
        setMaxPower(POWER_TYPE_MANA, res);

        if (getPower(POWER_TYPE_MANA) > res)
            setPower(POWER_TYPE_MANA, res);

        updateManaRegeneration();
    }

    // Spell haste rating
    float haste = 1.0f + calcRating(CR_HASTE_SPELL) / 100.0f;
    if (haste != m_spellHasteRatingBonus)
    {
        float value = getModCastSpeed() * m_spellHasteRatingBonus / haste; // remove previous mod and apply current

        setModCastSpeed(value);
        m_spellHasteRatingBonus = haste; // keep value for next run
    }

    // Shield Block
    Item* itemShield = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);
    if (itemShield != nullptr && itemShield->getItemProperties()->InventoryType == INVTYPE_SHIELD)
    {
        float block_multiplier = (100.0f + m_modBlockAbsorbValue) / 100.0f;
        block_multiplier = std::max(block_multiplier, 1.0f);

        int32_t blockable_damage = Util::float2int32((itemShield->getItemProperties()->Block + m_modBlockValueFromSpells + getCombatRating(CR_BLOCK) + (str / 2.0f) - 1.0f) * block_multiplier);
        setShieldBlock(blockable_damage);
    }
    else
    {
        setShieldBlock(0);
    }

    // Dynamic aura application, auras 212, 268
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        for (const auto& aurEff : getAuraEffectList(SPELL_AURA_MOD_ATTACK_POWER_BY_STAT_PCT))
            aurEff->getAura()->updateModifiers();
    }
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        for (const auto& aurEff : getAuraEffectList(SPELL_AURA_MOD_RANGED_ATTACK_POWER_BY_STAT_PCT))
            aurEff->getAura()->updateModifiers();

        updateChances();
    }

    calculateDamage();
}

void Player::onRemoveInRangeObject(Object* object)
{
    if (object == nullptr)
        return;

    // Visibility cache / out-of-range packet handling is now owned by
    // WorldMap::applyQueuedVisibilityHidden(). This hook keeps the old non-container
    // side effects only.
    Unit::onRemoveInRangeObject(object);

    if (object->getGuid() == getCharmGuid())
    {
        Unit* unit = getWorldMapUnit(getCharmGuid());
        if (!unit)
            return;

        unPossess();

        if (isCastingSpell())
            interruptSpell();

        setCharmGuid(0);
    }
}

void Player::eventCannibalize(uint32_t amount)
{
    if (getChannelSpellId() != 20577)
    {
        sEventMgr.RemoveEvents(this, EVENT_CANNIBALIZE);
        m_cannibalize = false;
        m_cannibalizeCount = 0;
        return;
    }

    uint32_t amt = (getMaxHealth() * amount) / 100;

    uint32_t newHealth = getHealth() + amt;
    if (newHealth <= getMaxHealth())
        setHealth(newHealth);
    else
        setHealth(getMaxHealth());

    m_cannibalizeCount++;
    if (m_cannibalizeCount == 5)
        setEmoteState(EMOTE_ONESHOT_NONE);

    sendPeriodicAuraLog(GetNewGUID(), GetNewGUID(), sSpellMgr.getSpellInfo(20577), amt, 0, 0, 0, SPELL_AURA_PERIODIC_HEAL_PCT, false);
}

void Player::calcResistance(uint8_t type)
{
    if (type < 7)
    {
        int32_t pos = (m_baseResistance[type] * m_baseResistanceModPctPos[type]) / 100;
        int32_t neg = (m_baseResistance[type] * m_baseResistanceModPctNeg[type]) / 100;

        pos += m_flatResistanceModifierPos[type];
        neg += m_flatResistanceModifierNeg[type];
        int32_t res = m_baseResistance[type] + pos - neg;

        if (type == 0)
            res += getStat(STAT_AGILITY) * 2; //fix armor from agi

        if (res < 0)
            res = 0;

        pos += (res * m_resistanceModPctPos[type]) / 100;
        neg += (res * m_resistanceModPctNeg[type]) / 100;
        res = pos - neg + m_baseResistance[type];

        if (type == 0)
            res += getStat(STAT_AGILITY) * 2; //fix armor from agi

        // Dynamic aura 285 application, removing bonus
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        {
            for (const auto& aurEff : getAuraEffectList(SPELL_AURA_MOD_ATTACK_POWER_OF_ARMOR))
            {
                auto modifiableAurEff = aurEff->getAura()->getModifiableAuraEffect(aurEff->getEffectIndex());
                aurEff->getAura()->SpellAuraModAttackPowerOfArmor(modifiableAurEff, false);
            }
        }

        if (res < 0)
            res = 1;

        if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        {
            setResistanceBuffModPositive(type, pos);
            setResistanceBuffModNegative(type, -neg);
        }
        setResistance(type, res > 0 ? res : 0);

        if (auto* const pet = getPet())
            pet->CalcResistance(type);  //Re-calculate pet's too.

        // Dynamic aura 285 application, adding bonus
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        {
            for (const auto& aurEff : getAuraEffectList(SPELL_AURA_MOD_ATTACK_POWER_OF_ARMOR))
            {
                auto modifiableAurEff = aurEff->getAura()->getModifiableAuraEffect(aurEff->getEffectIndex());
                aurEff->getAura()->SpellAuraModAttackPowerOfArmor(modifiableAurEff, true);
            }
        }
    }
}

void Player::calcStat(uint8_t type)
{
    if (type < 5)
    {
        int32_t pos = (int32_t)m_baseStats[type] * (int32_t)m_statModPctPos[type] / 100 + (int32_t)m_flatStatModPos[type];
        int32_t neg = (int32_t)m_baseStats[type] * (int32_t)m_statModPctNeg[type] / 100 + (int32_t)m_flatStatModNeg[type];
        int32_t res = pos + (int32_t)m_baseStats[type] - neg;
        if (res <= 0)
            res = 1;

        pos += (res * (int32_t)this->m_totalStatModPctPos[type]) / 100;
        neg += (res * (int32_t)this->m_totalStatModPctNeg[type]) / 100;
        res = pos + m_baseStats[type] - neg;
        if (res <= 0)
            res = 1;

        setPosStat(type, pos);

        if (neg < 0)
            setNegStat(type, -neg);
        else
            setNegStat(type, neg);

        setStat(type, res);
        if (type == STAT_AGILITY)
            calcResistance(0);

        if (type == STAT_STAMINA || type == STAT_INTELLECT)
        {
            if (auto* const pet = getPet())
                pet->CalcStat(type);  //Re-calculate pet's too
        }
    }
}

void Player::regenerateHealth(bool inCombat)
{
    const auto currentHealth = getHealth();
    if (currentHealth == 0)
        return;

    const auto maxHealth = getMaxHealth();
    if (currentHealth >= maxHealth)
        return;

    float_t amt = 0.0f;

    // While polymorphed health is regenerated rapidly
    // Exact value is yet unknown but it's roughly 10% of health per sec
    if (hasUnitStateFlag(UNIT_STATE_POLYMORPHED))
        amt = getMaxHealth() * 0.10f;
    else
        amt = calculateHealthRegenerationValue(inCombat);

    modHealth(static_cast<int32_t>(std::ceil(amt)));
}

void Player::leaveCurrentWorldMapForTransfer()
{
    if (!IsInWorld())
        return;

    WorldMap* oldMap = getWorldMap();
    if (!oldMap)
        return;

    // WorldMap::onPlayerLeave is the one map-side detach path. The Player
    // object itself remains alive and is reused when WORLDPORT_ACK attaches it
    // to the destination map.
    oldMap->onPlayerLeave(this);

    // Between maps the session belongs to the global updater so it can process
    // WORLDPORT_ACK. The update guard in WorldSession prevents overlap with the
    // currently unwinding map-owned Update() call.
    if (m_session)
    {
        m_session->SetGlobalUpdateOwner();
        sWorld.addGlobalSession(m_session);
    }
}

void Player::_Relocate(uint32_t mapid, const LocationVector& v, bool sendpending, bool force_new_world, uint32_t instance_id)
{
    const bool sameWorld =
        mapid == m_mapId &&
        (!instance_id || instance_id == static_cast<uint32_t>(m_instanceId));

    if (sameWorld && !force_new_world)
    {
        // Same-map teleports have no worldport ACK, so clear the transfer state here.
        sendTeleportAckPacket(v);
        m_sentTeleportPosition = v;
        SetPosition(v);
        sendTeleportPacket(v);
        m_zAxisPosition = 0.0f;
        setTransferStatus(TRANSFER_NONE);
        return;
    }

    dismount(false);

    if (sendpending)
    {
        SmsgTransferPending managedPacket(mapid);
        getSession()->sendManagedPacket(managedPacket);
    }

    leaveCurrentWorldMapForTransfer();

    resetMovementStateForTeleport();

    SetMapId(mapid);
    SetInstanceID(instance_id);

    SmsgNewWorld managedPacket(mapid, v);
    getSession()->sendManagedPacket(managedPacket);

    setTransferStatus(TRANSFER_PENDING);
    m_sentTeleportPosition = v;
    SetPosition(v);
    m_zAxisPosition = 0.0f;
}

void Player::addItemsToWorld()
{
    if (m_WorldMap == nullptr)
        return;

    for (uint8_t slotIndex = 0; slotIndex < CURRENCYTOKEN_SLOT_END; ++slotIndex)
    {
        if (auto* const inventoryItem = getItemInterface()->GetInventoryItem(slotIndex))
        {
            inventoryItem->registerToWorld(*m_WorldMap);

            if (slotIndex < INVENTORY_SLOT_BAG_END) // Only equipment slots get mods
                applyItemMods(inventoryItem, slotIndex, true, false, true);

            if (slotIndex >= CURRENCYTOKEN_SLOT_START)
                updateKnownCurrencies(inventoryItem->getEntry(), true);

            if (inventoryItem->isContainer() && getItemInterface()->IsBagSlot(slotIndex))
            {
                const auto containerSlots = inventoryItem->getItemProperties()->ContainerSlots;
                for (uint32_t containerSlot = 0; containerSlot < containerSlots; ++containerSlot)
                {
                    if (auto* const item = static_cast<Container*>(inventoryItem)->getItem(static_cast<int16_t>(containerSlot)))
                        item->registerToWorld(*m_WorldMap);
                }
            }
        }
    }

    updateStats();
}

void Player::removeItemsFromWorld()
{
    for (uint8_t slotIndex = 0; slotIndex < CURRENCYTOKEN_SLOT_END; ++slotIndex)
    {
        if (Item* inventoryItem = getItemInterface()->GetInventoryItem((int8_t)slotIndex))
        {
            if (inventoryItem->IsInWorld())
            {
                if (slotIndex < INVENTORY_SLOT_BAG_END)
                    applyItemMods(inventoryItem, static_cast<int16_t>(slotIndex), false, false, true);

                inventoryItem->removeFromWorld();
            }

            if (inventoryItem->isContainer() && getItemInterface()->IsBagSlot(static_cast<int16_t>(slotIndex)))
            {
                for (uint32_t containerSlot = 0; containerSlot < inventoryItem->getItemProperties()->ContainerSlots; ++containerSlot)
                {
                    Item* item = (static_cast<Container*>(inventoryItem))->getItem(static_cast<int16_t>(containerSlot));
                    if (item && item->IsInWorld())
                        item->removeFromWorld();
                }
            }
        }
    }

    updateStats();
}

void Player::clearCooldownsOnLine(uint32_t skillLine, uint32_t calledFrom)
{
    for (const auto& spellId : m_spellSet)
    {
        if (spellId == calledFrom)
            continue;

        const auto spellSkillRange = sSpellMgr.getSkillEntryRangeForSpell(spellId);
        for (const auto& [_, skill_line_ability] : spellSkillRange)
        {
            if (skill_line_ability->skilline == skillLine)
                clearCooldownForSpell(spellId);
        }
    }
}

void Player::sendMirrorTimer(MirrorTimerTypes mirrorType, uint32_t current, uint32_t max, int32_t regen)
{
    if (static_cast<int>(max) == -1)
    {
        if (static_cast<int>(current) != -1)
            sendStopMirrorTimerPacket(mirrorType);

        return;
    }

    SmsgStartMirrorTimer managedPacket(mirrorType, current, max, regen);
    getSession()->sendManagedPacket(managedPacket);
}

float Player::calcRating(PlayerCombatRating index)
{
    uint32_t level = getLevel();
    if (level > 100)
        level = 100;

    uint32_t rating = getCombatRating(index);

    WDB::Structures::GtCombatRatingsEntry const* combatRatingsEntry = sGtCombatRatingsStore.lookupEntry(index * 100 + level - 1);
    if (combatRatingsEntry == nullptr || combatRatingsEntry->val == 0.0f)
        return float(rating);

    return (rating / combatRatingsEntry->val);
}

void Player::buildFlagUpdateForNonGroupSet(uint32_t index, uint32_t flag)
{
    for (const auto& inRangeObject : getInRangeObjectsSet())
    {
        if (inRangeObject && inRangeObject->isPlayer())
        {
            auto group = static_cast<Player*>(inRangeObject)->getGroup();
            if (!group && group != getGroup())
            {
                BuildFieldUpdatePacket(static_cast<Player*>(inRangeObject), index, flag);
            }
        }
    }
}

void Player::completeLoading()
{
    setGuildAndGroupInfo();

    SpellCastTargets targets(getGuid());

    if (getClass() == WARRIOR)
        castSpell(this, sSpellMgr.getSpellInfo(2457), true);

    for (const auto& spellId : m_spellSet)
    {
        const auto spellInfo = sSpellMgr.getSpellInfo(spellId);

        if (spellInfo != nullptr && spellInfo->isPassive())
        {
            Spell* newSpell = sSpellMgr.newSpell(this, spellInfo, true, nullptr);
            newSpell->prepare(&targets);
        }
    }

    for (auto& loginaura : m_loginAuras)
    {
        if (SpellInfo const* sp = sSpellMgr.getSpellInfo(loginaura.id))
        {
            auto aura = sSpellMgr.newAura(sp, loginaura.dur, this, this, false);
            for (uint8_t x = 0; x < 3; x++)
            {
                if (sp->getEffect(x) == SPELL_EFFECT_APPLY_AURA)
                {
                    aura->addAuraEffect(static_cast<AuraEffect>(sp->getEffectApplyAuraName(x)), sp->getEffectBasePoints(x) + 1, sp->getEffectMiscValue(x), 1.0f, false, x);
                }
            }

            if (sp->getProcCharges() > 0 && loginaura.charges > 0)
                aura->setCharges(static_cast<uint16_t>(loginaura.charges), false);

            this->addAura(std::move(aura));
        }
    }

    if (getHealth() <= 0 && !hasPlayerFlags(PLAYER_FLAG_DEATH_WORLD_ENABLE))
    {
        setDeathState(CORPSE);
    }
    else if (hasPlayerFlags(PLAYER_FLAG_DEATH_WORLD_ENABLE))
    {
        // A persistent corpse can live in another (or currently unloaded) instance.
        // Do not use the current WorldMap registry to decide whether this ghost
        // already released spirit; otherwise login would send an existing ghost
        // back to the graveyard and overwrite its saved ghost position.
        if (hasCorpseData())
            setDeathState(CORPSE);
        else if (const auto corpse = (m_WorldMap ? m_WorldMap->getRegistry().getCorpseByOwner(getGuidLow()) : nullptr))
            setDeathState(CORPSE);
        else
            sEventMgr.AddEvent(this, &Player::repopAtGraveyard, GetPositionX(), GetPositionY(), GetPositionZ(), GetMapId(), EVENT_PLAYER_CHECKFORCHEATS, 1000, 1, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
    }

    // A normal character login does not run onWorldPortAck(). If a released
    // ghost was saved inside the instance that contains its corpse, complete
    // the same automatic resurrection here that a portal worldport would do.
    // CorpseData is map-based on purpose; the concrete instance is resolved by
    // the normal player/group InstanceSave logic.
    if (isDead() && hasCorpseData() && m_WorldMap &&
        m_WorldMap->getBaseMap()->isInstanceableMap() &&
        getCorpseMapId() == m_WorldMap->getBaseMap()->getMapId())
    {
        resurrect();
    }

    if (isDead() && hasCorpseData())
    {
        if (const auto corpse = (m_WorldMap ? m_WorldMap->getRegistry().getCorpseByOwner(getGuidLow()) : nullptr))
            corpse->resetDeathClock();

        SmsgCorpseReclaimDelay managedPacket(CORPSE_RECLAIM_TIME_MS);
        getSession()->sendManagedPacket(managedPacket);
    }

    // useless logon spell
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        if (const auto logonSpellInfo = sSpellMgr.getSpellInfo(836))
        {
            if (auto logonspell = sSpellMgr.newSpell(this, logonSpellInfo, false, nullptr))
                logonspell->prepare(&targets);
        }
    }

    if (isBanned())
    {
        kickFromServer(10000);
        broadcastMessage(getSession()->localizedWorldSrv(ServerString::SS_NOT_ALLOWED_TO_PLAY));
        broadcastMessage(fmt::runtime(getSession()->localizedWorldSrv(ServerString::SS_BANNED_FOR_TIME)), getBanReason());
    }

    if (m_playerInfo->m_Group)
    {
        sEventMgr.AddEvent(this, &Player::eventGroupFullUpdate, EVENT_UNK, 100, 1, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
    }

    if (m_sendOnlyRaidgroup)
    {
        sendRaidGroupOnly(0xFFFFFFFF, 0);
        m_sendOnlyRaidgroup = false;
    }

    // add glyphs
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        for (uint8_t j = 0; j < getGlyphsCount(); ++j)
        {
            auto glyph_properties = sGlyphPropertiesStore.lookupEntry(m_specs[m_talentActiveSpec].getGlyph(j));
            if (glyph_properties == nullptr)
                continue;

            castSpell(this, glyph_properties->SpellID, true);
        }

        //sEventMgr.AddEvent(this,&Player::SendAllAchievementData,EVENT_SEND_ACHIEVEMNTS_TO_PLAYER,ACHIEVEMENT_SEND_DELAY,1,0);
        sEventMgr.AddEvent(static_cast<Unit*>(this), &Unit::sendPowerUpdate, true, EVENT_SEND_PACKET_TO_PLAYER_AFTER_LOGIN, LOGIN_CIENT_SEND_DELAY, 1, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
    }
}

void Player::modifyBonuses(uint32_t type, int32_t val, bool apply)
{
    // Added some updateXXXX calls so when an item modifies a stat they get updated
    // also since this is used by auras now it will handle it for those
    int32_t _val = val;
    if (!apply)
        val = -val;

    switch (type)
    {
        case ITEM_MOD_MANA:
        {
            modMaxPower(POWER_TYPE_MANA, val);
            m_manaFromItems += val;
        }
        break;
        case ITEM_MOD_HEALTH:
        {
            modMaxHealth(val);
            m_healthFromItems += val;
        }
        break;
        case ITEM_MOD_AGILITY:       // modify agility
        case ITEM_MOD_STRENGTH:      // modify strength
        case ITEM_MOD_INTELLECT:     // modify intellect
        case ITEM_MOD_SPIRIT:        // modify spirit
        case ITEM_MOD_STAMINA:       // modify stamina
        {
            uint8_t convert[] = { 1, 0, 3, 4, 2 };
            if (_val > 0)
                m_flatStatModPos[convert[type - 3]] += val;
            else
                m_flatStatModNeg[convert[type - 3]] -= val;
            calcStat(convert[type - 3]);
        }
        break;
        case ITEM_MOD_WEAPON_SKILL_RATING:
        {
            modCombatRating(CR_WEAPON_SKILL_RANGED, val);
            modCombatRating(CR_WEAPON_SKILL_MAINHAND, val); // melee main hand
            modCombatRating(CR_WEAPON_SKILL_OFFHAND, val); // melee off hand
        }
        break;
        case ITEM_MOD_DEFENSE_RATING:
        {
            modCombatRating(CR_DEFENSE_SKILL, val);
        }
        break;
        case ITEM_MOD_DODGE_RATING:
        {
            modCombatRating(CR_DODGE, val);
        }
        break;
        case ITEM_MOD_PARRY_RATING:
        {
            modCombatRating(CR_PARRY, val);
        }
        break;
        case ITEM_MOD_SHIELD_BLOCK_RATING:
        {
            modCombatRating(CR_BLOCK, val);
        }
        break;
        case ITEM_MOD_MELEE_HIT_RATING:
        {
            modCombatRating(CR_HIT_MELEE, val);
        }
        break;
        case ITEM_MOD_RANGED_HIT_RATING:
        {
            modCombatRating(CR_HIT_RANGED, val);
        }
        break;
        case ITEM_MOD_SPELL_HIT_RATING:
        {
            modCombatRating(CR_HIT_SPELL, val);
        }
        break;
        case ITEM_MOD_MELEE_CRITICAL_STRIKE_RATING:
        {
            modCombatRating(CR_CRIT_MELEE, val);
        }
        break;
        case ITEM_MOD_RANGED_CRITICAL_STRIKE_RATING:
        {
            modCombatRating(CR_CRIT_RANGED, val);
        }
        break;
        case ITEM_MOD_SPELL_CRITICAL_STRIKE_RATING:
        {
            modCombatRating(CR_CRIT_SPELL, val);
        }
        break;
        case ITEM_MOD_MELEE_HIT_AVOIDANCE_RATING:
        {
            modCombatRating(CR_HIT_TAKEN_MELEE, val);
        }
        break;
        case ITEM_MOD_RANGED_HIT_AVOIDANCE_RATING:
        {
            modCombatRating(CR_HIT_TAKEN_RANGED, val);
        }
        break;
        case ITEM_MOD_SPELL_HIT_AVOIDANCE_RATING:
        {
            modCombatRating(CR_HIT_TAKEN_SPELL, val);
        }
        break;
        case ITEM_MOD_MELEE_CRITICAL_AVOIDANCE_RATING:
        {
        } break;
        case ITEM_MOD_RANGED_CRITICAL_AVOIDANCE_RATING:
        {
        } break;
        case ITEM_MOD_SPELL_CRITICAL_AVOIDANCE_RATING:
        {
        } break;
        case ITEM_MOD_MELEE_HASTE_RATING:
        {
            modCombatRating(CR_HASTE_MELEE, val); // melee
        }
        break;
        case ITEM_MOD_RANGED_HASTE_RATING:
        {
            modCombatRating(CR_HASTE_RANGED, val); // ranged
        }
        break;
        case ITEM_MOD_SPELL_HASTE_RATING:
        {
            modCombatRating(CR_HASTE_SPELL, val); // spell
        }
        break;
        case ITEM_MOD_HIT_RATING:
        {
            modCombatRating(CR_HIT_MELEE, val); // melee
            modCombatRating(CR_HIT_RANGED, val); // ranged
            modCombatRating(CR_HIT_SPELL, val); // spell
        }
        break;
        case ITEM_MOD_CRITICAL_STRIKE_RATING:
        {
            modCombatRating(CR_CRIT_MELEE, val);  // melee
            modCombatRating(CR_CRIT_RANGED, val);  // ranged
            modCombatRating(CR_CRIT_SPELL, val);   // spell
        }
        break;
        case ITEM_MOD_HIT_AVOIDANCE_RATING: // this is guessed based on layout of other fields
        {
            modCombatRating(CR_HIT_TAKEN_MELEE, val); // melee
            modCombatRating(CR_HIT_TAKEN_RANGED, val); // ranged
            modCombatRating(CR_HIT_TAKEN_SPELL, val); // spell
        }
        break;
        case ITEM_MOD_CRITICAL_AVOIDANCE_RATING:
        {
        } break;
        case ITEM_MOD_EXPERTISE_RATING:
        {
            modCombatRating(CR_EXPERTISE, val);
        }
        break;
        case ITEM_MOD_RESILIENCE_RATING:
        {
            // 4.x+ knows the first two as resilience ratings, same indexes
            modCombatRating(CR_CRIT_TAKEN_MELEE, val); // melee
            modCombatRating(CR_CRIT_TAKEN_RANGED, val); // ranged
            modCombatRating(CR_CRIT_TAKEN_SPELL, val); // spell
        }
        break;
        case ITEM_MOD_HASTE_RATING:
        {
            modCombatRating(CR_HASTE_MELEE, val); // melee
            modCombatRating(CR_HASTE_RANGED, val); // ranged
            modCombatRating(CR_HASTE_SPELL, val); // spell
        }
        break;
        case ITEM_MOD_ATTACK_POWER:
        {
            modAttackPowerMods(val);
            modRangedAttackPowerMods(val);
        }
        break;
        case ITEM_MOD_RANGED_ATTACK_POWER:
        {
            modRangedAttackPowerMods(val);
        }
        break;
        case ITEM_MOD_FERAL_ATTACK_POWER:
        {
            modAttackPowerMods(val);
        }
        break;
        case ITEM_MOD_SPELL_HEALING_DONE:
        {
            // no item mod of 1.x
            if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
                break;

            for (uint8_t school = 1; school < TOTAL_SPELL_SCHOOLS; ++school)
            {
                m_healDoneMod[school] += val;
            }
            modModHealingDone(val);
        }
        break;
        case ITEM_MOD_SPELL_DAMAGE_DONE:
        {
            for (uint8_t school = 1; school < TOTAL_SPELL_SCHOOLS; ++school)
            {
                modModDamageDonePositive(school, val);
            }
        }
        break;
        case ITEM_MOD_MANA_REGENERATION:
        {
            m_manaFromItems += val;
        }
        break;
        case ITEM_MOD_ARMOR_PENETRATION_RATING:
        {
            // the rating came with 3.x
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                modCombatRating(CR_ARMOR_PENETRATION, val);
        }
        break;
        case ITEM_MOD_SPELL_POWER:
        {
            for (uint8_t school = 1; school < 7; ++school)
            {
                modModDamageDonePositive(school, val);
                m_healDoneMod[school] += val;
            }
            modModHealingDone(val);
        }
        break;
    }
}

void Player::saveAuras(std::stringstream& ss)
{
    ss << "'";
    uint32_t charges = 0;
    uint16_t prevX = 0;

    // save all auras why only just positive?
    //for (const auto& aur : getRemovableAuraRange())
    for (uint16_t x = AuraSlots::getRemovableSlotStart(); x < AuraSlots::getRemovableSlotEnd(); x++)
    {
        auto* const aur = getAuraWithAuraSlot(x);
        if (aur != nullptr && !aur->isTemporaryAura() && aur->getTimeLeft() > 3000)
        {
            for (uint8_t i = 0; i < 3; ++i)
                if (aur->getSpellInfo()->getEffect(i) == SPELL_EFFECT_APPLY_GROUP_AREA_AURA || aur->getSpellInfo()->getEffect(i) == SPELL_EFFECT_APPLY_RAID_AREA_AURA || aur->getSpellInfo()->getEffect(i) == SPELL_EFFECT_ADD_FARSIGHT)
                    continue;

            if (aur->getTriggeredBySpellId())
                continue; // these auras were gained due to some proc. We do not save these either to avoid exploits of not removing them

            // we are going to cast passive spells anyway on login so no need to save auras for them
            if (aur->isPassive() && !(aur->getSpellInfo()->getAttributesEx() & ATTRIBUTESEX_NO_INITIAL_AGGRO))
                continue;

            auto* const prevAura = getAuraWithAuraSlot(prevX);
            if (charges > 0 && aur->getSpellId() != prevAura->getSpellId())
            {
                ss << prevAura->getSpellId() << "," << prevAura->getTimeLeft() << "," << !prevAura->isNegative() << "," << charges << ",";
                charges = 0;
            }

            if (aur->getSpellInfo()->getProcCharges() == 0)
                ss << aur->getSpellId() << "," << aur->getTimeLeft() << "," << !aur->isNegative() << "," << uint32_t(0) << ",";
            else
                charges++;

            prevX = x;
        }
    }

    auto* const prevAura = getAuraWithAuraSlot(prevX);
    if (charges > 0 && prevAura)
        ss << prevAura->getSpellId() << "," << prevAura->getTimeLeft() << "," << !prevAura->isNegative() << "," << charges << ",";

    ss << "'";
}

void Player::calculateDamage()
{
    float rangeDamage;

    // Mainhand
    float attackPowerBonus = getCalculatedAttackPower() / 14000.0f;
    float deltaDone = (float)getModDamageDonePositive(SCHOOL_NORMAL) - (float)getModDamageDoneNegative(SCHOOL_NORMAL);

    if (isInFeralForm())
    {
        float damageMod = 1;
        for (std::map<uint32_t, WeaponModifier>::iterator i = m_damageDone.begin(); i != m_damageDone.end(); ++i)
        {
            if (i->second.wclass == (uint32_t)-1) // applying only "any weapon" modifiers
                damageMod += i->second.value;
        }

        uint32_t level = getLevel();
        float averageFeralDamage;
        uint32_t itemLeven; // the two hand weapon with dps equal to cat or bear dps

        uint8_t shapeShiftForm = getShapeShiftForm();
        if (shapeShiftForm == FORM_CAT)
        {
            if (level < 42)
                itemLeven = level - 1;
            else if (level < 46)
                itemLeven = level;
            else if (level < 49)
                itemLeven = 2 * level - 45;
            else if (level < 60)
                itemLeven = level + 4;
            else
                itemLeven = 64;

            // 3rd grade polinom for calculating blue two-handed weapon dps based on itemlevel
            if (itemLeven <= 28)
                averageFeralDamage = 1.563e-03f * itemLeven * itemLeven * itemLeven - 1.219e-01f * itemLeven * itemLeven + 3.802e+00f * itemLeven - 2.227e+01f;
            else if (itemLeven <= 41)
                averageFeralDamage = -3.817e-03f * itemLeven * itemLeven * itemLeven + 4.015e-01f * itemLeven * itemLeven - 1.289e+01f * itemLeven + 1.530e+02f;
            else
                averageFeralDamage = 1.829e-04f * itemLeven * itemLeven * itemLeven - 2.692e-02f * itemLeven * itemLeven + 2.086e+00f * itemLeven - 1.645e+01f;

            rangeDamage = averageFeralDamage * 0.79f + deltaDone + attackPowerBonus * 1000.0f;
            rangeDamage *= damageMod;
            setMinDamage(rangeDamage > 0 ? rangeDamage : 0);

            rangeDamage = averageFeralDamage * 1.21f + deltaDone + attackPowerBonus * 1000.0f;
            rangeDamage *= damageMod;
            setMaxDamage(rangeDamage > 0 ? rangeDamage : 0);
        }
        else // Bear or Dire Bear Form
        {
            if (shapeShiftForm == FORM_BEAR)
                itemLeven = level;
            else
                itemLeven = level + 5; // DIRE_BEAR dps is slightly better than bear dps

            if (itemLeven > 70)
                itemLeven = 70;

            // 3rd grade polinom for calculating green two-handed weapon dps based on itemlevel
            if (itemLeven <= 30)
                averageFeralDamage = 7.638e-05f * itemLeven * itemLeven * itemLeven + 1.874e-03f * itemLeven * itemLeven + 4.967e-01f * itemLeven + 1.906e+00f;
            else if (itemLeven <= 44)
                averageFeralDamage = -1.412e-03f * itemLeven * itemLeven * itemLeven + 1.870e-01f * itemLeven * itemLeven - 7.046e+00f * itemLeven + 1.018e+02f;
            else
                averageFeralDamage = 2.268e-04f * itemLeven * itemLeven * itemLeven - 3.704e-02f * itemLeven * itemLeven + 2.784e+00f * itemLeven - 3.616e+01f;

            averageFeralDamage *= 2.5f; // Bear Form attack speed

            rangeDamage = averageFeralDamage * 0.79f + deltaDone + attackPowerBonus * 2500.0f;
            rangeDamage *= damageMod;
            setMinDamage(rangeDamage > 0 ? rangeDamage : 0);

            rangeDamage = averageFeralDamage * 1.21f + deltaDone + attackPowerBonus * 2500.0f;
            rangeDamage *= damageMod;
            setMaxDamage(rangeDamage > 0 ? rangeDamage : 0);
        }

        return;
    }

    // no druid shapeShift
    uint32_t speed = 2000;
    Item* item = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND);

    if (item && !m_isDisarmed)
        speed = item->getItemProperties()->Delay;

    float bonus = attackPowerBonus * speed;
    float damageMod = 1;
    for (std::map<uint32_t, WeaponModifier>::iterator weaponMod = m_damageDone.begin(); weaponMod != m_damageDone.end(); ++weaponMod)
    {
        if ((weaponMod->second.wclass == (uint32_t)-1) || //any weapon
            (item && ((1 << item->getItemProperties()->SubClass) & weaponMod->second.subclass)))
            damageMod += weaponMod->second.value;
    }

    rangeDamage = m_baseDamage[0] + deltaDone + bonus;
    rangeDamage *= damageMod;
    setMinDamage(rangeDamage > 0 ? rangeDamage : 0);

    rangeDamage = m_baseDamage[1] + deltaDone + bonus;
    rangeDamage *= damageMod;
    setMaxDamage(rangeDamage > 0 ? rangeDamage : 0);

    uint32_t cr = 0;
    if (item)
    {
        if (this->m_wratings.size())
        {
            std::map<uint32_t, uint32_t>::iterator itr = m_wratings.find(item->getItemProperties()->SubClass);
            if (itr != m_wratings.end())
                cr = itr->second;
        }
    }
    //\todo investigate
    if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        setCombatRating(CR_WEAPON_SKILL_MAINHAND, cr);
    // Mainhand END

    // Offhand START
    cr = 0;
    item = this->getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);
    if (item)
    {
        if (!m_isDisarmed)
            speed = item->getItemProperties()->Delay;
        else
            speed = 2000;

        bonus = attackPowerBonus * speed;

        damageMod = 1;
        for (std::map<uint32_t, WeaponModifier>::iterator i = m_damageDone.begin(); i != m_damageDone.end(); ++i)
        {
            if ((i->second.wclass == (uint32_t)-1) || //any weapon
                (((1 << item->getItemProperties()->SubClass) & i->second.subclass))
                )
                damageMod += i->second.value;
        }

        rangeDamage = (m_baseOffhandDamage[0] + deltaDone + bonus) * m_offhandDmgMod;
        rangeDamage *= damageMod;
        setMinOffhandDamage(rangeDamage > 0 ? rangeDamage : 0);

        rangeDamage = (m_baseOffhandDamage[1] + deltaDone + bonus) * m_offhandDmgMod;
        rangeDamage *= damageMod;
        setMaxOffhandDamage(rangeDamage > 0 ? rangeDamage : 0);

        if (m_wratings.size())
        {
            std::map<uint32_t, uint32_t>::iterator itr = m_wratings.find(item->getItemProperties()->SubClass);
            if (itr != m_wratings.end())
                cr = itr->second;
        }
    }
    //\todo investigate
    if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        setCombatRating(CR_WEAPON_SKILL_OFFHAND, cr);
    // Offhand END
    // Ranged
    cr = 0;
    item = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_RANGED);
    if (item)
    {
        damageMod = 1;
        for (std::map<uint32_t, WeaponModifier>::iterator weaponMod = m_damageDone.begin(); weaponMod != m_damageDone.end(); ++weaponMod)
        {
            if ((weaponMod->second.wclass == (uint32_t)-1) || //any weapon
                (((1 << item->getItemProperties()->SubClass) & weaponMod->second.subclass)))
            {
                damageMod += weaponMod->second.value;
            }
        }

        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && item->getItemProperties()->SubClass != 19)//wands do not have bonuses from RAP & ammo
        {
            //                ap_bonus = (getRangedAttackPower()+(int32_t)getRangedAttackPowerMods())/14000.0;
            attackPowerBonus = getCalculatedRangedAttackPower() / 14000.0f;
            bonus = attackPowerBonus * item->getItemProperties()->Delay;

            if (getAmmoId() && !m_requiresNoAmmo)
            {
                ItemProperties const* xproto = sMySQLStore.getItemProperties(getAmmoId());
                if (xproto)
                {
                    bonus += ((xproto->Damage[0].Min + xproto->Damage[0].Max) * item->getItemProperties()->Delay) / 2000.0f;
                }
            }
        }
        else
            bonus = 0;

        rangeDamage = m_baseRangedDamage[0] + deltaDone + bonus;
        rangeDamage *= damageMod;
        setMinRangedDamage(rangeDamage > 0 ? rangeDamage : 0);

        rangeDamage = m_baseRangedDamage[1] + deltaDone + bonus;
        rangeDamage *= damageMod;
        setMaxRangedDamage(rangeDamage > 0 ? rangeDamage : 0);

        if (m_wratings.size())
        {
            std::map<uint32_t, uint32_t>::iterator itr = m_wratings.find(item->getItemProperties()->SubClass);
            if (itr != m_wratings.end())
                cr = itr->second;
        }
    }
    //\todo investigate
    if (!WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        setCombatRating(CR_WEAPON_SKILL_RANGED, cr);
    // Ranged END
    if (auto* const pet = getPet())
        pet->calculateDamage();//Re-calculate pet's too
}

uint32_t Player::getMainMeleeDamage(uint32_t attackPowerOverride)
{
    float result;

    float attackPowerBonus;
    if (attackPowerOverride)
        attackPowerBonus = attackPowerOverride / 14000.0f;
    else
        attackPowerBonus = getCalculatedAttackPower() / 14000.0f;

    if (isInFeralForm())
    {
        if (getShapeShiftForm() == FORM_CAT)
            result = attackPowerBonus * 1000.0f;
        else
            result = attackPowerBonus * 2500.0f;

        return Util::float2int32(result);
    }

    // no druid shapeShift
    uint32_t speed = 2000;
    Item* item = getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND);
    if (item && !m_isDisarmed)
        speed = item->getItemProperties()->Delay;

    result = attackPowerBonus * speed;
    return Util::float2int32(result);
}

void Player::startAchievementCriteria(uint8_t startEvent, uint32_t asset)
{
    m_achievementMgr->startCriteria(startEvent, asset);
}

void Player::failAchievementCriteria(uint8_t failEvent, uint32_t asset)
{
    m_achievementMgr->failCriteria(failEvent, asset);
}

void Player::updateAchievementCriteria(AchievementCriteriaTypes type, int32_t miscValue1 /*= 0*/, int32_t miscValue2 /*= 0*/, uint32_t miscValue3 /*= 0*/, Unit* unit /*= nullptr*/)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) || m_achievementMgr == nullptr)
        return;

    m_achievementMgr->updateAchievementCriteria(type, miscValue1, miscValue2, miscValue3, unit);

    Guild* guild = sGuildMgr.getGuildById(getGuildId());
    if (!guild)
        return;

    // Update only individual achievement criteria here, otherwise we may get multiple updates
    // from a single boss kill
    if (m_achievementMgr->isGroupCriteriaType(type))
        return;

    //\todo Cata Has Guild Achievements
    // if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    //guild->updateAchievementCriteria(type, miscValue1, miscValue2, miscValue3, unit, this);
}

Creature* Player::getCreatureWhenICanInteract(WoWGuid const& guid, uint32_t npcflagmask)
{
    // unit checks
    if (!guid)
        return nullptr;

    if (!IsInWorld())
        return nullptr;

    if (isInFlight())
        return nullptr;

    Creature* creature = getWorldMapCreature(guid.getRawGuid());
    if (!creature)
        return nullptr;

    // Deathstate checks
    if (!isAlive() && !(creature->GetCreatureProperties()->typeFlags & CREATURE_FLAG1_GHOST))
        return nullptr;

    // alive or spirit healer
    if (!creature->isAlive() && !(creature->GetCreatureProperties()->typeFlags & CREATURE_FLAG1S_DEAD_INTERACT))
        return nullptr;

    // appropriate npc type
    if (npcflagmask && !(creature->getNpcFlags() & npcflagmask))
        return nullptr;

    // not allow interaction under control, but allow with own pets
    if (creature->getCharmGuid())
        return nullptr;

    // not unfriendly/hostile
    if (this->isHostileTo(creature))
        return nullptr;

    // not too far
    if (!creature->IsWithinDistInMap(this, creature->getCombatReach() + 4.0f))
        return nullptr;

    return creature;
}

void Player::resetMovementStateForTeleport()
{
    obj_movement_info.setMovementFlags(MovementFlags(0));
    obj_movement_info.setMovementFlags2(MovementFlags2(0));
    obj_movement_info.fall_time = 0;
    obj_movement_info.pitch_rate = 0.0f;
    obj_movement_info.update_time = 0;
    obj_movement_info.spline_elevation = 0.0f;
    obj_movement_info.jump_info = {};
    obj_movement_info.getMovementStatusInfo() = {};
    m_zAxisPosition = 0.0f;
}
