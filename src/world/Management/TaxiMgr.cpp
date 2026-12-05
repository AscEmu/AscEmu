/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Storage/WDB/WDBStores.hpp"
#include "Management/TaxiMgr.hpp"
#include "Server/Opcodes.hpp"
#include "Objects/Units/Players/Player.hpp"

#include <charconv>
#include <string_view>
#include <cstdint>

#include "Logging/Logger.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Spell/Definitions/SpellEffects.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Utilities/Strings.hpp"

TaxiMask sTaxiNodesMask;
TaxiMask sOldContinentsNodesMask;
TaxiMask sHordeTaxiNodesMask;
TaxiMask sAllianceTaxiNodesMask;
TaxiMask sDeathKnightTaxiNodesMask;

static uint32_t getFieldForTaxiNode(uint32_t nodeId)
{
    return (nodeId - 1) / 8;
}

static uint8_t getSubmaskForTaxiNode(uint32_t nodeId)
{
    return static_cast<uint8_t>(1 << ((nodeId - 1) % 8));
}

// node 0 and nodes above the mask array have no bit
static bool isTaxiNodeInMask(uint32_t nodeId)
{
    return nodeId != 0 && (nodeId - 1) / 8 < MAX_TAXI_MASK_SIZE;
}

TaxiPath::TaxiPath()
{
    m_taximask.fill(0);
}

void TaxiPath::initTaxiNodesForLevel(uint32_t race, uint32_t chrClass, uint8_t level)
{
    // Class specific initial known nodes (WotLK+)
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && chrClass == DEATHKNIGHT)
    {
        for (uint32_t i = 0; i < getTaxiMaskSize(); ++i)
            m_taximask[i] |= sOldContinentsNodesMask[i];
    }

    const auto team = getSideByRace(static_cast<uint8_t>(race));

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        // Patch 4.2+: Players will now unlock all taxi nodes within the recommended level range of the player
        for (auto const& [nodeId, node] : sTaxiNodesStore)
        {
            // Skip scripted and debug nodes
            if (node.flags == TAXI_NODE_FLAG_SCRIPT)
                continue;

            // Skip nodes that are restricted to the player's opposite faction
            if ((!(node.flags & TAXI_NODE_FLAG_ALLIANCE_RESTRICTED) && team == TEAM_ALLIANCE)
                || (!(node.flags & TAXI_NODE_FLAG_HORDE_RESTRICTED) && team == TEAM_HORDE))
                continue;

            if (sTaxiMgr.isTaxiNodeUnlockedFor(nodeId, level))
                setTaximaskNode(nodeId);
        }
    }
    else
    {
        // Pre-Cata: Add race specific initial nodes
        switch (race)
        {
            case RACE_HUMAN:
                // Stormwind
                setTaximaskNode(2);
                break;
            case RACE_ORC:
                // Orgrimmar
                setTaximaskNode(23);
                break;
            case RACE_DWARF:
                // Ironforge
                setTaximaskNode(6);
                break;
            case RACE_NIGHTELF:
                // Auberdine
                setTaximaskNode(26);
                // Rut'theran Village
                setTaximaskNode(27);
                break;
            case RACE_UNDEAD:
                // Undercity
                setTaximaskNode(11);
                break;
            case RACE_TAUREN:
                // Thunder Bluff
                setTaximaskNode(22);
                break;
            case RACE_GNOME:
                // Ironforge
                setTaximaskNode(6);
                break;
            case RACE_TROLL:
                // Orgrimmar
                setTaximaskNode(23);
                break;
            case RACE_BLOODELF:
                // Silvermoon City
                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
                    setTaximaskNode(82);
                break;
            case RACE_DRAENEI:
                // Exodar
                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
                    setTaximaskNode(94);
                break;
            default:
                break;
        }

        // Isle of Quel'Danas (TBC+)
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC) && level >= 68)
            setTaximaskNode(213);
    }

    // New continent starting masks (It will be accessible only at new map)
    switch (team)
    {
        case TEAM_ALLIANCE:
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
            {
                // Honor Hold
                setTaximaskNode(100);

                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
                {
                    // Valiance Keep
                    setTaximaskNode(245);
                }
            }
            break;

        case TEAM_HORDE:
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
            {
                // Thrallmar
                setTaximaskNode(99);

                if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
                {
                    // Warsong Hold
                    setTaximaskNode(257);
                }
            }
            break;

        default:
            break;
    }
}

void TaxiPath::loadTaxiMask(std::string const& data)
{
    const auto tokens = AscEmu::Util::Strings::split(data, " ");
    auto iter = tokens.cbegin();
    uint32_t index = 0;
    const size_t currentMaskSize = getTaxiMaskSize();
    for (; index < currentMaskSize && iter != tokens.cend(); ++iter, ++index)
    {
        if (const uint32_t mask = std::stoul((*iter).c_str()))
        {
            // load and set bits only for existing taxi nodes
            m_taximask[index] = sTaxiNodesMask[index] & mask;
        }
        else
        {
            m_taximask[index] = 0;
        }
    }
}

bool TaxiPath::isTaximaskNodeKnown(uint32_t nodeidx) const
{
    if (!isTaxiNodeInMask(nodeidx))
        return false;

    const auto field = getFieldForTaxiNode(nodeidx);
    const auto submask = getSubmaskForTaxiNode(nodeidx);
    return (m_taximask[field] & submask) == submask;
}

bool TaxiPath::setTaximaskNode(uint32_t nodeidx)
{
    if (!isTaxiNodeInMask(nodeidx))
        return false;

    const auto field = getFieldForTaxiNode(nodeidx);
    const auto submask = getSubmaskForTaxiNode(nodeidx);
    if ((m_taximask[field] & submask) != submask)
    {
        m_taximask[field] |= submask;
        return true;
    }
    return false;
}

std::string TaxiPath::saveTaximaskNodeToString() const
{
    std::ostringstream ss;
    for (uint32_t i = 0; i < getTaxiMaskSize(); ++i)
        ss << uint32_t(m_taximask[i]) << " ";
    return ss.str();
}

bool TaxiPath::loadTaxiDestinationsFromString(std::string const& values, uint32_t team)
{
    clearTaxiDestinations();

    const auto tokens = AscEmu::Util::Strings::split(values, " ");
    for (const auto& itr : tokens)
    {
        if (const uint32_t node = std::stoul((itr).c_str()))
            addTaxiDestination(node);
        else
            return false;
    }

    if (m_TaxiDestinations.empty())
        return true;

    // Check integrity
    if (m_TaxiDestinations.size() < 2)
        return false;

    for (size_t i = 1; i < m_TaxiDestinations.size(); ++i)
    {
        uint32_t cost;
        uint32_t path;
        sTaxiMgr.getTaxiPath(m_TaxiDestinations[i - 1], m_TaxiDestinations[i], path, cost);
        if (!path)
            return false;
    }

    // can't load taxi path without mount set (quest taxi path?)
    if (!sTaxiMgr.getTaxiMountDisplayId(getTaxiSource(), team, true))
        return false;

    return true;
}

std::string TaxiPath::saveTaxiDestinationsToString() const
{
    if (m_TaxiDestinations.empty())
        return "";

    std::ostringstream ss;

    for (size_t i = 0; i < m_TaxiDestinations.size(); ++i)
    {
        ss << m_TaxiDestinations[i] << ' ';
    }

    return ss.str();
}

uint32_t TaxiPath::getCurrentTaxiPath() const
{
    if (m_TaxiDestinations.size() < 2)
        return 0;

    uint32_t path;
    uint32_t cost;

    sTaxiMgr.getTaxiPath(m_TaxiDestinations[0], m_TaxiDestinations[1], path, cost);

    return path;
}

uint32_t TaxiPath::nextTaxiDestination()
{
    m_TaxiDestinations.pop_front();
    return getTaxiDestination();
}

TaxiMask const& TaxiPath::getTaxiMask(bool all) const
{
    return all ? sTaxiNodesMask : m_taximask;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// Taxi Mgr
uint32_t TaxiMgr::getNearestTaxiNode(LocationVector const& pos, uint32_t mapid, uint32_t team) const
{
    bool found = false;
    float dist = 10000;
    uint32_t id = 0;

    for (auto const& [nodeId, node] : sTaxiNodesStore)
    {
        if (!isTaxiNodeInMask(nodeId))
            continue;

        if (node.mapId != mapid || (!node.mountCreatureId[team == TEAM_ALLIANCE ? 1 : 0] && node.mountCreatureId[0] != 32981)) // dk flight
            continue;

        const auto field = getFieldForTaxiNode(nodeId);
        const auto submask = getSubmaskForTaxiNode(nodeId);

        // skip not taxi network nodes
        if ((sTaxiNodesMask[field] & submask) == 0)
            continue;

        float dist2 = (node.x - pos.x) * (node.x - pos.x) + (node.y - pos.y) * (node.y - pos.y) + (node.z - pos.z) * (node.z - pos.z);

        // the rows have no order: the lowest id wins at the same distance
        if (!found || dist2 < dist || (dist2 == dist && nodeId < id))
        {
            found = true;
            dist = dist2;
            id = nodeId;
        }
    }

    return id;
}

void TaxiMgr::getTaxiPath(uint32_t source, uint32_t destination, uint32_t& path, uint32_t& cost) const
{
    const auto src_i = sTaxiPathSetBySource.find(source);
    if (src_i == sTaxiPathSetBySource.cend())
    {
        path = 0;
        cost = 0;
        return;
    }

    const auto& pathSet = src_i->second;

    const auto dest_i = pathSet.find(destination);
    if (dest_i == pathSet.cend())
    {
        path = 0;
        cost = 0;
        return;
    }

    cost = dest_i->second.price;
    path = dest_i->second.ID;
}

uint32_t TaxiMgr::getTaxiMountDisplayId(uint32_t id, uint32_t team, bool allowed_alt_team /* = false */) const
{
    uint32_t mount_id = 0;

    // select mount creature id
    if (const auto node = sTaxiNodesStore.lookupEntry(id))
    {
        uint32_t mount_entry = 0;
        if (team == TEAM_ALLIANCE)
            mount_entry = node->mountCreatureId[1];
        else
            mount_entry = node->mountCreatureId[0];

        // Fix for Alliance not being able to use Acherus taxi
        // only one mount type for both sides
        if (mount_entry == 0 && allowed_alt_team)
        {
            // Simply reverse the selection. At least one team in theory should have a valid mount ID to choose.
            mount_entry = team == TEAM_ALLIANCE ? node->mountCreatureId[0] : node->mountCreatureId[1];
        }

        if (const auto mount_info = sMySQLStore.getCreatureProperties(mount_entry))
        {
            mount_id = mount_info->getRandomModelId();
            if (mount_id == 0)
            {
                sLogger.failure("TaxiMgr:::No displayid found for the taxi mount with the entry {}! Can't load it!", mount_entry);
                return 0;
            }
        }
    }

    return mount_id;
}

void TaxiMgr::loadTaxiNodeLevelData()
{
    auto oldMSTime = Util::TimeNow();

    //                                               0            1
    auto result = WorldDatabase.query("SELECT TaxiNodeId, `Level` FROM taxi_level_data ORDER BY TaxiNodeId ASC");

    if (!result)
    {
        sLogger.info("TaxiMgr:: Loaded 0 taxi node level definitions. DB table `taxi_level_data` is empty.");
        return;
    }

    uint32_t count = 0;
    do
    {
        Field* fields = result->fetch();

        uint32_t taxiNodeId = fields[0].asUint16();
        uint8_t level = fields[1].asUint8();

        const auto node = sTaxiNodesStore.lookupEntry(taxiNodeId);
        if (node == nullptr)
        {
            sLogger.failure("TaxiMgr:: Table `taxi_level_data` has data for nonexistent taxi node (ID: {}), skipped", taxiNodeId);
            continue;
        };

        _taxiNodeLevelDataStore.emplace(taxiNodeId, level);

        ++count;
    } while (result->nextRow());

    sLogger.info("TaxiMgr:: Loaded {} taxi node level definitions in {} ms", count, Util::GetTimeDifferenceToNow(oldMSTime));
}

bool TaxiMgr::isTaxiNodeUnlockedFor(uint32_t taxiNodeId, uint8_t level) const
{
    const auto itr = _taxiNodeLevelDataStore.find(taxiNodeId);
    if (itr != _taxiNodeLevelDataStore.cend())
        return itr->second <= level;

    return false;
}

void TaxiMgr::initialize()
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        loadTaxiNodeLevelData();

    // Initialize global taxinodes mask
    // include existed nodes that have at least single not spell base (scripted) path
    std::set<uint32_t> spellPaths;

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        for (uint32_t i = 0; i < sSpellEffectStore.getNumRows(); ++i)
        {
            if (const auto sInfo = sSpellEffectStore.lookupEntry(i))
            {
                if (sInfo->Effect == SPELL_EFFECT_START_TAXI)
                    spellPaths.insert(sInfo->EffectMiscValue);
            }
        }
    }
    else
    {
        for (auto const& sInfo : sSpellStore | std::views::values)
        {
            for (size_t j = 0; j < sInfo.effect.size(); ++j)
            {
                if (sInfo.effect[j] == SPELL_EFFECT_START_TAXI)
                    spellPaths.insert(sInfo.effectMiscValue[j]);
            }
        }
    }

    sTaxiNodesMask.fill(0);
    sOldContinentsNodesMask.fill(0);
    sHordeTaxiNodesMask.fill(0);
    sAllianceTaxiNodesMask.fill(0);
    sDeathKnightTaxiNodesMask.fill(0);
    m_highestTaxiNodeId = 0;
    for (auto& [nodeId, node] : sTaxiNodesStore)
    {
        if (nodeId > m_highestTaxiNodeId)
            m_highestTaxiNodeId = nodeId;

        if (!isTaxiNodeInMask(nodeId))
            continue;

        const auto src_i = std::as_const(sTaxiPathSetBySource).find(nodeId);
        if (src_i != sTaxiPathSetBySource.cend() && !src_i->second.empty())
        {
            bool ok = false;
            for (auto dest_i = src_i->second.begin(); dest_i != src_i->second.end(); ++dest_i)
            {
                // not spell path
                if (spellPaths.find(dest_i->second.ID) == spellPaths.end())
                {
                    ok = true;
                    break;
                }
            }

            if (!ok)
                continue;
        }

        // valid taxi network node
        const auto field = getFieldForTaxiNode(nodeId);
        const auto submask = getSubmaskForTaxiNode(nodeId);

        sTaxiNodesMask[field] |= submask;
        if (node.mountCreatureId[0] && node.mountCreatureId[0] != 32981)
            sHordeTaxiNodesMask[field] |= submask;
        if (node.mountCreatureId[1] && node.mountCreatureId[1] != 32981)
            sAllianceTaxiNodesMask[field] |= submask;
        if (node.mountCreatureId[0] == 32981 || node.mountCreatureId[1] == 32981)
            sDeathKnightTaxiNodesMask[field] |= submask;

        // old continent node (+ nodes virtually at old continents, check explicitly to avoid loading map files for zone info)
        if (node.mapId < 2 || nodeId == 82 || nodeId == 83 || nodeId == 93 || nodeId == 94)
            sOldContinentsNodesMask[field] |= submask;

        // fix DK node at Ebon Hold and Shadow Vault flight master
        if (nodeId == 315 || nodeId == 333)
            node.mountCreatureId[1] = 32981;
    }
}