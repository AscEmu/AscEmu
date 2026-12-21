/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Setup.h"
#include "Objects/Units/Players/Player.hpp"
#include "Spell/Spell.hpp"
#include "Spell/SpellAura.hpp"
#include "Spell/SpellInfo.hpp"
#include "Spell/SpellMgr.hpp"
#include "Spell/SpellScript.hpp"
#include "Utilities/Narrow.hpp"

enum DruidSpells
{
    SPELL_FUROR_R1                          = 17056,
    SPELL_FUROR_RAGE                        = 17057,
    SPELL_FUROR_ENERGY                      = 17099,
    SPELL_IMPROVED_LEADER_OF_THE_PACK_R1    = 34297,
    SPELL_LEADER_OF_THE_PACK_DUMMY          = 17007,
    SPELL_LEADER_OF_THE_PACK_AURA           = 24932,
    SPELL_LEADER_OF_THE_PACK_HEAL           = 34299,
    SPELL_LEADER_OF_THE_PACK_MANA           = 60889,
    SPELL_LIFEBLOOM_R1                      = 33763,
    SPELL_LIFEBLOOM_FINAL                   = 33778,
    SPELL_LIFEBLOOM_MANA                    = 64372,
};

class FurorDummy : public SpellScript
{
public:
    SpellScriptCheckDummy onAuraDummyEffect(Aura* aur, AuraEffectModifier* aurEff, bool apply) override
    {
        if (aur == nullptr || aur->getOwner() == nullptr)
            return SpellScriptCheckDummy::DUMMY_OK;

        auto* owner = aur->getOwner();
        const auto casterGuid = aur->getCasterGuid();

        if (apply)
        {
            if (aurEff == nullptr)
                return SpellScriptCheckDummy::DUMMY_OK;

            const auto procChance = aurEff->getEffectDamage();

            // Make Furor rage proc on Bear Form passive aura
            // Make Furor rage proc on Bear Form / Dire Bear Form passive aura
            if (SpellInfo const* rageSpell = sSpellMgr.getSpellInfo(SPELL_FUROR_RAGE))
            {
                const uint32_t rageProcMask[3] = {0, 0, 0x2};
                owner->addProcTriggerSpell(rageSpell, aur->getSpellInfo(), casterGuid, procChance, PROC_ON_DONE_POSITIVE_SPELL_DAMAGE_CLASS_NONE, rageProcMask, aur);
            }

            // Make Furor energy proc on Cat Form passive aura
            if (SpellInfo const* energySpell = sSpellMgr.getSpellInfo(SPELL_FUROR_ENERGY))
            {
                const uint32_t energyProcMask[3] = {0x8000000, 0, 0};
                auto* spellProc = owner->addProcTriggerSpell(energySpell, aur->getSpellInfo(), casterGuid, procChance, PROC_ON_DONE_POSITIVE_SPELL_DAMAGE_CLASS_NONE, energyProcMask, aur);

                // WotLK+ content: X% chance to gain X% energy (energy amount equals proc chance)
                // Vanilla / TBC stay on the base proc; Forever's saved-energy mechanic needs separate handling.
                if (spellProc != nullptr && WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
                    spellProc->setOverrideEffectDamage(EFF_INDEX_0, procChance);
            }
        }
        else
        {
            owner->removeProcTriggerSpell(SPELL_FUROR_RAGE, casterGuid);
            owner->removeProcTriggerSpell(SPELL_FUROR_ENERGY, casterGuid);
        }

        return SpellScriptCheckDummy::DUMMY_OK;
    }
};

class Furor : public SpellScript
{
public:
    bool canProcOnTriggered(SpellProc* /*spellProc*/, Unit* /*victim*/, SpellInfo const* /*castingSpell*/, Aura* /*triggeredFromAura*/) override
    {
        // Both forms' passive auras are triggered spells
        return true;
    }
};

class ImprovedLeaderOfThePackDummy : public SpellScript
{
public:
    void onAuraApply(Aura* aur) override
    {
        // Mana effect only in wotlk
        if (!WoW::isServerExpansion(WoW::Expansion::_WotLK))
            return;

        auto spellProc = aur->getOwner()->addProcTriggerSpell(sSpellMgr.getSpellInfo(SPELL_LEADER_OF_THE_PACK_MANA), sSpellMgr.getSpellInfo(SPELL_LEADER_OF_THE_PACK_AURA), aur->getCasterGuid(), 100, PROC_ON_TAKEN_POSITIVE_SPELL_DAMAGE_CLASS_NONE, nullptr, aur);
        if (spellProc != nullptr)
            spellProc->setOverrideEffectDamage(EFF_INDEX_0, aur->getSpellInfo()->calculateEffectValue(EFF_INDEX_1));
    }

    void onAuraRemove(Aura* aur, AuraRemoveMode /*mode*/) override
    {
        // Mana effect only in wotlk
        if (!WoW::isServerExpansion(WoW::Expansion::_WotLK))
            return;

        aur->getOwner()->removeProcTriggerSpell(SPELL_LEADER_OF_THE_PACK_MANA, aur->getCasterGuid());
    }
};

class LeaderOfThePack : public SpellScript
{
public:
    SpellScriptCheckDummy onAuraDummyEffect(Aura* aur, AuraEffectModifier* aurEff, bool apply) override
    {
        if (aurEff->getEffectIndex() != EFF_INDEX_1)
            return SpellScriptCheckDummy::DUMMY_OK;

        if (apply)
        {
            // Check if caster has Improved Leader of the Pack
            if (aurEff->getEffectDamage() > 0)
            {
                auto spellProc = aur->getOwner()->addProcTriggerSpell(sSpellMgr.getSpellInfo(SPELL_LEADER_OF_THE_PACK_HEAL), aur, aur->getCasterGuid());
                if (spellProc != nullptr)
                    spellProc->setOverrideEffectDamage(EFF_INDEX_0, aurEff->getEffectDamage());
            }
        }
        else
        {
            aur->getOwner()->removeProcTriggerSpell(SPELL_LEADER_OF_THE_PACK_HEAL, aur->getCasterGuid());
        }

        return SpellScriptCheckDummy::DUMMY_OK;
    }
};

class LeaderOfThePackDummy : public SpellScript
{
public:
    SpellScriptCheckDummy onAuraDummyEffect(Aura* aur, AuraEffectModifier* /*aurEff*/, bool apply) override
    {
        if (apply)
        {
            if (aur->getPlayerOwner() != nullptr)
                aur->getPlayerOwner()->addShapeShiftSpell(SPELL_LEADER_OF_THE_PACK_AURA);
        }
        else
        {
            if (aur->getPlayerOwner() != nullptr)
                aur->getPlayerOwner()->removeShapeShiftSpell(SPELL_LEADER_OF_THE_PACK_AURA);
        }

        return SpellScriptCheckDummy::DUMMY_OK;
    }
};

class LeaderOfThePackHeal : public SpellScript
{
public:
    void onCreateSpellProc(SpellProc* spellProc, Object* /*obj*/) override
    {
        // should have 6 seconds cooldown
        spellProc->setProcInterval(6000);
        // should proc only on crits
        spellProc->setExtraProcFlags(EXTRA_PROC_ON_CRIT_ONLY);

        spellProc->setCastedByProcCreator(true);
        spellProc->setCastedOnProcOwner(true);
    }

    SpellScriptEffectDamage doCalculateEffect(Spell* spell, uint8_t /*effIndex*/, int32_t* damage) override
    {
        if (spell->getUnitTarget() != nullptr)
            *damage = Util::float2int32(spell->getUnitTarget()->getMaxHealth() * static_cast<float_t>(*damage / 100.0f));

        // no healing bonuses
        return SpellScriptEffectDamage::DAMAGE_NO_BONUSES;
    }
};

class LeaderOfThePackMana : public SpellScript
{
public:
    bool canProc(SpellProc* /*spellProc*/, Unit* /*victim*/, SpellInfo const* castingSpell, DamageInfo /*damageInfo*/) override
    {
        if (castingSpell == nullptr || castingSpell->getId() != SPELL_LEADER_OF_THE_PACK_HEAL)
            return false;

        // Mana spell should proc when heal spell has proced
        // this proc is only registered to talent owner so no need to do further checks
        return true;
    }

    bool canProcOnTriggered(SpellProc* /*spellProc*/, Unit* /*vicitm*/, SpellInfo const* /*castingSpell*/, Aura* /*triggeredFromAura*/) override
    {
        // Heal spell is triggered so this must proc on triggered
        return true;
    }
};

class Lifebloom : public SpellScript
{
    SpellScriptCheckDummy onAuraDummyEffect(Aura* /*aur*/, AuraEffectModifier* /*aurEff*/, bool /*apply*/) override
    {
        return SpellScriptCheckDummy::DUMMY_OK;
    }

    void onAuraRemove(Aura* aur, AuraRemoveMode mode) override
    {
        if (mode != AURA_REMOVE_ON_EXPIRE && mode != AURA_REMOVE_ON_DISPEL && mode != AURA_REMOVE_ON_STEAL)
            return;

        const auto* dummyAurEff = aur->getAuraEffect(EFF_INDEX_1);
        if (dummyAurEff == nullptr)
            return;

        const auto* bloomSpellInfo = sSpellMgr.getSpellInfo(SPELL_LIFEBLOOM_FINAL);
        if (bloomSpellInfo == nullptr)
            return;

        // In TBC bloom is unaffected by stack count
        const auto dummyAurEffValue = WoW::isServerExpansion(WoW::Expansion::_TBC) ?
            dummyAurEff->getEffectFloatDamage() / aur->getStackCount() :
            dummyAurEff->getEffectFloatDamage();

        auto* const unitCaster = aur->getUnitCaster();
        const auto bloomValue = Util::float2int32(aur->getOwner()->applySpellHealingBonusDone(unitCaster,
            aur->getSpellInfo(), EFF_INDEX_1, dummyAurEffValue, false, nullptr, dummyAurEff));

        // Little bit ugly but need to set original caster before casting
        auto* bloomSpell = sSpellMgr.newSpell(aur->getOwner(), bloomSpellInfo, true, aur);
        bloomSpell->forced_basepoints = std::make_shared<SpellForcedBasePoints>();
        bloomSpell->forced_basepoints->set(EFF_INDEX_0, bloomValue);
        if (WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
        {
            // Spell is casted by unit who owns the aura but heal effect is done by the druid
            bloomSpell->setOriginalCasterGuid(aur->getCasterGuid());
        }
        SpellCastTargets targets(aur->getOwner()->getGuid());
        bloomSpell->prepare(&targets);

        if (WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
        {
            if (unitCaster != nullptr)
            {
                // Druid regains half the cost of the spell (multiplied by stack amount)
                const auto spellManaCostPct = aur->getSpellInfo()->getManaCostPercentage();
                const int32_t manaRefund = unitCaster->getBaseMana() * spellManaCostPct * aur->getStackCount() / 100 / 2;

                SpellForcedBasePoints manaBasePoints;
                manaBasePoints.set(EFF_INDEX_0, manaRefund);
                unitCaster->castSpell(unitCaster, SPELL_LIFEBLOOM_MANA, manaBasePoints, true);
            }
        }
    }
};

class LifebloomFinal : public SpellScript
{
    SpellScriptEffectDamage doCalculateEffect(Spell* /*spell*/, uint8_t /*effIndex*/, int32_t* /*damage*/) override
    {
        // Calculated before cast
        return SpellScriptEffectDamage::DAMAGE_FULL_RECALCULATION;
    }
};

void setupDruidSpells(ScriptMgr* mgr)
{
    const auto contentExp = WoW::getContentExpansion(WoW::getServerExpansion());
    const bool isAtLeastTbc = WoW::isServerContentAtLeast(WoW::Expansion::_TBC);
    const bool isWotlk = (contentExp == WoW::Expansion::_WotLK);
    const bool isBeforeMop = WoW::isServerContentBefore(WoW::Expansion::_Mop);
    const bool isBeforeLegion = WoW::isServerContentBefore(WoW::Expansion::_Legion);

    // Call legacy script setup
    SetupLegacyDruidSpells(mgr);

    if (isBeforeMop)
    {
        mgr->register_spell_script(SPELL_FUROR_R1, new FurorDummy);
        mgr->register_spell_script(SPELL_FUROR_RAGE, new Furor);
        mgr->register_spell_script(SPELL_FUROR_ENERGY, new Furor);
    }

    if (isAtLeastTbc && WoW::isServerContentBefore(WoW::Expansion::_Cata))
    {
        mgr->register_spell_script(SPELL_IMPROVED_LEADER_OF_THE_PACK_R1, new ImprovedLeaderOfThePackDummy);
    }

    if (isBeforeLegion)
    {
        mgr->register_spell_script(SPELL_LEADER_OF_THE_PACK_DUMMY, new LeaderOfThePackDummy);
        mgr->register_spell_script(SPELL_LEADER_OF_THE_PACK_AURA, new LeaderOfThePack);

        if (isAtLeastTbc)
            mgr->register_spell_script(SPELL_LEADER_OF_THE_PACK_HEAL, new LeaderOfThePackHeal);

        if (isWotlk)
            mgr->register_spell_script(SPELL_LEADER_OF_THE_PACK_MANA, new LeaderOfThePackMana);
    }

    if (isAtLeastTbc)
    {
        mgr->register_spell_script(SPELL_LIFEBLOOM_R1, new Lifebloom);
        mgr->register_spell_script(SPELL_LIFEBLOOM_FINAL, new LifebloomFinal);
    }
}
