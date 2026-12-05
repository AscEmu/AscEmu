/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "SpellAura.hpp"
#include "Management/Achievements/AchievementEvents.hpp"

#include "Definitions/SpellCastTargetFlags.hpp"
#include "Definitions/SpellEffects.hpp"
#include "Definitions/SpellFamily.hpp"
#include "Definitions/SpellIsFlags.hpp"
#include "Definitions/SpellMechanics.hpp"
#include "Definitions/SpellTypes.hpp"
#include "Logging/Logger.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Server/Script/HookInterface.hpp"
#include "Server/Script/ScriptMgr.hpp"
#include "Spell.hpp"
#include "SpellCastTargets.hpp"
#include "SpellInfo.hpp"
#include "SpellMgr.hpp"
#include "SpellTarget.h"

extern const char* SpellAuraNames[TOTAL_SPELL_AURAS];

Aura::Aura(SpellInfo const* proto, int32_t duration, Object* caster, Unit* target, bool temporary, Item* i_caster)
    : m_auraEffects([]<size_t... indexSeq>(Aura& aur, std::index_sequence<indexSeq...>) {
          return std::array<AuraEffectModifier, MAX_SPELL_EFFECTS>{((void)indexSeq, AuraEffectModifier(aur))...};
      }(*this, std::make_index_sequence<MAX_SPELL_EFFECTS>{})), m_temporary(temporary), m_casterGuid(caster->getGuid()),
      m_target(target), m_spellInfo(proto)
{
    if (m_target->isPlayer())
        p_target = dynamic_cast<Player*>(m_target);

    if (i_caster != nullptr)
    {
        m_castedItemId = i_caster->getItemProperties()->ItemId;
        m_itemCasterGuid = i_caster->getGuid();
    }

    mPositive = !m_spellInfo->isNegativeAura();

    // TODO: remove variable when not used anymore, kept for legacy code -Appled
    m_flags = 0;

    // Initialize aura charges
    auto charges = m_spellInfo->getProcCharges();
    if (caster->isCreatureOrPlayer())
        static_cast<Unit*>(caster)->applySpellModifiers(SPELLMOD_CHARGES, &charges, m_spellInfo, nullptr, this);

    m_charges = static_cast<uint16_t>(charges);
    m_originalCharges = m_charges;

    m_updatingModifiers = true;

    // Initialize aura effect variables
    //m_auraEffects.fill(AuraEffectModifier(*this));

    if (!isPassive())
        m_originalDuration = duration;

    // Modifies current aura duration based on its mechanic type
    // TODO: move it elsewhere from constructor -Appled
    if (p_target != nullptr && m_originalDuration > 0)
    {
        auto DurationModifier = p_target->m_mechanicDurationPctMod[Spell::GetMechanic(proto)];
        if (DurationModifier < -100)
            DurationModifier = -100; // Can't reduce by more than 100%
        m_originalDuration = (m_originalDuration * (100 + DurationModifier)) / 100;
    }

    _calculateSpellPowerBonus();
    _calculateAttackPowerBonus();
    _calculateSpellHaste();
    calculateCritChance();

    // Set duration after haste calculation
    setMaxDuration(Util::float2int32(m_originalDuration * m_spellHaste));
    setTimeLeft(m_maxDuration);

    // Call aura script hook
    sScriptMgr.callScriptedAuraOnCreate(this);
}

Aura::~Aura()
{
    m_usedModifiers.clear();
}

AuraEffectModifier const* Aura::getAuraEffect(uint8_t effIndex) const
{
    return &m_auraEffects[effIndex];
}

AuraEffectModifier* Aura::getModifiableAuraEffect(uint8_t effIndex)
{
    return &m_auraEffects[effIndex];
}

bool Aura::hasAuraEffect(AuraEffect auraEffect) const
{
    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        if (m_auraEffects[i].getAuraEffectType() == auraEffect)
            return true;
    }

    return false;
}

AuraEffectModifier* Aura::addAuraEffect(AuraEffect auraEffect, int32_t damage, int32_t miscValue, float_t effectPctModifier, bool isStaticDamage, uint8_t effIndex, bool reapplying/* = false*/)
{
    if (effIndex >= MAX_SPELL_EFFECTS)
        return nullptr;

    if (auraEffect >= TOTAL_SPELL_AURAS)
    {
        sLogger.failure("Aura::addAuraEffect : Unknown aura effect type {} for spell id {}", auraEffect, getSpellId());
        return nullptr;
    }

    if (m_auraEffects[effIndex].getAuraEffectType() != SPELL_AURA_NONE)
    {
        sLogger.failure("Aura::addAuraEffect : Tried to add effect to index {} but effect already exists", effIndex);
        return nullptr;
    }

    m_auraEffects[effIndex].setAuraEffectType(auraEffect);
    m_auraEffects[effIndex].setEffectDamage(reapplying ? damage * getStackCount() : damage);
    m_auraEffects[effIndex].setEffectBaseDamage(damage);
    m_auraEffects[effIndex].setEffectMiscValue(miscValue);
    m_auraEffects[effIndex].setEffectPercentModifier(effectPctModifier);
    m_auraEffects[effIndex].setEffectDamageStatic(isStaticDamage);
    m_auraEffects[effIndex].setEffectIndex(effIndex);
    ++m_auraEffectCount;

    // Add aura effect to unit only if aura has a slot
    if (m_auraSlot != 0xFFFF)
        getOwner()->_addAuraEffect(&m_auraEffects[effIndex]);

    if (!reapplying)
    {
        // Calculate effect amplitude
        m_auraEffects[effIndex].calculateEffectAmplitude();
    }

    return &m_auraEffects[effIndex];
}

AuraEffectModifier* Aura::addAuraEffect(AuraEffectModifier const* auraEffect, bool reapplying/* = false*/)
{
    if (auraEffect == nullptr)
        return nullptr;

    return addAuraEffect(auraEffect->getAuraEffectType(), auraEffect->getEffectBaseDamage(), auraEffect->getEffectMiscValue(),
                         auraEffect->getEffectPercentModifier(), auraEffect->isEffectDamageStatic(), auraEffect->getEffectIndex(), reapplying);
}

void Aura::removeAuraEffect(uint8_t effIndex)
{
    if (effIndex >= MAX_SPELL_EFFECTS)
        return;

    if (m_auraEffects[effIndex].getAuraEffectType() == SPELL_AURA_NONE)
        return;

    // Remove aura effect from unit
    getOwner()->_removeAuraEffect(&m_auraEffects[effIndex]);

    // Unapply the modifier
    m_auraEffects[effIndex].applyEffect(false);

    m_auraEffects[effIndex].resetEffect();
    --m_auraEffectCount;

    // Check aura effects on next update
    m_checkAuraEffects = true;
}

void Aura::removeAllAuraEffects()
{
    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        if (m_auraEffects[i].getAuraEffectType() == SPELL_AURA_NONE)
            continue;

        removeAuraEffect(i);
    }
}

uint8_t Aura::getAppliedEffectCount() const
{
    return m_auraEffectCount;
}

uint16_t Aura::getAuraSlot() const
{
    return m_auraSlot;
}

void Aura::setAuraSlot(uint16_t slot)
{
    m_auraSlot = slot;
}

uint8_t Aura::getVisualSlot() const
{
    return m_visualSlot;
}

void Aura::setVisualSlot(uint8_t visualSlot)
{
    m_visualSlot = visualSlot;
}

int32_t Aura::getEffectDamage(uint8_t effIndex) const
{
    if (effIndex >= MAX_SPELL_EFFECTS)
        return 0;

    return m_auraEffects[effIndex].getEffectDamage();
}

int32_t Aura::getEffectDamageByEffect(AuraEffect auraEffect) const
{
    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        if (m_auraEffects[i].getAuraEffectType() == auraEffect)
            return m_auraEffects[i].getEffectDamage();
    }

    return 0;
}

void Aura::removeAura(AuraRemoveMode mode/* = AURA_REMOVE_BY_SERVER*/)
{
    // Check if aura has already been removed
    if (m_isGarbage)
        return;

    sScriptMgr.callScriptedAuraOnRemove(this, mode);
    sHookInterface.OnAuraRemove(this);

    sLogger.debugAura("Removing aura {} from unit {}", getSpellId(), getOwner()->getGuid());

    m_isGarbage = true;

    if (getOwner()->isPlayer())
        static_cast<Player*>(getOwner())->failAchievementCriteria(Achievements::FailLoseAura, getSpellId());

    // Reset diminishing return timer
    getOwner()->removeDiminishingReturnTimer(getSpellInfo());

    const auto caster = getUnitCaster();
    if (caster != nullptr)
    {
        /**********************Cooldown**************************
        * this is only needed for some spells
        * for now only spells that have:
        * (m_spellInfo->Attributes == 0x2050000) && !(m_spellInfo->AttributesEx) ||
        * m_spellProto->Attributes == 0x2040100
        * are handled. Its possible there are more spells like this
        *************************************************************/
        if (caster->isPlayer() && caster->IsInWorld() && getSpellInfo()->custom_c_is_flags & SPELL_FLAG_IS_REQUIRECOOLDOWNUPDATE)
        {
            const auto p = static_cast<Player*>(caster);
            p->sendSpellCooldownEventPacket(getSpellInfo()->getId());
        }

        // Far Sight effect
        ///\ todo: handle this in effects
        if (caster->isPlayer() && caster->IsInWorld() && static_cast<Player*>(caster)->getFarsightGuid() != 0)
        {
            uint8_t j = 0;
            for (; j < MAX_SPELL_EFFECTS; ++j)
                if (getSpellInfo()->getEffect(j) == SPELL_EFFECT_ADD_FARSIGHT)
                    break;

            if (j != MAX_SPELL_EFFECTS)
            {
                auto* player = static_cast<Player*>(caster);

                // Tear down the remote visibility source while PLAYER_FIELD_FARSIGHT
                // still contains the DynamicObject guid. SpellAuraAddFarSight(false)
                // runs later in aura teardown and cannot resolve the viewer after the
                // guid has already been cleared here.
                if (WorldMap* map = player->getWorldMap())
                    map->changeFarsightLocation(player, nullptr);

                player->setFarsightGuid(0);
            }
        }

        // If this aura can affect one target at a time, remove this target from the caster map
        if (getSpellInfo()->getAttributesExE() & ATTRIBUTESEXE_SINGLE_TARGET_AURA && getOwner()->getAuraCountForId(getSpellId()) == 1)
            getOwner()->removeSingleTargetGuidForAura(getSpellInfo()->getId());

        // only remove channel stuff if caster == target, then it's not removed twice, for example, arcane missiles applies a dummy aura to target
        if (caster == getOwner() && m_spellInfo->getChannelInterruptFlags() != 0)
        {
            caster->setChannelObjectGuid(0);
            caster->setChannelSpellId(0);
        }

        if (caster->isPlayer() && getSpellInfo()->hasEffect(SPELL_EFFECT_SUMMON))
        {
            const auto charm = caster->getWorldMapUnit(caster->getCharmGuid());
            if (charm != nullptr && charm->getCreatedBySpellId() == getSpellInfo()->getId())
                caster->unPossess();
        }
    }

    // Clear area aura targets
    if (m_areaAura && m_casterGuid == m_target->getGuid())
        clearAreaAuraTargets();

    // Send packet before removing modifiers
    // Otherwise shapeshift spells can still appear active on stance bar -Appled
    if (m_visualSlot < AuraSlots::getNegativeVisualSlotEnd())
    {
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        {
            getOwner()->setAura(this, false);
            getOwner()->setAuraFlags(this, false);
            getOwner()->setAuraLevel(this);
            getOwner()->setAuraApplication(this);
        }

        getOwner()->m_auraVisualList[m_visualSlot] = 0;
        getOwner()->sendAuraUpdate(this, true);
        getOwner()->updateAuraForGroup(m_visualSlot);
    }

    // Remove aura from unit before removing modifiers
    auto auraHolder = getOwner()->_removeAura(this);

    // Remove all modifiers
    removeAllAuraEffects();

    // Remove aurastates
    if (getSpellInfo()->getMechanicsType() == MECHANIC_ENRAGED && !--m_target->m_ascEnraged)
        getOwner()->removeAuraStateAndAuras(AURASTATE_FLAG_ENRAGED);
    else if (getSpellInfo()->getMechanicsType() == MECHANIC_BLEEDING && !--m_target->m_ascBleed)
        getOwner()->removeAuraStateAndAuras(AURASTATE_FLAG_BLEED);
    if (getSpellInfo()->custom_BGR_one_buff_on_target & SPELL_TYPE_SEAL && !--m_target->m_ascSeal)
        getOwner()->removeAuraStateAndAuras(AURASTATE_FLAG_JUDGEMENT);

    getOwner()->addGarbageAura(std::move(auraHolder));
}

bool Aura::canPeriodicEffectCrit() const
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        // Periodic effects never crit in Classic or TBC
        return false;
    }

    const auto* const caster = getUnitCaster();
    if (caster == nullptr)
        return false;

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        // TODO: Confirm whether all periodic effects can crit from Cataclysm onward
        return caster->isPlayer();
    }

    // WotLK
    const auto* const spellInfo = getSpellInfo();

    if (caster->isPlayer())
    {
        // Patch 3.3.3 - The damage-over-time component of Rupture can now produce critical strikes
        if (spellInfo->getSpellFamilyName() == SPELLFAMILY_ROGUE && (spellInfo->getSpellFamilyFlags(0) & 0x100000) != 0)
            return true;
    }

    return std::ranges::any_of(caster->getAuraEffectList(SPELL_AURA_ALLOW_DOT_TO_CRIT),
                               [spellInfo](const auto* aurEff)
                               {
                                   return aurEff->getAura()->getSpellInfo()->isAuraEffectAffectingSpell(SPELL_AURA_ALLOW_DOT_TO_CRIT, spellInfo);
                               });
}

void Aura::applyModifiers(bool apply, AuraEffect applyOnlyFor/* = SPELL_AURA_NONE*/)
{
    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        if (m_auraEffects[i].getAuraEffectType() == SPELL_AURA_NONE)
            continue;

        if (applyOnlyFor != SPELL_AURA_NONE && m_auraEffects[i].getAuraEffectType() != applyOnlyFor)
            continue;

        m_auraEffects[i].applyEffect(apply);

        sLogger.debugAura("Aura::applyModifiers : Spell Id {}, Aura Effect {} ({}), Target GUID {}, EffectIndex {}, Duration {}, Damage {}, MiscValue {}.",
            getSpellInfo()->getId(), m_auraEffects[i].getAuraEffectType(), SpellAuraNames[m_auraEffects[i].getAuraEffectType()], getOwner()->getGuid(), i, getTimeLeft(), m_auraEffects[i].getEffectDamage(), m_auraEffects[i].getEffectMiscValue());
    }

    // Modifiers are applied => aura can be updated now
    m_updatingModifiers = false;
}

void Aura::updateModifiers()
{
    m_updatingModifiers = true;
    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        const auto auraType = m_auraEffects[i].getAuraEffectType();
        if (auraType == SPELL_AURA_NONE)
            continue;

        if (auraType == SPELL_AURA_MOD_DECREASE_SPEED)
        {
            UpdateAuraModDecreaseSpeed(&m_auraEffects[i]);
        }
        else if ((WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && auraType == SPELL_AURA_MOD_ATTACK_POWER_BY_STAT_PCT) ||
            (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC) && auraType == SPELL_AURA_MOD_RANGED_ATTACK_POWER_BY_STAT_PCT))
        {
            m_auraEffects[i].applyEffect(false);
            m_auraEffects[i].applyEffect(true);
        }

        const char* auraName = (static_cast<size_t>(auraType) < std::size(SpellAuraNames)) ? SpellAuraNames[auraType] : "UNKNOWN";
        const uint64_t ownerGuid = getOwner() ? getOwner()->getGuid() : 0;

        sLogger.debug("Aura::updateModifiers : Spell Id {}, Aura Effect {} ({}), Target GUID {}, EffectIndex {}, Duration {}, Damage {}, MiscValue {}",
                      getSpellInfo()->getId(), auraType, auraName, ownerGuid, i, getTimeLeft(), m_auraEffects[i].getEffectDamage(), m_auraEffects[i].getEffectMiscValue());
    }

    m_updatingModifiers = false;
}

int32_t Aura::getTimeLeft() const
{
    return m_duration;
}

void Aura::setTimeLeft(int32_t dur)
{
    if (dur > getMaxDuration())
        dur = getMaxDuration();

    m_duration = dur;
}

int32_t Aura::getMaxDuration() const
{
    return m_maxDuration;
}

void Aura::setMaxDuration(int32_t dur)
{
    m_maxDuration = dur;
}

int32_t Aura::getOriginalDuration() const
{
    return m_originalDuration;
}

void Aura::setOriginalDuration(int32_t dur)
{
    m_originalDuration = dur;
}

void Aura::setNewMaxDuration(int32_t dur, bool refreshDuration/* = true*/)
{
    m_originalDuration = dur;

    if (refreshDuration)
    {
        refreshOrModifyStack();
    }
    else
    {
        const auto newDur = static_cast<int32_t>(dur * m_spellHaste);
        setMaxDuration(newDur);
        setTimeLeft(newDur);
    }
}

uint16_t Aura::getPeriodicTickCountForEffect(uint8_t effIndex) const
{
    if (m_auraEffects[effIndex].getAuraEffectType() == SPELL_AURA_NONE)
        return 1;

    if (m_auraEffects[effIndex].getEffectAmplitude() == 0 || getMaxDuration() == -1)
        return 1;

    // Never return 0 to avoid division by zero later
    return std::max(static_cast<uint16_t>(1), static_cast<uint16_t>(getMaxDuration() / m_auraEffects[effIndex].getEffectAmplitude()));
}

void Aura::refreshOrModifyStack([[maybe_unused]]bool saveMods/* = false*/, int16_t modifyStackAmount/* = 0*/)
{
    int32_t maxStacks = getSpellInfo()->getMaxstack() == 0 ? 1 : static_cast<int32_t>(getSpellInfo()->getMaxstack());

    // Check for aura stack cheat
    const auto* plrHolder = getPlayerOwner();
    if (plrHolder != nullptr && plrHolder->m_cheats.hasAuraStackCheat)
        maxStacks = 255;
    else
        maxStacks = std::min(maxStacks, 255);

    const auto curStackCount = getStackCount();
    int32_t newStackCount = curStackCount + modifyStackAmount;

    if (modifyStackAmount < 0)
    {
        // If stack count reaches zero, remove aura
        if (newStackCount <= 0)
        {
            removeAura();
            return;
        }
    }
    else
    {
        newStackCount = std::min(newStackCount, maxStacks);

        // Before Cataclysm, crit chance and attack power bonuses were preserved on refresh when saveMods is true
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) || !saveMods)
        {
            _calculateAttackPowerBonus();
            calculateCritChance();
        }
        _calculateSpellPowerBonus();
        _calculateSpellHaste();

        // Recalculate aura duration and effect amplitudes based on new haste
        setMaxDuration(static_cast<int32_t>(m_originalDuration * m_spellHaste));
        for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (m_auraEffects[i].getAuraEffectType() == SPELL_AURA_NONE)
                continue;

            m_auraEffects[i].calculateEffectAmplitude();
        }

        // Reset charges to max count
        if (m_originalCharges > 0)
            setCharges(m_originalCharges, false);

        // Reset duration to max
        setTimeLeft(getMaxDuration());
    }

    m_updatingModifiers = true;
    const auto unsignedStackCount = static_cast<uint8_t>(newStackCount);
    m_stackCount = unsignedStackCount;

    // Reapply modifiers
    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        if (m_auraEffects[i].getAuraEffectType() != SPELL_AURA_NONE)
        {
            m_auraEffects[i].applyEffect(false, true);
            m_auraEffects[i].setEffectDamage(m_auraEffects[i].getEffectBaseDamage() * m_stackCount);
            m_auraEffects[i].applyEffect(true, true);
        }
    }

    m_updatingModifiers = false;
    takeUsedSpellModifiers();

    // Call script hook
    sScriptMgr.callScriptedAuraOnRefreshOrGainNewStack(this, unsignedStackCount, curStackCount);

    if (auto* const owner = getOwner())
    {
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
            owner->setAuraApplication(this);

        // Send aura update
        owner->sendAuraUpdate(this, false);
        owner->updateAuraForGroup(m_visualSlot);
    }
}

uint8_t Aura::getStackCount() const
{
    return m_stackCount;
}

uint16_t Aura::getCharges() const
{
    return m_charges;
}

void Aura::setCharges(uint16_t count, bool sendUpdatePacket/* = true*/)
{
    if (m_charges == count)
        return;

    m_charges = count;

    if (auto* const owner = getOwner(); sendUpdatePacket && owner != nullptr)
    {
        if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
            owner->setAuraApplication(this);
        else
            owner->sendAuraUpdate(this, false);
    }
}

void Aura::removeCharge()
{
    auto charges = getCharges();
    if (charges == 0)
        return;

    --charges;
    if (charges == 0)
    {
        removeAura();
        return;
    }

    setCharges(charges);
}

uint8_t Aura::getAuraFlags() const
{
    ///\ todo: these seem to be wrong for tbc
    uint8_t auraFlags = isNegative() ? AFLAG_NEGATIVE : AFLAG_CANCELLABLE;

    // Aura flag byte only reserves bits 0..2 (0x01, 0x02, 0x04) for effect indices
    constexpr uint8_t MAX_AURA_FLAG_EFFECTS = 3;
    for (uint8_t i = 0; i < std::min<uint8_t>(MAX_SPELL_EFFECTS, MAX_AURA_FLAG_EFFECTS); ++i)
    {
        if (m_auraEffects[i].getAuraEffectType() != SPELL_AURA_NONE)
            auraFlags |= static_cast<uint8_t>(1u << i);
    }

    if (const auto* const owner = getOwner(); owner != nullptr && getCasterGuid() == owner->getGuid())
        auraFlags |= AFLAG_IS_CASTER;

    if (getMaxDuration() > 0 && !(getSpellInfo()->getAttributesExE() & ATTRIBUTESEXE_HIDE_DURATION))
        auraFlags |= AFLAG_DURATION;

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) &&
        (getSpellInfo()->getAttributesExH() & ATTRIBUTESEXH_SEND_AURA_EFFECT_AMOUNT))
    {
        auraFlags |= AFLAG_SEND_EFFECT_AMOUNT;
    }

    return auraFlags;
}

void Aura::setNegative(bool negative)
{
    mPositive = !negative;
}

bool Aura::isNegative() const
{
    return !mPositive;
}

bool Aura::isPassive() const
{
    return m_spellInfo->isPassive();
}

float_t Aura::getCritChance() const
{
    return m_critChance;
}

void Aura::setCritChance(float_t critChance)
{
    m_critChance = critChance;
}

void Aura::calculateCritChance()
{
    const auto casterUnit = getUnitCaster();
    if (casterUnit == nullptr)
    {
        m_critChance = 0.0f;
        return;
    }

    const bool hasNonTriggerPeriodicEffect = std::ranges::any_of(m_auraEffects, [](const auto& aurEff)
    {
        const auto auraType = aurEff.getAuraEffectType();
        if (auraType == SPELL_AURA_NONE || !aurEff.isPeriodicEffect())
            return false;

        // Periodic trigger effects still snapshot caster crit chance even when regular periodic effects cannot crit
        return auraType != SPELL_AURA_PERIODIC_TRIGGER_SPELL &&
            auraType != SPELL_AURA_PERIODIC_TRIGGER_DUMMY &&
            auraType != SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE;
    });

    if (hasNonTriggerPeriodicEffect && !canPeriodicEffectCrit())
    {
        m_critChance = 0.0f;
        return;
    }

    // Get snapshot of caster's current crit chance
    m_critChance = casterUnit->getSpellCriticalChanceDone(m_spellInfo, nullptr, this);
}

int32_t Aura::getSpellPowerBonus() const
{
    return m_spellPowerBonus;
}

int32_t Aura::getHealPowerBonus() const
{
    return m_healPowerBonus;
}

uint32_t Aura::getAttackPowerBonus() const
{
    return m_attackPowerBonus;
}

float_t Aura::getHaste() const
{
    return m_spellHaste;
}

uint32_t Aura::absorbDamage(uint8_t effIndex, uint32_t* dmg, bool initialCheck)
{
    if (effIndex >= MAX_SPELL_EFFECTS || dmg == nullptr)
        return 0;

    auto& aurEff = m_auraEffects[effIndex];
    if (aurEff.getAuraEffectType() != SPELL_AURA_SCHOOL_ABSORB && aurEff.getAuraEffectType() != SPELL_AURA_MANA_SHIELD)
        return 0;

    const auto batchedAbsorb = aurEff.getEffectExtraField();
    uint32_t absorbedDamage = initialCheck ?
                                  0 :
                                  static_cast<uint32_t>(batchedAbsorb);

    const auto scriptResult = sScriptMgr.callScriptedAuraOnAbsorb(this, &aurEff, &absorbedDamage, dmg, initialCheck);
    if (scriptResult == SpellScriptExecuteState::EXECUTE_PREVENT)
        return absorbedDamage;

    if (m_target == nullptr)
        return absorbedDamage;

    auto remainingAbsorb = aurEff.getEffectDamage();

    // Handle aura effect 267
    AuraEffectModifier* aurEff267 = nullptr;
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        for (auto& tmpAurEff : m_auraEffects)
        {
            if (tmpAurEff.getAuraEffectType() == SPELL_AURA_IMMUNE_NEGATIVE_AURA_SCHOOL_AND_CANCEL_AURA_WHEN_ABSORBED)
            {
                remainingAbsorb = tmpAurEff.getEffectExtraField();
                aurEff267 = &tmpAurEff;
                break;
            }
        }
    }

    // Absorb damage is checked before packets are sent but the real absorption happens on health update
    if (initialCheck)
    {
        uint32_t absorbValue = remainingAbsorb <= 0 || batchedAbsorb > remainingAbsorb ?
                                   0 :
                                   remainingAbsorb - batchedAbsorb;

        // Unit must have enough mana to absorb damage with mana shields
        if (absorbValue > 0 && aurEff.getAuraEffectType() == SPELL_AURA_MANA_SHIELD)
        {
            const auto manaConvertRate = std::abs(aurEff.getEffectExtra2Field());
            if (manaConvertRate > 0)
            {
                const uint64_t batchedManaCost = static_cast<uint64_t>(std::max(0, batchedAbsorb)) * manaConvertRate / 10;
                const auto curPower = m_target->getPower(POWER_TYPE_MANA);
                // Check first if absorb in batch already eats all mana
                if (batchedManaCost >= curPower)
                {
                    absorbValue = 0;
                }
                else
                {
                    // Unit has enough mana to absorb damage fully or partially
                    absorbValue = static_cast<uint32_t>(std::min<uint64_t>(absorbValue, curPower * 10 / manaConvertRate));
                }

                // If mana shield fails due to low mana lets mark the aura for removal
                // Sometimes unit might recover enough mana before health update and aura will not get removed
                if (*dmg >= absorbValue)
                    aurEff.setEffectExtra2Field(-manaConvertRate);
            }
        }

        // Check if absorption was already calculated in script
        if (absorbedDamage != 0)
        {
            if (absorbedDamage >= absorbValue)
            {
                // If absorption calculated in scripts is higher than aura value,
                // add remainder back to dmg
                *dmg += absorbedDamage - absorbValue;
                absorbedDamage = absorbValue;
            }
        }
        else
        {
            if (*dmg >= absorbValue)
            {
                absorbedDamage = absorbValue;
                *dmg -= absorbValue;
            }
            else
            {
                absorbedDamage = *dmg;
                *dmg = 0;
            }
        }

        aurEff.setEffectExtraField(batchedAbsorb + static_cast<int32_t>(absorbedDamage));
        return absorbedDamage;
    }
    else
    {
        if (remainingAbsorb > batchedAbsorb)
            remainingAbsorb -= batchedAbsorb;
        else
            remainingAbsorb = 0;

        if (aurEff.getAuraEffectType() == SPELL_AURA_MANA_SHIELD)
        {
            const auto manaConvertRate = aurEff.getEffectExtra2Field();
            const uint64_t manaCost = static_cast<uint64_t>(std::max(0, batchedAbsorb)) * std::abs(manaConvertRate) / 10;
            if (manaCost > 0)
                m_target->modPower(POWER_TYPE_MANA, -static_cast<int32_t>(manaCost));

            // Mana shield was set to destroy due to absorb amount used or low mana, remove it
            if (manaConvertRate < 0)
            {
                removeAura(AURA_REMOVE_ON_ABSORBED);
                return 0;
            }
        }

        aurEff.setEffectExtraField(0);
        if (remainingAbsorb <= 0)
        {
            removeAura(AURA_REMOVE_ON_ABSORBED);
            return 0;
        }

        if (aurEff267 != nullptr)
            aurEff267->setEffectExtraField(remainingAbsorb);
        else
            aurEff.setEffectDamage(remainingAbsorb);
    }

    return 0;
}

void Aura::addUsedSpellModifier(AuraEffectModifier const* aurEff)
{
    m_usedModifiers.insert(std::make_pair(aurEff, false));
}

void Aura::removeUsedSpellModifier(AuraEffectModifier const* aurEff)
{
    if (m_usedModifiers.empty())
        return;

    // Mark the spell modifier as removed to prevent memory corruption
    for (auto& usedMod : m_usedModifiers)
    {
        if (usedMod.first == aurEff)
        {
            usedMod.second = true;
            break;
        }
    }
}

void Aura::takeUsedSpellModifiers()
{
    if (m_usedModifiers.empty())
        return;

    const auto usedModifiers = std::exchange(m_usedModifiers, {});

    for (const auto& [aurEff, isConsumed] : usedModifiers)
    {
        // Check for faulty entry
        if (aurEff == nullptr || aurEff->getAura() == nullptr || isConsumed)
            continue;

        aurEff->getAura()->removeCharge();
    }
}

bool Aura::isAreaAura() const
{
    return m_areaAura;
}

void Aura::setIsAreaAura(bool set)
{
    m_areaAura = set;
}

void Aura::clearAreaAuraTargets()
{
    for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        if (m_auraEffects[i].getAuraEffectType() == SPELL_AURA_NONE)
            continue;

        m_auraEffects[i].clearAreaAuraEffectTargets();
    }
}

void Aura::resetAreaAuraTargetTimer()
{
    m_areaAuraTargetUpdateTimer = AREA_AURA_UPDATE_INTERVAL;
}

bool Aura::isDeleted() const
{
    return m_isGarbage;
}

bool Aura::isTemporaryAura() const
{
    return m_temporary;
}

Unit* Aura::getOwner() const
{
    return m_target;
}

Player* Aura::getPlayerOwner() const
{
    return p_target;
}

Object* Aura::getCaster() const
{
    if (m_target == nullptr)
        return nullptr;
    if (m_casterGuid == m_target->getGuid())
        return m_target;

    return m_target->getWorldMapObject(m_casterGuid);
}

Unit* Aura::getUnitCaster() const
{
    if (m_target == nullptr)
        return nullptr;
    if (m_casterGuid == m_target->getGuid())
        return m_target;

    return m_target->getWorldMapUnit(m_casterGuid);
}

Player* Aura::getPlayerCaster() const
{
    if (m_target == nullptr)
        return nullptr;
    if (m_casterGuid == m_target->getGuid())
        return p_target;

    return m_target->getWorldMapPlayer(m_casterGuid);
}

uint64_t Aura::getCasterGuid() const
{
    return m_casterGuid;
}

uint64_t Aura::getItemCasterGuid() const
{
    return m_itemCasterGuid;
}

uint32_t Aura::getCastedItemId() const
{
    return m_castedItemId;
}

void Aura::setCastedItemId(uint32_t itemId)
{
    m_castedItemId = itemId;
}

void Aura::update(unsigned long diff, bool skipDurationCheck/* = false*/)
{
    // Do not update trash
    if (m_isGarbage)
        return;

    // Do not update aura while updating modifiers
    if (m_updatingModifiers)
        return;

    // Check aura effects if aura has been flagged for check
    if (m_checkAuraEffects)
    {
        if (m_auraEffectCount == 0)
        {
            // Aura is active but has no effects -> remove aura
            removeAura();
            return;
        }

        m_checkAuraEffects = false;
    }

    // Area auras target update
    auto updateAreaEffectTargets = false;
    if (m_areaAura)
    {
        m_areaAuraTargetUpdateTimer -= diff;
        if (m_areaAuraTargetUpdateTimer <= 0)
        {
            resetAreaAuraTargetTimer();

            const auto* const unitCaster = getUnitCaster();
            if (unitCaster == nullptr)
            {
                // Caster no longer valid -> remove aura
                removeAura();
                return;
            }

            // Update target map only through caster's aura
            // and update area aura only if caster is in world
            updateAreaEffectTargets = m_target->getGuid() == unitCaster->getGuid() &&
                unitCaster->IsInWorld();
        }
    }

    // Update each aura effect
    // Caster updates aura effects for area aura targets
    if (!m_areaAura || (m_areaAura && m_target->getGuid() == m_casterGuid))
    {
        for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (m_auraEffects[i].getAuraEffectType() == SPELL_AURA_NONE)
                continue;

            m_auraEffects[i].update(diff, updateAreaEffectTargets);
        }
    }

    // Check if aura is about to expire
    if (m_duration > 0 && !skipDurationCheck)
    {
        m_duration -= diff;
        if (m_duration <= 0)
        {
            m_duration = 0;
            removeAura(AURA_REMOVE_ON_EXPIRE);
        }
    }
}

bool Aura::wasCastedInDuel() const
{
    return m_castedInDuel;
}

void Aura::setCastedInDuel(bool set)
{
    m_castedInDuel = set;
}

bool Aura::isTriggeredBySpellId() const
{
    return m_triggeredBySpellId != 0;
}

uint32_t Aura::getTriggeredBySpellId() const
{
    return m_triggeredBySpellId;
}

void Aura::setTriggeredBySpellId(uint32_t spellId)
{
    m_triggeredBySpellId = spellId;
}

SpellInfo const* Aura::getSpellInfo() const
{
    return m_spellInfo;
}

uint32_t Aura::getSpellId() const
{
    return getSpellInfo()->getId();
}

void Aura::_calculateSpellPowerBonus()
{
    const auto* const casterUnit = getUnitCaster();
    if (casterUnit == nullptr)
    {
        m_spellPowerBonus = 0;
        m_healPowerBonus = 0;
        return;
    }

    // Get snapshot of caster's current spell power
    m_spellPowerBonus = casterUnit->GetDamageDoneMod(getSpellInfo()->getFirstSchoolFromSchoolMask());
    m_healPowerBonus = casterUnit->m_healDoneMod[getSpellInfo()->getFirstSchoolFromSchoolMask()];
}

void Aura::_calculateAttackPowerBonus()
{
    const auto* const casterUnit = getUnitCaster();
    if (casterUnit == nullptr)
    {
        m_attackPowerBonus = 0;
        return;
    }

    // Get snapshot of caster's current attack power
    m_attackPowerBonus = casterUnit->getCalculatedAttackPower();
}

void Aura::_calculateSpellHaste()
{
    // Reset modifier
    m_spellHaste = 1.0f;

    // Get snapshot of caster's current haste
    const auto* const caster = getUnitCaster();
    if (_canHasteAffectDuration() && caster != nullptr)
        m_spellHaste = caster->getModCastSpeed();
}

bool Aura::_canHasteAffectDuration() const
{
    const auto* const spellInfo = getSpellInfo();

    if (spellInfo->getAttributesExE() & ATTRIBUTESEXE_HASTE_AFFECTS_DURATION)
        return true;

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return false;

    const auto* const caster = getUnitCaster();
    if (caster == nullptr)
        return false;

    // Check if caster has an aura which allows haste to modify duration
    return std::ranges::any_of(caster->getAuraEffectList(SPELL_AURA_ALLOW_HASTE_AFFECT_DURATION),
                               [spellInfo](const auto* aurEff)
                               {
                                   return aurEff->getAura()->getSpellInfo()->isAuraEffectAffectingSpell(SPELL_AURA_ALLOW_HASTE_AFFECT_DURATION, spellInfo);
                               });
}
