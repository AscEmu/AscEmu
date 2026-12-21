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

#include "Spell/Spell.hpp"
#include "Spell/SpellInfo.hpp"
#include "Spell/SpellMgr.hpp"
#include "SpellAura.hpp"
#include "Definitions/SpellSchoolConversionTable.hpp"
#include "Definitions/DispelType.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/Units/Creatures/Summons/Summon.hpp"
#include "Objects/Units/Creatures/Summons/SummonHandler.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Utilities/Random.hpp"
#include "Utilities/Util.hpp"

//////////////////////////////////////////////////////////////////////////////////////////
// Mage Scripts
class FirestarterTalent : public Spell
{
public:
    FirestarterTalent(Object* Caster, SpellInfo* info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo* info, bool triggered, Aura* aur) { return new FirestarterTalent(Caster, info, triggered, aur); }

    void DoAfterHandleEffect(Unit* target, uint32_t /*i*/) override
    {
        if (p_caster != NULL && target != NULL && p_caster->hasAurasWithId(54741)) // Cronicman: Player has "Firestarter" aura so we remove it AFTER casting Flamestrike.
        {
            p_caster->removeAllAurasById(54741);
        }
    }
};

class MissileBarrage : public Spell
{
public:
    MissileBarrage(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) { return new MissileBarrage(Caster, info, triggered, aur); }

    void DoAfterHandleEffect(Unit* target, uint32_t /*i*/) override
    {
        if (p_caster != NULL && target != NULL && p_caster->hasAurasWithId(44401)) // Player has "Missile Barrage" aura so we remove it AFTER casting arcane missles.
        {
            p_caster->removeAllAurasById(44401);
        }
    }
};

//////////////////////////////////////////////////////////////////////////////////////////
// Warrior Scripts

//////////////////////////////////////////////////////////////////////////////////////////
// Warlock Scripts

//////////////////////////////////////////////////////////////////////////////////////////
// Shaman Scripts
class FireNova : public Spell
{
public:
    FireNova(Object* caster, SpellInfo* info, bool triggered, Aura* aur) : Spell(caster, info, triggered, aur) {}

    static Spell* Create(Object* caster, SpellInfo* info, bool triggered, Aura* aur) { return new FireNova(caster, info, triggered, aur); }

    SpellCastResult canCast(const bool tolerate, uint32_t* parameter1, uint32_t* parameter2) override
    {
        auto result = Spell::canCast(tolerate, parameter1, parameter2);

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK) && result == SPELL_CAST_SUCCESS)
        {
            if (u_caster != nullptr)
            {
                if (auto* const totem = u_caster->getTotem(SUMMON_SLOT_TOTEM_FIRE); totem != nullptr)
                {
                    CastSpell(totem);
                }
                else
                {
                    if (parameter1 != nullptr)
                        *parameter1 = SPELL_EXTRA_ERROR_MUST_HAVE_FIRE_TOTEM;

                    result = SPELL_FAILED_CUSTOM_ERROR;
                }
            }
        }

        return result;
    }

    void CastSpell(Unit* totem)
    {
        // All ranks are linked with an extra damage spell in HackFixes.cpp
        totem->castSpellLoc(totem->GetPosition(), getSpellInfo(), true);
    }
};

//////////////////////////////////////////////////////////////////////////////////////////
// Priest Scripts
class DispersionSpell : public Spell
{
public:
    DispersionSpell(Object* Caster, SpellInfo* info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo* info, bool triggered, Aura* aur) { return new DispersionSpell(Caster, info, triggered, aur); }

    void DoAfterHandleEffect(Unit* target, uint32_t /*i*/)
    {
        if (p_caster != NULL)
        {
            // Mana regeneration
            p_caster->castSpell(target, 60069, true);
            // Remove snares and movement impairing effects and make player immune to them
            p_caster->castSpell(target, 63230, true);
        }
    }
};

//////////////////////////////////////////////////////////////////////////////////////////
// Druid Scripts
class InnervateSpell : public Spell
{
public:
    InnervateSpell(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) { return new InnervateSpell(Caster, info, triggered, aur); }

    int32_t DoCalculateEffect(uint32_t i, Unit* target, int32_t value)
    {
        if (p_caster != NULL && i == 0 && target != NULL)
            value = (uint32_t)(p_caster->getBaseMana() * 0.225f);

        return value;
    }
};

//////////////////////////////////////////////////////////////////////////////////////////
// DeathKnight Scripts
class BloodPlagueSpell : public Spell
{
public:
    BloodPlagueSpell(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) { return new BloodPlagueSpell(Caster, info, triggered, aur); }

    int32_t DoCalculateEffect(uint32_t i, Unit* /*target*/, int32_t value)
    {
        if (p_caster != NULL && i == 0)
            value += (uint32_t)(p_caster->getCalculatedAttackPower() * 0.055 * 1.15);

        return value;
    }
};

class IcyTouchSpell : public Spell
{
public:
    IcyTouchSpell(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) { return new IcyTouchSpell(Caster, info, triggered, aur); }

    int32_t DoCalculateEffect(uint32_t i, Unit* /*target*/, int32_t value) override
    {
        if (p_caster != NULL && i == 0)
            value += (uint32_t)(p_caster->getCalculatedAttackPower() * 0.1);

        return value;
    }
};

class FrostFeverSpell : public Spell
{
public:
    FrostFeverSpell(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) { return new FrostFeverSpell(Caster, info, triggered, aur); }

    int32_t DoCalculateEffect(uint32_t i, Unit* /*target*/, int32_t value) override
    {
        if (p_caster != NULL && i == 0)
            value += (uint32_t)(p_caster->getCalculatedAttackPower() * 0.055 * 1.15);

        return value;
    }
};

class BloodBoilSpell : public Spell
{
public:
    BloodBoilSpell(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) { return new BloodBoilSpell(Caster, info, triggered, aur); }

    int32_t DoCalculateEffect(uint32_t i, Unit* target, int32_t value)
    {
        if (p_caster != NULL && i == 0)
        {
            int32_t ap = p_caster->getCalculatedAttackPower();

            value += (uint32_t)(ap * 0.08);

            // Does additional damage if target has diseases (http://www.tankspot.com/forums/f14/48814-3-1-blood-boil-mechanics-tested.html)
            if (target != NULL && (target->hasAurasWithId(55078) || target->hasAurasWithId(55095)))
                value += (uint32_t)(ap * 0.015 + 95);
        }

        return value;
    }
};

class BloodStrikeSpell : public Spell
{
public:
    BloodStrikeSpell(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo *info, bool triggered, Aura* aur) { return new BloodStrikeSpell(Caster, info, triggered, aur); }

    int32_t DoCalculateEffect(uint32_t /*i*/, Unit* target, int32_t value)
    {
        if (target != NULL)
        {
            uint32_t count = target->getAuraCountWithDispelType(DISPEL_DISEASE, m_caster->getGuid());
            if (count)
                value += value * count * (getSpellInfo()->calculateEffectValue(2)) / 200;
        }

        return value;
    }

    void DoAfterHandleEffect(Unit* target, uint32_t i)
    {
        if (p_caster == NULL || i != 1)
            return;

        uint32_t suddenDoom[] =
        {
            //SPELL_HASH_SUDDEN_DOOM
            49018,
            49529,
            49530,
            0
        };

        Aura* aur = p_caster->getAuraWithId(suddenDoom);
        if (aur == NULL)
            return;

        if (!Util::checkChance(aur->getSpellInfo()->getProcChance()))
            return;

        p_caster->castSpell(target, 47632, false);
    }
};

class DeathCoilSpell : public Spell
{
public:
    DeathCoilSpell(Object* Caster, SpellInfo* info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo* info, bool triggered, Aura* aur) { return new DeathCoilSpell(Caster, info, triggered, aur); }

    SpellCastResult canCast(const bool tolerate, uint32_t* parameter1, uint32_t* parameter2)
    {
        auto result = Spell::canCast(tolerate, parameter1, parameter2);

        if (result == SPELL_CAST_SUCCESS)
        {
            if (m_caster != NULL && m_caster->IsInWorld())
            {
                Unit* target = m_caster->getWorldMapUnit(m_targets.getUnitTargetGuid());

                if (target == NULL || !(m_caster->isValidAttackableTarget(target) || target->getRace() == RACE_UNDEAD))
                    result = SPELL_FAILED_BAD_TARGETS;
            }
        }

        return result;
    }
};

class RuneStrileSpell : public Spell
{
public:
    RuneStrileSpell(Object* Caster, SpellInfo* info, bool triggered, Aura* aur) : Spell(Caster, info, triggered, aur) {}

    static Spell* Create(Object* Caster, SpellInfo* info, bool triggered, Aura* aur) { return new RuneStrileSpell(Caster, info, triggered, aur); }

    void DoAfterHandleEffect(Unit* /*target*/, uint32_t /*i*/)
    {
        if (u_caster != NULL)
            u_caster->removeAllAurasById(56817);
    }
};

class BloodwormSpell : public Spell
{
public:
    BloodwormSpell(Object* caster, SpellInfo* info, bool triggered, Aura* aur) : Spell(caster, info, triggered, aur) {}

    static Spell* Create(Object* caster, SpellInfo* info, bool triggered, Aura* aur) { return new BloodwormSpell(caster, info, triggered, aur); }

    int32_t DoCalculateEffect(uint32_t i, Unit* /*target*/, int32_t value) override
    {
        // In WotLK, Bloodworms spawns 2-4 worms per proc; from Cataclysm onward (Blood Parasite), it spawns 1 (DBC default)
        if (i == 0 && !WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            return static_cast<int32_t>(2u + Util::getRandomUInt(2));

        return value;
    }
};

class VampiricBloodSpell : public Spell
{
public:
    VampiricBloodSpell(Object* caster, SpellInfo* info, bool triggered, Aura* aur) : Spell(caster, info, triggered, aur) {}

    static Spell* Create(Object* caster, SpellInfo* info, bool triggered, Aura* aur) { return new VampiricBloodSpell(caster, info, triggered, aur); }

    int32_t DoCalculateEffect(uint32_t i, Unit* /*target*/, int32_t value) override
    {
        // In WotLK, Effect 1 is flat SPELL_AURA_MOD_INCREASE_HEALTH calculated from max HP;
        // from Cataclysm onward, it uses percentage-based SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT directly
        if (i == 1 && u_caster != nullptr && !WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
        {
            const int64_t pct = static_cast<int64_t>(getSpellInfo()->getEffectBasePoints(static_cast<uint8_t>(i))) + 1;
            value = static_cast<int32_t>(static_cast<int64_t>(u_caster->getMaxHealth()) * pct / 100);
        }

        return value;
    }
};

class HeartStrikeSpell : public Spell
{
public:
    HeartStrikeSpell(Object* caster, SpellInfo* info, bool triggered, Aura* aur) : Spell(caster, info, triggered, aur) {}

    static Spell* Create(Object* caster, SpellInfo* info, bool triggered, Aura* aur) { return new HeartStrikeSpell(caster, info, triggered, aur); }

protected:
    void DoAfterHandleEffect(Unit* target, uint32_t i) override
    {
        if (p_caster == nullptr || target == nullptr || i != 1)
            return;

        // Sudden Doom (WotLK talent): Heart Strike has a chance to trigger a free Death Coil
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
            return;

        std::array<uint32_t, 4> suddenDoomRanks =
        {
            49018, // Rank 1
            49529, // Rank 2
            49530, // Rank 3
            0
        };

        const auto* const aur = p_caster->getAuraWithId(suddenDoomRanks.data());
        if (aur == nullptr)
            return;

        if (!Util::checkChance(aur->getSpellInfo()->getProcChance()))
            return;

        constexpr uint32_t SPELL_DEATH_COIL_TRIGGERED = 47632;
        p_caster->castSpell(target, SPELL_DEATH_COIL_TRIGGERED, true);
    }
};

void SpellMgr::setupSpellClassScripts()
{
    const auto addSpells = [this](auto creator, std::initializer_list<uint32_t> spellIds)
    {
        for (const uint32_t spellId : spellIds)
            addSpellById(spellId, creator);
    };

    const bool isAtLeastTbc = WoW::isServerContentAtLeast(WoW::Expansion::_TBC);
    const bool isAtLeastWotlk = WoW::isServerContentAtLeast(WoW::Expansion::_WotLK);
    const bool isWotlk = WoW::getContentExpansion(WoW::getServerExpansion()) == WoW::Expansion::_WotLK;
    const bool isBeforeCata = WoW::isServerContentBefore(WoW::Expansion::_Cata);
    const bool isBeforeMop = WoW::isServerContentBefore(WoW::Expansion::_Mop);
    const bool isBeforeLegion = WoW::isServerContentBefore(WoW::Expansion::_Legion);
    const bool isBeforeShadowlands = WoW::isServerContentBefore(WoW::Expansion::_Shadowlands);
    const bool isWowForever = WoW::isServerExpansion(WoW::Expansion::_WoWForever);

    //////////////////////////////////////////////////////////////////////////////////////////
    // Mage
    addSpellById(2120, FirestarterTalent::Create); // Rank 1

    if (isBeforeCata)
    {
        addSpells(&FirestarterTalent::Create, {2121, 8422, 8423, 10215, 10216}); // Ranks 2-6
        if (isAtLeastTbc)
            addSpellById(27086, &FirestarterTalent::Create); // Rank 7
        if (isWotlk)
            addSpells(&FirestarterTalent::Create, {42925, 42926}); // Ranks 8-9
    }

    addSpellById(5143, MissileBarrage::Create); // Rank 1

    if (isBeforeCata)
    {
        addSpells(&MissileBarrage::Create, {5144, 5145, 8416, 8417, 10211, 10212, 25345}); // Ranks 2-8
        if (isAtLeastTbc)
            addSpells(&MissileBarrage::Create, {27075, 38699, 38704}); // Ranks 9-11
        if (isWotlk)
            addSpells(&MissileBarrage::Create, {42843, 42846}); // Ranks 12-13
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    // Warrior

    //////////////////////////////////////////////////////////////////////////////////////////
    // Warlock

    //////////////////////////////////////////////////////////////////////////////////////////
    // Shaman
    if (!isWowForever) // Fire Nova is not available in WoW Forever
    {
        if (isBeforeShadowlands)
            addSpellById(1535, &FireNova::Create); // Rank 1
        if (isBeforeCata)
        {
            addSpells(&FireNova::Create, {8498, 8499, 11314, 11315}); // Ranks 2-5
            if (isAtLeastTbc)
                addSpells(&FireNova::Create, {25546, 25547}); // Ranks 6-7
            if (isWotlk)
                addSpells(&FireNova::Create, {61649, 61657}); // Ranks 8-9
        }
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    // Priest
    if (isAtLeastWotlk)
    {
        addSpellById(47585, &DispersionSpell::Create);
    }

    //////////////////////////////////////////////////////////////////////////////////////////
    // Druid
    addSpellById(29166, &InnervateSpell::Create);

    //////////////////////////////////////////////////////////////////////////////////////////
    // DeathKnight
    if (isAtLeastWotlk)
    {
        addSpellById(55078, &BloodPlagueSpell::Create);
        addSpellById(55095, &FrostFeverSpell::Create);
        addSpellById(47541, &DeathCoilSpell::Create); // Rank 1
        addSpellById(55233, &VampiricBloodSpell::Create);

        if (isBeforeMop)
            addSpellById(45902, &BloodStrikeSpell::Create); // Rank

        if (isBeforeLegion)
        {
            addSpellById(45477, &IcyTouchSpell::Create);
            addSpellById(48721, &BloodBoilSpell::Create); // Rank 1
            addSpellById(56815, &RuneStrileSpell::Create);
            addSpellById(50452, &BloodwormSpell::Create);
            addSpellById(55050, &HeartStrikeSpell::Create); // Rank 1
        }

        if (isWotlk)
        {
            addSpells(&BloodBoilSpell::Create, {49939, 49940, 49941}); // Ranks 2-4
            addSpells(&BloodStrikeSpell::Create, {49926, 49927, 49928, 49929, 49930}); // Ranks 2-6
            addSpells(&DeathCoilSpell::Create, {49892, 49893, 49894, 49895}); // Ranks 2-5
            addSpells(&HeartStrikeSpell::Create, {55258, 55259, 55260, 55261, 55262}); // Ranks 2-6
        }
    }
}
