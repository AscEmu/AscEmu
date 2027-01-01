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
 *
 */

#include "Pet.h"
#include "Macros/PetMacros.hpp"
#include "Creature.h"
#include "Logging/Logger.hpp"
#include "Management/Group.h"
#include "Objects/Units/Unit.hpp"
#include "Objects/DynamicObject.hpp"
#include "Objects/Transporter.hpp"
#include "Management/HonorHandler.h"
#include "Management/ObjectMgr.hpp"
#include "Objects/Units/Stats.h"
#include "Management/Battleground/Battleground.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Storage/MySQLStructures.h"
#include "Map/Management/MapMgr.hpp"
#include "Map/Maps/BattleGroundMap.hpp"
#include "Objects/Units/Creatures/Summons/SummonHandler.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "Server/EventMgr.h"
#include "Server/Packets/SmsgUpdateTalentData.h"
#include "Server/World.h"
#include "Server/WorldSession.h"
#include "Spell/SpellAura.hpp"
#include "Spell/Definitions/PowerType.hpp"
#include "Spell/Definitions/SpellEffectTarget.hpp"
#include "Spell/SpellTarget.h"
#include "Storage/WDB/WDBStores.hpp"
#include "Management/Skill.hpp"
#include "Server/Packets/SmsgPetActionFeedback.h"
#include "Server/Packets/SmsgPetBroken.h"
#include "Server/Packets/SmsgPetCastFailed.h"
#include "Server/Packets/SmsgPetLearnedSpell.h"
#include "Server/Packets/SmsgPetSpells.h"
#include "Server/Packets/SmsgPetUnlearnedSpell.h"
#include "Server/Script/CreatureAIScript.hpp"
#include "Server/Script/HookInterface.hpp"
#include "Spell/Spell.hpp"
#include "Spell/SpellInfo.hpp"
#include "Spell/Definitions/SpellEffects.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Utilities/Random.hpp"
#include "Server/ClientProtocol.hpp"

#include <algorithm>
#include <ranges>

using namespace AscEmu::Packets;

//////////////////////////////////////////////////////////////////////////////////////////
// MIT START

Pet::Pet(uint64_t guid, WDB::Structures::SummonPropertiesEntry const* properties) : Summon(guid, properties)
{
    // Override initialization from Summon class
    getThreatManager().initialize();
}

Pet::~Pet()
{
}

//////////////////////////////////////////////////////////////////////////////////////////
// Essential functions

void Pet::Update(unsigned long time_passed)
{
    Summon::Update(time_passed);

    // Update happiness, hunter pets have it up to 3.x
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && isAlive() && m_petType == PET_TYPE_HUNTER)
    {
        if (m_happinessTimer == 0)
        {
            // According to Wowpedia pet loses 50 happiness in 6 minutes so 1042 in 7.5 seconds
            int16_t happinessLoss = 1042;
            // In combat reduce burn by half (guessed)
            if (isInCombat())
                happinessLoss >>= 1;

            modPower(POWER_TYPE_HAPPINESS, -happinessLoss);
            m_happinessTimer = PET_HAPPINESS_UPDATE_TIMER;

            // Loyalty follows the happiness
            switch (getHappinessState())
            {
                case HAPPINESS_STATE_UNHAPPY:
                    modLoyalty(PET_LOYALTY_CHANGE_UNHAPPY);
                    break;
                case HAPPINESS_STATE_CONTENT:
                    modLoyalty(PET_LOYALTY_CHANGE_CONTENT);
                    break;
                case HAPPINESS_STATE_HAPPY:
                    modLoyalty(PET_LOYALTY_CHANGE_HAPPY);
                    break;
                default:
                    break;
            }
        }
        else if (!IsInBg())
        {
            // Pets won't lose happiness in battlegrounds
            if (time_passed > m_happinessTimer)
                m_happinessTimer = 0;
            else
                m_happinessTimer -= static_cast<uint16_t>(time_passed);
        }
    }
}

void Pet::PrepareForRemove()
{
    Summon::PrepareForRemove();

    auto* const plrOwner = getPlayerOwner();
    if (!m_petExpires)
    {
        // Remove dead minions from pet cache map
        if (!isAlive() && m_petType != PET_TYPE_HUNTER)
        {
            if (plrOwner != nullptr)
                plrOwner->removePetCache(m_petId);
        }
        // If pet/minion is alive and not being deleted, update and save it before removing
        else if (!m_isScheduledForDeletion)
        {
            updatePetInfo(!m_isScheduledForTemporaryUnsummon);
            // Save is not required when unsummoning temporarily
            if (plrOwner != nullptr && !m_isScheduledForTemporaryUnsummon)
                plrOwner->_savePet(nullptr, false, this);
        }
    }

    m_isScheduledForDeletion = false;
    m_isScheduledForTemporaryUnsummon = false;

    if (IsInWorld() && isActive())
        deactivate(m_WorldMap);
}

void Pet::onAttachToWorld()
{
    // Cast pet related spells
    if (auto* plrOwner = getPlayerOwner())
        plrOwner->eventSummonPet(this);

    Summon::onAttachToWorld();
}

void Pet::onPreDetachFromWorld()
{
    sEventMgr.RemoveEvents(this);

    // Temporary unsummon during a map transfer must also remove the pet from
    // the transport passenger set. Otherwise the transporter keeps a stale
    // Pet* while the owner changes maps.
    if (auto* transport = GetTransport())
        transport->RemovePassenger(this);

    if (m_unitOwner != nullptr)
        m_unitOwner->addGarbagePet(this);

    Summon::onPreDetachFromWorld();
}

void Pet::sendSpellsToController(Unit* controller, uint32_t duration)
{
    if (controller != m_unitOwner)
        return;

    // TODO: find out values for this
    const uint16_t petFlags = 0;
    const auto familyId = static_cast<uint16_t>(myFamily != nullptr ? myFamily->id : 0);

    // Action bar
    AscEmu::Packets::SmsgPetActionsArray petActions{};
    std::ranges::transform(m_actionBar, petActions.begin(), [](const auto& action) { return action.raw; });

    // Send other spells in spell book for permanent pets
    AscEmu::Packets::SmsgPetSpellsVector petSpells;
    if (!m_petExpires)
    {
        petSpells.reserve(mSpells.size());
        for (const auto& spell : mSpells)
            petSpells.emplace_back(AscEmu::Packets::packPetActionButtonData(spell.first, spell.second));
    }

    if (controller->isPlayer())
    {
        if (auto player = controller->ToPlayer())
        {
            AscEmu::Packets::SmsgPetSpells managedPacket(getGuid(), familyId, duration, getAIInterface()->getReactState(),
                m_petAction, petFlags, std::move(petActions), std::move(petSpells));
            player->getSession()->sendManagedPacket(managedPacket);
        }
    }
}

void Pet::setDeathState(DeathState s)
{
    Summon::setDeathState(s);

    if (s != JUST_DIED || m_unitOwner == nullptr)
        return;

    m_unitOwner->getSummonInterface()->notifyOnPetDeath(this);
}

//////////////////////////////////////////////////////////////////////////////////////////
// General functions

void Pet::load(CreatureProperties const* /*creatureProperties*/, Unit* /*unitOwner*/, LocationVector const& /*position*/, uint32_t /*duration*/, uint32_t /*spellId*/)
{
    // NOTE: Pet class should not call this directly, use createAsSummon instead
}

bool Pet::createAsSummon(CreatureProperties const* creatureProperties, Creature* createdFromCreature, Unit* unitOwner, LocationVector const& position, uint32_t duration, SpellInfo const* createdBySpell, uint8_t effIndex, PetTypes type)
{
    // The caller has to delete us
    if (creatureProperties == nullptr || unitOwner == nullptr || type == PET_TYPE_NONE)
        return false;

    Summon::load(creatureProperties, unitOwner, position, duration, createdBySpell != nullptr ? createdBySpell->getId() : 0);
    const auto plrOwner = getPlayerOwner();

    m_petType = type;
    m_petExpires = duration > 0;
    // Generate id only for permanent pets
    if (plrOwner != nullptr && !m_petExpires)
        m_petId = plrOwner->getFreePetNumber();

    creature_properties = creatureProperties;
    myFamily = sCreatureFamilyStore.lookupEntry(creatureProperties->Family);

    Create(m_unitOwner->GetMapId(), position.x, position.y, position.z, m_unitOwner->GetOrientation());

    const auto ownerLevel = m_unitOwner->getLevel();
    auto petLevel = ownerLevel;
    if (m_unitOwner->isPlayer() && createdFromCreature != nullptr)
    {
        petLevel = std::min(createdFromCreature->getLevel(), ownerLevel);
    }
    else if (createdBySpell != nullptr)
    {
        const auto intLevel = static_cast<int32_t>(ownerLevel) + static_cast<int32_t>(createdBySpell->getEffectMultipleValue(effIndex));
        petLevel = static_cast<uint32_t>(std::max(1, intLevel));
    }
    setLevel(petLevel);

    // Use the actual model from the tamed creature
    const auto modelId = createdFromCreature != nullptr
        ? createdFromCreature->getNativeDisplayId()
        : creatureProperties->Male_DisplayID;
    setDisplayId(modelId);
    setNativeDisplayId(modelId);
    eventModelChange();

    if (m_petType == PET_TYPE_HUNTER && m_unitOwner->isPlayer())
    {
        // Newly tamed hunter pet
        m_petName = "Pet";
        if (myFamily != nullptr)
        {
            m_petName.assign(myFamily->name);
        }
    }
    else
    {
        // Other summoned pets (warlock minions, water elemental, npc pets etc)
        _setNameForEntry(creatureProperties->Id, createdBySpell);
    }

    // Save permanent player pets (rest are updated in updatePetInfo)
    if (plrOwner != nullptr && !m_petExpires)
    {
        auto petCache = std::make_unique<PetCache>();
        petCache->number = m_petId;
        petCache->type = m_petType;
        petCache->model = getNativeDisplayId();
        // Check if player has a free slot for new pet
        const auto petSlot = plrOwner->findFreeActivePetSlot();
        if (!petSlot.has_value())
            return false;

        petCache->slot = petSlot.value();
        petCache->spellid = createdBySpell != nullptr ? createdBySpell->getId() : 0;
        petCache->alive = true;

        plrOwner->addPetCache(std::move(petCache), petCache->number);
    }

    return _preparePetForPush(nullptr);
}

bool Pet::loadFromDB(Player* owner, PetCache const* petCache)
{
    // The caller has to delete us
    if (petCache == nullptr || owner == nullptr)
        return false;

    creature_properties = sMySQLStore.getCreatureProperties(petCache->entry);
    // The caller has to delete us
    if (creature_properties == nullptr)
        return false;

    auto pos = owner->GetPosition();
    pos.x += 2.0f, pos.y += 2.0f;
    Summon::load(creature_properties, owner, pos, 0, petCache->spellid);

    myFamily = sCreatureFamilyStore.lookupEntry(creature_properties->Family);
    Create(owner->GetMapId(), pos.x, pos.y, pos.z, owner->GetOrientation());

    m_petType = static_cast<PetTypes>(petCache->type);
    m_petId = petCache->number;
    m_petName.assign(petCache->name);

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        m_talentResetTime = petCache->reset_time;
        m_talentResetCost = petCache->reset_cost;
    }

    // _preparePetForPush will validate level
    setLevel(petCache->level);

    const auto modelId = petCache->model != 0 ? petCache->model : creature_properties->Male_DisplayID;
    setDisplayId(modelId);
    setNativeDisplayId(modelId);
    eventModelChange();

    return _preparePetForPush(petCache);
}

void Pet::updatePetInfo(bool setPetOffline) const
{
    // Update only permanent pets
    if (m_petExpires)
        return;

    const auto* plrOwner = getPlayerOwner();
    if (plrOwner == nullptr)
        return;

    auto* const petCache = plrOwner->getModifiablePetCache(m_petId);
    if (petCache == nullptr)
        return;

    petCache->entry = getEntry();
    petCache->model = getNativeDisplayId();
    petCache->name.assign(m_petName);
    petCache->number = m_petId;
    petCache->xp = getPetExperience();
    petCache->level = getLevel();
    petCache->active = !setPetOffline;

    // Save actionbar
    // TODO: copied from legacy method, rewrite this later
    std::stringstream ss;
    ss.rdbuf()->str("");
    for (uint8_t i = 0; i < 10; ++i)
    {
        if (m_actionBar[i].raw != 0)
            ss << m_actionBar[i].parts.spellId << " " << m_actionBar[i].parts.state;
        else
            ss << "0 0";

        ss << ",";
    }

    petCache->actionbar = ss.str();
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        petCache->reset_cost = m_talentResetCost;
        petCache->reset_time = m_talentResetTime;
    }
    else
    {
        petCache->reset_cost = 0;
        petCache->reset_time = 0;
    }

    // only 3.x and 4.x have the talent point field, it reads 0 elsewhere
    petCache->talentpoints = getPetTalentPoints();
    petCache->petstate = getAIInterface()->getReactState();
    petCache->loyalty = usesTrainingPoints() ? getPetLoyalty() : PET_LOYALTY_REBELLIOUS;
    petCache->loyalty_points = m_loyaltyPoints;
    petCache->alive = isAlive();
    petCache->current_power = getPower(getPowerType());
    petCache->current_hp = getHealth();
    petCache->current_happiness = WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) ? 0 : getPower(POWER_TYPE_HAPPINESS);

    // 1.x keeps the pet flags in the unit flags
    if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
        petCache->renamable = hasUnitFlags(UNIT_FLAG_PET_CAN_BE_RENAMED);
    else
        petCache->renamable = getPetFlags() & PET_FLAG_CAN_BE_RENAMED ? true : false;
}

void Pet::abandonPet()
{
    // Find pet cache from player and delete it
    auto* const plrOwner = getPlayerOwner();
    if (plrOwner != nullptr && !m_petExpires)
        plrOwner->removePetCache(m_petId);

    m_isScheduledForDeletion = true;
    unSummon();
}

void Pet::unSummonTemporarily()
{
    m_isScheduledForTemporaryUnsummon = true;
    unSummon();
}

void Pet::unSummon()
{
    if (m_petType != PET_TYPE_HUNTER)
    {
        // Summons and minions should always be deleted on unsummon
        // unless they are just temporarily unsummoned
        if (!m_isScheduledForDeletion && !m_isScheduledForTemporaryUnsummon)
        {
            abandonPet();
            return;
        }
    }

    if (auto* const plrOwner = getPlayerOwner())
    {
        plrOwner->addGroupUpdateFlag(GROUP_UPDATE_PET);

        // Avoid double aura remove if unsummoned on death
        if (isAlive())
            plrOwner->removePetAuraSpells();

        if (plrOwner->getBattleground() != nullptr)
        {
            // If owner is in battleground, save pet id or spell so it will be spawned on resurrect
            // Do not reset on temporary pet so previous permanent pet can be summoned
            if (!m_petExpires)
            {
                if (m_petType == PET_TYPE_HUNTER)
                    plrOwner->setLastBattlegroundPetId(m_petId);
                else
                    plrOwner->setLastBattlegroundPetSpell(getCreatedBySpellId());
            }
        }
    }

    Summon::unSummon();
}

uint8_t Pet::getPetId() const
{
    return m_petId;
}

void Pet::rename(utf8_string const& newName)
{
    m_petName.assign(newName);
    updatePetInfo(false);

    // Update timestamp to force a re-query
    setPetNameTimestamp(static_cast<uint32_t>(UNIXTIME));

    // Save summoned pet's new name to db (.pet renamepet)
    if (m_petType == PET_TYPE_SUMMON && !m_petExpires && m_unitOwner != nullptr)
    {
        CharacterDatabase.execute("UPDATE `playersummons` SET `name`='%s' WHERE `ownerguid`=%u AND `entry`=%u",
            m_petName.data(), m_unitOwner->getGuidLow(), getEntry());
    }

    if (auto* const plrOwner = getPlayerOwner())
        plrOwner->addGroupUpdateFlag(GROUP_UPDATE_FLAG_PET_NAME);
}

utf8_string const& Pet::getName() const
{
    return m_petName;
}

bool Pet::isHunterPet() const
{
    return m_petType == PET_TYPE_HUNTER;
}

void Pet::giveXp(uint32_t xp)
{
    if (!m_unitOwner->isPlayer())
        return;

    auto newXP = xp + getPetExperience();
    auto nextLevelXp = getPetNextLevelExperience();
    auto petLevel = getLevel();

    // Check if pet levels up
    auto levelUp = false;
    while (newXP >= nextLevelXp && newXP > 0)
    {
        // Check owner's level
        if (m_unitOwner->getLevel() <= petLevel)
        {
            // Pet is at the same level as owner, do not level up
            newXP = nextLevelXp - 1;
            break;
        }

        levelUp = true;
        ++petLevel;

        newXP -= nextLevelXp;
        nextLevelXp = getNextLevelXp(petLevel);
        setPetNextLevelExperience(nextLevelXp);
    }

    if (levelUp)
    {
        setLevel(petLevel);
        setPetTalentPoints(getTotalTalentPoints() - getSpentTalentPoints());
        applyStatsForLevel();
        updateSpellList();
        SendTalentsToOwner();
    }

    setPetExperience(newXP);
}

bool Pet::canGainXp() const
{
    // Only hunter pets which are below owner level can gain experience
    if (m_petType != PET_TYPE_HUNTER || m_unitOwner == nullptr || getLevel() >= m_unitOwner->getLevel())
        return false;

    return true;
}

uint32_t Pet::getNextLevelXp(uint32_t level) const
{
    const auto nextLevelXP = sMySQLStore.getPlayerXPForLevel(level);
    // Pets need only 25% of XP to level up compared to players
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return static_cast<uint32_t>(std::round(nextLevelXP * 0.25f));

    // Pets need only 5% of XP to level up compared to players
    return static_cast<uint32_t>(std::round(nextLevelXP * 0.05f));
}

void Pet::applyStatsForLevel()
{
    if (m_petType == PET_TYPE_HUNTER)
        ApplyPetLevelAbilities();
    else
        ApplySummonLevelAbilities();

    // Apply scale for this hunter pet family
    // Size scaling is affected by level of the pet
    if (m_petType == PET_TYPE_HUNTER && m_unitOwner->isPlayer() && myFamily != nullptr && myFamily->minSize > 0.0f)
    {
        float_t scaleValue = 0.0f;
        const auto petLevel = getLevel();
        if (petLevel >= myFamily->maxLevel)
        {
            scaleValue = myFamily->maxSize;
        }
        else if (petLevel < myFamily->minLevel)
        {
            scaleValue = myFamily->minSize;
        }
        else
        {
            const float_t levelDiff = static_cast<float_t>(petLevel - myFamily->minLevel) / myFamily->maxLevel;
            const auto scaleDiff = static_cast<float_t>(myFamily->maxSize - myFamily->minSize);
            scaleValue = scaleDiff * levelDiff + myFamily->minSize;
        }

        setScale(scaleValue);
    }
    else
    {
        setScale(1.0f);
    }

    updateTrainingPoints();

    setFullHealth();
    setPower(POWER_TYPE_MANA, getMaxPower(POWER_TYPE_MANA));
    setPower(POWER_TYPE_FOCUS, getMaxPower(POWER_TYPE_FOCUS));
}

void Pet::setPetAction(PetCommands action)
{
    m_petAction = action;
}

PetCommands Pet::getPetAction() const
{
    return m_petAction;
}

HappinessStates Pet::getHappinessState() const
{
    const auto happinessPoints = getPower(POWER_TYPE_HAPPINESS);
    if (happinessPoints < PET_HAPPINESS_UPDATE_VALUE)
        return HAPPINESS_STATE_UNHAPPY;

    if (happinessPoints >= (PET_HAPPINESS_UPDATE_VALUE * 2))
        return HAPPINESS_STATE_HAPPY;

    return HAPPINESS_STATE_CONTENT;
}

float_t Pet::getHappinessDamageMod() const
{
    return 0.25f * static_cast<float_t>(getHappinessState()) + 0.5f;
}

uint8_t Pet::getPetDiet() const
{
    return m_petDiet;
}

bool Pet::usesTrainingPoints() const
{
    return m_petType == PET_TYPE_HUNTER && !WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK);
}

uint32_t Pet::getTotalTrainingPoints() const
{
    const uint8_t loyalty = getPetLoyalty();
    return usesTrainingPoints() && loyalty > PET_LOYALTY_REBELLIOUS ? getLevel() * (loyalty - PET_LOYALTY_REBELLIOUS) : 0;
}

uint32_t Pet::getSpentTrainingPoints() const
{
    // Only the highest rank of an ability is known and its cost includes the lower ranks
    uint32_t spent = 0;
    for (const auto spellId : mSpells | std::views::keys)
        spent += sSpellMgr.getPetTrainingCost(spellId);

    return spent;
}

void Pet::updateTrainingPoints()
{
    if (usesTrainingPoints())
        setTrainingPoints(static_cast<uint16_t>(getTotalTrainingPoints()), static_cast<uint16_t>(getSpentTrainingPoints()));
}

void Pet::modLoyalty(int32_t amount)
{
    if (!usesTrainingPoints() || m_petExpires)
        return;

    m_loyaltyPoints += amount;

    const uint8_t loyalty = getPetLoyalty();
    if (m_loyaltyPoints >= PET_LOYALTY_LEVEL_UP * loyalty)
    {
        if (loyalty < PET_LOYALTY_BEST_FRIEND)
            _setLoyaltyLevel(loyalty + 1);
        else
            m_loyaltyPoints = PET_LOYALTY_LEVEL_UP * loyalty;
    }
    else if (m_loyaltyPoints <= -(PET_LOYALTY_LEVEL_DOWN + PET_LOYALTY_LEVEL_DOWN_PER_LEVEL * (loyalty - PET_LOYALTY_REBELLIOUS)))
    {
        if (loyalty > PET_LOYALTY_REBELLIOUS)
        {
            _setLoyaltyLevel(loyalty - 1);
            return;
        }

        // A rebellious pet that stays unhappy runs away
        if (auto* const plrOwner = getPlayerOwner())
        {
            AscEmu::Packets::SmsgPetBroken managedPacket;
            plrOwner->getSession()->sendManagedPacket(managedPacket);
        }
        abandonPet();
    }
}

void Pet::_setLoyaltyLevel(uint8_t level)
{
    m_loyaltyPoints = 0;
    setPetLoyalty(level);
    updateTrainingPoints();
}

void Pet::teachAbilityToOwner(SpellInfo const* spellInfo)
{
    auto* const plrOwner = getPlayerOwner();
    if (plrOwner == nullptr || !usesTrainingPoints() || !hasSpell(spellInfo->getId()) || !plrOwner->hasSkillLine(SKILL_BEAST_TRAINING))
        return;

    for (const auto& [_, skillEntry] : sSpellMgr.getSkillEntryRangeForSkill(SKILL_BEAST_TRAINING))
    {
        const auto* const teachingSpell = sSpellMgr.getSpellInfo(skillEntry->spell);
        if (teachingSpell == nullptr || teachingSpell->getEffect(0) != SPELL_EFFECT_LEARN_SPELL || teachingSpell->getEffectTriggerSpell(0) != spellInfo->getId())
            continue;

        if (!plrOwner->hasSpell(teachingSpell->getId()) && Util::checkChance(PET_ABILITY_LEARN_CHANCE))
            plrOwner->addSpell(teachingSpell->getId());

        return;
    }
}

bool Pet::_preparePetForPush(PetCache const* petCache)
{
    const auto isNewSummon = petCache == nullptr;
    setEntry(creature_properties->Id);
    setPhase(PHASE_SET, m_unitOwner->GetPhase());

    // Validate pet level if owner is player
    if (m_unitOwner->isPlayer())
    {
        const auto ownerLevel = m_unitOwner->getLevel();
        // Pet level should never be higher
        auto petLevel = std::min(getLevel(), ownerLevel);
        if (WoW::isServerExpansion(WoW::Expansion::_WotLK))
        {
            // Hunter pets should be max 5 levels below owner in wotlk
            if (m_petType == PET_TYPE_HUNTER)
                petLevel = ownerLevel > 5 && petLevel < (ownerLevel - 5) ? ownerLevel - 5 : petLevel;
        }
        else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        {
            // todo: confirm this
            petLevel = ownerLevel;
        }
        setLevel(petLevel);
    }

    if (m_petType == PET_TYPE_HUNTER)
    {
        setClass(WARRIOR);
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        {
            setMaxPower(POWER_TYPE_HAPPINESS, 1000000);
            setPower(POWER_TYPE_HAPPINESS, PET_HAPPINESS_UPDATE_VALUE / 2);
        }
        setMaxPower(POWER_TYPE_FOCUS, 100);
        setPower(POWER_TYPE_FOCUS, 100);
        setPowerType(POWER_TYPE_FOCUS);

        setPetExperience(isNewSummon ? 0 : petCache->xp);
        setPetNextLevelExperience(getNextLevelXp(getLevel()));

        // Since TBC all hunter pets have same base attack speed
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        {
            setBaseAttackTime(MELEE, 2000);
            setBaseAttackTime(OFFHAND, 2000);
            setBaseAttackTime(RANGED, 2000);
        }
    }
    else
    {
        setClass(MAGE);
        setPowerType(POWER_TYPE_MANA);

        // todo: should warlock minions also use properties?
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        {
            setBaseAttackTime(MELEE, creature_properties->AttackTime);
            setBaseAttackTime(OFFHAND, creature_properties->AttackTime);
            setBaseAttackTime(RANGED, creature_properties->RangedAttackTime);
        }
    }

    if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
    {
        setBaseAttackTime(MELEE, creature_properties->AttackTime);
        setBaseAttackTime(OFFHAND, creature_properties->AttackTime);
        setBaseAttackTime(RANGED, creature_properties->RangedAttackTime);
    }

    setAttackPower(0);
    setAttackPowerMods(0);
    setModCastSpeed(1.0f);
    setBoundingRadius(creature_properties->BoundingRadius);
    setCombatReach(creature_properties->CombatReach);
    setSheathType(SHEATH_STATE_MELEE);

    // Set base damage values
    for (uint8_t i = 0; i < 2; ++i)
    {
        m_baseDamage[i] = 0;
        m_baseOffhandDamage[i] = 0;
        m_baseRangedDamage[i] = 0;
    }

    applyStatsForLevel();
    resetCurrentSpeeds();

    if (!isNewSummon)
    {
        setHealth(petCache->current_hp);
        setPower(getPowerType(), petCache->current_power);

        if (m_petType == PET_TYPE_HUNTER)
        {
            if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
                setPower(POWER_TYPE_HAPPINESS, petCache->current_happiness);

            setPetTalentPoints(static_cast<uint8_t>(petCache->talentpoints));

            if (usesTrainingPoints())
            {
                m_loyaltyPoints = petCache->loyalty_points;
                setPetLoyalty(std::clamp(petCache->loyalty, PET_LOYALTY_REBELLIOUS, PET_LOYALTY_BEST_FRIEND));
            }

            if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
            {
                if (!petCache->renamable)
                    addUnitFlags(UNIT_FLAG_PET_CAN_BE_ABANDONED);
                else
                    addUnitFlags(UNIT_FLAG_PET_CAN_BE_ABANDONED | UNIT_FLAG_PET_CAN_BE_RENAMED);
            }
            else
            {
                if (!petCache->renamable)
                    setPetFlags(PET_FLAG_CAN_BE_ABANDONED);
                else
                    setPetFlags(PET_FLAG_CAN_BE_ABANDONED | PET_FLAG_CAN_BE_RENAMED);
            }
        }
    }
    else if (isNewSummon && m_petType == PET_TYPE_HUNTER && m_unitOwner->isPlayer())
    {
        setPetTalentPoints(getTotalTalentPoints());

        if (usesTrainingPoints())
            setPetLoyalty(PET_LOYALTY_REBELLIOUS);

        if (WoW::isServerExpansion(WoW::Expansion::_Vanilla))
            addUnitFlags(UNIT_FLAG_PET_CAN_BE_ABANDONED | UNIT_FLAG_PET_CAN_BE_RENAMED);
        else
            setPetFlags(PET_FLAG_CAN_BE_ABANDONED | PET_FLAG_CAN_BE_RENAMED);
    }

    // loadFromDB() (called by Player::spawnPet()) now always revives the Pet if it was dead.
    if (petCache != nullptr && !petCache->alive)
    {
        //\note remove all dynamic flags
        setDynamicFlags(0);
        setHealth(getMaxHealth()); // this is modified (if required) in Spell::SpellEffectSummonDeadPet()
        setDeathState(ALIVE);
    }

    getAIInterface()->Init(this, m_unitOwner);
    getAIInterface()->setPetOwner(m_unitOwner);
    getAIInterface()->handleEvent(EVENT_FOLLOWOWNER, this, 0);
    if (!m_unitOwner->isPlayer())
        getAIInterface()->setReactState(REACT_AGGRESSIVE);
    else if (!isNewSummon)
        getAIInterface()->setReactState(static_cast<ReactStates>(petCache->petstate));
    else
        getAIInterface()->setReactState(REACT_DEFENSIVE);

    if (isPermanentSummon())
    {
        // Enable pet details tab only for hunter pets and permanent warlock minions and dk ghouls
        if (m_petType == PET_TYPE_HUNTER || creature_properties->Type == UNIT_TYPE_DEMON || creature_properties->Type == UNIT_TYPE_UNDEAD)
            setPetNumber(GetUIdFromGUID());
    }

    setPetNameTimestamp(static_cast<uint32_t>(UNIXTIME));
    _setPetDiet();
    setServersideFaction();

    if (m_petType == PET_TYPE_HUNTER)
    {
        // Dead hunter pets despawn when corpse is removed
        m_despawnType = DEAD_DESPAWN;
    }
    else if (!m_petExpires)
    {
        // Most permanent summoned pets should despawn 10 seconds from death
        switch (getEntry())
        {
            case PET_WATER_ELEMENTAL:
            case PET_WATER_ELEMENTAL_NEW:
            case PET_GHOUL:
                setNewLifeTime(SUMMON_CORPSE_DESPAWN_DEFAULT_TIMER);
                break;
            default:
                setNewLifeTime(SUMMON_CORPSE_DESPAWN_EXTENDED_TIMER);
                break;
        }
        m_despawnType = CORPSE_TIMED_DESPAWN;
    }
    else
    {
        // Temporary summoned pets despawn on death or when expired
        m_despawnType = TIMED_OR_CORPSE_DESPAWN;
    }

    // Load hunter pet spells from database
    // Summon spells are loaded in updateSpellList
    if (!isNewSummon && m_petType == PET_TYPE_HUNTER)
    {
        auto query = CharacterDatabase.query("SELECT * FROM playerpetspells WHERE ownerguid = %u AND petnumber = %u", m_unitOwner->getGuidLow(), m_petId);
        if (query != nullptr)
        {
            do
            {
                auto* field = query->fetch();
                _addSpell(sSpellMgr.getSpellInfo(field[2].asUint32()), false, field[3].asUint8());
            } while (query->nextRow());
        }
    }

    switch (getEntry())
    {
        case PET_WATER_ELEMENTAL:
        case PET_WATER_ELEMENTAL_NEW:
        {
            // Water elemental inherits 33% of master's frost spell power
            // TODO: should be updated when owner's spell power changes
            const float_t spellBonus = m_unitOwner->GetDamageDoneMod(SCHOOL_FROST) * 0.33f;
            ModDamageDone[SCHOOL_FROST] += static_cast<int32_t>(spellBonus);
        } break;
        case PET_IMP:
        {
            getAIInterface()->setMeleeDisabled(true);
        } break;
        case PET_FELGUARD:
        {
            setVirtualItemSlotOrDisplayId(MELEE, 12784);
        } break;
        default:
            break;
    }

    updateSpellList(true, isNewSummon);
    updateTrainingPoints();

    // Set actionbars before push
    auto* const plrOwner = getPlayerOwner();
    if (plrOwner != nullptr)
    {
        // Setup action bars
        if (isNewSummon || petCache->actionbar.size() < 2)
        {
            _setDefaultActionBar();
        }
        else
        {
            // TODO: copied from legacy function, rewrite this -Appled
            {
                auto* ab = strdup(petCache->actionbar.c_str());
                auto* p = strchr(ab, ',');
                auto* q = ab;
                uint32_t spellId = 0;
                uint32_t spellState = 0;

                uint8_t i = 0;
                while (p && i < 10)
                {
                    *p = 0;

                    if (sscanf(q, "%u %u", &spellId, &spellState) != 2)
                        break;

                    m_actionBar[i] = PetActionButtonData{ .parts {.spellId = spellId, .state = spellState } };
                    // SetSpellState(sSpellMgr.getSpellInfo(spellid), spstate);
                    if (!(m_actionBar[i].parts.state & PET_SPELL_STATE_NOT_SPELL) && spellId != 0)
                    {
                        mSpells[spellId] = static_cast<uint8_t>(spellState);

                        // Hackfix to fix minion autocast spells on resummon
                        // until their spells are properly saved -Appled
                        if (m_petType == PET_TYPE_SUMMON && spellState == PET_SPELL_STATE_AUTOCAST)
                            _createAISpell(sSpellMgr.getSpellInfo(spellId));
                    }

                    ++i;
                    q = p + 1;
                    p = strchr(q, ',');
                }
                free(ab);
            }
        }
    }

    if (m_unitOwner->getWorldMap())
    {
        m_unitOwner->getWorldMap()->getObjectFactory().attachToWorld(this);
    }

    if (!IsInWorld())
    {
        sLogger.failure("Pet::_preparePetForPush : Pet was pushed to world but it is not in world, aborting");
        return false;
    }

    // Cast passive spells
    for (const auto& [spellId, spellState] : mSpells)
    {
        const auto spellInfo = sSpellMgr.getSpellInfo(spellId);
        if (spellInfo->isPassive())
        {
            castSpell(getGuid(), spellInfo, true);
            continue;
        }
    }

    if (plrOwner != nullptr)
    {
        plrOwner->castPetAuraSpells();

        // SendSpellsToOwner();
        // Send pet talents
        if (m_petType == PET_TYPE_HUNTER)
            SendTalentsToOwner();

        // Update player pet data for permanent pets
        if (!m_petExpires)
            updatePetInfo(false);

        plrOwner->addGroupUpdateFlag(GROUP_UPDATE_PET);
    }

    return true;
}

void Pet::_setNameForEntry(uint32_t entry, SpellInfo const* createdBySpell)
{
    const auto isCreatedBySummonPetSpell = createdBySpell != nullptr && (createdBySpell->hasEffect(SPELL_EFFECT_SUMMON_PET) || createdBySpell->hasEffect(SPELL_EFFECT_TAMECREATURE));
    if (!m_unitOwner->isPlayer() || !isCreatedBySummonPetSpell)
    {
        // TODO: fix localization for cata+
        // Pets that are owned by creatures or are not from summon pet spell should use default name
        const auto localizedCreature = WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) ? nullptr : sMySQLStore.getLocalizedCreature(creature_properties->Id, sWorld.getDbcLocaleLanguageId());
        if (localizedCreature != nullptr)
            m_petName.assign(localizedCreature->name);
        else
            m_petName.assign(creature_properties->Name);

        return;
    }

    switch (entry)
    {
        case PET_IMP:
        case PET_VOIDWALKER:
        case PET_SUCCUBUS:
        case PET_FELHUNTER:
        case PET_FELGUARD:
        {
            auto result = CharacterDatabase.query("SELECT `name` FROM `playersummons` WHERE `ownerguid`=%u AND `entry`=%d", m_unitOwner->getGuidLow(), entry);
            if (result != nullptr)
            {
                m_petName.assign(result->fetch()->asCString());
            }
            else
            {
                // Pet name is not found, generate new name and save it
                m_petName.assign(generateName());
                CharacterDatabase.execute("INSERT INTO playersummons VALUES(%u, %u, '%s')", m_unitOwner->getGuidLow(), entry, m_petName.data());
            }
        } break;
        case PET_GHOUL:
        {
            // TODO: fix localization for cata+
            // TODO: name should be randomized but name gen data not in dbcs?
            // Use creature name for now
            const auto localizedGhoul = WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) ? nullptr : sMySQLStore.getLocalizedCreature(creature_properties->Id, sWorld.getDbcLocaleLanguageId());
            if (localizedGhoul != nullptr)
                m_petName.assign(localizedGhoul->name);
            else
                m_petName.assign(creature_properties->Name);
        } break;
        default:
        {
            m_petName.assign(generateName());
        } break;
    }
}

void Pet::_setPetDiet()
{
    m_petDiet = myFamily != nullptr ? static_cast<uint8_t>(myFamily->petDietFlags) : 0;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Spells

PetSpellMap const& Pet::getSpellMap() const
{
    return mSpells;
}

bool Pet::hasSpell(uint32_t spellId) const
{
    return mSpells.find(spellId) != mSpells.cend();
}

void Pet::addSpell(SpellInfo const* spellInfo, bool silently/* = false*/)
{
    // A newly learned, non-passive pet spell defaults to autocast enabled (real Blizzard behavior -
    // Pet::addSpell only leaves a spell on manual-cast when the caller explicitly says so, e.g. the
    // player toggling it off later via the pet action bar). _addSpell already downgrades this to
    // PET_SPELL_STATE_PASSIVE for passive spells regardless of what's passed here.
    _addSpell(spellInfo, silently, PET_SPELL_STATE_AUTOCAST);
}

bool Pet::removeSpell(uint32_t spellId, bool silently/* = false*/)
{
    const auto [removed, _] = _removeSpell(spellId, silently);
    return removed;
}

SpellCastResult Pet::canLearnSpell(SpellInfo const* spellInfo) const
{
    // Check level
    if (getLevel() < spellInfo->getSpellLevel())
        return SPELL_FAILED_LEVEL_REQUIREMENT;

    if (!usesTrainingPoints())
        return SPELL_CAST_SUCCESS;

    // The ability must belong to the family of the pet or to all pets
    const auto isFamilySkill = [this](const auto& entry) { return myFamily != nullptr && (entry.second->skilline == myFamily->skillLine || entry.second->skilline == myFamily->tameable); };
    if (std::ranges::none_of(sSpellMgr.getSkillEntryRangeForSpell(spellInfo->getId()), isFamilySkill))
        return SPELL_FAILED_BAD_TARGETS;

    // A rank replaces the lower one, which gives its points back
    uint32_t replacedSpell = 0;
    for (const auto spellId : mSpells | std::views::keys)
    {
        if (spellId == spellInfo->getId())
            return SPELL_FAILED_SPELL_LEARNED;

        const auto* const knownSpell = sSpellMgr.getSpellInfo(spellId);
        if (knownSpell == nullptr || !spellInfo->hasSpellRanks() || !knownSpell->hasSpellRanks() || spellInfo->getRankInfo()->getFirstSpell() != knownSpell->getRankInfo()->getFirstSpell())
            continue;

        if (knownSpell->getRankInfo()->getRank() > spellInfo->getRankInfo()->getRank())
            return SPELL_FAILED_SPELL_LEARNED;

        replacedSpell = spellId;
    }

    if (replacedSpell == 0 && !spellInfo->isPassive()
        && std::ranges::count_if(mSpells, [](const auto& spell) { return spell.second != PET_SPELL_STATE_PASSIVE; }) >= PET_MAX_ACTIVE_ABILITIES)
        return SPELL_FAILED_TOO_MANY_SKILLS;

    const uint32_t cost = sSpellMgr.getPetTrainingCost(spellInfo->getId());
    const uint32_t refund = replacedSpell != 0 ? sSpellMgr.getPetTrainingCost(replacedSpell) : 0;
    if (cost > refund && getSpentTrainingPoints() - refund + cost > getTotalTrainingPoints())
        return SPELL_FAILED_TRAINING_POINTS;

    return SPELL_CAST_SUCCESS;
}

void Pet::updateSpellList(bool onSummon/* = false*/, bool isNewlyTamed/* = false*/)
{
    if (usesTrainingPoints() && !isNewlyTamed)
        return;

    if (creature_properties->spelldataid != 0)
    {
        if (const auto spellData = sCreatureSpellDataStore.lookupEntry(creature_properties->spelldataid))
        {
            for (const auto& spellId : spellData->spells)
            {
                if (spellId == 0)
                    continue;
                addSpell(sSpellMgr.getSpellInfo(spellId), onSummon);
            }
        }
    }

    // Get first 4 AI spells from properties
    for (uint8_t i = 0; i < 4; ++i)
    {
        if (const auto spellId = creature_properties->AISpells[i])
            addSpell(sSpellMgr.getSpellInfo(spellId), onSummon);
    }

    // Get summon/minion spells from owner
    if (creature_properties->Family == 0 && m_petType == PET_TYPE_SUMMON)
    {
        if (auto* const plrOwner = getPlayerOwner())
        {
            if (const auto* summonSpells = plrOwner->getSummonSpells(getEntry()))
            {
                for (const auto& spellId : *summonSpells)
                    addSpell(sSpellMgr.getSpellInfo(spellId), onSummon);
            }
        }
        return;
    }

    // Helper lambda function
    const auto learnNewSkillSpells = [this, onSummon](uint32_t skillLine) -> void
    {
        if (skillLine == 0)
            return;

        const auto skillRange = sSpellMgr.getSkillEntryRangeForSkill(static_cast<uint16_t>(skillLine));
        for (const auto& [_, skillEntry] : skillRange)
        {
            // Add new "automatic-acquired" spells
            if (skillEntry->acquireMethod != 2)
                continue;

            const auto spellInfo = sSpellMgr.getSpellInfo(skillEntry->spell);
            if (spellInfo == nullptr || spellInfo->getBaseLevel() > getLevel())
                continue;

            addSpell(spellInfo, onSummon);
        }
    };

    // Get creature family spells
    if (myFamily != nullptr)
    {
        learnNewSkillSpells(myFamily->skillLine);
        learnNewSkillSpells(myFamily->tameable);
    }
}

uint8_t Pet::getSpellState(uint32_t spellId) const
{
    const auto itr = mSpells.find(spellId);
    return itr != mSpells.cend() ? itr->second : PET_SPELL_STATE_DEFAULT;
}

void Pet::setSpellState(uint32_t spellId, uint8_t state, std::optional<uint32_t> actionSlotId/* = std::nullopt*/)
{
    auto itr = mSpells.find(spellId);
    if (itr == mSpells.cend())
        return;

    const auto oldState = itr->second;
    itr->second = state;

    // Update actionbar data as well
    if (actionSlotId.has_value())
    {
        if (actionSlotId.value() < PET_MAX_ACTION_BAR_SLOT)
            m_actionBar[actionSlotId.value()] = PetActionButtonData{ .parts {.spellId = spellId, .state = state } };
    }
    else
    {
        for (auto& button : m_actionBar)
        {
            if (button.parts.spellId == spellId)
                button.parts.state = state;
        }
    }

    if (oldState == PET_SPELL_STATE_AUTOCAST && state != PET_SPELL_STATE_AUTOCAST)
        _removeAISpell(spellId);
    else if (oldState != PET_SPELL_STATE_AUTOCAST && state == PET_SPELL_STATE_AUTOCAST)
        _createAISpell(sSpellMgr.getSpellInfo(spellId));
}

void Pet::setActionBarSlot(uint8_t slot, uint32_t spellId, uint8_t state)
{
    if (slot >= PET_MAX_ACTION_BAR_SLOT)
        return;

    m_actionBar[slot] = PetActionButtonData{ .parts {.spellId = spellId, .state = state } };
}

uint8_t Pet::getTotalTalentPoints() const
{
    const auto level = getLevel();
    // Pet gains first point at level 20 and then every 4 levels
    return level >= 20 ? static_cast<uint8_t>(level - 16) >> 2 : 0;
}

uint8_t Pet::getSpentTalentPoints() const
{
    return getTotalTalentPoints() - getPetTalentPoints();
}

uint32_t Pet::getUntrainCost()
{
    // Get days since last reset
    const auto daysSince = static_cast<uint32_t>(UNIXTIME - m_talentResetTime) / (60 * 60 * 24);

    // Talent or beast training reset goes from 10 silver, then 50 silver, then 1 gold
    // After than increasing by 1 gold and capping at 10 gold
    // Also after 1 days since last reset the cost is resetted to 10 silver
    if (m_talentResetCost < 1000 || daysSince > 0)
        m_talentResetCost = 1000;
    else if (m_talentResetCost < 5000)
        m_talentResetCost = 5000;
    else if (m_talentResetCost < 10000)
        m_talentResetCost = 10000;
    else
        m_talentResetCost = (m_talentResetCost + 10000) > 100000 ? 100000 : m_talentResetCost + 10000;

    return m_talentResetCost;
}

void Pet::_addSpell(SpellInfo const* spellInfo, [[maybe_unused]] bool silently, uint8_t spellState)
{
    if (spellInfo == nullptr)
        return;

    if (sSpellMgr.isSpellDisabled(spellInfo->getId()))
        return;

    // Check if pet already knows this spell
    if (hasSpell(spellInfo->getId()))
        return;

    uint32_t supercededSpellId = 0;
    if (spellInfo->hasSpellRanks())
    {
        // Check if pet already knows a higher rank of this spell
        const auto* higherRankInfo = spellInfo->getRankInfo()->getLastSpell();
        do
        {
            // If pet can know only one rank of this spell rank chain, try find an existing higher rank
            // Possible lower ranks are removed when a higher rank is added to spell map
            if (hasSpell(higherRankInfo->getId()))
                return;

            if (higherRankInfo->getId() == spellInfo->getId())
                break;

            higherRankInfo = higherRankInfo->getRankInfo()->getPreviousSpell();
        } while (higherRankInfo != nullptr);

        // Pets can have only a single rank known from spell rank chain, remove all previous ranks
        // TODO: confirm if true for all pets and spells
        const auto* previousRank = spellInfo->getRankInfo()->getPreviousSpell();
        const auto sendRemovePacket = !spellInfo->isTalent();
        while (previousRank != nullptr)
        {
            const auto [removedSpell, tmpSpellState] = _removeSpell(previousRank->getId(), sendRemovePacket, true);
            if (removedSpell)
            {
                if (!spellInfo->isTalent())
                {
                    supercededSpellId = previousRank->getId();
                    spellState = tmpSpellState;
                }
                break;
            }

            previousRank = previousRank->getRankInfo()->getPreviousSpell();
        }
    }

    if (spellInfo->isPassive())
        spellState = PET_SPELL_STATE_PASSIVE;
    // SpellDefines.hpp already carries this exact bit under the
    // name ATTRIBUTESEX_REMAIN_OOC (used elsewhere only for an unrelated cooldown check), so reuse
    // it here instead of introducing a duplicate flag for the same underlying attribute.
    else if (spellState == PET_SPELL_STATE_AUTOCAST && (spellInfo->getAttributesEx() & ATTRIBUTESEX_REMAIN_OOC))
        spellState = PET_SPELL_STATE_DEFAULT;

    mSpells.try_emplace(spellInfo->getId(), spellState);
    updateTrainingPoints();

    if (spellState == PET_SPELL_STATE_AUTOCAST)
        _createAISpell(spellInfo);

    // Update action bar
    if (!spellInfo->isPassive())
    {
        if (supercededSpellId != 0)
        {
            for (auto& button : m_actionBar)
            {
                if (button.parts.spellId == supercededSpellId)
                    button = PetActionButtonData{ .parts{.spellId = spellInfo->getId(), .state = spellState} };
            }
        }
        else
        {
            // Try find an empty slot
            for (auto& button : m_actionBar)
            {
                if (button.raw == 0)
                {
                    button = PetActionButtonData{ .parts{.spellId = spellInfo->getId(), .state = spellState} };
                    break;
                }
            }
        }
    }

    if (!IsInWorld())
        return;

    if (!silently && !(spellInfo->getAttributes() & ATTRIBUTES_NO_CAST))
    {
        if (auto* const plrOwner = getPlayerOwner())
        {
            AscEmu::Packets::SmsgPetLearnedSpell managedPacket(spellInfo->getId());
            plrOwner->getSession()->sendManagedPacket(managedPacket);
        }
    }

    // Cast talents and auto castable spells with learn spell effect
    if ((spellInfo->isTalent() || spellInfo->getAttributesEx() & ATTRIBUTESEX_AUTOCASTED_AT_SPELL_LEARN) && spellInfo->hasEffect(SPELL_EFFECT_LEARN_SPELL))
        castSpell(getGuid(), spellInfo, true);
    // Cast passive spells
    else if (spellInfo->isPassive())
        castSpell(getGuid(), spellInfo, true);

    sendSpellsToController(m_unitOwner, m_duration);
}

std::tuple<bool, uint8_t> Pet::_removeSpell(uint32_t spellId, [[maybe_unused]]bool silently/* = false*/, bool removingPreviousRanks/* = false*/)
{
    const auto itr = std::as_const(mSpells).find(spellId);
    if (itr == mSpells.cend())
        return { false, PET_SPELL_STATE_DEFAULT };

    const auto spellState = itr->second;

    mSpells.erase(itr);
    updateTrainingPoints();
    removeAllAurasById(spellId, getGuid());

    const auto* const spellInfo = sSpellMgr.getSpellInfo(spellId);
    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        switch (spellInfo->getEffect(i))
        {
            case SPELL_EFFECT_LEARN_SPELL:
                // If spell teaches another spell, remove it recursively as well
                if (const auto taughtSpellId = spellInfo->getEffectTriggerSpell(i))
                    removeSpell(taughtSpellId);
                break;
            case SPELL_EFFECT_TRIGGER_SPELL:
                if (const auto triggerSpellId = spellInfo->getEffectTriggerSpell(i))
                    removeAllAurasById(triggerSpellId, getGuid());
                break;
            default:
                break;
        }
    }

    if (!silently)
    {
        if (auto* const plrOwner = getPlayerOwner())
        {
            if (plrOwner->IsInWorld())
            {
                AscEmu::Packets::SmsgPetUnlearnedSpell managedPacket(spellId);
                plrOwner->getSession()->sendManagedPacket(managedPacket);
            }
        }
    }

    if (!removingPreviousRanks)
    {
        // Remove spell from action bar as well
        for (auto& button : m_actionBar)
        {
            if (button.parts.spellId == spellId)
                button.raw = 0;
        }
    }

    // Remove AI spell
    _removeAISpell(spellId);

    return { true, spellState };
}

CreatureAISpells* Pet::_createAISpell(SpellInfo const* spellInfo)
{
    if (spellInfo == nullptr)
        return nullptr;

    uint8_t targetType = TARGET_SELF;
    std::function<Unit* ()> targetFunc = nullptr;

    // Set AI target by spell target mask
    const auto spellTargetMask = spellInfo->getRequiredTargetMask(true);
    if (spellTargetMask & SPELL_TARGET_AREA_SELF)
    {
        targetType = TARGET_SOURCE;
    }
    else if (spellTargetMask & SPELL_TARGET_AREA)
    {
        targetType = TARGET_DESTINATION;
    }
    else if (spellTargetMask & SPELL_TARGET_OBJECT_PETOWNER)
    {
        targetType = TARGET_FUNCTION;
        targetFunc = [this]() { return getUnitOwner(); };
    }
    else if (spellTargetMask & SPELL_TARGET_REQUIRE_ATTACKABLE)
    {
        targetType = TARGET_ATTACKING;
    }

    // Autocasted imp Fire Shield should be casted on party members in combat
    if (spellInfo->hasEffectApplyAuraName(SPELL_AURA_DAMAGE_SHIELD))
    {
        targetType = TARGET_FUNCTION;
        targetFunc = [this, spellId = spellInfo->getId()]() {
            std::vector<Unit*> targetVector;
            if (auto* const plrOwner = getPlayerOwner())
            {
                // Try group or just owner itself
                if (auto* const group = plrOwner->getGroup())
                {
                    // Get group members only from same subgroup
                    if (const auto* subGroup = group->GetSubGroup(plrOwner->getSubGroupSlot()))
                    {
                        group->Lock();
                        for (const auto& member : subGroup->getGroupMembers())
                        {
                            if (auto* const plrMember = sObjectMgr.getPlayer(member->guid))
                                targetVector.emplace_back(plrMember);
                        }
                        group->Unlock();
                    }
                }
                else
                {
                    targetVector.emplace_back(plrOwner);
                }
            }
            else if (auto* const owner = getUnitOwner())
            {
                targetVector.emplace_back(owner);
            }

            if (targetVector.size() > 1)
                Util::randomShuffleVector(targetVector);

            Unit* spellTarget = nullptr;
            for (const auto& target : targetVector)
            {
                // Check for combat
                if (!target->isInCombat())
                    continue;
                // Check for existing aura
                auto foundAura = false;
                for (const auto& aurEff : target->getAuraEffectList(SPELL_AURA_DAMAGE_SHIELD))
                {
                    if (aurEff->getAura()->getSpellId() == spellId && aurEff->getAura()->getCasterGuid() == getGuid())
                    {
                        foundAura = true;
                        break;
                    }
                }
                if (foundAura)
                    continue;
                spellTarget = target;
                break;
            }

            return spellTarget;
        };
    }

    // Set spell cooldown
    // addAISpell expects cooldown in seconds
    const auto cooldown = sObjectMgr.getPetSpellCooldown(spellInfo->getId()) / 1000;

    auto aiSpell = getAIInterface()->addAISpell(spellInfo->getId(), 80.0f, targetType, 0, cooldown);
    aiSpell->setMinMaxDistance(spellInfo->getMinRange(), std::max(spellInfo->getMaxRange(), std::sqrt(spellInfo->custom_base_range_or_radius_sqr)));
    aiSpell->getTargetFunction = targetFunc;

    return aiSpell;
}

void Pet::_removeAISpell(uint32_t spellId)
{
    getAIInterface()->removeAISpell(spellId);
}

void Pet::_setDefaultActionBar()
{
    m_actionBar[0] = PetActionButtonData{ .parts {.spellId = PET_ACTION_ATTACK, .state = PET_SPELL_STATE_SET_ACTION } };
    m_actionBar[1] = PetActionButtonData{ .parts {.spellId = PET_ACTION_FOLLOW, .state = PET_SPELL_STATE_SET_ACTION } };
    m_actionBar[2] = PetActionButtonData{ .parts {.spellId = PET_ACTION_STAY, .state = PET_SPELL_STATE_SET_ACTION } };

    // Fill up 4 slots with pet spells
    if (!mSpells.empty())
    {
        // Take first 4 non-passive spells from spell map
        auto filteredSpells = mSpells |
            std::views::filter([](const auto& pair) { return pair.second != PET_SPELL_STATE_PASSIVE; }) |
            //std::views::keys |
            std::views::take(4) |
            std::views::transform([](const auto& pair) {
                return PetActionButtonData{ .parts {.spellId = pair.first, .state = pair.second } };
            });

        std::ranges::copy(filteredSpells, m_actionBar.begin() + 3);
    }

    m_actionBar[7] = PetActionButtonData{ .parts {.spellId = PET_STATE_AGGRESSIVE, .state = PET_SPELL_STATE_SET_REACT } };
    m_actionBar[8] = PetActionButtonData{ .parts {.spellId = PET_STATE_DEFENSIVE, .state = PET_SPELL_STATE_SET_REACT } };
    m_actionBar[9] = PetActionButtonData{ .parts {.spellId = PET_STATE_PASSIVE, .state = PET_SPELL_STATE_SET_REACT } };
}

//////////////////////////////////////////////////////////////////////////////////////////
// Packets

void Pet::sendActionFeedback(PetActionFeedback feedback)
{
    auto* const plrOwner = getPlayerOwner();
    if (plrOwner == nullptr)
        return;

    AscEmu::Packets::SmsgPetActionFeedback managedPacket(feedback);
    plrOwner->getSession()->sendManagedPacket(managedPacket);
}

void Pet::sendPetCastFailed(uint32_t spellId, uint16_t reason)
{
    auto* const plrOwner = getPlayerOwner();
    if (plrOwner == nullptr)
        return;

    AscEmu::Packets::SmsgPetCastFailed managedPacket(spellId, reason);
    plrOwner->getSession()->sendManagedPacket(managedPacket);
}

// MIT END
//////////////////////////////////////////////////////////////////////////////////////////

void Pet::SendTalentsToOwner()
{
    // pet talents exist in 3.x and 4.x
    if (!WoW::isServerExpansionBetween(WoW::Expansion::_WotLK, WoW::Expansion::_Cata))
        return;

    auto* plrOwner = getPlayerOwner();
    if (plrOwner == nullptr || plrOwner->getSession() == nullptr)
        return;

    WDB::Structures::CreatureFamilyEntry const* cfe = sCreatureFamilyStore.lookupEntry(GetCreatureProperties()->Family);
    if (!cfe || static_cast<int32_t>(cfe->talentTree) < 0)
        return;

    PetTalentData petTalents;
    petTalents.unspentPoints = getPetTalentPoints();

    // go through talent trees
    for (uint32_t tte_id = PET_TALENT_TREE_START; tte_id <= PET_TALENT_TREE_END; tte_id++)
    {
        auto talent_tab = sTalentTabStore.lookupEntry(tte_id);
        if (talent_tab == nullptr)
            continue;

        // check if we match talent tab
        if (!(talent_tab->PetTalentMask & (1 << cfe->talentTree)))
            continue;

        for (auto const& [talentId, talent] : sTalentStore)
        {
            // get talent entries for our talent tree
            if (talentId == 0 || talent.talentTree != tte_id)
                continue;

            // check our spells
            for (uint8_t j = 0; j < 5; j++)
                if (talent.rankId[j] > 0 && hasSpell(talent.rankId[j]))
                    petTalents.talents.emplace_back(talentId, j);
        }
        // the rows have no order, the talents are sent in id order
        std::sort(petTalents.talents.begin(), petTalents.talents.end());
        // tab loaded, we can exit
        break;
    }

    SmsgUpdateTalentData managedPacket(std::move(petTalents));
    plrOwner->getSession()->sendManagedPacket(managedPacket);
}

void Pet::WipeTalents()
{
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        return;

    if (usesTrainingPoints())
    {
        // Everything that was paid with training points is forgotten
        std::vector<uint32_t> trainedSpells;
        for (const auto spellId : mSpells | std::views::keys)
            if (sSpellMgr.getPetTrainingCost(spellId) != 0)
                trainedSpells.push_back(spellId);

        for (const auto spellId : trainedSpells)
            removeSpell(spellId);
    }

    for (auto const& talent : sTalentStore | std::views::values)
    {
        if (talent.talentTree < PET_TALENT_TREE_START || talent.talentTree > PET_TALENT_TREE_END) // 409-Tenacity, 410-Ferocity, 411-Cunning
            continue;

        for (uint8_t j = 0; j < 5; j++)
            if (talent.rankId[j] != 0)
                removeSpell(talent.rankId[j]);
    }

    sendSpellsToController(m_unitOwner, m_duration);
}

void Pet::ApplySummonLevelAbilities()
{
    uint32_t level = getLevel();
    double pet_level = level;

    int stat_index = -1; // Determine our stat index.
    //float scale = 1;
    bool has_mana = true;

    switch (getEntry())
    {
        case PET_IMP:
            stat_index = 0;
            m_aiInterface->setMeleeDisabled(true);
            break;
        case PET_VOIDWALKER:
            stat_index = 1;
            break;
        case PET_SUCCUBUS:
            stat_index = 2;
            break;
        case PET_FELHUNTER:
            stat_index = 3;
            break;
        case PET_DOOMGUARD:
        case PET_INFERNAL:
        case PET_FELGUARD:
        case PET_GHOUL:
        case PET_DANCING_RUNEWEAPON:
            stat_index = 4;
            break;
        case PET_WATER_ELEMENTAL:
        case PET_WATER_ELEMENTAL_NEW:
            stat_index = 5;
            m_aiInterface->setMeleeDisabled(true);
            break;
        case PET_SHADOWFIEND:
        case PET_SPIRITWOLF:
            stat_index = 5;
            break;
    }
    if (getEntry() == PET_INFERNAL)
        has_mana = false;

    if (stat_index < 0)
    {
        sLogger.failure("PETSTAT: No stat index found for entry {}, `{}`! Using 5 as a default.", getEntry(), GetCreatureProperties()->Name);
        stat_index = 5;
    }

    static double R_base_str[6] = { 18.1884058, -15, -15, -15, -15, -15 };
    static double R_mod_str[6] = { 1.811594203, 2.4, 2.4, 2.4, 2.4, 2.4 };
    static double R_base_agi[6] = { 19.72463768, -1.25, -1.25, -1.25, -1.25, -1.25 };
    static double R_mod_agi[6] = { 0.275362319, 1.575, 1.575, 1.575, 1.575, 1.575 };
    static double R_base_sta[6] = { 18.82608695, -3.5, -17.75, -17.75, -17.75, 0 };
    static double R_mod_sta[6] = { 1.173913043, 4.05, 4.525, 4.525, 4.525, 4.044 };
    static double R_base_int[6] = { 19.44927536, 12.75, 12.75, 12.75, 12.75, 20 };
    static double R_mod_int[6] = { 4.550724638, 1.875, 1.875, 1.875, 1.875, 2.8276 };
    static double R_base_spr[6] = { 19.52173913, -2.25, -2.25, -2.25, -2.25, 20.5 };
    static double R_mod_spr[6] = { 3.47826087, 1.775, 1.775, 1.775, 1.775, 3.5 };
    static double R_base_pwr[6] = { 7.202898551, -101, -101, -101, -101, -101 };
    static double R_mod_pwr[6] = { 2.797101449, 6.5, 6.5, 6.5, 6.5, 6.5 };
    static double R_base_armor[6] = { -11.69565217, -702, -929.4, -1841.25, -1157.55, 0 };
    static double R_mod_armor[6] = { 31.69565217, 139.6, 74.62, 89.175, 101.1316667, 20 };
    static double R_pet_sta_to_hp[6] = { 4.5, 15.0, 7.5, 10.0, 10.6, 7.5 };
    static double R_pet_int_to_mana[6] = { 15.0, 15.0, 15.0, 15.0, 15.0, 5.0 };
    static double R_base_min_dmg[6] = { 0.550724638, 4.566666667, 26.82, 29.15, 20.17888889, 20 };
    static double R_mod_min_dmg[6] = { 1.449275362, 1.433333333, 2.18, 1.85, 1.821111111, 1 };
    static double R_base_max_dmg[6] = { 1.028985507, 7.133333333, 36.16, 39.6, 27.63111111, 20 };
    static double R_mod_max_dmg[6] = { 1.971014493, 1.866666667, 2.84, 2.4, 2.368888889, 1.1 };

    double base_str = R_base_str[stat_index];
    double mod_str = R_mod_str[stat_index];
    double base_agi = R_base_agi[stat_index];
    double mod_agi = R_mod_agi[stat_index];
    double base_sta = R_base_sta[stat_index];
    double mod_sta = R_mod_sta[stat_index];
    double base_int = R_base_int[stat_index];
    double mod_int = R_mod_int[stat_index];
    double base_spr = R_base_spr[stat_index];
    double mod_spr = R_mod_spr[stat_index];
    double base_pwr = R_base_pwr[stat_index];
    double mod_pwr = R_mod_pwr[stat_index];
    double base_armor = R_base_armor[stat_index];
    double mod_armor = R_mod_armor[stat_index];
    double base_min_dmg = R_base_min_dmg[stat_index];
    double mod_min_dmg = R_mod_min_dmg[stat_index];
    double base_max_dmg = R_base_max_dmg[stat_index];
    double mod_max_dmg = R_mod_max_dmg[stat_index];
    double pet_sta_to_hp = R_pet_sta_to_hp[stat_index];
    double pet_int_to_mana = R_pet_int_to_mana[stat_index];

    // Calculate bonuses
    double pet_str = base_str + pet_level * mod_str;
    double pet_agi = base_agi + pet_level * mod_agi;
    double pet_sta = base_sta + pet_level * mod_sta;
    double pet_int = base_int + pet_level * mod_int;
    double pet_spr = base_spr + pet_level * mod_spr;
    double pet_pwr = base_pwr + pet_level * mod_pwr;
    double pet_arm = base_armor + pet_level * mod_armor;

    // Calculate values
    m_baseStats[STAT_STRENGTH] = (uint32_t)(pet_str);
    m_baseStats[STAT_AGILITY] = (uint32_t)(pet_agi);
    m_baseStats[STAT_STAMINA] = (uint32_t)(pet_sta);
    m_baseStats[STAT_INTELLECT] = (uint32_t)(pet_int);
    m_baseStats[STAT_SPIRIT] = (uint32_t)(pet_spr);

    double pet_min_dmg = base_min_dmg + pet_level * mod_min_dmg;
    double pet_max_dmg = base_max_dmg + pet_level * mod_max_dmg;
    m_baseDamage[0] = float(pet_min_dmg);
    m_baseDamage[1] = float(pet_max_dmg);

    // Apply attack power.
    setAttackPower((uint32_t)(pet_pwr));

    m_baseResistance[0] = (uint32_t)(pet_arm);
    CalcResistance(0);

    // Calculate health / mana
    double health = pet_sta * pet_sta_to_hp;
    double mana = has_mana ? (pet_int * pet_int_to_mana) : 0.0;
    if (health == 0)
    {
        sLogger.failure("Pet with entry {} has 0 health !!", getEntry());
        health = 100;
    }
    setBaseHealth((uint32_t)(health));
    setMaxHealth((uint32_t)(health));
    setBaseMana((uint32_t)(mana));
    setMaxPower(POWER_TYPE_MANA, (uint32_t)(mana));

    for (uint8_t x = 0; x < 5; ++x)
        CalcStat(x);
}

void Pet::ApplyPetLevelAbilities()
{
    uint32_t pet_family = GetCreatureProperties()->Family;
    uint32_t level = getLevel();

    if (level > worldConfig.player.playerLevelCap)
        level = worldConfig.player.playerLevelCap;
    else if (level < 1)
        level = 1;

    static uint32_t family_aura[47] = 
    {
        0     /*0*/,
        17223 /*1*/, 17210 /*2*/, 17129  /*3*/, 17208 /*4*/, 7000  /*5*/, 17212 /*6*/, 17209 /*7*/, 17211 /*8*/, 17214 /*9*/, 0    /*10*/,
        17217/*11*/, 17220/*12*/, 0     /*13*/, 0    /*14*/, 0    /*15*/, 0    /*16*/, 0    /*17*/, 0    /*18*/, 0    /*19*/, 17218/*20*/,
        17221/*21*/, 0    /*22*/, 0     /*23*/, 17206/*24*/, 17215/*25*/, 17216/*26*/, 17222/*27*/, 0    /*28*/, 0    /*29*/, 34887/*30*/,
        35257/*31*/, 35254/*32*/, 35258 /*33*/, 35253/*34*/, 35386/*35*/, 0    /*36*/, 50297/*37*/, 54642/*38*/, 54676/*39*/, 0    /*40*/,
        55192/*41*/, 55729/*42*/, 56634 /*43*/, 56635/*44*/, 58598/*45*/, 61199/*46*/
    };

    if (pet_family < 47)
        removeAllAurasById(family_aura[pet_family]); // If the pet gained a level, we need to remove the auras to re-calculate everything.

    LoadPetAuras(-1); // These too

    MySQLStructure::PetLevelAbilities const* pet_abilities = sMySQLStore.getPetLevelAbilities(level);
    if (pet_abilities == nullptr)
    {
        sLogger.failure("No abilities for level {} in table pet_level_abilities! Auto apply abilities of level 80!", level);
        pet_abilities = sMySQLStore.getPetLevelAbilities(WoW::getExpansionMaxLevel(WoW::getServerExpansion()));
    }

    m_baseResistance[0] = pet_abilities->armor;
    m_baseStats[0] = pet_abilities->strength;
    m_baseStats[1] = pet_abilities->agility;
    m_baseStats[2] = pet_abilities->stamina;
    m_baseStats[3] = pet_abilities->intellect;
    m_baseStats[4] = pet_abilities->spirit;

    setBaseHealth(pet_abilities->health);
    setMaxHealth(pet_abilities->health);

    // Family Aura
    if (pet_family > 46)
        sLogger.failure("PetStat : Creature family {} [{}] has missing data.", pet_family, myFamily->name);
    else if (family_aura[pet_family] != 0)
        this->castSpell(this, family_aura[pet_family], true);

    for (uint8_t x = 0; x < 5; ++x)
        CalcStat(x);

    LoadPetAuras(-2); // Load all BM auras
}

void Pet::LoadPetAuras(int32_t id)
{
    /*
    Talent               | Aura Id
    -------------------- | ---------
    Unleashed Fury       | 8875
    Thick Hide           | 19580
    Endurance Training   | 19581
    Bestial Swiftness    | 19582
    Bestial Discipline   | 19589
    Ferocity             | 19591
    Animal Handler       | 34666
    Catlike Reflexes     | 34667
    Serpent's Swiftness  | 34675
    */
    static uint32_t mod_auras[9] = { 8875, 19580, 19581, 19582, 19589, 19591, 34666, 34667, 34675 }; // Beastmastery Talent's auras.

    if (id == -1) // unload all
    {
        for (uint32_t x = 0; x < 9; ++x)
            removeAllAurasById(mod_auras[x]);
    }
    else if (id == -2) // load all
    {
        for (uint32_t x = 0; x < 9; ++x)
            castSpell(this, mod_auras[x], true);
    }
    else if (mod_auras[id]) // reload one
    {
        removeAllAurasById(mod_auras[id]);
        castSpell(this, mod_auras[id], true);
    }
}

void Pet::UpdateAP()
{
    // Only hunter pets
    if (m_petType != PET_TYPE_HUNTER || !m_unitOwner->isPlayer())
        return;

    uint32_t str = getStat(STAT_STRENGTH);
    uint32_t AP = (str * 2 - 20);
    if (m_unitOwner != nullptr)
        AP += m_unitOwner->getCalculatedRangedAttackPower() * 22 / 100;

    if (static_cast<int32_t>(AP) < 0)
        AP = 0;

    setAttackPower(AP);
}

void Pet::die(Unit* pAttacker, uint32_t /*damage*/, [[maybe_unused]] uint32_t spellid)
{
    // general hook for die
    if (pAttacker != nullptr && !sHookInterface.OnPreUnitDie(pAttacker, this))
        return;

    setDeathState(JUST_DIED);
    getAIInterface()->enterEvadeMode(pAttacker);

    if (getChannelObjectGuid() != 0)
    {

        Spell* spl = getCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (spl != nullptr)
        {
            for (uint8_t i = 0; i < 3; i++)
            {
                if (spl->getSpellInfo()->getEffect(i) == SPELL_EFFECT_PERSISTENT_AREA_AURA)
                {
                    uint64_t guid = getChannelObjectGuid();
                    DynamicObject* dObj = getWorldMapDynamicObject(guid);
                    if (!dObj)
                        return;

                    dObj->remove();
                }
            }

            if (spl->getSpellInfo()->getChannelInterruptFlags() == 48140)
                interruptSpellWithSpellType(CURRENT_CHANNELED_SPELL);
        }
    }

    // Stop players from casting
    for (const auto& itr : getInRangePlayersSet())
    {
        Unit* attacker = static_cast<Unit*>(itr);
        if (attacker && attacker->isCastingSpell())
        {
            for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
            {
                Spell* curSpell = attacker->getCurrentSpell(CurrentSpellType(i));
                if (curSpell != nullptr && curSpell->m_targets.getUnitTargetGuid() == getGuid())
                    attacker->interruptSpellWithSpellType(CurrentSpellType(i));
            }
        }
    }

    smsg_AttackStop(this);
    setHealth(0);

    if (pAttacker != nullptr)
    {
        if (pAttacker->IsInWorld() && pAttacker->isCreature() && static_cast<Creature*>(pAttacker)->GetScript())
            static_cast<Creature*>(pAttacker)->GetScript()->OnTargetDied(this);

        pAttacker->getAIInterface()->eventOnTargetDied(this);
        pAttacker->smsg_AttackStop(this);
    }

    // Clear Threat
    getThreatManager().clearAllThreat();
    getThreatManager().removeMeFromThreatLists();

    getCombatHandler().clearCombat();

    if (auto* const plrOwner = m_unitOwner->ToPlayer())
    {
        //////////////////////////////////////////////////////////////////////////////////////////
        // Pet death handling

        // Remove pet aura spells instantly on death
        plrOwner->removePetAuraSpells();

        Pet* pPet = this;

        // dying pet looses 1 happiness level (not in BG)
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && m_petType == PET_TYPE_HUNTER && !pPet->IsInBg())
        {
            pPet->modPower(POWER_TYPE_HAPPINESS, -PET_HAPPINESS_UPDATE_VALUE);
        }
    } //////////////////////////////////////////////////////////////////////////////////////////

    // Clear health batch on death
    clearHealthBatch();

    if (m_WorldMap->getBaseMap()->isBattlegroundOrArena())
    {
        reinterpret_cast<BattlegroundMap*>(m_WorldMap)->getBattleground()->HookOnUnitDied(this);
    }
}
