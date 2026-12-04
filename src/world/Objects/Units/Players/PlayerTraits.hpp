/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Platform/SymbolVisibility.hpp"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

class Player;
class QueryBuffer;
class QueryResult;

namespace AscEmu::Traits
{
    enum class ConfigType : int32_t
    {
        Invalid = 0,
        Combat = 1,
        Profession = 2,
        Generic = 3
    };

    // the combat config its specialization uses
    inline constexpr int32_t CombatConfigActiveForSpec = 0x1;

    // a tree whose ranks are only given back by a reset
    inline constexpr uint32_t TreeFlagNoRefund = 0x1;

    // the talent learn results of the client
    enum class CommitResult : uint8_t
    {
        Ok = 0,
        Unknown = 1,
        NotNow = 4,
        InCombat = 5,
        NoRefund = 6
    };

    struct Entry
    {
        int32_t nodeId = 0;
        int32_t choiceId = 0;
        int32_t rank = 0;
        int32_t grantedRanks = 0;
    };

    struct Config
    {
        int32_t id = 0;
        ConfigType type = ConfigType::Invalid;
        int32_t specializationId = 0;
        int32_t combatConfigFlags = 0;
        int32_t localIdentifier = 0;
        int32_t skillLineId = 0;
        int32_t traitSystemId = 0;
        std::string name;
        std::vector<Entry> entries;
    };
}

// The trait configs of a player: the talents of the clients that learn them as trait nodes.
class SERVER_DECL PlayerTraits
{
public:
    using ConfigMap = std::map<int32_t, AscEmu::Traits::Config>;

    explicit PlayerTraits(Player* owner) : m_owner(owner) {}

    [[nodiscard]] ConfigMap const& getConfigs() const noexcept { return m_configs; }
    [[nodiscard]] AscEmu::Traits::Config const* getConfig(int32_t configId) const;

    // the config of the class talents: created when missing, its spells are taught
    void prepareCombatConfig();

    // the changed entries of a config as the client sends them, every entry with its new rank
    AscEmu::Traits::CommitResult commit(int32_t configId, std::vector<AscEmu::Traits::Entry> const& changes);

    // takes every bought rank of the combat config back
    void resetCombatConfig();

    void loadFromDB(QueryResult* configs, QueryResult* entries);
    void saveToDB(QueryBuffer* buf) const;

private:
    [[nodiscard]] AscEmu::Traits::Config* activeCombatConfig();
    [[nodiscard]] bool isValid(AscEmu::Traits::Config const& config) const;
    [[nodiscard]] int32_t earnedCurrency(uint32_t traitCurrencyId) const;

    [[nodiscard]] std::set<uint32_t> spellsOf(AscEmu::Traits::Config const& config) const;
    void changeSpells(std::set<uint32_t> const& before, std::set<uint32_t> const& after);
    void notifyClient();

    Player* m_owner;
    ConfigMap m_configs;
};
