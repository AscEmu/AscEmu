/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Chat/ChatCommandHandler.hpp"
#include "Management/Loot/LootItem.hpp"
#include "Management/Loot/LootMgr.hpp"
#include "Management/Loot/LootTemplate.hpp"
#include "Management/ObjectMgr.hpp"
#include "Movement/MovementManager.h"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Creatures/Summons/Summon.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Server/ClientProtocol.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Server/EventMgr.h"
#include "Server/WorldSession.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/Script/CreatureAIScript.hpp"
#include "Spell/SpellInfo.hpp"
#include "Spell/SpellMgr.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Map/Visibility/VisibilityTypes.hpp"


namespace
{
    void syncEditedCreatureSpawn(Creature* creature)
    {
        if (!creature || !creature->getWorldMap())
            return;

        auto& spawnManager = creature->getWorldMap()->getSpawnManager();
        if (spawnManager.isPersistentSpawn(creature->GetNewGUID().getRawGuid()))
            creature->SaveToDB();
        else
            spawnManager.syncCreatureSpawn(creature);
    }
}

//.npc addagent
bool ChatCommandHandler::HandleNpcAddAgentCommand(const char* args, WorldSession* m_session)
{
    //new
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    uint32_t ai_type;
    uint32_t procEvent;
    uint32_t procChance;
    uint32_t maxcount;
    uint32_t spellId;
    uint32_t spellType;
    uint32_t spelltargetType;
    uint32_t spellCooldown;
    float floatMisc1;
    uint32_t Misc2;

    if (sscanf(args, "%u %u %u %u %u %u %u %u %f %u", &ai_type, &procEvent, &procChance, &maxcount, &spellId, &spellType, &spelltargetType, &spellCooldown, &floatMisc1, &Misc2) != 10)
    {
        redSystemMessage(m_session, "Command must be in format: .npc add trainerspell <ai_type> <procEvent> <procChance> <maxcount> <spellId> <spellType> <spelltarget_overwrite> <spellCooldown> <floatMisc1> <Misc2>.");
        return true;
    }

    auto spell_entry = sSpellMgr.getSpellInfo(spellId);
    if (spell_entry == nullptr)
    {
        redSystemMessage(m_session, "Spell {} is not invalid!", spellId);
        return true;
    }

    systemMessage(m_session, "Added agent_type {} for spell {} to creature {} (entry: {}).", ai_type, spellId, creature_target->GetCreatureProperties()->Name, creature_target->getEntry());
    sGMLog.writefromsession(m_session, "Added agent_type {} for spell {} to creature {} (entry: {}).", ai_type, spellId, creature_target->GetCreatureProperties()->Name, creature_target->getEntry());
    WorldDatabase.execute("INSERT INTO ai_agents VALUES(%u, 4, %u, %u, %u, %u, %u, %u, %u, %u, %f, %u",
        creature_target->getEntry(), ai_type, procEvent, procChance, maxcount, spellId, spellType, spelltargetType, spellCooldown, floatMisc1, Misc2);

    auto ai_spell = std::make_unique<AI_Spell>();
    ai_spell->agent = static_cast<uint16_t>(ai_type);
    ai_spell->procChance = procChance;
    ai_spell->procCount = maxcount;
    ai_spell->spell = spell_entry;
    ai_spell->spellType = static_cast<uint8_t>(spellType);
    ai_spell->spelltargetType = static_cast<uint8_t>(spelltargetType);
    ai_spell->floatMisc1 = floatMisc1;
    ai_spell->Misc2 = Misc2;
    ai_spell->cooldown = spellCooldown;
    ai_spell->procCounter = 0;
    ai_spell->cooldowntime = 0;
    ai_spell->minrange = spell_entry->getMinRange();
    ai_spell->maxrange = spell_entry->getMaxRange();

    if (auto* creatureProperties = const_cast<CreatureProperties*>(creature_target->GetCreatureProperties()))
    {
        if (!spell_entry->isPassive())
            creatureProperties->castable_spells.emplace_back(spell_entry->getId());
        else
            creatureProperties->start_auras.emplace(spell_entry->getId());
    }

    switch (ai_type)
    {
        case AGENT_MELEE:
            creature_target->getAIInterface()->setMeleeDisabled(false);
            break;
        case AGENT_RANGED:
            creature_target->getAIInterface()->setRangedDisabled(false);
            break;
        case AGENT_FLEE:
            creature_target->getAIInterface()->setCanFlee(true);
            break;
        case AGENT_SPELL:
            creature_target->getAIInterface()->addSpellToList(std::move(ai_spell));
            break;
        case AGENT_CALLFORHELP:
            creature_target->getAIInterface()->setCanCallForHelp(true);
            break;
        default:
        {
            redSystemMessage(m_session, "Invalid ai_type {}", ai_type);
            break;
        }
    }
    return true;
}

bool ChatCommandHandler::HandleNpcAppearCommand(const char* /*_*/, WorldSession* session)
{
    const auto target = GetSelectedCreature(session);
    if (!target) {
        return true;
    }

    session->GetPlayer()->teleport(target->GetPosition(), target->getWorldMap());
    return true;
}

//.npc addtrainerspell
bool ChatCommandHandler::HandleNpcAddTrainerSpellCommand(const char* args, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    uint32_t spellid;
    uint32_t cost;
    uint32_t reqlevel;
    uint32_t reqspell;
    uint32_t delspell;

    if (sscanf(args, "%u %u %u %u %u", &spellid, &cost, &reqspell, &reqlevel, &delspell) != 5)
    {
        redSystemMessage(m_session, "Command must be in format: .npc addtrainerspell <spell_id> <cost> <required_spell> <required_player_level> <delete_spell_id>.");
        return true;
    }

    // the spell joins the spell set of the trainer for the build of this server
    const auto creature_trainer = creature_target->GetTrainer();
    if (creature_trainer == nullptr)
    {
        redSystemMessage(m_session, "{} ({}) is not a trainer, it has no spell set!", creature_target->GetCreatureProperties()->Name, creature_target->getEntry());
        return true;
    }

    const auto learn_spell = sSpellMgr.getSpellInfo(spellid);
    if (learn_spell == nullptr)
    {
        redSystemMessage(m_session, "Invalid spell {}.", spellid);
        return true;
    }

    if (learn_spell->hasEffect(SPELL_EFFECT_INSTANT_KILL))
    {
        redSystemMessage(m_session, "You are not allowed to learn spells with instant kill effect!");
        return true;
    }

    if (const auto spellSet = sObjectMgr.getTrainerSpellSetById(creature_trainer->spellset_id))
    {
        for (const auto& trainerSpell : *spellSet)
        {
            const auto taught = trainerSpell.castSpell != nullptr ? trainerSpell.castSpell : trainerSpell.learnSpell;
            if (taught != nullptr && taught->getId() == spellid)
            {
                redSystemMessage(m_session, "Spell {} is already in spell set {}.", spellid, creature_trainer->spellset_id);
                return true;
            }
        }
    }

    TrainerSpell sp;
    sp.cost = cost;
    sp.requiredSpell[0] = reqspell;
    sp.requiredLevel = reqlevel;
    sp.deleteSpell = delspell;
    if (!sObjectMgr.resolveTrainerSpell(creature_trainer->spellset_id, 0, spellid, sp))
    {
        redSystemMessage(m_session, "Spell {} teaches nothing.", spellid);
        return true;
    }

    sObjectMgr.addTrainerSpell(creature_trainer->spellset_id, sp);

    const auto timelineExpansion = WoW::getConfigTimelineExpansion();
    WorldDatabase.execute("REPLACE INTO trainer_properties_spellset (id, min_expansion, max_expansion, cast_spell, learn_spell, spellcost, reqspell, reqskill, reqskillvalue, reqlevel, deletespell, static, timeline_mask) VALUES(%u, %u, %u, 0, %u, %u, %u, 0, 0, %u, %u, 0, %u)",
        creature_trainer->spellset_id, timelineExpansion, timelineExpansion, spellid, cost, reqspell, reqlevel, delspell, WoW::getConfigTimelineMask());

    systemMessage(m_session, "Added spell {} ({}) to spell set {} of trainer {} (entry: {}) for expansion {}.", learn_spell->getName(), spellid, creature_trainer->spellset_id, creature_target->GetCreatureProperties()->Name, creature_target->getEntry(), timelineExpansion);
    sGMLog.writefromsession(m_session, "Added spell {} ({}) to spell set {} of trainer {} (entry: {}).", learn_spell->getName(), spellid, creature_trainer->spellset_id, creature_target->GetCreatureProperties()->Name, creature_target->getEntry());

    return true;
}

//.npc cast
bool ChatCommandHandler::HandleNpcCastCommand(const char* args, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    uint32_t spell_id;
    if (sscanf(args, "%u", &spell_id) != 1)
    {
        redSystemMessage(m_session, "Command must be in format: .npc cast <spellid>.");
        return true;
    }

    auto spell_entry = sSpellMgr.getSpellInfo(spell_id);
    if (spell_entry == nullptr)
    {
        redSystemMessage(m_session, "Invalid Spell ID: {} !", spell_id);
        return true;
    }

    auto unit_target = static_cast<Unit*>(creature_target);
    unit_target->castSpell(unit_target, spell_id, false);

    return true;
}

//.npc come
bool ChatCommandHandler::HandleNpcComeCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    auto player = m_session->GetPlayer();

    creature_target->getMovementManager()->movePoint(
        0,
        player->GetPositionX(),
        player->GetPositionY(),
        player->GetPositionZ(),
        true,
        player->GetOrientation());

    sGMLog.writefromsession(
        m_session,
        "Moved creature %s (entry: %u, spawn ID: %u) to your location.",
        creature_target->GetCreatureProperties()->Name.c_str(),
        creature_target->getEntry(),
        creature_target->getSpawnId());

    return true;
}

//.npc delete
bool ChatCommandHandler::HandleNpcDeleteCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    if (creature_target->isPet())
    {
        systemMessage(m_session, "You can't delete a pet.");
        return true;
    }

    if (creature_target->isSummon())
    {
        creature_target->destroy();
        return true;
    }

    WorldMap* map = creature_target->getWorldMap();
    if (map == nullptr)
        return true;

    auto& spawnManager = map->getSpawnManager();

    const uint32_t spawnId = creature_target->getSpawnId();
    const bool persistent =
        spawnManager.isPersistentSpawn(creature_target->GetNewGUID().getRawGuid());

    if (persistent)
        creature_target->DeleteFromDB();

    blueSystemMessage(
        m_session,
        "Creature {} ({}) deleted{}.",
        creature_target->GetCreatureProperties()->Name,
        spawnId,
        persistent ? " from creature_spawns" : " (ephemeral)");

    sGMLog.writefromsession(
        m_session,
        "Used .npc delete on creature {} (entry: {}, spawn ID: {}, persistent: {}) at X: {}, Y: {}, Z: {}.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        spawnId,
        persistent,
        creature_target->GetPositionX(),
        creature_target->GetPositionY(),
        creature_target->GetPositionZ());

    spawnManager.eraseCreatureSpawnBySpawnID(spawnId);
    creature_target->despawn();

    return true;
}

//.npc follow
bool ChatCommandHandler::HandleNpcFollowCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    creature_target->getMovementManager()->moveFollow(
        m_session->GetPlayer(),
        PET_FOLLOW_DIST,
        PET_FOLLOW_ANGLE);

    blueSystemMessage(
        m_session,
        "Set creature {} (entry: {}, spawn ID: {}) to follow you.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        creature_target->getSpawnId());

    sGMLog.writefromsession(
        m_session,
        "Set creature {} (entry: {}, spawn ID: {}) to follow you.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        creature_target->getSpawnId());

    return true;
}

std::string ChatCommandHandler::getNpcFlagString(Creature* creature)
{
    std::string s = "";
    if (creature->isBattleMaster())
        s.append(" (Battlemaster)");
    if (creature->isTrainer())
        s.append(" (Trainer)");
    if (creature->isProfessionTrainer())
        s.append(" (Profession Trainer)");
    if (creature->isQuestGiver())
        s.append(" (Quests)");
    if (creature->isGossip())
        s.append(" (Gossip)");
    if (creature->isTaxi())
        s.append(" (Taxi)");
    if (creature->isCharterGiver())
        s.append(" (Charter)");
    if (creature->isGuildBank())
        s.append(" (Guild Bank)");
    if (creature->isSpiritHealer())
        s.append(" (Spirit Healer)");
    if (creature->isInnkeeper())
        s.append(" (Innkeeper)");
    if (creature->isTabardDesigner())
        s.append(" (Tabard Designer)");
    if (creature->isAuctioneer())
        s.append(" (Auctioneer)");
    if (creature->isStableMaster())
        s.append(" (Stablemaster)");
    if (creature->isArmorer())
        s.append(" (Armorer)");

    return s;
}

//.npc info
bool ChatCommandHandler::HandleNpcInfoCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    uint32_t guid = WoWGuid::getLowGuidFromRaw(m_session->GetPlayer()->getTargetGuid());

    systemMessage(m_session, "Showing Creature info of {} =============", creature_target->GetCreatureProperties()->Name);
    redSystemMessage(m_session, "EntryID: {}", creature_target->getEntry());
    redSystemMessage(m_session, "SpawnID: {}", creature_target->getSpawnId());
    systemMessage(m_session, "GUID: {}", guid);
    systemMessage(m_session, "Faction: {}", creature_target->getFactionTemplate());
    systemMessage(m_session, "Phase: {}", creature_target->GetPhase());

    systemMessage(m_session, "DisplayID: {}", creature_target->getDisplayId());

    uint8_t creature_gender = creature_target->getGender();
    if (creature_gender <= 2)
        systemMessage(m_session, "Gender: {}", GENDER[creature_gender].data());
    else
        systemMessage(m_session, "Gender: invalid {}", creature_gender);

    uint8_t creature_class = creature_target->getClass();
    if (creature_class <= 11)
        systemMessage(m_session, "Class: {}", CLASS[creature_class].data());
    else
        systemMessage(m_session, "Class: invalid {}", creature_class);

    systemMessage(m_session, "Health (cur / max): {} / {}", creature_target->getHealth(), creature_target->getMaxHealth());

    auto powertype = creature_target->getPowerType();
    constexpr auto powertype_count = std::size(POWERTYPE);

    if (auto powertype_index = static_cast<int>(powertype); powertype_index >= 0 && std::cmp_less(powertype_index, powertype_count))
    {
        systemMessage(m_session, "Powertype: {}", POWERTYPE[static_cast<size_t>(powertype_index)].data());
        systemMessage(m_session, "Power (cur / max): {} / {}", creature_target->getPower(powertype), creature_target->getMaxPower(powertype));
    }

    systemMessage(m_session, "Damage (min / max): {} / {}", creature_target->getMinDamage(), creature_target->getMaxDamage());

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        if (creature_target->getPetLoyalty() != 0)
            systemMessage(m_session, "Pet loyalty level: {}", creature_target->getPetLoyalty());
    }
    else if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        if (creature_target->getPetTalentPoints() != 0)
            systemMessage(m_session, "Free pet talent points: {}", creature_target->getPetTalentPoints());
    }

    if (creature_target->GetCreatureProperties()->vehicleid > 0)
        systemMessage(m_session, "VehicleID: {}", creature_target->GetCreatureProperties()->vehicleid);

    if (creature_target->getServersideFactionTemplate())
        systemMessage(m_session, "Combat Support: {}", creature_target->getServersideFactionTemplate()->friendlyMask);

    if (creature_target->getCombatHandler().isInCombat())
        systemMessage(m_session, "Is in combat!");
    else
        systemMessage(m_session, "Not in combat!");

    uint8_t sheat = creature_target->getSheathType();
    if (sheat <= 2)
        systemMessage(m_session, "Sheat state: {}", SHEATSTATE[sheat].data());

    systemMessage(m_session, "=================================");

    //////////////////////////////////////////////////////////////////////////////////////////
    // resistance
    if (creature_target->getResistance(SCHOOL_NORMAL) || creature_target->getResistance(SCHOOL_HOLY) ||
        creature_target->getResistance(SCHOOL_FIRE) || creature_target->getResistance(SCHOOL_NATURE) ||
        creature_target->getResistance(SCHOOL_FROST) || creature_target->getResistance(SCHOOL_SHADOW) ||
        creature_target->getResistance(SCHOOL_ARCANE))
    {
        greenSystemMessage(m_session, "Resistance =======================");
        if (creature_target->getResistance(SCHOOL_NORMAL))
            greenSystemMessage(m_session, "-- Armor: {}", creature_target->getResistance(SCHOOL_NORMAL));
        if (creature_target->getResistance(SCHOOL_HOLY))
            greenSystemMessage(m_session, "-- Holy: {}", creature_target->getResistance(SCHOOL_HOLY));
        if (creature_target->getResistance(SCHOOL_FIRE))
            greenSystemMessage(m_session, "-- Fire: {}", creature_target->getResistance(SCHOOL_FIRE));
        if (creature_target->getResistance(SCHOOL_NATURE))
            greenSystemMessage(m_session, "-- Nature: {}", creature_target->getResistance(SCHOOL_NATURE));
        if (creature_target->getResistance(SCHOOL_FROST))
            greenSystemMessage(m_session, "-- Frost: {}", creature_target->getResistance(SCHOOL_FROST));
        if (creature_target->getResistance(SCHOOL_SHADOW))
            greenSystemMessage(m_session, "-- Shadow: {}", creature_target->getResistance(SCHOOL_SHADOW));
        if (creature_target->getResistance(SCHOOL_ARCANE))
            greenSystemMessage(m_session, "-- Arcane: {}", creature_target->getResistance(SCHOOL_ARCANE));
        greenSystemMessage(m_session, "=================================");
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    // show byte
    std::stringstream sstext;
    sstext << "UNIT_FIELD_BYTES_0 are:" << '\n';
    sstext << " -Race: " << std::to_string(creature_target->getRace()) << '\n';
    sstext << " -Class: " << std::to_string(creature_target->getClass()) << '\n';
    sstext << " -Gender: " << std::to_string(creature_target->getGender()) << '\n';
    sstext << " -Power Type: " << std::to_string(creature_target->getPowerType()) << '\n';
    sstext << '\n';

    sstext << "UNIT_FIELD_BYTES_1 are:" << '\n';
    sstext << " -StandState: " << std::to_string(creature_target->getStandState()) << '\n';
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        sstext << " -Pet Loyalty: " << std::to_string(creature_target->getPetLoyalty()) << '\n';
    else if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        sstext << " -Pet TP: " << std::to_string(creature_target->getPetTalentPoints()) << '\n';
    else
        sstext << " -Unk1: " << std::to_string(uint16_t((uint8_t)(creature_target->getBytes1() >> 8) & 0xFF)) << '\n';
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        sstext << " -ShapeShift Form: " << std::to_string(creature_target->getShapeShiftForm()) << '\n';
        sstext << " -StandState Flag: " << std::to_string(creature_target->getStandStateFlags()) << '\n';
    }
    else
    {
        sstext << " -StandState Flag: " << std::to_string(creature_target->getStandStateFlags()) << '\n';
        sstext << " -Animation Flag: " << std::to_string(creature_target->getAnimationFlags()) << '\n';
    }
    sstext << '\n';

    sstext << "UNIT_FIELD_BYTES_2 are:" << '\n';
    sstext << " -SheathType: " << std::to_string(creature_target->getSheathType()) << '\n';
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        const auto theBytes = creature_target->getBytes2();
        sstext << " -Unk1: " << uint16_t((uint8_t)(theBytes >> 8) & 0xFF) << '\n';
        sstext << " -Unk2: " << uint16_t((uint8_t)(theBytes >> 16) & 0xFF) << '\n';
        sstext << " -Unk3: " << uint16_t((uint8_t)(theBytes >> 24) & 0xFF) << '\n';
    }
    else
    {
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
            sstext << " -Positive Aura Limit: " << std::to_string(creature_target->getPositiveAuraLimit()) << '\n';
        else
            sstext << " -PvP Flag: " << std::to_string(creature_target->getPvpFlags()) << '\n';
        sstext << " -Pet Flag: " << std::to_string(creature_target->getPetFlags()) << '\n';
        sstext << " -ShapeShift Form: " << std::to_string(creature_target->getShapeShiftForm()) << '\n';
    }
    sstext << '\0';

    systemMessage(m_session, "UNIT_FIELD_BYTES =================");
    SendMultilineMessage(m_session, sstext.str().c_str());
    systemMessage(m_session, "=================================");

    //////////////////////////////////////////////////////////////////////////////////////////
    // flags
    greenSystemMessage(m_session, "Flags ============================");
    std::string s = getNpcFlagString(creature_target);
    greenSystemMessage(m_session, "NpcFlags: {}{}", creature_target->getNpcFlags(), s);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        uint8_t pvp_flags = creature_target->getPvpFlags();
        greenSystemMessage(m_session, "PvPFlags: {}", pvp_flags);

        for (uint32_t i = 0; i < numpvpflags; i++)
            if ((pvp_flags & UnitPvPFlagToName[i].Flag) != 0)
                greenSystemMessage(m_session, "{}", UnitPvPFlagToName[i].Name.data());
    }

    uint8_t pet_flags = creature_target->getPetFlags();
    if (pet_flags != 0 && WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        greenSystemMessage(m_session, "PetFlags: {}", pet_flags);
        for (uint32_t i = 0; i < numpetflags; i++)
            if ((pet_flags & PetFlagToName[i].Flag) != 0)
                greenSystemMessage(m_session, "{}", PetFlagToName[i].Name.data());
    }

    uint32_t unit_flags = creature_target->getUnitFlags();
    greenSystemMessage(m_session, "UnitFlags: {}", unit_flags);

    for (uint32_t i = 0; i < numflags; i++)
        if ((unit_flags & UnitFlagToName[i].Flag) != 0)
            greenSystemMessage(m_session, "-- {}", UnitFlagToName[i].getName().data());

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        uint32_t unit_flags2 = creature_target->getUnitFlags2();
        greenSystemMessage(m_session, "UnitFlags2: {}", unit_flags2);

        for (uint32_t i = 0; i < numflags2; i++)
            if ((unit_flags2 & UnitFlagToName2[i].Flag) != 0)
                greenSystemMessage(m_session, "-- {}", UnitFlagToName2[i].Name.data());
    }

    uint32_t dyn_flags = creature_target->getDynamicFlags();
    greenSystemMessage(m_session, "UnitDynamicFlags: {}", dyn_flags);

    for (uint32_t i = 0; i < numdynflags; i++)
        if ((dyn_flags & UnitDynFlagToName[i].Flag) != 0)
            greenSystemMessage(m_session, "{}", UnitDynFlagToName[i].Name.data());

    greenSystemMessage(m_session, "=================================");

    //////////////////////////////////////////////////////////////////////////////////////////
    // owner/summoner
    Unit* unit_owner = nullptr;
    bool owner_header_set = false;
    if (creature_target->isSummon())
        unit_owner = static_cast<Summon*>(creature_target)->getUnitOwner();

    if (unit_owner != nullptr)
    {
        systemMessage(m_session, "Owner/Summoner ===================");

        if (unit_owner->isPlayer())
            systemMessage(m_session, "Owner is Player: {}", static_cast<Player*>(unit_owner)->getName());
        if (unit_owner->isPet())
            systemMessage(m_session, "Owner is Pet: {}", static_cast<Creature*>(unit_owner)->GetCreatureProperties()->Name);
        if (unit_owner->isCreature())
            systemMessage(m_session, "Owner is Creature: {}", static_cast<Creature*>(unit_owner)->GetCreatureProperties()->Name);

        owner_header_set = true;
    }

    if (creature_target->getCreatedByGuid() || creature_target->getSummonedByGuid() ||
        creature_target->getCharmedByGuid() || creature_target->getCreatedBySpellId())
    {
        if (!owner_header_set)
        {
            systemMessage(m_session, "Owner/Summoner ===================");
            owner_header_set = true;
        }

        if (creature_target->getCreatedByGuid())
            systemMessage(m_session, "Creator GUID: {}", WoWGuid::getLowGuidFromRaw(creature_target->getCreatedByGuid()));
        if (creature_target->getSummonedByGuid())
            systemMessage(m_session, "Summoner GUID: {}", WoWGuid::getLowGuidFromRaw(creature_target->getSummonedByGuid()));
        if (creature_target->getCharmedByGuid())
            systemMessage(m_session, "Charmer GUID: {}", WoWGuid::getLowGuidFromRaw(creature_target->getCharmedByGuid()));
        if (creature_target->getCreatedBySpellId())
            systemMessage(m_session, "Creator Spell: {}", WoWGuid::getLowGuidFromRaw(creature_target->getCreatedBySpellId()));
    }

    if (owner_header_set)
        systemMessage(m_session, "=================================");

    if (creature_target->getWorldMap()->getSpawnManager().isPersistentSpawn(creature_target->GetNewGUID().getRawGuid()))
        systemMessage(m_session, "Spawn persistence: database-backed");
    else
        systemMessage(m_session, "Spawn persistence: ephemeral/runtime");

    //////////////////////////////////////////////////////////////////////////////////////////
    // equipment
    greenSystemMessage(m_session, "Equipment ============================");
    greenSystemMessage(m_session, "-- Melee: {}", creature_target->getVirtualItemSlotOrDisplayId(MELEE));
    greenSystemMessage(m_session, "-- Offhand: {}", creature_target->getVirtualItemSlotOrDisplayId(OFFHAND));
    greenSystemMessage(m_session, "-- Ranged: {}", creature_target->getVirtualItemSlotOrDisplayId(RANGED));

    //////////////////////////////////////////////////////////////////////////////////////////
    // transport
    if (creature_target->GetTransport())
    {
        systemMessage(m_session, "Creature is on Transporter!");
        if (creature_target->obj_movement_info.hasMovementFlag(MOVEFLAG_TRANSPORT))
            systemMessage(m_session, "Creature has MovementFlag MOVEFLAG_TRANSPORT");
        else
            systemMessage(m_session, "!!!!!!!!! NO MovementFlag MOVEFLAG_TRANSPORT !!!!!!!!!!!!");
    }

    if (sScriptMgr.has_creature_script(creature_target->getEntry()))
        systemMessage(m_session, "Creature has C++/LUA script");
    else
        systemMessage(m_session, "Creature doesn't have C++/LUA script");

    if (sScriptMgr.has_creature_gossip(creature_target->getEntry()))
        systemMessage(m_session, "Creature has C++/LUA gossip script");
    else
        systemMessage(m_session, "Creature doesn't have C++/LUA gossip script");

    redSystemMessage(m_session, "EntryID: {}", creature_target->getEntry());
    redSystemMessage(m_session, "SpawnID: {}", creature_target->getSpawnId());

    return true;
}

//.npc listagent
bool ChatCommandHandler::HandleNpcListAIAgentCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    auto result = WorldDatabase.query("SELECT * FROM ai_agents where entry=%u", creature_target->getEntry());
    if (result == nullptr)
    {
        redSystemMessage(m_session, "Selected Creature {} ({}) has no entries in ai_agents table!", creature_target->GetCreatureProperties()->Name, creature_target->getEntry());
        return true;
    }
    systemMessage(m_session, "Agent list for Creature {} ({})", creature_target->GetCreatureProperties()->Name, creature_target->getEntry());
    do
    {
        Field* fields = result->fetch();
        systemMessage(m_session, "-- agent: {} | spellId: {} | event: {} | chance: {} | maxcount: {}", fields[1].asUint32(), fields[5].asUint32(), fields[2].asUint32(), fields[3].asUint32(), fields[4].asUint32());
    } while (result->nextRow());

    return true;
}

//.npc listloot
bool ChatCommandHandler::HandleNpcListLootCommand(const char* args, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    // the loaded template: the set of the build with the references of loot_groups resolved
    const auto& creatureLoot = sLootMgr.getCreatureLoot();
    const auto lootTemplate = creatureLoot.find(creature_target->getEntry());
    if (lootTemplate != creatureLoot.end() && lootTemplate->second->size() != 0)
    {
        uint8_t numFound = 0;

        uint32_t minQuality = 0;
        if (*args)
            minQuality = std::stoul(args);

        systemMessage(m_session, "Listing loot for Creature {} ({})", creature_target->GetCreatureProperties()->Name, creature_target->getEntry());

        static const char* const indexNames[4] = { "N10", "N25", "H10", "H25" };
        const auto listEntry = [&](LootEntry const& entry, uint8_t groupIndex)
        {
            if (entry.groupId != 0)
            {
                systemMessage(m_session, "-- loot group {} x{} chance ({}) group of the set ({})", entry.groupId, entry.rolls, entry.item.chance, entry.referencedGroup);
                return;
            }

            if (entry.item.itemproto == nullptr || entry.item.itemproto->Quality < minQuality)
                return;

            redSystemMessage(m_session, "ItemID: {} {}", entry.item.itemproto->ItemId, sMySQLStore.getItemLinkByProto(entry.item.itemproto, m_session->language));
            systemMessage(m_session, "-- chance ({}) min/max ({}/{}) exclusive group ({})", entry.item.chance, entry.item.mincount, entry.item.maxcount, groupIndex);
            ++numFound;
        };

        for (uint8_t index = 0; index < 4 && numFound <= 25; ++index)
        {
            const auto set = lootTemplate->second->getRowSet(index);
            if (set == nullptr)
                continue;

            // a set shared with an earlier index is listed there
            std::string indexes = indexNames[index];
            bool listed = false;
            for (uint8_t other = 0; other < 4; ++other)
            {
                if (other == index || lootTemplate->second->getRowSet(other) != set)
                    continue;
                if (other < index)
                    listed = true;
                else
                    indexes += std::string(" ") + indexNames[other];
            }
            if (listed)
                continue;

            systemMessage(m_session, "Difficulty {}:", indexes);
            for (const auto& entry : set->getIndependent())
                listEntry(entry, 0);
            for (const auto& [groupIndex, entries] : set->getExclusive())
                for (const auto& entry : entries)
                    listEntry(entry, groupIndex);
        }

        if (numFound > 25)
            redSystemMessage(m_session, "More than 25 results found. Use .npc listloot <min quality> to increase the results.");
        else
            systemMessage(m_session, "{} results found.", numFound);
    }
    else
    {
        redSystemMessage(m_session, "No loot in loot_creatures table for {} ({}).", creature_target->GetCreatureProperties()->Name, creature_target->getEntry());
    }
    return true;
}

//.npc stopfollow
bool ChatCommandHandler::HandleNpcStopFollowCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    creature_target->getMovementManager()->remove(FOLLOW_MOTION_TYPE);

    sGMLog.writefromsession(
        m_session,
        "Stopped creature {} (entry: {}, spawn ID: {}) from following you.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        creature_target->getSpawnId());

    return true;
}

//.npc respawn
bool ChatCommandHandler::HandleNpcRespawnCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    if (creature_target->isCreature() &&
        creature_target->getDeathState() == CORPSE &&
        creature_target->getSpawnId() != 0)
    {
        sEventMgr.RemoveEvents(creature_target, EVENT_CREATURE_RESPAWN);

        blueSystemMessage(
            m_session,
            "Respawned creature {} (entry: {}, map: {}, spawn ID: {}).",
            creature_target->GetCreatureProperties()->Name,
            creature_target->getEntry(),
            creature_target->getWorldMap()->getBaseMap()->getMapId(),
            creature_target->getSpawnId());

        sGMLog.writefromsession(
            m_session,
            "Respawned creature {} (entry: {}, map: {}, spawn ID: {}).",
            creature_target->GetCreatureProperties()->Name,
            creature_target->getEntry(),
            creature_target->getWorldMap()->getBaseMap()->getMapId(),
            creature_target->getSpawnId());

        /*
        if (creature_target->getWorldMap()->pInstance != nullptr)
        {
            creature_target->getWorldMap()->pInstance->m_killedNpcs.erase(creature_target->getSpawnId());
            creature_target->getWorldMap()->pInstance->m_killedNpcs.erase(creature_target->getEntry());
        }*/

        creature_target->despawn(0, 1000);
    }
    else
    {
        redSystemMessage(
            m_session,
            "You must select a creature's corpse with a valid spawn ID.");

        return true;
    }

    return true;
}

//.npc return
bool ChatCommandHandler::HandleNpcReturnCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    creature_target->getMovementManager()->moveTargetedHome();

    sGMLog.writefromsession(
        m_session,
        "Returned creature {} (entry: {}, spawn ID: {}) to its spawn point.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        creature_target->getSpawnId());

    return true;
}

//.npc say
bool ChatCommandHandler::HandleNpcSayCommand(const char* args, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    if (!args)
    {
        redSystemMessage(m_session, "No text specified. Usage: .npc say <text>");
        return true;
    }

    creature_target->sendChatMessage(CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, args);

    return true;
}

//.npc select
bool ChatCommandHandler::HandleNpcSelectCommand(const char* /*args*/, WorldSession* m_session)
{
    Creature* near_creature = nullptr;
    float dist = 999999.0f;
    float dist2;

    auto player = m_session->GetPlayer();
    for (const auto& itr : player->getInRangeObjectsSet())
    {
        if (itr && (dist2 = player->GetDistance2dSq(itr)) < dist && (itr)->isCreature())
        {
            near_creature = static_cast<Creature*>(itr);
            dist = dist2;
        }
    }

    if (near_creature == nullptr)
    {
        redSystemMessage(m_session, "No inrange creatures found.");
        return true;
    }

    player->setTargetGuid(near_creature->getGuid());
    systemMessage(m_session, "Nearest Creature {} spawnID: {} GUID: {} selected", near_creature->GetCreatureProperties()->Name, near_creature->getSpawnId(), near_creature->getGuid());
    return true;
}

//.npc spawn
bool ChatCommandHandler::HandleNpcSpawnCommand(const char* args, WorldSession* m_session)
{
    uint32_t entry = 0;
    uint32_t persistent = 0;
    if (!args || sscanf(args, "%u %u", &entry, &persistent) < 1 || entry == 0 || persistent > 1)
    {
        redSystemMessage(m_session, "Wrong Syntax! Use: .npc spawn <entry> [persistent 0|1]");
        return true;
    }

    auto const* creatureProperties = sMySQLStore.getCreatureProperties(entry);
    if (creatureProperties == nullptr)
    {
        redSystemMessage(
            m_session,
            "Creature with entry {} is not a valid entry (no properties information in database)",
            entry);

        return true;
    }

    Player* player = m_session->GetPlayer();
    if (player == nullptr || player->getWorldMap() == nullptr)
        return true;

    Creature* creature = player->getWorldMap()->getSpawnManager().spawnCreature(
        entry,
        player->GetPosition());

    if (creature == nullptr)
    {
        redSystemMessage(m_session, "Failed to spawn creature with entry {}.", entry);
        return true;
    }

    const uint32_t ephemeralSpawnId = creature->getSpawnId();

    if (persistent != 0)
        creature->SaveToDB();

    blueSystemMessage(
        m_session,
        "Spawned creature {} (entry: {}, spawn ID: {}, {}) at map: {}, X: {}, Y: {}, Z: {}.",
        creatureProperties->Name,
        entry,
        creature->getSpawnId(),
        persistent != 0 ? "persistent" : "ephemeral",
        player->GetMapId(),
        creature->GetPositionX(),
        creature->GetPositionY(),
        creature->GetPositionZ());

    if (persistent != 0 && ephemeralSpawnId != creature->getSpawnId())
    {
        systemMessage(
            m_session,
            "Ephemeral spawn ID {} migrated to DB spawn ID {}.",
            ephemeralSpawnId,
            creature->getSpawnId());
    }

    sGMLog.writefromsession(
        m_session,
        "Spawned creature {} (entry: {}, spawn ID: {}, persistent: {}) at map: {}, X: {}, Y: {}, Z: {}.",
        creatureProperties->Name,
        entry,
        creature->getSpawnId(),
        persistent != 0,
        player->GetMapId(),
        creature->GetPositionX(),
        creature->GetPositionY(),
        creature->GetPositionZ());

    return true;
}

//.npc yell
bool ChatCommandHandler::HandleNpcYellCommand(const char* args, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    if (!args)
    {
        redSystemMessage(m_session, "No text set. Use .npc say <text>!");
        return true;
    }

    creature_target->sendChatMessage(CHAT_MSG_MONSTER_YELL, LANG_UNIVERSAL, args);

    return true;
}

// Zyres: following commands are for units
//.npc possess
bool ChatCommandHandler::HandlePossessCommand(const char* /*args*/, WorldSession* m_session)
{
    auto unit_target = GetSelectedUnit(m_session);
    if (unit_target != nullptr)
    {
        if (unit_target->isPet() || unit_target->getCreatedByGuid() != 0)
        {
            redSystemMessage(m_session, "You can not possess a pet!");
            return false;
        }

        if (unit_target->isPlayer())
        {
            auto player = static_cast<Player*>(unit_target);

            blueSystemMessage(
                m_session,
                "Selected player {}.",
                player->getName());

            sGMLog.writefromsession(
                m_session,
                "Possessed player {}.",
                player->getName());
        }
        else if (unit_target->isCreature())
        {
            auto creature = static_cast<Creature*>(unit_target);

            blueSystemMessage(
                m_session,
                "Selected creature {}.",
                creature->GetCreatureProperties()->Name);

            sGMLog.writefromsession(
                m_session,
                "Possessed creature {} (entry: {}, spawn ID: {}).",
                creature->GetCreatureProperties()->Name,
                creature->getEntry(),
                creature->getSpawnId());
        }
    }
    else
    {
        redSystemMessage(m_session, "You must select a Player/Creature.");
        return false;
    }

    m_session->GetPlayer()->possess(unit_target);

    return true;
}

//.npc vendoradditem
bool ChatCommandHandler::HandleNpcVendorAddItemCommand(const char* args, WorldSession* m_session)
{
    char* pitem = strtok(const_cast<char*>(args), " ");
    if (!pitem)
        return false;

    WoWGuid wowGuid;
    wowGuid.init(m_session->GetPlayer()->getTargetGuid());

    if (wowGuid.getRawGuid() == 0)
    {
        systemMessage(m_session, "No selection.");
        return true;
    }

    Creature* selected_creature = m_session->GetPlayer()->getWorldMapCreature(wowGuid.getRawGuid());
    if (selected_creature == nullptr)
    {
        systemMessage(m_session, "You should select a creature.");
        return true;
    }

    uint32_t item = atoi(pitem);
    int amount = -1;

    char* pamount = strtok(nullptr, " ");
    if (pamount)
        amount = atoi(pamount);

    if (amount == -1)
    {
        systemMessage(m_session, "You need to specify an amount.");
        return true;
    }

    uint32_t costid = 0;
    char* pcostid = strtok(nullptr, " ");
    if (pcostid)
        costid = atoi(pcostid);

    // sItemExtendedCostStore does not hava values for Classic (always returning nullptr)
    auto item_extended_cost = (costid > 0) ? sItemExtendedCostStore.lookupEntry(costid) : nullptr;
    if (costid > 0 && sItemExtendedCostStore.lookupEntry(costid) == nullptr)
    {
        systemMessage(m_session, "You've entered invalid extended cost id.");
        return true;
    }

    ItemProperties const* tmpItem = sMySQLStore.getItemProperties(item);
    if (tmpItem)
    {
        WorldDatabase.execute("INSERT INTO vendors (entry, expansion, item, amount, max_amount, inctime, extended_cost) VALUES (%u, %u, %u, %d, 0, 0, %u)", selected_creature->getEntry(), WoW::getConfigExpansion(), item, amount, costid);

        selected_creature->AddVendorItem(item, amount, item_extended_cost);

        if (costid > 0)
            blueSystemMessage(m_session, "Item {} ({}) added to vendorlist with extended cost %u.", item, tmpItem->Name, costid);
        else
            blueSystemMessage(m_session, "Item {} ({}) added to vendorlist.", item, tmpItem->Name);
    }
    else
    {
        redSystemMessage(m_session, "Item {} not found in database", item);
    }

    sGMLog.writefromsession(m_session, "Added item {} to vendor {} (entry: {}).", item, selected_creature->GetCreatureProperties()->Name, selected_creature->getEntry());

    return true;
}

//.npc vendorremoveitem
bool ChatCommandHandler::HandleNpcVendorRemoveItemCommand(const char* args, WorldSession* m_session)
{
    char* iguid = strtok((char*)args, " ");
    if (!iguid)
        return false;

    WoWGuid wowGuid;
    wowGuid.init(m_session->GetPlayer()->getTargetGuid());
    if (wowGuid.getRawGuid() == 0)
    {
        systemMessage(m_session, "No selection.");
        return true;
    }

    Creature* selected_creature = m_session->GetPlayer()->getWorldMapCreature(wowGuid.getRawGuid());
    if (selected_creature == nullptr)
    {
        systemMessage(m_session, "You should select a creature.");
        return true;
    }

    uint32_t itemguid = atoi(iguid);
    int slot = selected_creature->GetSlotByItemId(itemguid);
    if (slot != -1)
    {
        uint32_t creatureId = selected_creature->getEntry();

        WorldDatabase.execute("DELETE FROM vendors WHERE entry = %u AND item = %u", creatureId, itemguid);

        selected_creature->RemoveVendorItem(itemguid);

        ItemProperties const* tmpItem = sMySQLStore.getItemProperties(itemguid);
        if (tmpItem)
            blueSystemMessage(m_session, "Removed item {} ({}) from vendor list.", itemguid, tmpItem->Name);
        else
            blueSystemMessage(m_session, "Removed item {} from vendor list.", itemguid);

        sGMLog.writefromsession(m_session, "Removed item {} from vendor creature {} (entry: {}).", itemguid, selected_creature->GetCreatureProperties()->Name, creatureId);
    }
    else
    {
        redSystemMessage(m_session, "Item {} not found in vendor list.", itemguid);
    }

    return true;
}

//.npc unpossess
bool ChatCommandHandler::HandleUnPossessCommand(const char* /*args*/, WorldSession* m_session)
{
    auto unit_target = GetSelectedUnit(m_session);

    if (unit_target != nullptr)
    {
        if (unit_target->isPlayer())
        {
            auto player = static_cast<Player*>(unit_target);
            blueSystemMessage(m_session, "Player {} is no longer possessed by you.", player->getName());
        }
        else if (unit_target->isCreature())
        {
            auto creature = static_cast<Creature*>(unit_target);
            blueSystemMessage(m_session, "Creature {} is no longer possessed by you.", creature->GetCreatureProperties()->Name);
        }
    }
    else
    {
        redSystemMessage(m_session, "You must select a Player/Creature.");
        return false;
    }

    m_session->GetPlayer()->unPossess();

    return true;
}

//.npc showtimers
bool ChatCommandHandler::HandleNpcShowTimersCommand(const char* /*args*/, WorldSession* m_session)
{
    Creature* creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    if (CreatureAIScript* creatureScript = creature_target->GetScript())
        creatureScript->displayCreatureTimerList(m_session->GetPlayer());

    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////
// .npc set commands
//.npc set canfly
bool ChatCommandHandler::HandleNpcSetCanFlyCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    const bool oldCanFly = creature_target->IsFlying();
    const bool newCanFly = !oldCanFly;

    creature_target->setMoveCanFly(newCanFly);
    syncEditedCreatureSpawn(creature_target);

    const uint32_t spawnId = creature_target->getSpawnId();
    const bool persistent =
        creature_target->getWorldMap()->getSpawnManager().isPersistentSpawn(
            creature_target->GetNewGUID().getRawGuid());

    greenSystemMessage(
        m_session,
        "CanFly changed from {} to {} for creature {} (spawn ID: {}).{}",
        oldCanFly ? 1 : 0,
        newCanFly ? 1 : 0,
        creature_target->GetCreatureProperties()->Name,
        spawnId,
        persistent ? " Saved to DB." : " Ephemeral; not saved to DB.");

    sGMLog.writefromsession(
        m_session,
        "Changed CanFly for creature {} (entry: {}, spawn ID: {}, persistent: {}) from {} to {}.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        spawnId,
        persistent,
        oldCanFly ? 1 : 0,
        newCanFly ? 1 : 0);

    return true;
}

//.npc set equip
bool ChatCommandHandler::HandleNpcSetEquipCommand(const char* args, WorldSession* m_session)
{
    uint8_t equipment_slot;
    uint32_t item_id;

    if (sscanf(args, "%hhu %u", &equipment_slot, &item_id) != 2)
    {
        redSystemMessage(m_session, "Command must be in format: .npc add equipment <slot> <item_id>.");
        redSystemMessage(m_session, "Slots: (0)melee, (1)offhand, (2)ranged");
        return true;
    }

    Creature* creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    auto item_entry = sItemStore.lookupEntry(item_id);
    if (item_entry == nullptr)
    {
        redSystemMessage(m_session, "Item ID: {} is not a valid item!", item_id);
        return true;
    }

    const auto previousValue = creature_target->getVirtualItemSlotOrDisplayId(equipment_slot);

    switch (equipment_slot)
    {
        case MELEE:
        {
            greenSystemMessage(
                m_session,
                "Melee slot successfully changed from {} to {} for creature {}.",
                previousValue,
                item_id,
                creature_target->GetCreatureProperties()->Name);

            sGMLog.writefromsession(
                m_session,
                "Changed melee slot from {} to {} for creature {} (entry: {}, spawn ID: {}).",
                previousValue,
                item_id,
                creature_target->GetCreatureProperties()->Name,
                creature_target->getEntry(),
                creature_target->getSpawnId());

            break;
        }

        case OFFHAND:
        {
            greenSystemMessage(
                m_session,
                "Offhand slot successfully changed from {} to {} for creature {}.",
                previousValue,
                item_id,
                creature_target->GetCreatureProperties()->Name);

            sGMLog.writefromsession(
                m_session,
                "Changed offhand slot from {} to {} for creature {} (entry: {}, spawn ID: {}).",
                previousValue,
                item_id,
                creature_target->GetCreatureProperties()->Name,
                creature_target->getEntry(),
                creature_target->getSpawnId());

            break;
        }

        case RANGED:
        {
            greenSystemMessage(
                m_session,
                "Ranged slot successfully changed from {} to {} for creature {}.",
                previousValue,
                item_id,
                creature_target->GetCreatureProperties()->Name);

            sGMLog.writefromsession(
                m_session,
                "Changed ranged slot from {} to {} for creature {} (entry: {}, spawn ID: {}).",
                previousValue,
                item_id,
                creature_target->GetCreatureProperties()->Name,
                creature_target->getEntry(),
                creature_target->getSpawnId());

            break;
        }

        default:
        {
            redSystemMessage(
                m_session,
                "Invalid slot {}. Valid values: 0 (melee), 1 (offhand), 2 (ranged).",
                equipment_slot);

            return true;
        }
    }

    creature_target->setVirtualItemSlotOrDisplayId(equipment_slot, item_id);
    syncEditedCreatureSpawn(creature_target);

    return true;
}

//.npc set emote
bool ChatCommandHandler::HandleNpcSetEmoteCommand(const char* args, WorldSession* m_session)
{
    uint32_t emote;

    if (sscanf(args, "%u", &emote) != 1)
    {
        redSystemMessage(m_session, "Command must be at least in format: .npc set emote <emote>.");
        redSystemMessage(m_session, "Use the following format to save the emote: .npc set emote <emote> 1.");
        return true;
    }

    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    const uint32_t oldEmote = creature_target->getEmoteState();

    creature_target->setEmoteState(emote);
    syncEditedCreatureSpawn(creature_target);

    greenSystemMessage(
        m_session,
        "Set creature emote from {} to {} for spawn ID: {}.",
        oldEmote,
        emote,
        creature_target->getSpawnId());

    sGMLog.writefromsession(
        m_session,
        "Changed creature emote for {} (entry: {}, spawn ID: {}) from {} to {}.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        creature_target->getSpawnId(),
        oldEmote,
        emote);

    return true;
}

//.npc set formationmaster
bool ChatCommandHandler::HandleNpcSetFormationMasterCommand(const char* /*args*/, WorldSession* m_session)
{
    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    m_session->GetPlayer()->m_formationMaster = creature_target;
    blueSystemMessage(m_session, "Formation Master set to {} spawn ID: {}.", creature_target->GetCreatureProperties()->Name, creature_target->getSpawnId());
    return true;
}

//.npc set formationslave
bool ChatCommandHandler::HandleNpcSetFormationSlaveCommand(const char* /*args*/, WorldSession* /*m_session*/)
{
    return true;
}

//.npc set formationclear
bool ChatCommandHandler::HandleNpcSetFormationClearCommand(const char* /*args*/, WorldSession* /*m_session*/)
{
    return true;
}

//.npc set flags
bool ChatCommandHandler::HandleNpcSetFlagsCommand(const char* args, WorldSession* m_session)
{
    uint32_t npc_flags;

    if (sscanf(args, "%u", &npc_flags) < 1)
    {
        redSystemMessage(m_session, "You need to define the flag value!");
        redSystemMessage(m_session, ".npc set flags <unit_flags>");
        return true;
    }

    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return false;

    const uint32_t oldNpcFlags = creature_target->getUnitFlags();

    creature_target->setUnitFlags(npc_flags);
    syncEditedCreatureSpawn(creature_target);

    greenSystemMessage(
        m_session,
        "Changed creature flags for {} (spawn ID: {}) from {} to {}. You may need to clear your client cache.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getSpawnId(),
        oldNpcFlags,
        npc_flags);

    sGMLog.writefromsession(
        m_session,
        "Changed creature flags for {} (entry: {}, spawn ID: {}) from {} to {}.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        creature_target->getSpawnId(),
        oldNpcFlags,
        npc_flags);

    return true;
}

//.npc set phase
bool ChatCommandHandler::HandleNpcSetPhaseCommand(const char* args, WorldSession* m_session)
{
    uint32_t npc_phase;

    if (sscanf(args, "%u", &npc_phase) < 1)
    {
        redSystemMessage(m_session, "You need to define the phase!");
        redSystemMessage(m_session, ".npc set phase <npc_phase>");
        return true;
    }

    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return false;

    const uint32_t oldNpcPhase = creature_target->GetPhase();

    creature_target->setPhase(PHASE_SET, npc_phase);
    syncEditedCreatureSpawn(creature_target);

    greenSystemMessage(
        m_session,
        "Changed NPC phase of {} (spawn ID: {}) from {} to {}.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getSpawnId(),
        oldNpcPhase,
        npc_phase);

    sGMLog.writefromsession(
        m_session,
        "Changed NPC phase of {} (entry: {}, spawn ID: {}) from {} to {}.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        creature_target->getSpawnId(),
        oldNpcPhase,
        npc_phase);

    return true;
}

//.npc set standstate
bool ChatCommandHandler::HandleNpcSetStandstateCommand(const char* args, WorldSession* m_session)
{
    uint8_t standstate;

    if (sscanf(args, "%hhu", &standstate) < 1)
    {
        redSystemMessage(m_session, "You must specify a standstate value.");
        redSystemMessage(m_session, ".npc set standstate <standstate>");
        return true;
    }

    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    const uint8_t oldStandstate = creature_target->getStandState();

    creature_target->setStandState(standstate);
    syncEditedCreatureSpawn(creature_target);

    greenSystemMessage(
        m_session,
        "Changed NPC standstate of {} (spawn ID: {}) from {} to {}.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getSpawnId(),
        oldStandstate,
        standstate);

    sGMLog.writefromsession(
        m_session,
        "Changed NPC standstate of {} (entry: {}, spawn ID: {}) from {} to {}.",
        creature_target->GetCreatureProperties()->Name,
        creature_target->getEntry(),
        creature_target->getSpawnId(),
        oldStandstate,
        standstate);

    return true;
}

//.npc set entry
bool ChatCommandHandler::HandleNpcChangeEntry(const char* args, WorldSession* m_session)
{
    uint32_t entry;

    if (sscanf(args, "%u", &entry) < 1)
    {
        redSystemMessage(m_session, "You must specify a entry value.");
        redSystemMessage(m_session, ".npc set entry <entry>");
        return true;
    }

    auto creature_target = GetSelectedCreature(m_session, true);
    if (creature_target == nullptr)
        return true;

    uint32_t old_entry = creature_target->getEntry();
    creature_target->updateEntry(entry);

    greenSystemMessage(m_session, "CreatureEntry temporarily set from {} to {} for spawn ID: {}.", old_entry, entry, creature_target->getSpawnId());

    return true;
}
