/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "ObjectMgr.hpp"
#include "Server/ClientProtocol.hpp"

#include <utility>
#include <unordered_map>

#include "Charter.hpp"
#include "shared/WoWGuid.hpp"
#include "Group.h"
#include "QuestMgr.h"
#include "Gossip/GossipMenu.hpp"
#include "Logging/Logger.hpp"
#include "Macros/GuildMacros.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Management/QuestLogEntry.hpp"
#include "Objects/Container.hpp"
#include "Objects/Units/Stats.h"
#include "Management/ArenaTeam.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Storage/MySQLStructures.h"
#include "Objects/Units/Players/PlayerClasses.hpp"
#include "Map/Maps/InstanceDefines.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Map/Maps/MapScriptInterface.h"
#include "Spell/SpellMgr.hpp"
#include "Objects/Units/Creatures/Pet.h"
#include "Spell/Definitions/SpellEffects.hpp"
#include "Management/TaxiMgr.hpp"
#include "Management/LFG/LFGMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Movement/MovementManager.h"
#include "Objects/GameObject.h"
#include "Objects/GameObjectProperties.hpp"
#include "Objects/Units/Creatures/Corpse.hpp"
#include "Objects/Units/Creatures/Summons/Summon.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Server/EventMgr.h"
#include "Server/World.h"
#include "Utilities/Strings.hpp"
#include "Server/WorldSession.h"
#include "Spell/SpellInfo.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Utilities/Narrow.hpp"

#include "Management/Guild/Guild.hpp"

ObjectMgr::ObjectMgr() = default;
ObjectMgr::~ObjectMgr() = default;

ObjectMgr& ObjectMgr::getInstance()
{
    static ObjectMgr mInstance;
    return mInstance;
}

void ObjectMgr::initialize()
{
    loadCreatureDisplayInfo();
}

void ObjectMgr::finalize()
{
    sLogger.info("ObjectMgr : Clearing Vendors...");
    m_vendors.clear();

    sLogger.info("ObjectMgr : Clearing TrainerSpellSets...");
    m_trainerSpellSet.clear();

    sLogger.info("ObjectMgr : Clearing Trainers...");
    m_trainers.clear();

    sLogger.info("ObjectMgr : Clearing Level Information...");
    for (const auto& levelInfoPair : m_levelInfo)
        levelInfoPair.second->clear();

    m_levelInfo.clear();

    sLogger.info("ObjectMgr : Clearing timed emote Cache...");
    m_timedEmotes.clear();

    sLogger.info("ObjectMgr : Clearing Charters...");
    for (auto& charter : m_charters)
        charter.clear();

    sLogger.info("ObjectMgr : Clearing Reputation Tables...");
    m_reputationFaction.clear();
    m_reputationCreature.clear();
    m_reputationInstance.clear();

    sLogger.info("ObjectMgr : Deleting Groups...");
    for (const auto& groupPair : m_groups)
    {
        auto& group = groupPair.second;
        if (group != nullptr)
        {
            for (uint32_t i = 0; i < group->GetSubGroupCount(); ++i)
            {
                SubGroup* pSubGroup = group->GetSubGroup(i);
                if (pSubGroup != nullptr)
                    pSubGroup->Disband();
            }
        }
    }

    sLogger.info("ObjectMgr : Clearing Player Information...");
    m_cachedCharacterInfo.clear();

    sLogger.info("ObjectMgr : Clearing Boss Information...");
    m_dungeonEncounterStore.clear();

    sLogger.info("ObjectMgr : Clearing Arena Teams...");
    m_arenaTeams.clear();

    sLogger.info("ObjectMgr : Cleaning up vehicle accessories...");
    m_vehicleAccessoryStore.clear();
    m_vehicleSeatAddonStore.clear();

    sLogger.info("ObjectMgr : Cleaning up worldstate templates...");
    m_worldstateTemplates.clear();

    m_creatureDisplayInfoData.clear();

    sLogger.info("ObjectMgr : Clearing up event scripts...");
    m_eventScriptMaps.clear();
    m_spellEffectMaps.clear();
}

//////////////////////////////////////////////////////////////////////////////////////////
// Arena Team
void ObjectMgr::loadArenaTeams()
{
    auto result = CharacterDatabase.query("SELECT * FROM arenateams");
    if (result != nullptr)
    {
        if (result->getFieldCount() != 22)
        {
            sLogger.failure("arenateams table format is invalid. Please update your database.");
            return;
        }
        do
        {
            const auto [arenaItr, _] = m_arenaTeams.emplace(result->fetch()[0].asUint32(), std::make_unique<ArenaTeam>(result->fetch()));
            m_arenaTeamMap[arenaItr->second->m_type].emplace(arenaItr->second->m_id, arenaItr->second.get());
            if (arenaItr->second->m_id > static_cast<uint32_t>(m_hiArenaTeamId.load()))
                m_hiArenaTeamId = static_cast<uint32_t>(arenaItr->second->m_id);
        } while (result->nextRow());
    }

    updateArenaTeamRankings();
}

ArenaTeam* ObjectMgr::createArenaTeam(uint8_t type, Player const* leaderPlr, std::string_view name, uint32_t rating, ArenaTeamEmblem const& emblem)
{
    if (leaderPlr == nullptr)
        return nullptr;

    std::lock_guard guard(m_arenaTeamLock);

    auto arenaTeam = std::make_unique<ArenaTeam>(type, generateArenaTeamId());
    arenaTeam->m_leader = leaderPlr->getGuidLow();
    arenaTeam->m_name = name;
    arenaTeam->m_emblem = emblem;
    arenaTeam->m_stats.rating = rating;

    if (!arenaTeam->addMember(leaderPlr->getPlayerInfo()))
        return nullptr;

    const auto [arenaItr, _] = m_arenaTeams.emplace(arenaTeam->m_id, std::move(arenaTeam));
    m_arenaTeamMap[arenaItr->second->m_type].emplace(arenaItr->second->m_id, arenaItr->second.get());
    return arenaItr->second.get();
}

void ObjectMgr::removeArenaTeam(ArenaTeam const* _arenaTeam)
{
    std::lock_guard guard(m_arenaTeamLock);
    m_arenaTeamMap[_arenaTeam->m_type].erase(_arenaTeam->m_id);
    m_arenaTeams.erase(_arenaTeam->m_id);
}

ArenaTeam const* ObjectMgr::getArenaTeamByName(std::string& _name, uint32_t /*type*/) const
{
    std::lock_guard guard(m_arenaTeamLock);
    for (auto& arenaTeam : m_arenaTeams)
        if (arenaTeam.second->m_name == _name)
            return arenaTeam.second.get();

    return nullptr;
}

ArenaTeam* ObjectMgr::getArenaTeamById(uint32_t _id) const
{
    std::lock_guard guard(m_arenaTeamLock);
    const auto arenaTeam = m_arenaTeams.find(_id);
    return arenaTeam == m_arenaTeams.end() ? nullptr : arenaTeam->second.get();
}

ArenaTeam* ObjectMgr::getArenaTeamByGuid(uint32_t _guid, uint32_t _type) const
{
    std::lock_guard guard(m_arenaTeamLock);
    for (auto& arenaTeam : m_arenaTeamMap[_type])
    {
        if (arenaTeam.second->isMember(_guid))
            return arenaTeam.second;
    }
    return nullptr;
}

class ArenaSorter
{
public:
    bool operator()(ArenaTeam const* _arenaTeamA, ArenaTeam const* _arenaTeamB) const
    {
        return (_arenaTeamA->m_stats.rating > _arenaTeamB->m_stats.rating);
    }

    bool operator()(ArenaTeam* _arenaTeamA, ArenaTeam* _arenaTeamB) const
    {
        return (_arenaTeamA->m_stats.rating > _arenaTeamB->m_stats.rating);
    }
};

void ObjectMgr::updateArenaTeamRankings() const
{
    std::lock_guard guard(m_arenaTeamLock);
    for (auto& arenaTeams : m_arenaTeamMap)
    {
        std::vector<ArenaTeam*> ranking;
        ranking.reserve(arenaTeams.size());

        for (auto& arenaTeamPair : arenaTeams)
            ranking.push_back(arenaTeamPair.second);

        std::ranges::sort(ranking, ArenaSorter());
        uint32_t rank = 1;

        for (const auto& arenaTeam : ranking)
        {
            if (arenaTeam->m_stats.ranking != rank)
            {
                arenaTeam->m_stats.ranking = rank;
                arenaTeam->saveToDB();
            }

            ++rank;
        }
    }
}

void ObjectMgr::updateArenaTeamWeekly() const
{
    std::lock_guard guard(m_arenaTeamLock);
    for (auto& arenaTeams : m_arenaTeamMap)
    {
        for (const auto& arenaTeamPair : arenaTeams)
        {
            if (auto* const arenaTeam = arenaTeamPair.second)
            {
                arenaTeam->m_stats.played_week = 0;
                arenaTeam->m_stats.won_week = 0;

                for (uint32_t j = 0; j < arenaTeam->m_memberCount; ++j)
                {
                    arenaTeam->m_members[j].Played_ThisWeek = 0;
                    arenaTeam->m_members[j].Won_ThisWeek = 0;
                }

                arenaTeam->saveToDB();
            }
        }
    }
}

void ObjectMgr::resetArenaTeamRatings() const
{
    std::lock_guard guard(m_arenaTeamLock);
    for (auto& arenaTeams : m_arenaTeamMap)
    {
        for (auto& arenaTeamPair : arenaTeams)
        {
            if (auto* const arenaTeam = arenaTeamPair.second)
            {
                arenaTeam->m_stats.played_season = 0;
                arenaTeam->m_stats.played_week = 0;
                arenaTeam->m_stats.won_season = 0;
                arenaTeam->m_stats.won_week = 0;
                arenaTeam->m_stats.rating = 1500;

                for (uint32_t j = 0; j < arenaTeam->m_memberCount; ++j)
                {
                    arenaTeam->m_members[j].Played_ThisSeason = 0;
                    arenaTeam->m_members[j].Played_ThisWeek = 0;
                    arenaTeam->m_members[j].Won_ThisSeason = 0;
                    arenaTeam->m_members[j].Won_ThisWeek = 0;
                    arenaTeam->m_members[j].PersonalRating = 1500;
                }
                arenaTeam->saveToDB();
            }
        }
    }

    updateArenaTeamRankings();
}

//////////////////////////////////////////////////////////////////////////////////////////
// Charter
void ObjectMgr::loadCharters()
{
    m_hiCharterId = 0;

    if (auto result = CharacterDatabase.query("SELECT * FROM charters"))
    {
        do
        {
            const auto* fields = result->fetch();
            const auto id = fields[0].asUint32();
            const auto type = fields[1].asUint8();
            const auto [itr, _] = m_charters[type].try_emplace(id, Util::LazyInstanceCreator([fields] {
                return std::make_unique<Charter>(fields);
            }));

            if (itr->second->getId() > static_cast<int64_t>(m_hiCharterId.load()))
                m_hiCharterId = itr->second->getId();
        } while (result->nextRow());
    }
    sLogger.info("ObjectMgr : {} charters loaded.", static_cast<uint32_t>(m_charters[0].size()));
}

void ObjectMgr::removeCharter(Charter const* _charter)
{
    if (_charter)
    {
        if (_charter->getCharterType() >= NUM_CHARTER_TYPES)
        {
            sLogger.debug("ObjectMgr : Charter {} cannot be destroyed as type {} is not a valid type.", _charter->getId(), static_cast<uint32_t>(_charter->getCharterType()));
            return;
        }

        std::lock_guard guard(m_charterLock);
        m_charters[_charter->getCharterType()].erase(_charter->getId());
    }
}

Charter* ObjectMgr::createCharter(const WoWGuid& _leaderGuid, CharterTypes _type)
{
    uint32_t charterId = ++m_hiCharterId;

    std::lock_guard guard(m_charterLock);
    const auto [charterItr, _] = m_charters[_type].try_emplace(charterId, std::make_unique<Charter>(charterId, _leaderGuid, _type));

    return charterItr->second.get();
}

Charter* ObjectMgr::getCharterByName(const std::string& _charterName, const CharterTypes _type) const
{
    std::lock_guard guard(m_charterLock);

    for (auto& charterPair : m_charters[_type])
        if (charterPair.second->getGuildName() == _charterName)
            return charterPair.second.get();

    return nullptr;
}

Charter const* ObjectMgr::getCharter(const uint32_t _charterId, const CharterTypes _type) const
{
    std::lock_guard guard(m_charterLock);
    const auto charterPair = m_charters[_type].find(_charterId);
    return charterPair == m_charters[_type].end() ? nullptr : charterPair->second.get();
}

Charter* ObjectMgr::getCharterByGuid(const WoWGuid& _playerGuid, const CharterTypes _type) const
{
    std::lock_guard guard(m_charterLock);
    for (auto& charterPair : m_charters[_type])
    {
        if (_playerGuid == charterPair.second->getLeaderGuid())
            return charterPair.second.get();

        for (const auto& playerGuid : charterPair.second->getSignatures())
            if (playerGuid == _playerGuid)
                return charterPair.second.get();
    }

    return nullptr;
}

Charter* ObjectMgr::getCharterByItemGuid(const WoWGuid& _itemGuid) const
{
    std::lock_guard guard(m_charterLock);
    for (auto& charterType : m_charters)
    {
        for (auto& charterPair : charterType)
            if (charterPair.second->getItemGuid() == _itemGuid)
                return charterPair.second.get();
    }

    return nullptr;
}

//////////////////////////////////////////////////////////////////////////////////////////
// CachedCharacterInfo
void ObjectMgr::loadCharacters()
{
    auto result = CharacterDatabase.query("SELECT guid, name, race, class, level, gender, zoneid, timestamp, acct, surname FROM characters");
    if (result)
    {
        do
        {
            const auto* fields = result->fetch();
            m_cachedCharacterInfo.try_emplace(fields[0].asUint32(), Util::LazyInstanceCreator([fields] {
                return std::make_unique<CachedCharacterInfo>(fields);
            }));
        } while (result->nextRow());
    }

    sLogger.info("ObjectMgr : {} players loaded.", static_cast<uint32_t>(m_cachedCharacterInfo.size()));
}

CachedCharacterInfo* ObjectMgr::addCachedCharacterInfo(std::unique_ptr<CachedCharacterInfo> _characterInfo)
{
    std::lock_guard guard(m_cachedCharacterLock);
    const auto [itr, _] = m_cachedCharacterInfo.try_emplace(_characterInfo->guid, std::move(_characterInfo));
    return itr->second.get();
}

CachedCharacterInfo* ObjectMgr::getCachedCharacterInfo(uint32_t _playerGuid) const
{
    std::lock_guard guard(m_cachedCharacterLock);

    const auto characterPair = m_cachedCharacterInfo.find(_playerGuid);
    if (characterPair != m_cachedCharacterInfo.end())
        return characterPair->second.get();

    return nullptr;
}

CachedCharacterInfo* ObjectMgr::getCachedCharacterInfoByName(std::string _playerName) const
{
    std::string searchName = std::string(std::move(_playerName));
    AscEmu::Util::Strings::toLowerCase(searchName);

    std::lock_guard guard(m_cachedCharacterLock);

    for (const auto& characterPair : m_cachedCharacterInfo)
    {
        std::string characterName = characterPair.second->name;
        AscEmu::Util::Strings::toLowerCase(characterName);
        if (characterName == searchName)
            return characterPair.second.get();
    }

    return nullptr;
}

CachedCharacterInfo* ObjectMgr::getCachedCharacterInfoByNameAndSurname(std::string _playerName, std::string _playerSurname) const
{
    AscEmu::Util::Strings::toLowerCase(_playerName);
    AscEmu::Util::Strings::toLowerCase(_playerSurname);

    std::lock_guard guard(m_cachedCharacterLock);

    for (const auto& characterPair : m_cachedCharacterInfo)
    {
        std::string characterName = characterPair.second->name;
        std::string characterSurname = characterPair.second->surname;
        AscEmu::Util::Strings::toLowerCase(characterName);
        AscEmu::Util::Strings::toLowerCase(characterSurname);

        if (characterName == _playerName && characterSurname == _playerSurname)
            return characterPair.second.get();
    }

    return nullptr;
}

void ObjectMgr::updateCachedCharacterInfoName(const CachedCharacterInfo* _characterInfo, const std::string& _newName) const
{
    std::lock_guard guard(m_cachedCharacterLock);

    for (const auto& characterPair : m_cachedCharacterInfo)
        if (_characterInfo == characterPair.second.get())
            characterPair.second->name = _newName;
}

void ObjectMgr::updateCachedCharacterInfoNameAndSurname(const CachedCharacterInfo* _characterInfo, const std::string& _newName, const std::string& _newSurname) const
{
    std::lock_guard guard(m_cachedCharacterLock);

    for (const auto& characterPair : m_cachedCharacterInfo)
    {
        if (_characterInfo == characterPair.second.get())
        {
            characterPair.second->name = _newName;
            characterPair.second->surname = _newSurname;
            return;
        }
    }
}

void ObjectMgr::deleteCachedCharacterInfo(const uint32_t _playerGuid)
{
    std::lock_guard guard(m_cachedCharacterLock);

    const auto characterPair = m_cachedCharacterInfo.find(_playerGuid);
    if (characterPair == m_cachedCharacterInfo.end())
        return;

    const auto& characterInfo = characterPair->second;
    if (characterInfo->m_Group)
        characterInfo->m_Group->RemovePlayer(characterInfo.get());

    m_cachedCharacterInfo.erase(characterPair);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Corpse
void ObjectMgr::loadCorpsesForInstance(WorldMap* _worldMap)
{
    if (!_worldMap)
        return;

    if (auto result = CharacterDatabase.query(
        "SELECT guid, positionx, positiony, positionz, orientation, zoneId, mapId, instanceid, data "
        "FROM corpses WHERE mapId = %u AND instanceid = %u",
        _worldMap->getBaseMap()->getMapId(), _worldMap->getInstanceId()))
    {
        std::unordered_map<uint32_t, Corpse*> loadedCorpseByOwner;

        do
        {
            Field* fields = result->fetch();
            const uint64_t rawGuid = (static_cast<uint64_t>(HIGHGUID_TYPE_CORPSE) << 32) | fields[0].asUint32();
            Corpse* corpse = _worldMap->getObjectFactory().createCorpse(rawGuid);
            if (!corpse)
                continue;

            corpse->SetPosition(fields[1].asFloat(), fields[2].asFloat(), fields[3].asFloat(), fields[4].asFloat());
            corpse->setZoneId(fields[5].asUint32());
            corpse->SetMapId(fields[6].asUint32());
            corpse->SetInstanceID(fields[7].asUint32());
            corpse->setCorpseDataFromDbString(fields[8].asCString());
            corpse->setLoadedFromDB(true);

            if (corpse->getDisplayId() == 0)
            {
                delete corpse;
                continue;
            }

            WoWGuid owner;
            owner.init(corpse->getOwnerGuid());
            const uint32_t ownerLow = owner.getCounter();

            if (ownerLow != 0)
            {
                auto duplicateItr = loadedCorpseByOwner.find(ownerLow);
                if (duplicateItr != loadedCorpseByOwner.end())
                {
                    Corpse* keep = duplicateItr->second;
                    Corpse* drop = corpse;

                    // Crash recovery: if multiple body corpses for the same owner
                    // exist in the DB, keep the newest/highest corpse guid and
                    // delink/delete the older one so resurrection never targets a
                    // stale corpse.
                    if (corpse->getGuidLow() > keep->getGuidLow())
                    {
                        drop = keep;
                        keep = corpse;
                        duplicateItr->second = corpse;
                    }

                    drop->delink();

                    if (drop == corpse)
                    {
                        delete corpse;
                        continue;
                    }

                    addCorpseDespawnTime(drop);
                }
                else
                {
                    loadedCorpseByOwner.emplace(ownerLow, corpse);
                }
            }

            _worldMap->getObjectFactory().attachToWorld(corpse);
        } while (result->nextRow());
    }
}

void ObjectMgr::addCorpseDespawnTime(const Corpse* _corpse) const
{
    if (!_corpse || !_corpse->IsInWorld())
        return;

    auto* corpse = const_cast<Corpse*>(_corpse);

    sEventMgr.AddEvent(corpse, &Corpse::destroy, EVENT_CORPSE_DESPAWN, 600000, 1, EVENT_FLAG_DO_NOT_EXECUTE_IN_WORLD_CONTEXT);
}

void ObjectMgr::deleteCorpseRecordsForPlayer(uint64_t ownerGuid) const
{
    if (!ownerGuid)
        return;

    // The corpse owner is stored as the fifth token in the serialized data
    // column: guid otype entry scale ownerGuid displayId ...
    // Clean up stale duplicates left behind by crashes before a new body corpse
    // is saved. This keeps the active invariant: one linked body corpse per
    // player.
    CharacterDatabase.execute(
        "DELETE FROM corpses WHERE data REGEXP '^([^ ]+ ){4}%llu( |$)'",
        static_cast<unsigned long long>(ownerGuid));
}

void ObjectMgr::delinkCorpseForPlayer(const Player* _player) const
{
    if (!_player || !_player->getWorldMap())
        return;

    if (Corpse* corpse = _player->getWorldMap()->getRegistry().getCorpseByOwner(_player->getGuidLow()))
    {
        corpse->delink();
        addCorpseDespawnTime(corpse);
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Vendors
void ObjectMgr::loadVendors()
{
    m_vendors.clear();

    // the vendor list of the highest build up to the build of this server
    auto result = sMySQLStore.getWorldDBQuery("SELECT entry, item, amount, max_amount, inctime, extended_cost, comment FROM vendors base "
        "WHERE expansion=(SELECT MAX(expansion) FROM vendors buildspecific WHERE base.entry = buildspecific.entry AND (expansion BETWEEN %u AND %u OR expansion = %u))", WoW::getConfigFirstExpansion(), WoW::getConfigLastInheritedExpansion(), WoW::getConfigExpansion());
    if (result != nullptr)
    {
        std::vector<CreatureItem>* items = nullptr;

        if (result->getFieldCount() < 7)
        {
            sLogger.failure("Invalid format in vendors ({}/7) columns, not enough data to proceed.", result->getFieldCount());
            return;
        }

        do
        {
            Field* fields = result->fetch();
            items = createVendorList(fields[0].asUint32());

            const uint32_t itemId = fields[1].asUint32();
            // the Vanilla client has no Item.dbc
            const bool isValidItem = WoW::isServerExpansion(WoW::Expansion::_Vanilla)
                ? sMySQLStore.getItemProperties(itemId) != nullptr
                : sItemStore.lookupEntry(itemId) != nullptr;
            if (!isValidItem)
                continue;

            CreatureItem itm{};
            itm.itemid = itemId;
            itm.amount = fields[2].asUint32();
            itm.available_amount = fields[3].asUint32();
            itm.max_amount = fields[3].asUint32();
            itm.incrtime = fields[4].asUint32();
            itm.extended_cost = nullptr;
            if (const uint32_t ecId = fields[5].asUint32(); ecId > 0)
            {
                if (WoW::isServerContentAtLeast(WoW::Expansion::_TBC))
                {
                    const auto item_extended_cost = sItemExtendedCostStore.lookupEntry(ecId);
                    if (item_extended_cost == nullptr)
                    {
                        sLogger.debugDbTables("LoadVendors : Extendedcost for item {} references nonexistent EC {}.", itemId, ecId);
                    }
                    else
                    {
                        itm.extended_cost = item_extended_cost;
                    }
                }
            }

            items->push_back(itm);
        } while (result->nextRow());
    }
    sLogger.info("ObjectMgr : {} vendors loaded.", static_cast<uint32_t>(m_vendors.size()));
}

std::vector<CreatureItem>* ObjectMgr::getVendorList(uint32_t _entry) const
{
    const auto itr = m_vendors.find(_entry);
    return itr != m_vendors.cend() ? itr->second.get() : nullptr;
}

std::vector<CreatureItem>* ObjectMgr::createVendorList(uint32_t _entry)
{
    const auto [vendorItr, _] = m_vendors.try_emplace(_entry, Util::LazyInstanceCreator([] {
        return std::make_unique<std::vector<CreatureItem>>();
    }));
    return vendorItr->second.get();
}

//////////////////////////////////////////////////////////////////////////////////////////
// Achievement
void ObjectMgr::loadAchievementRewards()
{
    m_achievementRewards.clear();

    auto result = WorldDatabase.query("SELECT entry, gender, title_A, title_H, item, sender, subject, text FROM achievement_reward");
    if (result == nullptr)
    {
        sLogger.info("Loaded 0 achievement rewards. DB table `achievement_reward` is empty.");
        return;
    }

    uint32_t count = 0;

    do
    {
        Field* fields = result->fetch();
        uint32_t entry = fields[0].asUint32();

        if (sAchievementStore.lookupEntry(entry) == nullptr)
        {
            sLogger.debugDbTables("ObjectMgr : Achievement reward entry {} has wrong achievement, ignore.", entry);
            continue;
        }

        AchievementReward reward;
        reward.gender   = fields[1].asUint8();
        reward.titel_A  = fields[2].asUint32();
        reward.titel_H  = fields[3].asUint32();
        reward.itemId   = fields[4].asUint32();
        reward.sender   = fields[5].asUint32();
        reward.subject  = fields[6].asCString() != nullptr ? fields[6].asCString() : "";
        reward.text     = fields[7].asCString() != nullptr ? fields[7].asCString() : "";

        if (reward.gender > GENDER_NONE)
        {
            sLogger.debug("ObjectMgr : achievement reward {} has wrong gender {}.", entry, static_cast<uint32_t>(reward.gender));
        }

        bool dup = false;
        auto bounds = m_achievementRewards.equal_range(entry);
        for (const auto& iter : std::ranges::subrange(bounds.first, bounds.second))
        {
            if (iter.second.gender == GENDER_NONE || reward.gender == GENDER_NONE)
            {
                dup = true;
                sLogger.debugDbTables("ObjectMgr : Achievement reward {} must have single GENDER_NONE ({}), ignore duplicate case.", entry, GENDER_NONE);
                break;
            }
        }

        if (dup)
            continue;

        // must be title or mail at least
        if (reward.titel_A == 0 && reward.titel_H == 0 && reward.sender == 0)
        {
            sLogger.debugDbTables("ObjectMgr : achievement_reward {} not have any rewards, ignore.", entry);
            continue;
        }

        //check mail data before item for report including wrong item case
        if (reward.sender != 0)
        {
            if (sMySQLStore.getCreatureProperties(reward.sender) == nullptr)
            {
                sLogger.debugDbTables("ObjectMgr : achievement_reward {} has invalid creature entry {} as sender, ignore.", entry, reward.sender);
                continue;
            }

            if (reward.subject.empty() || reward.text.empty())
            {
                sLogger.debugDbTables("ObjectMgr : achievement_reward {} has invalid mail text data (subject, text), ignored.", entry);
                continue;
            }
        }

        if (reward.itemId != 0)
        {
            if (sMySQLStore.getItemProperties(reward.itemId) == nullptr)
            {
                sLogger.debugDbTables("ObjectMgr : achievement_reward {} has invalid item id {}, ignore.", entry, reward.itemId);
                continue;
            }

            if (reward.sender == 0)
            {
                sLogger.debugDbTables("ObjectMgr : achievement_reward {} has item id {} but has no sender, ignore.", entry, reward.itemId);
                continue;
            }
        }

        if (reward.titel_A != 0 && sCharTitlesStore.lookupEntry(reward.titel_A) == nullptr)
        {
            sLogger.debugDbTables("ObjectMgr : achievement_reward {} has invalid title id ({}) in `title_A`, ignore.", entry, reward.titel_A);
            continue;
        }

        if (reward.titel_H != 0 && sCharTitlesStore.lookupEntry(reward.titel_H) == nullptr)
        {
            sLogger.debugDbTables("ObjectMgr : achievement_reward {} has invalid title id ({}) in `title_H`, ignore.", entry, reward.titel_H);
            continue;
        }

        m_achievementRewards.emplace(entry, reward);
        ++count;
    } while (result->nextRow());

    sLogger.info("ObjectMgr : Loaded {} achievement rewards", count);
}

void ObjectMgr::loadCompletedAchievements()
{
    auto result = CharacterDatabase.query("SELECT achievement FROM character_achievement GROUP BY achievement");

    if (!result)
    {
        sLogger.failure("Query failed: SELECT achievement FROM character_achievement");
        return;
    }

    do
    {
        Field* fields = result->fetch();
        m_allCompletedAchievements.insert(fields[0].asUint32());
    } while (result->nextRow());
}

AchievementReward const* ObjectMgr::getAchievementReward(uint32_t _entry, uint8_t _gender)
{
    auto bounds = m_achievementRewards.equal_range(_entry);
    for (const auto& [_, reward] : std::ranges::subrange(bounds.first, bounds.second))
    {
        if (reward.gender == 2 || reward.gender == _gender)
            return &reward;
    }
    return nullptr;
}

void ObjectMgr::addCompletedAchievement(uint32_t _achievementId)
{
    m_allCompletedAchievements.insert(_achievementId);
}

bool ObjectMgr::isInCompletedAchievements(uint32_t _achievementId)
{
    auto const achievementItr = m_allCompletedAchievements.find(_achievementId);
    if (achievementItr != m_allCompletedAchievements.end())
        return true;
    return false;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Reputation Mods
void ObjectMgr::loadReputationModifiers()
{
    loadReputationModifierTable("reputation_creature_onkill", m_reputationCreature);
    loadReputationModifierTable("reputation_faction_onkill", m_reputationFaction);
    loadInstanceReputationModifiers();
}

void ObjectMgr::loadReputationModifierTable(const char* _tableName, ReputationModMap& _reputationModMap)
{
    auto result = WorldDatabase.query("SELECT * FROM %s", _tableName);
    if (result)
    {
        do
        {
            const auto entry = result->fetch()[0].asUint32();

            const auto [repModItr, createdNew] = _reputationModMap.try_emplace(entry, Util::LazyInstanceCreator([] {
                return std::make_unique<ReputationModifier>();
            }));
            if (createdNew)
                repModItr->second->entry = entry;

            const auto& reputationMod = repModItr->second->mods.emplace_back(std::make_unique<ReputationMod>());
            if (AscEmu::Util::Strings::isEqual(_tableName, "reputation_creature_onkill"))
            {
                reputationMod->faction[TEAM_ALLIANCE] = result->fetch()[1].asUint32();
                reputationMod->faction[TEAM_HORDE] = result->fetch()[2].asUint32();
                reputationMod->value = result->fetch()[3].asInt32();
                reputationMod->replimit = result->fetch()[4].asUint32();
            }

            if (AscEmu::Util::Strings::isEqual(_tableName, "reputation_faction_onkill"))
            {
                reputationMod->faction[TEAM_ALLIANCE] = result->fetch()[1].asUint32();
                reputationMod->faction[TEAM_HORDE] = result->fetch()[4].asUint32();
                reputationMod->value = result->fetch()[2].asInt32();
                reputationMod->replimit = result->fetch()[3].asUint32();
            }

        } while (result->nextRow());
    }
    sLogger.info("ObjectMgr : {} reputation modifiers on {}.", static_cast<uint32_t>(_reputationModMap.size()), _tableName);
}

void ObjectMgr::loadInstanceReputationModifiers()
{
    auto result = WorldDatabase.query("SELECT * FROM reputation_instance_onkill");
    if (!result)
        return;
    do
    {
        Field* field = result->fetch();

        const auto mapId = field[0].asUint32();
        const auto [repInstanceItr, createdNew] = m_reputationInstance.try_emplace(mapId, Util::LazyInstanceCreator([] {
            return std::make_unique<InstanceReputationModifier>();
        }));
        if (createdNew)
            repInstanceItr->second->mapid = mapId;

        const auto& reputationMod = repInstanceItr->second->mods.emplace_back(std::make_unique<InstanceReputationMod>());
        reputationMod->mapid = mapId;
        reputationMod->mob_rep_reward = field[1].asInt32();
        reputationMod->mob_rep_limit = field[2].asUint32();
        reputationMod->boss_rep_reward = field[3].asInt32();
        reputationMod->boss_rep_limit = field[4].asUint32();
        reputationMod->faction[TEAM_ALLIANCE] = field[5].asUint32();
        reputationMod->faction[TEAM_HORDE] = field[6].asUint32();

    } while (result->nextRow());

    sLogger.info("ObjectMgr : {} instance reputation modifiers loaded.", static_cast<uint32_t>(m_reputationInstance.size()));
}

ReputationModifier const* ObjectMgr::getReputationModifier(uint32_t _entry, uint32_t _factionId) const
{
    auto reputationPair = m_reputationCreature.find(_entry);
    if (reputationPair != m_reputationCreature.end())
        return reputationPair->second.get();

    reputationPair = m_reputationFaction.find(_factionId);
    if (reputationPair != m_reputationFaction.end())
        return reputationPair->second.get();

    return nullptr;
}

bool ObjectMgr::handleInstanceReputationModifiers(Player* _player, Unit* _unitVictim)
{
    const uint32_t team = _player->getTeam();

    if (!_unitVictim->isCreature())
        return false;

    const auto itr = m_reputationInstance.find(_unitVictim->GetMapId());
    if (itr == m_reputationInstance.end())
        return false;

    bool isBoss = false;
    if (dynamic_cast<Creature*>(_unitVictim)->GetCreatureProperties()->isBoss)
        isBoss = true;

    int32_t repLimit;
    int32_t value;

    for (const auto& instanceRepMod : itr->second->mods)
    {
        if (!instanceRepMod->faction[team])
            continue;

        if (isBoss)
        {
            value = instanceRepMod->boss_rep_reward;
            repLimit = instanceRepMod->boss_rep_limit;
        }
        else
        {
            value = instanceRepMod->mob_rep_reward;
            repLimit = instanceRepMod->mob_rep_limit;
        }

        if (!value || (repLimit && _player->getFactionStanding(instanceRepMod->faction[team]) >= repLimit))
            continue;

        value = Util::float2int32(value * worldConfig.getFloatRate(RATE_KILLREPUTATION));
        _player->modFactionStanding(instanceRepMod->faction[team], value);
    }

    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Group
void ObjectMgr::loadGroups()
{
    auto result = CharacterDatabase.query("SELECT * FROM `groups`");
    if (result)
    {
        if (result->getFieldCount() != 52)
        {
            sLogger.failure("groups table format is invalid. Please update your database.");
            return;
        }
        do
        {
            auto group = std::make_unique<Group>(false);
            group->LoadFromDB(result->fetch());
            m_groups.try_emplace(group->GetID(), std::move(group));
        } while (result->nextRow());
    }

    sLogger.info("ObjectMgr : {} groups loaded.", static_cast<uint32_t>(this->m_groups.size()));
}

void ObjectMgr::loadGroupInstances()
{
    CharacterDatabase.execute("DELETE FROM group_instance WHERE guid NOT IN (SELECT guid FROM `groups`)");

    auto result = CharacterDatabase.query("SELECT gi.guid, i.map, gi.instance, gi.permanent, i.difficulty, i.resettime, (SELECT COUNT(1) FROM character_instance ci LEFT JOIN `groups` g ON ci.guid = g.group1member1 WHERE ci.instance = gi.instance AND ci.permanent = 1 LIMIT 1) FROM group_instance gi LEFT JOIN instance i ON gi.instance = i.id ORDER BY guid");
    if (!result)
    {
        sLogger.info("Loaded 0 group-instance saves. DB table `group_instance` is empty!");
        return;
    }

    uint32_t count = 0;
    do
    {
        Field* fields = result->fetch();
        auto* group = sObjectMgr.getGroupById(fields[0].asUint32());
        if (group == nullptr)
        {
            // the group was disbanded or never saved, its row stayed behind
            sLogger.failure("Entry in group_instance table for group {} that does not exist", fields[0].asUint32());
            continue;
        }

        WDB::Structures::MapEntry const* mapEntry = sMapStore.lookupEntry(fields[1].asUint16());
        if (!mapEntry || !mapEntry->isInstanceMap())
        {
            sLogger.failure("Incorrect entry in group_instance table : no dungeon map {}", fields[1].asUint16());
            continue;
        }

        uint32_t diff = fields[4].asUint8();
        bool knownDifficulty = diff < static_cast<uint32_t>(mapEntry->isRaid() ? InstanceDifficulty::maxRaidDifficulty() : InstanceDifficulty::Difficulties::MAX_DUNGEON_DIFFICULTY);
        // 5.x: the map has to know the difficulty id
        if (InstanceDifficulty::usesDifficultyIds())
            knownDifficulty = getMapDifficultyData(mapEntry->id, InstanceDifficulty::Difficulties(diff)) != nullptr;
        if (!knownDifficulty)
        {
            sLogger.failure("Wrong dungeon difficulty use in group_instance table: {}", diff + 1);
            diff = mapEntry->isRaid() ? InstanceDifficulty::defaultRaidDifficulty() : InstanceDifficulty::defaultDungeonDifficulty();
        }

        InstanceSaved* save = sInstanceMgr.addInstanceSave(mapEntry->id, fields[2].asUint32(), InstanceDifficulty::Difficulties(diff), time_t(fields[5].asUint64()), fields[6].asUint64() == 0, true);
        group->bindToInstance(save, fields[3].asBool(), true);
        ++count;
    } while (result->nextRow());

    sLogger.info("Loaded {} group-instance saves", count);
}

uint32_t ObjectMgr::generateGroupId()
{
    uint32_t groupId = ++m_hiGroupId;
    return groupId;
}

Group* ObjectMgr::createGroup()
{
    std::lock_guard guard(m_groupLock);
    auto group = std::make_unique<Group>(true);
    const auto [groupItr, _] = m_groups.try_emplace(group->GetID(), std::move(group));
    return groupItr->second.get();
}

void ObjectMgr::removeGroup(uint32_t _groupId)
{
    std::lock_guard guard(m_groupLock);
    m_groups.erase(_groupId);
}

Group* ObjectMgr::getGroupByLeader(Player* pPlayer) const
{
    std::lock_guard guard(m_groupLock);

    for (auto& m_group : m_groups)
        if (m_group.second->GetLeader() == pPlayer->getPlayerInfo())
            return m_group.second.get();

    return nullptr;
}

Group* ObjectMgr::getGroupById(uint32_t _id) const
{
    std::lock_guard guard(m_groupLock);

    const auto itr = m_groups.find(_id);
    if (itr != m_groups.end())
        return itr->second.get();

    return nullptr;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Player
Player* ObjectMgr::createPlayer(uint8_t _class)
{
    const uint32_t guid = ++m_hiPlayerGuid;
    return createPlayerByGuid(_class, guid);
}

Player* ObjectMgr::createPlayerByGuid(uint8_t _class, uint32_t _guid)
{
    switch (_class)
    {
        case WARRIOR:
            return new Warrior(_guid);
        case PALADIN:
            return new Paladin(_guid);
        case HUNTER:
            return new Hunter(_guid);
        case ROGUE:
            return new Rogue(_guid);
        case PRIEST:
            return new Priest(_guid);
        case DEATHKNIGHT:
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                return new DeathKnight(_guid);
            return nullptr;
        case SHAMAN:
            return new Shaman(_guid);
        case MAGE:
            return new Mage(_guid);
        case WARLOCK:
            return new Warlock(_guid);
        case MONK:
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
                return new Monk(_guid);
            return nullptr;
        case DRUID:
            return new Druid(_guid);
        default:
            return nullptr;
    }
}

Player* ObjectMgr::getPlayer(const char* _name, bool _caseSensitive)
{
    std::lock_guard guard(m_playerLock);

    for (const auto player : m_players)
    {
        std::string searchName = _name;
        std::string availableName = player.second->getName();

        if (!_caseSensitive)
        {
            AscEmu::Util::Strings::toLowerCase(searchName);
            AscEmu::Util::Strings::toLowerCase(availableName);
        }

        if (availableName == searchName)
            return player.second;
    }

    return nullptr;
}

Player* ObjectMgr::getPlayer(uint32_t guid)
{
    std::lock_guard guard(m_playerLock);

    const auto playerPair = m_players.find(guid);
    return playerPair != m_players.end() ? playerPair->second : nullptr;
}

void ObjectMgr::addPlayer(Player* _player)
{
    std::lock_guard guard(m_playerLock);
    m_players[_player->getGuidLow()] = _player;
}

void ObjectMgr::removePlayer(Player* _player)
{
    std::lock_guard guard(m_playerLock);
    // Erase only this player's own entry: if the character logged in again before the old session's
    // player was removed, the map already holds the new player under the same guid.
    const auto it = m_players.find(_player->getGuidLow());
    if (it != m_players.end() && it->second == _player)
        m_players.erase(it);
}

void ObjectMgr::resetDailies()
{
    std::lock_guard guard(m_playerLock);

    for (const auto playerPair : m_players)
        if (Player* player = playerPair.second)
            player->resetFinishedDailies();
}

std::unordered_map<uint32_t, Player*> ObjectMgr::getPlayerStorage()
{
    return m_players;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Vehicle
void ObjectMgr::loadVehicleAccessories()
{
    m_vehicleAccessoryStore.clear();

    auto result = WorldDatabase.query("SELECT entry, accessory_entry, seat_id , minion, summontype, summontimer FROM vehicle_accessories;");

    if (result == nullptr)
        return;

    const auto spellClickInfoStore = sMySQLStore.getSpellClickSpellsStore();
    if (spellClickInfoStore == nullptr)
    {
        sLogger.failure("Table `vehicle_accessories`: npc_spellclick_spells store is null.");
        return;
    }

    do
    {
        Field* fields = result->fetch();

        uint32_t entry = fields[0].asUint32();
        uint32_t accessory = fields[1].asUint32();
        int8_t seatId = fields[2].asInt8();
        bool isMinion = fields[3].asBool();
        uint8_t summonType = fields[4].asUint8();
        uint32_t summonTimer = fields[5].asUint32();

        if (!sMySQLStore.getCreatureProperties(entry))
        {
            sLogger.failure("Table `vehicle_accessories`: creature template entry {} does not exist.", entry);
            continue;
        }

        if (!sMySQLStore.getCreatureProperties(accessory))
        {
            sLogger.failure("Table `vehicle_accessories`: Accessory {} does not exist.", accessory);
            continue;
        }

        if (!spellClickInfoStore->contains(entry))
        {
            sLogger.failure("Table `vehicle_accessories`: creature template entry {} has no data in npc_spellclick_spells", entry);
            continue;
        }

        m_vehicleAccessoryStore[entry].emplace_back(accessory, seatId, isMinion, summonType, summonTimer);
    } while (result->nextRow());
}

VehicleAccessoryList const* ObjectMgr::getVehicleAccessories(uint32_t _entry)
{
    const auto vehicleAccessoriesPair = m_vehicleAccessoryStore.find(_entry);
    if (vehicleAccessoriesPair != m_vehicleAccessoryStore.end())
        return &vehicleAccessoriesPair->second;

    return nullptr;
}

void ObjectMgr::loadVehicleSeatAddon()
{
    m_vehicleSeatAddonStore.clear();

    auto result = WorldDatabase.query("SELECT SeatEntry, SeatOrientation, ExitParamX , ExitParamY, ExitParamZ, ExitParamO, ExitParamValue FROM vehicle_seat_addon;");
    if (result != nullptr)
    {
        do
        {
            Field* fields = result->fetch();

            uint32_t seatID = fields[0].asUint32();
            float orientation = fields[1].asFloat();
            float exitX = fields[2].asFloat();
            float exitY = fields[3].asFloat();
            float exitZ = fields[4].asFloat();
            float exitO = fields[5].asFloat();
            uint8_t exitParam = fields[6].asUint8();

            m_vehicleSeatAddonStore[seatID] = VehicleSeatAddon(orientation, { exitX, exitY, exitZ, exitO }, exitParam);

        } while (result->nextRow());
    }
}

VehicleSeatAddon const* ObjectMgr::getVehicleSeatAddon(uint32_t _seatId) const
{
    const auto vehicleSeatAddonPair = m_vehicleSeatAddonStore.find(_seatId);
    if (vehicleSeatAddonPair != m_vehicleSeatAddonStore.end())
        return &vehicleSeatAddonPair->second;

    return nullptr;
}

//////////////////////////////////////////////////////////////////////////////////////////
// EventScripts
void ObjectMgr::loadEventScripts()
{
    sLogger.info("ObjectMgr : Loading Event Scripts...");

    bool success = false;
    const char* eventScriptsQuery = "SELECT `event_id`, `function`, `script_type`, `data_1`, `data_2`, `data_3`, `data_4`, `data_5`, `x`, `y`, `z`, `o`, `delay`, `next_event` FROM `event_scripts` WHERE `event_id` > 0 ORDER BY `event_id`";
    const auto result = WorldDatabase.query(&success, eventScriptsQuery);

    if (!success)
    {
        sLogger.debug("LoadEventScripts : Failed on Loading Queries from event_scripts.");
        return;
    }

    if (!result)
    {
        sLogger.debug("LoadEventScripts : Loaded 0 event_scripts. DB table `event_scripts` is empty.");
        return;
    }

    uint32_t count = 0;
    do
    {
        Field* fields = result->fetch();

        uint32_t event_id = fields[0].asUint32();
        SimpleEventScript eventscript;
        eventscript.eventId = event_id;
        eventscript.function = static_cast<ScriptCommands>(fields[1].asUint8());
        eventscript.scripttype = static_cast<EasyScriptTypes>(fields[2].asUint8());
        eventscript.data_1 = fields[3].asUint32();
        eventscript.data_2 = fields[4].asUint32();
        eventscript.data_3 = fields[5].asUint32();
        eventscript.data_4 = fields[6].asUint32();
        eventscript.data_5 = fields[7].asUint32();
        eventscript.x = fields[8].asUint32();
        eventscript.y = fields[9].asUint32();
        eventscript.z = fields[10].asUint32();
        eventscript.o = fields[11].asUint32();
        eventscript.delay = fields[12].asUint32();
        eventscript.nextevent = fields[13].asUint32();

        SimpleEventScript* SimpleEventScript = &m_eventScriptMaps.insert(EventScriptMaps::value_type(event_id, eventscript))->second;

        // for search by spellid ( data_1 is spell id )
        if (eventscript.data_1 && eventscript.scripttype == EasyScriptTypes::SCRIPT_TYPE_SPELL_EFFECT)
            m_spellEffectMaps.insert(SpellEffectMaps::value_type(eventscript.data_1, SimpleEventScript));

        ++count;

    } while (result->nextRow());

    sLogger.info("ObjectMgr : Loaded event_scripts for {} events...", count);
}

EventScriptBounds ObjectMgr::getEventScripts(uint32_t _eventId) const
{
    return EventScriptBounds(m_eventScriptMaps.lower_bound(_eventId), m_eventScriptMaps.upper_bound(_eventId));
}

SpellEffectMapBounds ObjectMgr::getSpellEffectBounds(uint32_t _data1) const
{
    return SpellEffectMapBounds(m_spellEffectMaps.lower_bound(_data1), m_spellEffectMaps.upper_bound(_data1));
}

bool ObjectMgr::checkForScripts(Player* _player, uint32_t _eventId)
{
    const EventScriptBounds eventScript = sObjectMgr.getEventScripts(_eventId);
    if (eventScript.first == eventScript.second)
        return false;

    for (auto itr = eventScript.first; itr != eventScript.second; ++itr)
        sEventMgr.AddEvent(this, &ObjectMgr::eventScriptsUpdate, _player, itr->second.eventId, EVENT_EVENT_SCRIPTS, itr->second.delay, 1, 0);

    return true;
}

bool ObjectMgr::checkForDummySpellScripts(Player* _player, uint32_t _data1)
{
    const SpellEffectMapBounds eventScript = sObjectMgr.getSpellEffectBounds(_data1);
    if (eventScript.first == eventScript.second)
        return false;

    for (auto itr = eventScript.first; itr != eventScript.second; ++itr)
        sEventMgr.AddEvent(this, &ObjectMgr::eventScriptsUpdate, _player, itr->second->eventId, EVENT_EVENT_SCRIPTS, itr->second->delay, 1, 0);

    return true;
}

void ObjectMgr::eventScriptsUpdate(Player* _player, uint32_t _nextEvent)
{
    const EventScriptBounds eventScript = sObjectMgr.getEventScripts(_nextEvent);

    for (auto itr = eventScript.first; itr != eventScript.second; ++itr)
    {
        if (itr->second.scripttype == EasyScriptTypes::SCRIPT_TYPE_SPELL_EFFECT || itr->second.scripttype == EasyScriptTypes::SCRIPT_TYPE_DUMMY)
        {
            switch (itr->second.function)
            {
                case ScriptCommands::SCRIPT_COMMAND_RESPAWN_GAMEOBJECT:
                {
                    Object* target = _player->getWorldMap()->getInterface()->getGameObjectNearestCoords(_player->GetPositionX(), _player->GetPositionY(), _player->GetPositionZ(), itr->second.data_1);
                    if (target == nullptr)
                        return;

                    dynamic_cast<GameObject*>(target)->despawn(1000, itr->second.data_2);
                } break;
                case ScriptCommands::SCRIPT_COMMAND_KILL_CREDIT:
                {
                    if (auto* questLog = _player->getQuestLogByQuestId(itr->second.data_2))
                    {
                        if (questLog->getQuestProperties()->required_mob_or_go[itr->second.data_5] >= 0)
                        {
                            const uint32_t requiredMob = questLog->getQuestProperties()->required_mob_or_go[itr->second.data_5];
                            const auto index = static_cast<uint8_t>(itr->second.data_5);
                            if (questLog->getMobCountByIndex(index) < requiredMob)
                            {
                                questLog->setMobCountForIndex(index, questLog->getMobCountByIndex(index) + 1);
                                questLog->sendUpdateAddKill(index);
                                questLog->updatePlayerFields();
                            }
                        }
                    }
                } break;
                default:
                    break;
            }
        }

        if (itr->second.scripttype == EasyScriptTypes::SCRIPT_TYPE_GAMEOBJECT || itr->second.scripttype == EasyScriptTypes::SCRIPT_TYPE_DUMMY)
        {
            switch (itr->second.function)
            {
                case ScriptCommands::SCRIPT_COMMAND_ACTIVATE_OBJECT:
                {
                    GameObject* gameObject;
                    MapScriptInterface* mapScript = _player->getWorldMap()->getInterface();
                    if ((itr->second.x || itr->second.y || itr->second.z) == 0)
                        gameObject = mapScript->getGameObjectNearestCoords(_player->GetPositionX(), _player->GetPositionY(), _player->GetPositionZ(), itr->second.data_1);
                    else
                        gameObject = mapScript->getGameObjectNearestCoords(static_cast<float>(itr->second.x), static_cast<float>(itr->second.y), static_cast<float>(itr->second.z), itr->second.data_1);

                    if (gameObject == nullptr)
                        return;

                    if (gameObject->getState() != GO_STATE_OPEN)
                        gameObject->setState(GO_STATE_OPEN);
                    else
                        gameObject->setState(GO_STATE_CLOSED);

                } break;
                default:
                    break;
            }
        }

        if (itr->second.nextevent != 0)
            sObjectMgr.checkForScripts(_player, itr->second.nextevent);
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Misc
void ObjectMgr::generateDatabaseGossipMenu(Object* _object, uint32_t _gossipMenuId, Player* _player, uint32_t _forcedTextId /*= 0*/)
{
    uint32_t textId = 2;

    if (_forcedTextId == 0)
    {
        auto gossipMenuTextStore = sMySQLStore.getGossipMenuInitTextId();
        for (auto& initItr : *gossipMenuTextStore)
        {
            if (initItr.first == _gossipMenuId)
            {
                textId = initItr.second.textId;
                break;
            }
        }
    }
    else
    {
        textId = _forcedTextId;
    }

    GossipMenu menu(_object->getGuid(), textId, _player->getSession()->language, _gossipMenuId);

    sQuestMgr.FillQuestMenu(dynamic_cast<Creature*>(_object), _player, menu);

    auto gossipEqualRange = sMySQLStore._gossipMenuItemsStores.equal_range(_gossipMenuId);
    for (const auto& itr : std::ranges::subrange(gossipEqualRange.first, gossipEqualRange.second))
    {
        // check requirements
        // 0 = none
        // 1 = has(active)Quest
        // 2 = has(finished)Quest
        // 3 = canGainXP
        // 4 = canNotGainXP

        if (itr.first == _gossipMenuId)
        {
            auto& gossipMenuItem = itr.second;
            if (gossipMenuItem.requirementType == 1 && !_player->hasQuestInQuestLog(gossipMenuItem.requirementData))
                continue;

            if (gossipMenuItem.requirementType == 2 && !_player->hasQuestFinished(gossipMenuItem.requirementData))
                continue;

            if (gossipMenuItem.requirementType == 3)
            {
                if (_player->canGainXp())
                    menu.addItem(gossipMenuItem.icon, gossipMenuItem.menuOptionText, gossipMenuItem.itemOrder, "", gossipMenuItem.onChooseData, _player->getSession()->localizedGossipOption(gossipMenuItem.onChooseData2));

                continue;
            }

            if (gossipMenuItem.requirementType == 4)
            {
                if (!_player->canGainXp())
                    menu.addItem(gossipMenuItem.icon, gossipMenuItem.menuOptionText, gossipMenuItem.itemOrder, "", gossipMenuItem.onChooseData, _player->getSession()->localizedGossipOption(gossipMenuItem.onChooseData2));

                continue;
            }

            menu.addItem(gossipMenuItem.icon, gossipMenuItem.menuOptionText, gossipMenuItem.itemOrder);
        }
    }

    menu.sendGossipPacket(_player);
}

// the confirmation of a dual talent specialization purchase out of a database gossip answers with this menu id
constexpr uint32_t DatabaseGossipDualSpecMenu = 0xFFFFFFF0;
constexpr uint32_t DualSpecCost = 10000000;

void ObjectMgr::generateDatabaseGossipOptionAndSubMenu(Object* _object, Player* _player, uint32_t _gossipItemId, uint32_t _gossipMenuId)
{
    sLogger.debug("GossipId: {}  gossipItemId: {}", _gossipMenuId, _gossipItemId);

    if (_gossipMenuId == DatabaseGossipDualSpecMenu)
    {
        GossipMenu::senGossipComplete(_player);

        if (!_player->hasEnoughCoinage(DualSpecCost))
        {
            _player->getSession()->sendNotification(_player->getSession()->localizedWorldSrv(NOT_ENOUGH_MONEY_DTS));
            return;
        }

        _player->modCoinage(-static_cast<int32_t>(DualSpecCost));
        _player->m_talentSpecsCount = 2;
        _player->castSpell(_player, 63624, true); // Show activate spec buttons
        _player->castSpell(_player, 63706, true); // Allow primary spec to be activated
        _player->castSpell(_player, 63707, true); // Allow secondary spec to be activated
        _player->saveToDB(false);
        return;
    }

    // bool openSubMenu = true;

    auto gossipEqualRange = sMySQLStore._gossipMenuItemsStores.equal_range(_gossipMenuId);
    for (const auto& itr : std::ranges::subrange(gossipEqualRange.first, gossipEqualRange.second))
    {
        if (itr.second.itemOrder == _gossipItemId)
        {
            // onChooseAction
            // 0 = None
            // 1 = sendPoiById (on_choose_data = poiId)
            // 2 = castSpell (on_choose_data = spellId)
            // 3 = sendTaxi (on_choose_data = taxiId, on_choose_data2 = modelId)
            // 4 = required standing (on_choose_data = factionId, on_choose_data2 = standing, on_choose_data3 = broadcastTextId)
            // 5 = close window (on_choose_data = poiId or 0)
            // 6 = toggleXPGain
            // 7 = vendor list
            // 8 = trainer list
            // 9 = taxi menu
            // 10 = spirit healer
            // 11 = innkeeper bind
            // 12 = banker
            // 13 = charter request
            // 14 = tabard designer
            // 15 = battlemaster
            // 16 = auctioneer
            // 17 = stable master
            // 18 = talent reset
            // 19 = pet talent reset
            // 20 = dual talent specialization purchase
            // 21 = npc function without server support, closes the window

            // onChooseData
            // depending on Action...
            const auto creature = _object->isCreature() ? _object->ToCreature() : nullptr;
            switch (itr.second.onChooseAction)
            {
            case 1:
            {
                generateDatabaseGossipMenu(_object, itr.second.nextGossipMenu, _player, itr.second.nextGossipMenuText);

                if (itr.second.onChooseData != 0)
                    _player->sendPoiById(itr.second.onChooseData);

            } break;
            case 2:
            {
                if (itr.second.onChooseData != 0)
                {
                    _player->castSpell(_player, sSpellMgr.getSpellInfo(itr.second.onChooseData), true);
                    GossipMenu::senGossipComplete(_player);
                }

            } break;
            case 3:
            {
                if (itr.second.onChooseData != 0)
                {
                    if (_object->isCreature())
                        _player->getSession()->sendTaxiMenu(_object->ToCreature());

                    GossipMenu::senGossipComplete(_player);
                }

            } break;
            case 4:
            {
                if (itr.second.onChooseData != 0)
                {
                    if (_player->getFactionStanding(itr.second.onChooseData) >= static_cast<int32_t>(itr.second.onChooseData2))
                        _player->castSpell(_player, sSpellMgr.getSpellInfo(itr.second.onChooseData3), true);
                    else
                        _player->broadcastMessage(_player->getSession()->localizedWorldSrv(itr.second.onChooseData4));

                    GossipMenu::senGossipComplete(_player);
                }

            } break;
            case 5:
            {
                if (itr.second.onChooseData != 0)
                    _player->sendPoiById(itr.second.onChooseData);

                GossipMenu::senGossipComplete(_player);

            } break;
            case 6:
            {
                if (_player->hasEnoughCoinage(itr.second.onChooseData))
                {
                    _player->modCoinage(-static_cast<int32_t>(itr.second.onChooseData));
                    _player->toggleXpGain();
                    GossipMenu::senGossipComplete(_player);
                }
            } break;
            case 7:
            {
                if (creature != nullptr)
                    _player->getSession()->sendInventoryList(creature);
            } break;
            case 8:
            {
                if (creature != nullptr)
                    _player->getSession()->sendTrainerList(creature);
            } break;
            case 9:
            {
                if (creature != nullptr)
                    _player->getSession()->sendTaxiMenu(creature);
            } break;
            case 10:
            {
                if (creature != nullptr)
                    _player->getSession()->sendSpiritHealerRequest(creature);
            } break;
            case 11:
            {
                if (creature != nullptr)
                    _player->getSession()->sendInnkeeperBind(creature);
            } break;
            case 12:
            {
                if (creature != nullptr)
                    _player->getSession()->sendBankerList(creature);
            } break;
            case 13:
            {
                if (creature != nullptr)
                    _player->getSession()->sendCharterRequest(creature);
            } break;
            case 14:
            {
                if (creature != nullptr)
                    _player->getSession()->sendTabardHelp(creature);
            } break;
            case 15:
            {
                if (creature != nullptr)
                    _player->getSession()->sendBattlegroundList(creature, 0);
            } break;
            case 16:
            {
                if (creature != nullptr)
                    _player->getSession()->sendAuctionList(creature);
            } break;
            case 17:
            {
                _player->getSession()->sendStabledPetList(_object->getGuid());
            } break;
            case 18:
            {
                GossipMenu::senGossipComplete(_player);
                _player->sendTalentResetConfirmPacket();
            } break;
            case 19:
            {
                GossipMenu::senGossipComplete(_player);
                _player->sendPetUnlearnConfirmPacket();
            } break;
            case 20:
            {
                if (_player->m_talentSpecsCount < 2)
                {
                    GossipMenu confirmMenu(_object->getGuid(), TXTID_DUALSPECPURCHASE, _player->getSession()->language, DatabaseGossipDualSpecMenu);
                    confirmMenu.addItem(GOSSIP_ICON_CHAT, 0, 1, _player->getSession()->localizedWorldSrv(PURCHASE_DTS), DualSpecCost, _player->getSession()->localizedWorldSrv(SURE_TO_PURCHASE_DTS));
                    confirmMenu.sendGossipPacket(_player);
                }
                else
                {
                    GossipMenu::senGossipComplete(_player);
                }
            } break;
            case 21:
            {
                GossipMenu::senGossipComplete(_player);
            } break;
            default: // action 0
            {
                generateDatabaseGossipMenu(_object, itr.second.nextGossipMenu, _player, itr.second.nextGossipMenuText);
            } break;
            }
        }
    }
}

void ObjectMgr::loadTrainerSpellSets()
{
    auto spellSetResult = sMySQLStore.getWorldDBQuery("SELECT * FROM trainer_properties_spellset WHERE min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0;", WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    if (spellSetResult != nullptr)
    {
        std::vector<TrainerSpell>* trainerSpells = nullptr;

        do
        {
            Field* fields = spellSetResult->fetch();

            const auto [spellSetItr, _] = m_trainerSpellSet.try_emplace(fields[0].asUint32(), Util::LazyInstanceCreator([] {
                return std::make_unique<std::vector<TrainerSpell>>();
            }));
            trainerSpells = spellSetItr->second.get();

            auto* const fields2 = spellSetResult->fetch();

            TrainerSpell ts;
            ts.cost = fields2[5].asUint32();
            ts.requiredSpell[0] = fields2[6].asUint32();
            ts.requiredSkillLine = fields2[7].asUint16();
            ts.requiredSkillLineValue = fields2[8].asUint32();
            ts.requiredLevel = fields2[9].asUint32();
            ts.deleteSpell = fields2[10].asUint32();
            ts.isStatic = fields2[11].asUint32();

            if (!resolveTrainerSpell(fields[0].asUint32(), fields2[3].asUint32(), fields2[4].asUint32(), ts))
                continue;

            trainerSpells->push_back(ts);
        } while (spellSetResult->nextRow());

        sLogger.info("LoadTrainers : {} TrainerSpellSet loaded", static_cast<uint32_t>(m_trainerSpellSet.size()));
    }
}

bool ObjectMgr::resolveTrainerSpell(uint32_t _setId, uint32_t _castSpellId, uint32_t _learnSpellId, TrainerSpell& ts) const
{
    if (_castSpellId != 0)
    {
        ts.castSpell = sSpellMgr.getSpellInfo(_castSpellId);
        if (ts.castSpell != nullptr)
        {
            // Check that the castable spell has learn spell effect
            for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
            {
                if (ts.castSpell->getEffect(i) == SPELL_EFFECT_LEARN_SPELL)
                {
                    ts.castRealSpell = sSpellMgr.getSpellInfo(ts.castSpell->getEffectTriggerSpell(i));
                    if (ts.castRealSpell == nullptr)
                    {
                        sLogger.failure("LoadTrainers : TrainerSpellSet {} contains cast spell {} that is non-teaching", _setId, _castSpellId);
                        return false;
                    }

                    break;
                }
            }
        }
    }

    if (_learnSpellId != 0)
        ts.learnSpell = sSpellMgr.getSpellInfo(_learnSpellId);

    // a teaching spell is cast: its learn effects give the real spells, its skill effects the skill lines
    if (ts.castSpell == nullptr && ts.learnSpell != nullptr && ts.learnSpell->hasEffect(SPELL_EFFECT_LEARN_SPELL))
    {
        ts.castSpell = ts.learnSpell;
        ts.learnSpell = nullptr;
        for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (ts.castSpell->getEffect(i) == SPELL_EFFECT_LEARN_SPELL)
            {
                ts.castRealSpell = sSpellMgr.getSpellInfo(ts.castSpell->getEffectTriggerSpell(i));
                break;
            }
        }
    }

    if (ts.castSpell == nullptr && ts.learnSpell == nullptr)
        return false;

    if (ts.castSpell != nullptr && ts.castRealSpell == nullptr)
        return false;

    // Check if spell teaches a primary profession skill
    if (ts.requiredSkillLine == 0 && ts.castRealSpell != nullptr)
        ts.isPrimaryProfession = ts.castRealSpell->isPrimaryProfession();

    // Add all required spells
    const auto spellInfo = ts.castRealSpell != nullptr ? ts.castSpell : ts.learnSpell;
    const auto requiredSpells = sSpellMgr.getSpellsRequiredRangeForSpell(spellInfo->getId());
    for (const auto& itr : requiredSpells)
    {
        for (auto& requiredSpell : ts.requiredSpell)
        {
            if (requiredSpell == itr.second)
                break;

            if (requiredSpell != 0)
                continue;

            requiredSpell = itr.second;
            break;
        }
    }

    return true;
}

void ObjectMgr::addTrainerSpell(uint32_t _setId, TrainerSpell const& _spell)
{
    const auto [spellSetItr, _] = m_trainerSpellSet.try_emplace(_setId, Util::LazyInstanceCreator([] {
        return std::make_unique<std::vector<TrainerSpell>>();
    }));
    spellSetItr->second->push_back(_spell);

    // every trainer of the set offers one spell more
    for (const auto& trainer : m_trainers | std::views::values)
        if (trainer->spellset_id == _setId)
            trainer->SpellCount = static_cast<uint32_t>(spellSetItr->second->size());
}

std::vector<TrainerSpell> const* ObjectMgr::getTrainerSpellSetById(uint32_t _id) const
{
    auto itr = m_trainerSpellSet.find(_id);
    return itr != m_trainerSpellSet.cend() ? itr->second.get() : nullptr;
}

void ObjectMgr::loadTrainers()
{
    std::string normalTalkMessage = "DMSG";

    // the trainer row of the highest build up to the build of this server
    if (auto trainerResult = sMySQLStore.getWorldDBQuery("SELECT * FROM trainer_properties base WHERE expansion=(SELECT MAX(expansion) FROM trainer_properties buildspecific "
        "WHERE base.entry = buildspecific.entry AND (expansion BETWEEN %u AND %u OR expansion = %u));", WoW::getConfigFirstExpansion(), WoW::getConfigLastInheritedExpansion(), WoW::getConfigExpansion()))
    {
        do
        {
            auto* const fields = trainerResult->fetch();
            const auto entry = fields[0].asUint32();
            const auto spellSetId = fields[12].asUint32();

            // a set without rows for this build means the creature does not train in this build
            const auto* trainerSpellSet = getTrainerSpellSetById(spellSetId);
            if (trainerSpellSet == nullptr)
            {
                sLogger.debugDbTables("ObjectMgr::loadTrainers : trainer {} has no spells in spellset {} for this build, skipping.", entry, spellSetId);
                continue;
            }

            const auto spellCount = static_cast<uint32_t>(trainerSpellSet->size());

            if (spellCount == 0)
                continue;

            const auto [trainerItr, _] = m_trainers.try_emplace(entry, Util::LazyInstanceCreator([] {
                return std::make_unique<Trainer>();
            }));

            auto* trainer = trainerItr->second.get();
            trainer->RequiredSkill = fields[2].asUint16();
            trainer->RequiredSkillLine = fields[3].asUint32();
            trainer->RequiredClass = fields[4].asUint32();
            trainer->RequiredRace = fields[5].asUint32();
            trainer->RequiredRepFaction = fields[6].asUint32();
            trainer->RequiredRepValue = fields[7].asUint32();
            trainer->TrainerType = fields[8].asUint32();
            trainer->Can_Train_Gossip_TextId = fields[10].asUint32();
            trainer->Cannot_Train_GossipTextId = fields[11].asUint32();
            trainer->spellset_id = fields[12].asUint32();
            trainer->can_train_max_level = fields[13].asUint32();
            trainer->can_train_min_skill_value = fields[14].asUint32();
            trainer->can_train_max_skill_value = fields[15].asUint32();

            if (!trainer->Can_Train_Gossip_TextId)
                trainer->Can_Train_Gossip_TextId = 1;
            if (!trainer->Cannot_Train_GossipTextId)
                trainer->Cannot_Train_GossipTextId = 1;

            std::string temp = fields[9].asCString();
            if (temp.length())
                trainer->UIMessage = temp;
            else
                trainer->UIMessage = normalTalkMessage;

            trainer->SpellCount = spellCount;

        } while (trainerResult->nextRow());

        sLogger.info("ObjectMgr : {} trainers loaded.", static_cast<uint32_t>(m_trainers.size()));
    }
}

Trainer const* ObjectMgr::getTrainer(uint32_t _entry) const
{
    const auto iter = m_trainers.find(_entry);
    if (iter == m_trainers.end())
        return nullptr;

    return iter->second.get();
}

void ObjectMgr::loadCreatureDisplayInfo()
{
    for (const auto& displayInfoEntry : sCreatureDisplayInfoStore | std::views::values)
    {
        CreatureDisplayInfoData data;
        data.id = displayInfoEntry.id;
        data.modelId = displayInfoEntry.modelId;
        data.extendedDisplayInfoId = displayInfoEntry.extendedDisplayInfoId;
        data.creatureModelScale = displayInfoEntry.creatureModelScale;
        data.modelInfo = sCreatureModelDataStore.lookupEntry(data.modelId);
        if (data.modelInfo != nullptr)
        {
            if (data.modelInfo->modelName.find("InvisibleStalker") != std::string::npos)
                data.isModelInvisibleStalker = true;
        }

        m_creatureDisplayInfoData.insert(std::make_pair(displayInfoEntry.id, data));
    }
}

CreatureDisplayInfoData const* ObjectMgr::getCreatureDisplayInfoData(uint32_t _displayId) const
{
    const auto itr = m_creatureDisplayInfoData.find(_displayId);
    if (itr == m_creatureDisplayInfoData.cend())
        return nullptr;

    return &itr->second;
}

GameObject* ObjectMgr::createGameObjectByGuid(uint32_t _id, uint32_t _guid)
{
    GameObjectProperties const* gameobjectProperties = sMySQLStore.getGameObjectProperties(_id);
    if (gameobjectProperties == nullptr)
        return nullptr;

    GameObject* gameObject;

    const uint64_t createdGuid = uint64_t((uint64_t(HIGHGUID_TYPE_GAMEOBJECT) << 32) | _guid);

    switch (gameobjectProperties->type)
    {
        case GAMEOBJECT_TYPE_DOOR:
            gameObject = new GameObject_Door(createdGuid);
            break;
        case GAMEOBJECT_TYPE_BUTTON:
            gameObject = new GameObject_Button(createdGuid);
            break;
        case GAMEOBJECT_TYPE_QUESTGIVER:
            gameObject = new GameObject_QuestGiver(createdGuid);
            break;
        case GAMEOBJECT_TYPE_CHEST:
            gameObject = new GameObject_Chest(createdGuid);
            break;
        case GAMEOBJECT_TYPE_TRAP:
            gameObject = new GameObject_Trap(createdGuid);
            break;
        case GAMEOBJECT_TYPE_CHAIR:
            gameObject = new GameObject_Chair(createdGuid);
            break;
        case GAMEOBJECT_TYPE_SPELL_FOCUS:
            gameObject = new GameObject_SpellFocus(createdGuid);
            break;
        case GAMEOBJECT_TYPE_GOOBER:
            gameObject = new GameObject_Goober(createdGuid);
            break;
        case GAMEOBJECT_TYPE_TRANSPORT:
            gameObject = new GameObject_Transport(createdGuid);
            break;
        case GAMEOBJECT_TYPE_CAMERA:
            gameObject = new GameObject_Camera(createdGuid);
            break;
        case GAMEOBJECT_TYPE_FISHINGNODE:
            gameObject = new GameObject_FishingNode(createdGuid);
            break;
        case GAMEOBJECT_TYPE_RITUAL:
            gameObject = new GameObject_Ritual(createdGuid);
            break;
        case GAMEOBJECT_TYPE_SPELLCASTER:
            gameObject = new GameObject_SpellCaster(createdGuid);
            break;
        case GAMEOBJECT_TYPE_MEETINGSTONE:
            gameObject = new GameObject_Meetingstone(createdGuid);
            break;
        case GAMEOBJECT_TYPE_FLAGSTAND:
            gameObject = new GameObject_FlagStand(createdGuid);
            break;
        case GAMEOBJECT_TYPE_FISHINGHOLE:
            gameObject = new GameObject_FishingHole(createdGuid);
            break;
        case GAMEOBJECT_TYPE_FLAGDROP:
            gameObject = new GameObject_FlagDrop(createdGuid);
            break;
        case GAMEOBJECT_TYPE_BARBER_CHAIR:
            gameObject = new GameObject_BarberChair(createdGuid);
            break;
        case GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING:
            gameObject = new GameObject_Destructible(createdGuid);
            break;
        default:
            gameObject = new GameObject(createdGuid);
            break;
    }

    gameObject->SetGameObjectProperties(gameobjectProperties);

    return gameObject;
}

void ObjectMgr::loadInstanceEncounters()
{
    const auto startTime = Util::TimeNow();

    //                                                 0         1            2                3               4       5
    auto result = WorldDatabase.query("SELECT entry, creditType, creditEntry, lastEncounterDungeon, comment, mapid FROM instance_encounters");
    if (result == nullptr)
    {
        sLogger.debug(">> Loaded 0 instance encounters, table is empty!");
        return;
    }

    // before 3.x the encounters have no client data, the table names their map
    const bool hasEncounterData = WoW::isServerContentAtLeast(WoW::Expansion::_WotLK);
    std::map<uint32_t, WDB::Structures::DungeonEncounterEntry const*> dungeonLastBosses;

    uint32_t count = 0;
    do
    {
        Field* fields = result->fetch();
        auto entry = fields[0].asUint32();
        auto creditType = fields[1].asUint8();
        auto creditEntry = fields[2].asUint32();
        auto lastEncounterDungeon = fields[3].asUint16();
        auto dungeonEncounterName = fields[4].asCString();

        const auto mapId = fields[5].asUint32();

        WDB::Structures::DungeonEncounterEntry const* dungeonEncounter = nullptr;
        if (hasEncounterData)
        {
            dungeonEncounter = sDungeonEncounterStore.lookupEntry(entry);
            if (dungeonEncounter == nullptr)
            {
                sLogger.debugDbTables("Table `instance_encounters` has an invalid encounter id {}, skipped!", entry);
                continue;
            }

            dungeonEncounterName = dungeonEncounter->encounterName;
        }

        if (lastEncounterDungeon && sLfgMgr.GetLFGDungeon(lastEncounterDungeon) == 0)
        {
            sLogger.debugDbTables("Table `instance_encounters` has an encounter {} ({}) marked as final for invalid dungeon id {}, skipped!", entry, dungeonEncounterName, lastEncounterDungeon);
            continue;
        }

        if (hasEncounterData && lastEncounterDungeon)
        {
            const auto itr = dungeonLastBosses.find(lastEncounterDungeon);
            if (itr != dungeonLastBosses.end())
            {
                const auto itrEncounterName = itr->second->encounterName;
                sLogger.debugDbTables("Table `instance_encounters` specified encounter {} ({}) as last encounter but {} ({}) is already marked as one, skipped!", entry, dungeonEncounterName, itr->second->id, itrEncounterName);
                continue;
            }

            dungeonLastBosses[lastEncounterDungeon] = dungeonEncounter;
        }

        switch (creditType)
        {
        case ENCOUNTER_CREDIT_KILL_CREATURE:
        {
            const auto creatureprop = sMySQLStore.getCreatureProperties(creditEntry);
            if (creatureprop == nullptr)
            {
                sLogger.debugDbTables("Table `instance_encounters` has an invalid creature (entry {}) linked to the encounter {} ({}), skipped!", creditEntry, entry, dungeonEncounterName);
                continue;
            }
            const_cast<CreatureProperties*>(creatureprop)->extra_a9_flags |= 0x10000000; // Flagged Dungeon Boss
            break;
        }
        case ENCOUNTER_CREDIT_CAST_SPELL:
        {
            if (sSpellMgr.getSpellInfo(creditEntry) == nullptr)
            {
                sLogger.debugDbTables("Table `instance_encounters` has an invalid spell (entry {}) linked to the encounter {} ({}), skipped!", creditEntry, entry, dungeonEncounterName);
                continue;
            }
            break;
        }
        default:
        {
            sLogger.debugDbTables("Table `instance_encounters` has an invalid credit type ({}) for encounter {} ({}), skipped!", creditType, entry, dungeonEncounterName);
            continue;
        }
        }

        // stored by map and difficulty of the client data, by the map of the table without it
        const uint32_t storeKey = dungeonEncounter != nullptr
            ? uint32_t(uint16_t(dungeonEncounter->mapId) | (uint32_t(dungeonEncounter->difficulty) << 16))
            : mapId;
        DungeonEncounterList& encounters = m_dungeonEncounterStore[storeKey];
        encounters.emplace_back(std::make_unique<DungeonEncounter>(dungeonEncounter, EncounterCreditType(creditType), creditEntry, lastEncounterDungeon));
        ++count;
    } while (result->nextRow());

    sLogger.info("ObjectMgr : Loaded {} instance encounters in {} ms", count, static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));
}

DungeonEncounterList const* ObjectMgr::getDungeonEncounterList(uint32_t _mapId, uint8_t _difficulty) const
{
    // from 3.x on the encounters are stored per difficulty
    const uint32_t storeKey = WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK)
        ? uint32_t(uint16_t(_mapId) | (uint32_t(_difficulty) << 16))
        : _mapId;
    std::unordered_map<uint32_t, DungeonEncounterList>::const_iterator itr = m_dungeonEncounterStore.find(storeKey);
    // 6.x: an encounter without difficulty counts for every difficulty of its map
    if (itr == m_dungeonEncounterStore.end() && WoW::isServerExpansionAtLeast(WoW::Expansion::_WoD))
        itr = m_dungeonEncounterStore.find(uint32_t(uint16_t(_mapId)));
    if (itr != m_dungeonEncounterStore.end())
        return &itr->second;
    return nullptr;
}

void ObjectMgr::loadCreatureMovementOverrides()
{
    const auto startTime = Util::TimeNow();
    uint32_t count = 0;

    m_creatureMovementOverrides.clear();

    auto result = WorldDatabase.query("SELECT SpawnId, Ground, Swim, Flight, Rooted, Chase, Random from creature_movement_override");
    if (!result)
    {
        sLogger.info("CreatureMovementOverrides : Loaded 0 creature movement overrides. DB table `creature_movement_override` is empty!");
        return;
    }

    do
    {
        Field* fields = result->fetch();
        uint32_t spawnId = fields[0].asUint32();

        auto spawnResult = WorldDatabase.query("SELECT * FROM creature_spawns WHERE id = %u", spawnId);
        if (spawnResult == nullptr)
        {
            sLogger.failure("Creature (SpawnId: {}) does not exist but has a record in `creature_movement_override`", spawnId);
            continue;
        }

        CreatureMovementData& movement = m_creatureMovementOverrides[spawnId];
        movement.Ground = static_cast<CreatureGroundMovementType>(fields[1].asUint8());
        movement.Swim = fields[2].asBool();
        movement.Flight = static_cast<CreatureFlightMovementType>(fields[3].asUint8());
        movement.Rooted = fields[4].asBool();
        movement.Chase = static_cast<CreatureChaseMovementType>(fields[5].asUint8());
        movement.Random = static_cast<CreatureRandomMovementType>(fields[6].asUint8());

        checkCreatureMovement(spawnId, movement);
        ++count;

    } while (result->nextRow());

    sLogger.info("ObjectMgr :  Loaded {} movement overrides in {} ms", count, static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)));
}

void ObjectMgr::checkCreatureMovement(uint32_t /*id*/, CreatureMovementData& _creatureMovement)
{
    if (_creatureMovement.Ground >= CreatureGroundMovementType::Max)
        _creatureMovement.Ground = CreatureGroundMovementType::Run;

    if (_creatureMovement.Flight >= CreatureFlightMovementType::Max)
        _creatureMovement.Flight = CreatureFlightMovementType::None;

    if (_creatureMovement.Chase >= CreatureChaseMovementType::Max)
        _creatureMovement.Chase = CreatureChaseMovementType::Run;

    if (_creatureMovement.Random >= CreatureRandomMovementType::Max)
        _creatureMovement.Random = CreatureRandomMovementType::Walk;
}

CreatureMovementData const* ObjectMgr::getCreatureMovementOverride(uint32_t _spawnId) const
{
    const auto itr = m_creatureMovementOverrides.find(_spawnId);
    if (itr != m_creatureMovementOverrides.end())
        return &itr->second;
    return nullptr;
}

void ObjectMgr::loadWorldStateTemplates()
{
    auto result = WorldDatabase.queryNA("SELECT DISTINCT map FROM worldstate_templates ORDER BY map;");
    if (result == nullptr)
        return;

    do
    {
        Field* field = result->fetch();
        uint32_t mapId = field[0].asUint32();

        m_worldstateTemplates.emplace(mapId, std::make_unique<WorldStateMap>());
    } while (result->nextRow());

    result = WorldDatabase.queryNA("SELECT map, zone, field, value FROM worldstate_templates;");
    if (result == nullptr)
        return;

    do
    {
        Field* field = result->fetch();
        WorldState worldState;

        uint32_t mapId = field[0].asUint32();
        uint32_t zone = field[1].asUint32();
        worldState.field = field[2].asUint32();
        worldState.value = field[3].asUint32();

        auto itr = m_worldstateTemplates.find(mapId);
        if (itr == m_worldstateTemplates.end())
            continue;

        itr->second->emplace(zone, worldState);
    } while (result->nextRow());
}

WorldStateMap const* ObjectMgr::getWorldStatesForMap(uint32_t _map) const
{
    const auto itr = m_worldstateTemplates.find(_map);
    if (itr == m_worldstateTemplates.end())
        return nullptr;
    return itr->second.get();
}

void ObjectMgr::loadCreatureTimedEmotes()
{
    auto result = WorldDatabase.query("SELECT * FROM creature_timed_emotes order by rowid asc");
    if (!result)
        return;

    uint32_t count = 0;
    do
    {
        Field* field = result->fetch();
        uint32_t spawnId = field[0].asUint32();

        const auto [timedEmoteItr, _] = m_timedEmotes.try_emplace(spawnId, Util::LazyInstanceCreator([] {
            return std::make_unique<TimedEmoteList>();
        }));

        const auto& timedEmotes = timedEmoteItr->second->emplace_back(std::make_unique<SpawnTimedEmotes>());
        timedEmotes->type = field[2].asUint8();
        timedEmotes->value = field[3].asUint32();
        timedEmotes->msg = field[4].asCString();
        timedEmotes->msg_type = field[5].asUint8();
        timedEmotes->msg_lang = field[6].asUint8();
        timedEmotes->expire_after = field[7].asUint32();

        ++count;
    } while (result->nextRow());

    sLogger.info("ObjectMgr : {} timed emotes cached.", count);
}

TimedEmoteList* ObjectMgr::getTimedEmoteList(uint32_t _spawnId) const
{
    const auto timedEmotesPair = m_timedEmotes.find(_spawnId);
    if (timedEmotesPair != m_timedEmotes.end())
        return timedEmotesPair->second.get();

    return nullptr;
}

void ObjectMgr::generateLevelUpInfo()
{
    struct MissingLevelData
    {
        uint32_t _level{0};
        uint8_t _race{};
        uint8_t _class{};
    };

    std::vector<MissingLevelData> _missingHealthLevelData;
    std::vector<MissingLevelData> _missingStatLevelData;

    uint32_t levelstat_counter = 0;
    uint32_t class_levelstat_counter = 0;

    for (uint8_t currentClass = WARRIOR; currentClass < MAX_PLAYER_CLASSES; ++currentClass)
    {
        auto playerClass = static_cast<Classes>(currentClass);
        for (uint32_t raceId : std::views::keys(sChrRacesStore))
        {
            const auto currentRace = static_cast<uint8_t>(raceId);
            auto playerRace = static_cast<Races>(currentRace);

            // the player create info of the build decides which class/race pairs exist
            if (sMySQLStore.getPlayerCreateInfo(currentRace, currentClass) == nullptr)
            {
                sLogger.debugDbTables("ObjectMgr : no player create info for class {} and race {}, no level info generated.", currentClass, currentRace);
                continue;
            }

            const auto [lvlMapItr, mapInserted] = m_levelInfo.insert_or_assign(std::make_pair(playerRace, playerClass), std::make_unique<LevelMap>());
            auto* levelMap = lvlMapItr->second.get();

            for (uint32_t level = 1; level <= worldConfig.player.playerLevelCap; ++level)
            {
                const auto [lvlInfoItr, infoInserted] = levelMap->insert_or_assign(level, std::make_unique<LevelInfo>());
                auto* levelInfo = lvlInfoItr->second.get();

                if (auto* playerClassLevelstats = sMySQLStore.getPlayerClassLevelStats(level, static_cast<uint8_t>(playerClass)))
                {
                    levelInfo->HP = playerClassLevelstats->health;
                    levelInfo->Mana = playerClassLevelstats->mana;
                    ++class_levelstat_counter;
                }
                else
                {
                    levelInfo->HP = 0;
                    levelInfo->Mana = 0;
                    _missingHealthLevelData.push_back({level, currentRace, currentClass});
                }

                if (auto* playerLevelstats = sMySQLStore.getPlayerLevelstats(level, static_cast<uint8_t>(playerRace), static_cast<uint8_t>(playerClass)))
                {
                    levelInfo->Stat[0] = playerLevelstats->strength;
                    levelInfo->Stat[1] = playerLevelstats->agility;
                    levelInfo->Stat[2] = playerLevelstats->stamina;
                    levelInfo->Stat[3] = playerLevelstats->intellect;
                    levelInfo->Stat[4] = playerLevelstats->spirit;
                    ++levelstat_counter;
                }
                else
                {
                    for (unsigned int& id : levelInfo->Stat)
                        id = 0;

                    _missingStatLevelData.push_back({level, currentRace, currentClass});
                }
            }
        }
    }

    sLogger.info("ObjectMgr : {} levelstats and {} classlevelstats applied from db.", levelstat_counter, class_levelstat_counter);

    // generate missing data
    uint32_t hp_counter = 0;
    for (auto missingHP : _missingHealthLevelData)
    {
        uint32_t TotalHealthGain = 0;
        uint32_t TotalManaGain = 0;

        // use legacy gaining
        switch (missingHP._class)
        {
            case WARRIOR:
                if (missingHP._level < 13) TotalHealthGain += 19;
                else if (missingHP._level < 36) TotalHealthGain += missingHP._level + 6;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 206;
                else TotalHealthGain += 2 * missingHP._level - 30;
                break;
            case HUNTER:
                if (missingHP._level < 13) TotalHealthGain += 17;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 161;
                else TotalHealthGain += missingHP._level + 4;

                if (missingHP._level < 11) TotalManaGain += 29;
                else if (missingHP._level < 27) TotalManaGain += missingHP._level + 18;
                else if (missingHP._level > 60) TotalManaGain += missingHP._level + 150;
                else TotalManaGain += 45;
                break;
            case ROGUE:
                if (missingHP._level < 15) TotalHealthGain += 17;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 191;
                else TotalHealthGain += missingHP._level + 2;
                break;
            case DRUID:
                if (missingHP._level < 17) TotalHealthGain += 17;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 176;
                else TotalHealthGain += missingHP._level;

                if (missingHP._level < 26) TotalManaGain += missingHP._level + 20;
                else if (missingHP._level > 60) TotalManaGain += missingHP._level + 150;
                else TotalManaGain += 45;
                break;
            case MAGE:
                if (missingHP._level < 23) TotalHealthGain += 15;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 190;
                else TotalHealthGain += missingHP._level - 8;

                if (missingHP._level < 28) TotalManaGain += missingHP._level + 23;
                else if (missingHP._level > 60) TotalManaGain += missingHP._level + 115;
                else TotalManaGain += 51;
                break;
            case SHAMAN:
                if (missingHP._level < 16) TotalHealthGain += 17;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 157;
                else TotalHealthGain += missingHP._level + 1;

                if (missingHP._level < 22) TotalManaGain += missingHP._level + 19;
                else if (missingHP._level > 60) TotalManaGain += missingHP._level + 175;
                else TotalManaGain += 49;
                break;
            case WARLOCK:
                if (missingHP._level < 17) TotalHealthGain += 17;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 192;
                else TotalHealthGain += missingHP._level - 2;

                if (missingHP._level < 30) TotalManaGain += missingHP._level + 21;
                else if (missingHP._level > 60) TotalManaGain += missingHP._level + 121;
                else TotalManaGain += 51;
                break;
            case PALADIN:
                if (missingHP._level < 14) TotalHealthGain += 18;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 167;
                else TotalHealthGain += missingHP._level + 4;

                if (missingHP._level < 30) TotalManaGain += missingHP._level + 17;
                else if (missingHP._level > 60) TotalManaGain += missingHP._level + 131;
                else TotalManaGain += 42;
                break;
            case PRIEST:
                if (missingHP._level < 21) TotalHealthGain += 15;
                else if (missingHP._level > 60) TotalHealthGain += missingHP._level + 157;
                else TotalHealthGain += missingHP._level - 6;

                if (missingHP._level < 22) TotalManaGain += missingHP._level + 22;
                else if (missingHP._level < 32) TotalManaGain += missingHP._level + 37;
                else if (missingHP._level > 60) TotalManaGain += missingHP._level + 207;
                else TotalManaGain += 54;
                break;
            case DEATHKNIGHT:
                TotalHealthGain += 92;
                break;
            default:
                TotalHealthGain += 15;
                TotalManaGain += 45;
                break;
        }

        if (auto level_info = sObjectMgr.getLevelInfo(missingHP._race, missingHP._class, missingHP._level))
        {
            level_info->HP = level_info->HP + TotalHealthGain;
            level_info->Mana = level_info->Mana + TotalManaGain;
            ++hp_counter;
        }
    }

    uint32_t stat_counter = 0;
    for (auto missingStat : _missingStatLevelData)
    {
        if (auto level_info = sObjectMgr.getLevelInfo(missingStat._race, missingStat._class, missingStat._level))
        {
            for (uint8_t id = 0; id < 5; ++id)
            {
                uint32_t val = GainStat(static_cast<uint16_t>(missingStat._level), missingStat._class, id);
                level_info->Stat[id] = level_info->Stat[id] + val;
            }

            ++stat_counter;
        }
    }

    sLogger.info("ObjectMgr : {} level up information generated.", (stat_counter + hp_counter));
}

LevelInfo* ObjectMgr::getLevelInfo(uint32_t _race, uint32_t _class, uint32_t _level) const
{
    for (const auto& levelInfoPair : m_levelInfo)
    {
        if (levelInfoPair.first.first == _race && levelInfoPair.first.second == _class)
        {
            if (_level > worldConfig.player.playerLevelCap)
                _level = worldConfig.player.playerLevelCap;

            const auto levelInfoMap = levelInfoPair.second->find(_level);
            if (levelInfoMap == levelInfoPair.second->end())
            {
                sLogger.info("GetLevelInfo : No level information found for level {}!", _level);
                return nullptr;
            }

            return levelInfoMap->second.get();
        }
    }

    return nullptr;
}

Pet* ObjectMgr::createPet(uint32_t _entry, WDB::Structures::SummonPropertiesEntry const* properties)
{
    const uint32_t guid = ++m_hiPetGuid;
    return new Pet(WoWGuid(guid, _entry, static_cast<uint32_t>(HIGHGUID_TYPE_PET)), properties);
}

void ObjectMgr::loadPetSpellCooldowns()
{
    for (auto const& creatureSpellData : sCreatureSpellDataStore | std::views::values)
    {
        for (uint8_t j = 0; j < 3; ++j)
        {
            uint32_t spellId = creatureSpellData.spells[j];
            uint32_t cooldown = creatureSpellData.cooldowns[j] * 10;

            if (spellId != 0 && cooldown != 0)
            {
                m_petSpellCooldowns.try_emplace(spellId, cooldown);
            }
        }
    }
}

uint32_t ObjectMgr::getPetSpellCooldown(uint32_t _spellId)
{
    const auto petCooldownPair = m_petSpellCooldowns.find(_spellId);
    if (petCooldownPair != m_petSpellCooldowns.end())
        return petCooldownPair->second;

    if (const auto spellInfo = sSpellMgr.getSpellInfo(_spellId))
    {
        if (spellInfo->getRecoveryTime() != 0 || spellInfo->getCategoryRecoveryTime() != 0)
            return std::max(spellInfo->getRecoveryTime(), spellInfo->getCategoryRecoveryTime());

        return spellInfo->getStartRecoveryTime();
    }

    return 0;
}

std::unique_ptr<Item> ObjectMgr::loadItem(uint32_t _lowGuid)
{
    auto result = CharacterDatabase.query("SELECT * FROM playeritems WHERE guid = %u", _lowGuid);
    std::unique_ptr<Item> item = nullptr;
    if (result)
    {
        if (const auto itemProperties = sMySQLStore.getItemProperties(result->fetch()[2].asUint32()))
        {
            if (itemProperties->InventoryType == INVTYPE_BAG)
            {
                item = std::make_unique<Container>(HIGHGUID_TYPE_CONTAINER, _lowGuid);
                dynamic_cast<Container*>(item.get())->loadFromDB(result->fetch());
            }
            else
            {
                item = std::make_unique<Item>();
                item->init(HIGHGUID_TYPE_ITEM, _lowGuid);
                item->loadFromDB(result->fetch(), nullptr, false);
            }
        }
    }

    return item;
}

std::unique_ptr<Item> ObjectMgr::createItem(uint32_t _entry, Player* _playerOwner)
{
    ItemProperties const* itemProperties = sMySQLStore.getItemProperties(_entry);
    if (itemProperties == nullptr)
        return nullptr;

    if (itemProperties->InventoryType == INVTYPE_BAG)
    {
        auto container = std::make_unique<Container>(HIGHGUID_TYPE_CONTAINER, generateLowGuid(HIGHGUID_TYPE_CONTAINER));
        container->create(_entry, _playerOwner);
        container->setStackCount(1);
        return container;
    }

    auto item = std::make_unique<Item>();
    item->init(HIGHGUID_TYPE_ITEM, generateLowGuid(HIGHGUID_TYPE_ITEM));
    item->create(_entry, _playerOwner);
    item->setStackCount(1);

    if (_playerOwner != nullptr)
    {
        const uint32_t* playedTime = _playerOwner->getPlayedTime();
        item->setCreatePlayedTime(playedTime[1]);
    }

    return item;
}

void ObjectMgr::setHighestGuids()
{
    auto result = CharacterDatabase.query("SELECT MAX(guid) FROM characters");
    if (result)
    {
        m_hiPlayerGuid = result->fetch()[0].asUint32();
    }

    result = CharacterDatabase.query("SELECT MAX(guid) FROM playeritems");
    if (result)
    {
        m_hiItemGuid = result->fetch()[0].asUint32();
    }

    result = WorldDatabase.query("SELECT MAX(entry) FROM item_pages");
    if (result)
    {
        m_hiItemPageEntry = result->fetch()[0].asUint32();
    }

    result = CharacterDatabase.query("SELECT MAX(guid) FROM corpses");
    if (result)
    {
        m_hiCorpseGuid = result->fetch()[0].asUint32();
    }

    result = sMySQLStore.getWorldDBQuery("SELECT MAX(id) FROM creature_spawns WHERE min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0 AND event_entry = 0", WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    if (result)
    {
        do
        {
            m_hiCreatureSpawnId = result->fetch()[0].asUint32();
        } while (result->nextRow());
    }

    result = sMySQLStore.getWorldDBQuery("SELECT MAX(id) FROM gameobject_spawns WHERE min_expansion <= %u AND max_expansion >= %u AND (timeline_mask & %u) <> 0 AND event_entry = 0", WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineExpansion(), WoW::getConfigTimelineMask());
    if (result)
    {
        do
        {
            m_hiGameObjectSpawnId = result->fetch()[0].asUint32();
        } while (result->nextRow());
    }

    result = CharacterDatabase.query("SELECT MAX(group_id) FROM `groups`");
    if (result)
    {
        m_hiGroupId = result->fetch()[0].asUint32();
    }

    result = CharacterDatabase.query("SELECT MAX(charterid) FROM charters");
    if (result)
    {
        m_hiCharterId = result->fetch()[0].asUint32();
    }

    result = CharacterDatabase.query("SELECT MAX(guildid) FROM guilds");
    if (result)
    {
        m_hiGuildId = result->fetch()[0].asUint32();
    }

    result = CharacterDatabase.query("SELECT MAX(UID) FROM playerbugreports");
    if (result != nullptr)
    {
        m_reportId = result->fetch()[0].asUint32() + 1;
    }

    result = CharacterDatabase.query("SELECT MAX(message_id) FROM mailbox");
    if (result)
    {
        m_mailId = result->fetch()[0].asUint32() + 1;
    }

    result = CharacterDatabase.query("SELECT MAX(setGUID) FROM equipmentsets");
    if (result != nullptr)
    {
        m_setGuid = result->fetch()[0].asUint32() + 1;
    }

    // void storage came with 4.x
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        result = CharacterDatabase.query("SELECT MAX(itemId) FROM character_void_storage");
        if (result != nullptr)
            m_voidItemId = uint64_t(result->fetch()[0].asUint32() + 1);
    }

    sLogger.info("ObjectMgr : HighGuid(CORPSE) = {}", m_hiCorpseGuid.load());
    sLogger.info("ObjectMgr : HighGuid(PLAYER) = {}", m_hiPlayerGuid.load());
    sLogger.info("ObjectMgr : HighGuid(GAMEOBJ) = {}", m_hiGameObjectSpawnId.load());
    sLogger.info("ObjectMgr : HighGuid(UNIT) = {}", m_hiCreatureSpawnId.load());
    sLogger.info("ObjectMgr : HighGuid(ITEM) = {}", m_hiItemGuid.load());
    sLogger.info("ObjectMgr : HighGuid(CONTAINER) = {}", m_hiItemGuid.load());
    sLogger.info("ObjectMgr : HighGuid(GROUP) = {}", m_hiGroupId.load());
    sLogger.info("ObjectMgr : HighGuid(CHARTER) = {}", m_hiCharterId.load());
    sLogger.info("ObjectMgr : HighGuid(GUILD) = {}", m_hiGuildId.load());
    sLogger.info("ObjectMgr : HighGuid(BUGREPORT) = {}", m_reportId.load() - 1);
    sLogger.info("ObjectMgr : HighGuid(MAIL) = {}", m_mailId.load());
    sLogger.info("ObjectMgr : HighGuid(EQUIPMENTSET) = {}", m_setGuid.load() - 1);
}

uint32_t ObjectMgr::generateReportId() { return ++m_reportId; }
uint32_t ObjectMgr::generateEquipmentSetId() { return ++m_setGuid; }
uint32_t ObjectMgr::generateMailId() { return ++m_mailId; }
uint32_t ObjectMgr::generateLowGuid(uint32_t _guidHigh)
{
    switch (_guidHigh)
    {
        case HIGHGUID_TYPE_PLAYER:
            return ++m_hiPlayerGuid;
        case HIGHGUID_TYPE_ITEM:
        case HIGHGUID_TYPE_CONTAINER:
            return ++m_hiItemGuid;
        default:
            sLogger.failure("ObjectMgr::GenerateLowGuid tried to generate low guid gor non player/item, return 0!");
            return 0;
    }
}

uint32_t ObjectMgr::generateArenaTeamId() { return ++m_hiArenaTeamId; }
uint32_t ObjectMgr::generateGuildId() { return ++m_hiGuildId; }
uint32_t ObjectMgr::generateCreatureSpawnId() { return ++m_hiCreatureSpawnId; }
uint32_t ObjectMgr::generateGameObjectSpawnId() { return ++m_hiGameObjectSpawnId; }
uint32_t ObjectMgr::generateItemPageEntry() { return ++m_hiItemPageEntry; }
uint64_t ObjectMgr::generateVoidStorageItemId() { return ++m_voidItemId; }
