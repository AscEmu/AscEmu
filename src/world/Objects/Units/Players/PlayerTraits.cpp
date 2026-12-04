/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "PlayerTraits.hpp"

#include "Player.hpp"
#include "Database/Database.hpp"
#include "Database/Field.hpp"
#include "Server/ClientProtocol.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Version/ObjectFields.hpp"

#include <algorithm>
#include <string>

using namespace AscEmu::Traits;
using Version::PlayerField;

namespace
{
    constexpr size_t MaxConfigEntries = 100;

    // the clients whose talents are trait nodes of one tree per class
    bool hasClassTraitTalents()
    {
        return WoW::isServerExpansion(WoW::Expansion::_WoWForever);
    }

    Entry* findEntry(std::vector<Entry>& entries, int32_t nodeId, int32_t choiceId)
    {
        const auto itr = std::ranges::find_if(entries, [nodeId, choiceId](Entry const& entry) { return entry.nodeId == nodeId && entry.choiceId == choiceId; });
        return itr != entries.end() ? &*itr : nullptr;
    }

    // what a config belongs to: specialization, skill line or trait system
    int32_t Config::* subjectOf(ConfigType type)
    {
        switch (type)
        {
            case ConfigType::Combat:
                return &Config::specializationId;
            case ConfigType::Profession:
                return &Config::skillLineId;
            case ConfigType::Generic:
                return &Config::traitSystemId;
            default:
                return nullptr;
        }
    }
}

Config const* PlayerTraits::getConfig(int32_t configId) const
{
    const auto itr = m_configs.find(configId);
    return itr != m_configs.end() ? &itr->second : nullptr;
}

Config* PlayerTraits::activeCombatConfig()
{
    const int32_t specializationId = static_cast<int32_t>(m_owner->getCurrentSpecId());
    for (auto& stored : m_configs)
    {
        Config& config = stored.second;
        if (config.type == ConfigType::Combat && config.specializationId == specializationId && (config.combatConfigFlags & CombatConfigActiveForSpec) != 0)
            return &config;
    }
    return nullptr;
}

void PlayerTraits::prepareCombatConfig()
{
    if (!hasClassTraitTalents())
        return;

    const int32_t specializationId = static_cast<int32_t>(m_owner->getCurrentSpecId());
    if (specializationId == 0)
        return;

    // ranks the client data or the level no longer allow: the config starts empty again
    for (auto& stored : m_configs)
    {
        if (isValid(stored.second))
            continue;

        changeSpells(spellsOf(stored.second), {});
        stored.second.entries.clear();
    }

    Config* config = activeCombatConfig();
    if (config == nullptr)
    {
        Config created;
        created.id = 1;
        while (m_configs.contains(created.id))
            ++created.id;
        created.type = ConfigType::Combat;
        created.specializationId = specializationId;
        created.combatConfigFlags = CombatConfigActiveForSpec;
        created.localIdentifier = 1;
        config = &m_configs.emplace(created.id, std::move(created)).first->second;
    }

    changeSpells({}, spellsOf(*config));
    m_owner->setField<uint32_t>(PlayerField::ActiveCombatTraitConfigId, static_cast<uint32_t>(config->id));
    notifyClient();
}

CommitResult PlayerTraits::commit(int32_t configId, std::vector<Entry> const& changes)
{
    const auto itr = m_configs.find(configId);
    if (itr == m_configs.end() || changes.size() > MaxConfigEntries)
        return CommitResult::Unknown;

    if (m_owner->isInCombat())
        return CommitResult::InCombat;
    if (!m_owner->isAlive())
        return CommitResult::NotNow;

    Config merged = itr->second;
    for (Entry const& change : changes)
    {
        Entry* current = findEntry(merged.entries, change.nodeId, change.choiceId);
        const int32_t currentRank = current != nullptr ? current->rank : 0;
        if (change.rank < 0 || change.grantedRanks != (current != nullptr ? current->grantedRanks : 0))
            return CommitResult::Unknown;

        if (change.rank < currentRank)
        {
            const auto* node = sTraitNodeStore.lookupEntry(static_cast<uint32_t>(change.nodeId));
            const auto* tree = node != nullptr ? sTraitTreeStore.lookupEntry(node->traitTreeId) : nullptr;
            if (tree == nullptr || (tree->flags & TreeFlagNoRefund) != 0)
                return CommitResult::NoRefund;
        }

        if (current != nullptr)
            current->rank = change.rank;
        else
            merged.entries.push_back({ change.nodeId, change.choiceId, change.rank, 0 });
    }
    std::erase_if(merged.entries, [](Entry const& entry) { return entry.rank == 0 && entry.grantedRanks == 0; });

    if (!isValid(merged))
        return CommitResult::Unknown;

    const bool active = &itr->second == activeCombatConfig() || itr->second.type == ConfigType::Generic;
    const auto before = spellsOf(itr->second);
    itr->second = std::move(merged);
    if (active)
        changeSpells(before, spellsOf(itr->second));

    notifyClient();
    return CommitResult::Ok;
}

void PlayerTraits::resetCombatConfig()
{
    Config* config = activeCombatConfig();
    if (config == nullptr)
        return;

    const auto before = spellsOf(*config);
    std::erase_if(config->entries, [](Entry const& entry) { return entry.grantedRanks == 0; });
    for (Entry& entry : config->entries)
        entry.rank = 0;
    changeSpells(before, spellsOf(*config));

    notifyClient();
}

bool PlayerTraits::isValid(Config const& config) const
{
    if (config.id <= 0 || config.entries.size() > MaxConfigEntries)
        return false;
    if (config.type != ConfigType::Combat && config.type != ConfigType::Generic)
        return false;

    const uint32_t classMask = m_owner->getClassMask();
    std::map<uint32_t, int64_t> spent;

    for (Entry const& entry : config.entries)
    {
        if (entry.nodeId <= 0 || entry.choiceId <= 0 || entry.rank < 0 || entry.grantedRanks < 0)
            return false;

        const auto* node = sTraitNodeStore.lookupEntry(static_cast<uint32_t>(entry.nodeId));
        const auto* choice = sTraitNodeChoiceStore.lookupEntry(static_cast<uint32_t>(entry.choiceId));
        if (node == nullptr || choice == nullptr || std::ranges::find(node->choices, choice->id) == node->choices.end())
            return false;

        const auto* tree = sTraitTreeStore.lookupEntry(node->traitTreeId);
        if (tree == nullptr)
            return false;

        // the talents of the own class, the trees of a system for the other configs
        if (config.type == ConfigType::Combat ? (tree->classMask & classMask) == 0 : static_cast<int32_t>(tree->traitSystemId) != config.traitSystemId)
            return false;

        if (entry.rank + entry.grantedRanks > static_cast<int32_t>(std::max<uint32_t>(1, choice->maxRanks)))
            return false;

        for (auto const& [traitCurrencyId, amount] : tree->rankCosts)
            spent[traitCurrencyId] += static_cast<int64_t>(amount) * entry.rank;
    }

    for (auto const& [traitCurrencyId, amount] : spent)
    {
        if (amount > earnedCurrency(traitCurrencyId))
            return false;
    }
    return true;
}

int32_t PlayerTraits::earnedCurrency(uint32_t traitCurrencyId) const
{
    // the sources a level gives, the ones of quests, achievements and nodes are not counted yet
    int32_t earned = 0;
    for (auto const& row : sTraitCurrencySourceStore)
    {
        auto const& source = row.second;
        if (source.traitCurrencyId != traitCurrencyId || source.questId != 0 || source.achievementId != 0 || source.traitNodeChoiceId != 0)
            continue;
        if (source.playerLevel <= m_owner->getLevel())
            earned += source.amount;
    }
    return earned;
}

std::set<uint32_t> PlayerTraits::spellsOf(Config const& config) const
{
    std::set<uint32_t> spells;
    for (Entry const& entry : config.entries)
    {
        if (entry.rank + entry.grantedRanks <= 0)
            continue;

        const auto* choice = sTraitNodeChoiceStore.lookupEntry(static_cast<uint32_t>(entry.choiceId));
        if (choice != nullptr && choice->spellId != 0)
            spells.insert(choice->spellId);
    }
    return spells;
}

void PlayerTraits::changeSpells(std::set<uint32_t> const& before, std::set<uint32_t> const& after)
{
    for (const uint32_t spellId : before)
    {
        if (!after.contains(spellId))
            m_owner->removeSpell(spellId, false);
    }

    for (const uint32_t spellId : after)
    {
        if (!m_owner->hasSpell(spellId))
            m_owner->addSpell(spellId);
    }
}

void PlayerTraits::notifyClient()
{
    // the configs are no values of the layout, their update follows this counter
    m_owner->setField<uint32_t>(PlayerField::TraitConfigsRevision, m_owner->getField<uint32_t>(PlayerField::TraitConfigsRevision) + 1);
}

void PlayerTraits::loadFromDB(QueryResult* configs, QueryResult* entries)
{
    m_configs.clear();

    if (configs != nullptr)
    {
        do
        {
            Field* fields = configs->fetch();
            Config config;
            config.id = fields[0].asInt32();
            config.type = static_cast<ConfigType>(fields[1].asInt32());
            if (const auto subject = subjectOf(config.type))
                config.*subject = fields[2].asInt32();
            config.combatConfigFlags = fields[3].asInt32();
            config.localIdentifier = fields[4].asInt32();
            config.name = fields[5].asCString();
            m_configs.emplace(config.id, std::move(config));
        } while (configs->nextRow());
    }

    if (entries != nullptr)
    {
        do
        {
            Field* fields = entries->fetch();
            const auto itr = m_configs.find(fields[0].asInt32());
            if (itr != m_configs.end())
                itr->second.entries.push_back({ fields[1].asInt32(), fields[2].asInt32(), fields[3].asInt32(), 0 });
        } while (entries->nextRow());
    }
}

void PlayerTraits::saveToDB(QueryBuffer* buf) const
{
    if (m_configs.empty())
        return;

    const uint32_t guid = m_owner->getGuidLow();
    const auto run = [buf](std::string const& query)
    {
        if (buf == nullptr)
            CharacterDatabase.executeNA(query.c_str());
        else
            buf->addQueryStr(query);
    };

    run("DELETE FROM character_traits WHERE guid = " + std::to_string(guid));
    run("DELETE FROM character_trait_ranks WHERE guid = " + std::to_string(guid));

    for (auto const& [id, config] : m_configs)
    {
        const auto subject = subjectOf(config.type);
        run("INSERT INTO character_traits (guid, config_id, kind, subject_id, flags, slot, name) VALUES ("
            + std::to_string(guid) + ", " + std::to_string(id) + ", " + std::to_string(static_cast<int32_t>(config.type)) + ", "
            + std::to_string(subject != nullptr ? config.*subject : 0) + ", " + std::to_string(config.combatConfigFlags) + ", "
            + std::to_string(config.localIdentifier) + ", '" + CharacterDatabase.escapeString(config.name) + "')");

        // only bought ranks are kept
        for (Entry const& entry : config.entries)
        {
            if (entry.rank <= 0)
                continue;

            run("INSERT INTO character_trait_ranks (guid, config_id, node_id, choice_id, ranks) VALUES ("
                + std::to_string(guid) + ", " + std::to_string(id) + ", " + std::to_string(entry.nodeId) + ", " + std::to_string(entry.choiceId) + ", "
                + std::to_string(entry.rank) + ")");
        }
    }
}
