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

#include "Spell.hpp"
#include "Spell/SpellInfo.hpp"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Creatures/Summons/Summon.hpp"
#include "Objects/Item.hpp"
#include "Management/ItemInterface.h"
#include "Objects/Units/Stats.h"
#include "Management/Battleground/Battleground.hpp"
#include "Storage/MySQLDataStore.hpp"
#include "Objects/Units/Players/PlayerClasses.hpp"
#include "Map/Management/MapMgr.hpp"
#include "SpellAura.hpp"
#include "Definitions/SpellModifierType.hpp"
#include "SpellHelpers.h"
#include "SpellMgr.hpp"
#include "Definitions/ProcFlags.hpp"
#include "Definitions/AuraInterruptFlags.hpp"
#include "Definitions/SpellSchoolConversionTable.hpp"
#include "Definitions/SpellTypes.hpp"
#include "Definitions/SpellMechanics.hpp"
#include "Definitions/PowerType.hpp"
#include "Definitions/SpellEffects.hpp"
#include "Logging/Logger.hpp"
#include "Management/Group.h"
#include "Management/ObjectMgr.hpp"
#include "Objects/Units/Creatures/Pet.h"
#include "Server/Packets/MsgChannelUpdate.h"
#include "Server/Packets/SmsgPlayerVehicleData.h"
#include "Server/Packets/SmsgSetForceReactions.h"
#include "Server/Packets/SmsgControlVehicle.h"
#include "Server/Packets/SmsgCancelCombat.h"
#include "Server/Script/ScriptMgr.hpp"
#include "Objects/Units/ThreatHandler.h"
#include "Objects/Units/Creatures/AIInterface.h"
#include "Server/WorldSession.h"
#include "Storage/WDB/WDBStores.hpp"
#include "Management/Battleground/BattlegroundDefines.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/GameObject.h"
#include "Objects/DynamicObject.hpp"
#include "Objects/Units/Creatures/Vehicle.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Utilities/CommonTime.hpp"
#include "Utilities/Narrow.hpp"
#include "Utilities/Random.hpp"
#include "Server/PacketBroadcast.hpp"
#include "Server/Packets/SmsgCancelAutoRepeat.h"
#include "Version/ObjectLayout.hpp"

using Version::ObjectField;
using Version::UnitField;

using namespace AscEmu::Packets;

using AscEmu::World::Spell::Helpers::decimalToMask;

//------------------------- Aura Effects -----------------------------

void Aura::SpellAuraModBaseResistance(AuraEffectModifier* aurEff, bool apply)
{
    SpellAuraModResistance(aurEff, apply);
    //both add/decrease some resistance difference is unknown
}

void Aura::SpellAuraModBaseResistancePerc(AuraEffectModifier* aurEff, bool apply)
{
    uint32_t Flag = aurEff->getEffectMiscValue();
    int32_t amt;
    if (apply)
    {
        amt = aurEff->getEffectDamage();
        if (amt > 0)
            mPositive = true;
        else
            mPositive = false;
    }
    else
        amt = -aurEff->getEffectDamage();

    for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; x++)
    {
        if (Flag & (((uint32_t)1) << x))
        {
            if (m_target->isPlayer())
            {
                if (aurEff->getEffectDamage() > 0)
                {
                    static_cast<Player*>(m_target)->m_baseResistanceModPctPos[x] += amt;
                }
                else
                {
                    static_cast<Player*>(m_target)->m_baseResistanceModPctNeg[x] -= amt;
                }
                static_cast<Player*>(m_target)->calcResistance(x);
            }
            else if (m_target->isCreature())
            {
                static_cast<Creature*>(m_target)->BaseResistanceModPct[x] += amt;
                static_cast<Creature*>(m_target)->CalcResistance(x);
            }
        }
    }
}

void Aura::SpellAuraBindSight(AuraEffectModifier* /*aurEff*/, bool apply)
{
    mPositive = true;
    // MindVision
    Player* caster = getPlayerCaster();
    if (caster == nullptr)
        return;

    if (apply)
        caster->setFarsightGuid(m_target->getGuid());
    else
        caster->setFarsightGuid(0);
}

void Aura::SpellAuraModPossess(AuraEffectModifier* /*aurEff*/, bool apply)
{
    Unit* caster = getPlayerCaster();

    if (apply)
    {
        if (caster != nullptr && caster->IsInWorld())
            caster->possess(m_target);
    }
    else
    {
        if (caster != nullptr && caster->IsInWorld())
        {
            caster->unPossess();
            m_target->removeAllAurasById(getSpellId());
        }

        // make sure Player::UnPossess() didn't fail, if it did we will just free the target here
        if (m_target->getCharmedByGuid() != 0)
        {
            if (m_target->isCreature())
            {
                m_target->setAItoUse(true);
                m_target->m_redirectSpellPackets = nullptr;
            }

            m_target->setCharmedByGuid(0);
            m_target->removeUnitFlags(UNIT_FLAG_PLAYER_CONTROLLED_CREATURE | UNIT_FLAG_PVP_ATTACKABLE);
            m_target->setFaction(m_target->getCharmTempVal());
        }
        else
        {
            //mob woke up and realized he was controlled. He will turn to controller and also notify the other mobs he is fighting that they should attack the caster
            //sadly i got only 3 test cases about this so i might be wrong :(
            //zack : disabled until tested
            m_target->getAIInterface()->eventChangeFaction(caster);
        }
    }
}

void Aura::SpellAuraModConfuse(AuraEffectModifier* aurEff, bool apply)
{
    Unit* u_caster = getUnitCaster();

    if (m_target->isTotem())
        return;

    if (apply)
    {
        if (u_caster == nullptr) return;

        // Check Mechanic Immunity
        if (m_target->m_mechanicsDispels[MECHANIC_DISORIENTED]
            || (m_spellInfo->getMechanicsType() == MECHANIC_POLYMORPHED && m_target->m_mechanicsDispels[MECHANIC_POLYMORPHED])
        )
        {
            m_flags |= 1 << aurEff->getEffectIndex();
            return;
        }
        mPositive = false;
        m_target->addUnitFlags(UNIT_FLAG_CONFUSED);
        m_target->interruptSpell();

        m_target->setAItoUse(true);
        m_target->setControlled(true, UNIT_STATE_CONFUSED);
        m_target->getThreatManager().evaluateSuppressed();

        if (p_target)
        {
            // this is a hackfix to stop player from moving -> see AIInterface::_UpdateMovement() Wander AI for more info
            p_target->sendClientControlPacket(m_target, 0);

            p_target->speedCheatDelay(getTimeLeft());
        }
    }
    else if ((m_flags & (1 << aurEff->getEffectIndex())) == 0) //add these checks to mods where immunity can cancel only 1 mod and not whole spell
    {
        m_target->setControlled(false, UNIT_STATE_CONFUSED);
        m_target->removeUnitFlags(UNIT_FLAG_CONFUSED);
        if (p_target)
            p_target->speedCheatReset();

        if (p_target)
        {
            // re-enable movement
            p_target->sendClientControlPacket(m_target, 1);

            m_target->setAItoUse(false);
        }
        else
        {
            m_target->getAIInterface()->onHostileAction(u_caster);
        }
    }
}

void Aura::SpellAuraModCharm(AuraEffectModifier* aurEff, bool apply)
{
    Player* caster = getPlayerCaster();
    if (caster == nullptr)
        return;
    if (!m_target->isCreature())
        return;

    Creature* target = static_cast<Creature*>(m_target);

    if (target->isTotem())
        return;

    mPositive = true; //we ignore the other 2 effect of this spell and force it to be a positive spell

    if (apply)
    {
        if ((int32_t)m_target->getLevel() > aurEff->getEffectDamage() || m_target->isPet())
            return;

        // this should be done properly
        if (target->GetEnslaveCount() >= 10)
            return;

        if (caster->getCharmGuid() != 0)
            return;

        m_target->addUnitStateFlag(UNIT_STATE_CHARMED);
        m_target->setCharmTempVal(m_target->getFactionTemplate());
        m_target->setFaction(caster->getFactionTemplate());
        m_target->getAIInterface()->Init(m_target, caster);
        m_target->setCharmedByGuid(caster->getGuid());
        caster->setCharmGuid(target->getGuid());
        //damn it, the other effects of enslave demon will agro him on us anyway :S
        m_target->getThreatManager().clearAllThreat();

        target->SetEnslaveCount(target->GetEnslaveCount() + 1);

        if (caster->getSession()) // crashfix
        {
            target->sendSpellsToController(caster, getMaxDuration());
            target->SetEnslaveSpell(m_spellInfo->getId());
        }
    }
    else
    {
        m_target->removeUnitStateFlag(UNIT_STATE_CHARMED);
        m_target->setFaction(m_target->getCharmTempVal());
        m_target->getThreatManager().clearAllThreat();
        m_target->getAIInterface()->Init(m_target);
        m_target->setCharmedByGuid(0);

        if (caster->getSession() != nullptr) // crashfix
        {
            caster->setCharmGuid(0);
            caster->sendEmptyPetSpellList();
            target->SetEnslaveSpell(0);
        }
    }
}

void Aura::SpellAuraModFear(AuraEffectModifier* aurEff, bool apply)
{
    Unit* u_caster = getUnitCaster();

    if (m_target->isCreature() &&
        (m_target->isTotem() || m_target->isRooted()))
        return;

    if (apply)
    {
        if (u_caster == nullptr) return;
        // Check Mechanic Immunity
        if (m_target->m_mechanicsDispels[MECHANIC_FLEEING])
        {
            m_flags |= 1 << aurEff->getEffectIndex();
            return;
        }

        mPositive = false;
        m_target->addUnitFlags(UNIT_FLAG_FLEEING);
        m_target->setAItoUse(true);
        m_target->getAIInterface()->handleEvent(EVENT_FEAR, u_caster, 0);
        m_target->m_fearModifiers++;
        if (p_target)
        {
            // this is a hackfix to stop player from moving -> see AIInterface::_UpdateMovement() Fear AI for more info
            p_target->sendClientControlPacket(m_target, 0);

            p_target->speedCheatDelay(getTimeLeft());
        }
    }
    else if ((m_flags & (1 << aurEff->getEffectIndex())) == 0) //add these checks to mods where immunity can cancel only 1 mod and not whole spell
    {
        m_target->m_fearModifiers--;

        if (m_target->m_fearModifiers <= 0)
        {
            m_target->removeUnitFlags(UNIT_FLAG_FLEEING);
            m_target->getAIInterface()->handleEvent(EVENT_UNFEAR, nullptr, 0);

            if (p_target)
            {
                // re-enable movement
                p_target->sendClientControlPacket(m_target, 1);

                m_target->setAItoUse(false);
                p_target->speedCheatReset();
            }
            else
            {
                m_target->getAIInterface()->onHostileAction(u_caster);
            }
        }
    }
}

void Aura::SpellAuraModAttackSpeed(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff == nullptr || m_target == nullptr)
        return;

    const auto damage = aurEff->getEffectDamage();
    mPositive = (damage >= 0);

    const auto amount = apply ? damage : -damage;
    m_target->modAttackSpeedModifier(MELEE, amount);

    //\ todo: Verify whether OFFHAND also needs to be modified in TBC+ (depending on modAttackSpeedModifier)
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        m_target->modAttackSpeedModifier(OFFHAND, amount);
        m_target->modAttackSpeedModifier(RANGED, amount);
    }

    if (const auto player = m_target->ToPlayer())
        player->updateStats();
}

void Aura::SpellAuraModThreatGenerated(AuraEffectModifier* aurEff, bool apply)
{
    aurEff->getEffectDamage() < 0 ? mPositive = true : mPositive = false;
    for (uint32_t x = 0; x < 7; x++)
    {
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
        {
            if (apply)
                m_target->modGeneratedThreatModifyer(x, aurEff->getEffectDamage());
            else
                m_target->modGeneratedThreatModifyer(x, -(aurEff->getEffectDamage()));
        }
    }
}

void Aura::SpellAuraModTaunt(AuraEffectModifier* /*aurEff*/, bool /*apply*/)
{
    Unit* m_caster = getUnitCaster();

    if (!m_caster || !m_caster->isAlive() || !m_target->isAlive() || !m_target->getThreatManager().canHaveThreatList())
        return;

    mPositive = false;

    m_target->getThreatManager().tauntUpdate();
}

void Aura::SpellAuraModDetaunt(AuraEffectModifier* /*aurEff*/, bool /*apply*/)
{
    Unit* caster = getUnitCaster();

    if (!caster || !caster->isAlive() || !m_target->isAlive() || !caster->getThreatManager().canHaveThreatList())
        return;

    caster->getThreatManager().tauntUpdate();
}

void Aura::SpellAuraModStun(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        // Check Mechanic Immunity
        // Stun is a tricky one... it's used for all different kinds of mechanics as a base Aura

        switch (m_spellInfo->getId())
        {
            //SPELL_HASH_ICE_BLOCK
            case 27619:
            case 36911:
            case 41590:
            case 45438:
            case 45776:
            case 46604:
            case 46882:
            case 56124:
            case 56644:
            case 62766:
            case 65802:
            case 69924:
                break;
            default:
            {
                if (isNegative())    // ice block stuns you, don't want our own spells to ignore stun effects
                {
                    if ((m_spellInfo->getMechanicsType() == MECHANIC_CHARMED &&  m_target->m_mechanicsDispels[MECHANIC_CHARMED])
                        || (m_spellInfo->getMechanicsType() == MECHANIC_INCAPACIPATED && m_target->m_mechanicsDispels[MECHANIC_INCAPACIPATED])

                        || (m_spellInfo->getMechanicsType() == MECHANIC_SAPPED && m_target->m_mechanicsDispels[MECHANIC_SAPPED])
                        || (m_target->m_mechanicsDispels[MECHANIC_STUNNED])
                        )
                    {
                        m_flags |= 1 << aurEff->getEffectIndex();
                        return;
                    }
                }
            } break;
        }
        mPositive = false;

        //\todo Zyres: is tis really the way this should work?
        m_target->m_rootCounter++;

        if (m_target->m_rootCounter == 1)
            m_target->setMoveRoot(true);

        m_target->removeAllAurasByAuraEffect(SPELL_AURA_MOD_STEALTH);

        m_target->m_stunned++;
        m_target->setControlled(true, UNIT_STATE_STUNNED);
        m_target->addUnitFlags(UNIT_FLAG_STUNNED);
        m_target->getThreatManager().evaluateSuppressed();

        // remove the current spell
        if (m_target->isCastingSpell())
        {
            m_target->interruptSpell();
        }

        //warrior talent - second wind triggers on stun and immobilize. This is not used as proc to be triggered always !
        Unit* caster = getUnitCaster();
        if (caster != nullptr)
        {
            caster->eventStunOrImmobilize(m_target);
            m_target->eventStunOrImmobilize(caster, true);
        }
    }
    else if ((m_flags & (1 << aurEff->getEffectIndex())) == 0)   //add these checks to mods where immunity can cancel only 1 mod and not whole spell
    {
        //\todo Zyres: is tis relly the way this should work?
        m_target->m_rootCounter--;

        if (m_target->m_rootCounter == 0)
            m_target->setMoveRoot(false);

        m_target->m_stunned--;

        if (m_target->m_stunned == 0)
        {
            m_target->setControlled(false, UNIT_STATE_STUNNED);
            m_target->removeUnitFlags(UNIT_FLAG_STUNNED);
        }

        // attack them back.. we seem to lose this sometimes for some reason
        if (m_target->isCreature())
        {
            Unit* target = getUnitCaster();
            if (m_target->getAIInterface()->getCurrentTarget() != nullptr)
                target = m_target->getAIInterface()->getCurrentTarget();

            if (target == nullptr)
                return;

            m_target->getAIInterface()->onHostileAction(target, nullptr);
        }
    }

    /*
        if (apply)
        {
        switch(this->m_spellProto->getId())
        {
        case 652:
        case 2070:
        case 6770:
        case 6771:
        case 11297:
        case 11298:
        {
        // sap
        Unit* c = getUnitCaster();
        if (c)
        c->removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_START_ATTACK);  // remove stealth
        }break;
        case 1776:
        case 1777:
        case 1780:
        case 1781:
        case 8629:
        case 8630:
        case 11285:
        case 11286:
        case 11287:
        case 11288:
        case 12540:
        case 13579:
        case 24698:
        case 28456:
        {
        // gouge
        Unit* c = getUnitCaster();
        if (c && c->getObjectTypeId() == TYPEID_PLAYER)
        {
        //TO< Player* >(c)->CombatModeDelay = 10;
        TO< Player* >(c)->EventAttackStop();
        c->smsg_AttackStop(m_target);
        c->removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_START_ATTACK);  // remove stealth
        }
        }
        }
        }*/
}

void Aura::SpellAuraModDamageDone(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val;

    if (m_target->isPlayer())
    {
        if (aurEff->getEffectDamage() > 0)
        {
            if (apply)
            {
                mPositive = true;
                val = aurEff->getEffectDamage();
            }
            else
            {
                val = -aurEff->getEffectDamage();
            }

            for (uint16_t x = 0; x < 7; ++x)
            {
                if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                    dynamic_cast<Player*>(m_target)->modModDamageDonePositive(x, val);
            }
        }
        else
        {
            if (apply)
            {
                mPositive = false;
                val = -aurEff->getEffectDamage();
            }
            else
            {
                val = aurEff->getEffectDamage();
            }

            for (uint16_t x = 0; x < 7; ++x)
            {
                if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                    dynamic_cast<Player*>(m_target)->modModDamageDoneNegative(x, val);
            }
        }
    }
    else if (m_target->isCreature())
    {
        if (aurEff->getEffectDamage() > 0)
        {
            if (apply)
            {
                mPositive = true;
                val = aurEff->getEffectDamage();
            }
            else
            {
                val = -aurEff->getEffectDamage();
            }
        }
        else
        {
            if (apply)
            {
                mPositive = false;
                val = aurEff->getEffectDamage();
            }
            else
            {
                val = -aurEff->getEffectDamage();
            }
        }

        for (uint32_t x = 0; x < 7; ++x)
        {
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                static_cast< Creature* >(m_target)->ModDamageDone[x] += val;
        }
    }

    if (aurEff->getEffectMiscValue() & 1)
        m_target->calculateDamage();
}

void Aura::SpellAuraModDamageTaken(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val = (apply) ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();
    for (uint32_t x = 0; x < 7; x++)
    {
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
        {
            m_target->m_damageTakenMod[x] += val;
        }
    }
}

void Aura::SpellAuraDamageShield(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        mPositive = true;
        DamageProc ds;// = new DamageShield();
        ds.m_damage = aurEff->getEffectDamage();
        ds.m_spellId = getSpellInfo()->getId();
        ds.m_school = getSpellInfo()->getFirstSchoolFromSchoolMask();
        ds.m_flags = PROC_ON_TAKEN_MELEE_HIT | PROC_ON_TAKEN_MELEE_SPELL_HIT; //maybe later we might want to add other flags too here
        ds.owner = (void*)this;
        m_target->m_damageShields.push_back(ds);
    }
    else
    {
        for (std::list<struct DamageProc>::iterator i = m_target->m_damageShields.begin(); i != m_target->m_damageShields.end(); ++i)
        {
            if (i->owner == this)
            {
                m_target->m_damageShields.erase(i);
                return;
            }
        }
    }
}

namespace
{
    constexpr bool isStealthSpell(uint32_t spellId) noexcept
    {
        switch (spellId)
        {
            // SPELL_HASH_STEALTH
            case 1784: case 1785: case 1786: case 1787: case 8822:
            case 30831: case 30991: case 31526: case 31621: case 32199:
            case 32615: case 34189: case 42347: case 42866: case 42943:
            case 52188: case 58506:
                return true;
            default:
                return false;
        }
    }

    constexpr bool isVanishSpell(uint32_t spellId) noexcept
    {
        switch (spellId)
        {
            // SPELL_HASH_VANISH
            case 1856: case 1857: case 11327: case 11329: case 24223:
            case 24228: case 24229: case 24230: case 24231: case 24232:
            case 24233: case 24699: case 26888: case 26889: case 27617:
            case 29448: case 31619: case 35205: case 39667: case 41476:
            case 41479: case 44290: case 55964: case 71400:
                return true;
            default:
                return false;
        }
    }
}

void Aura::SpellAuraModStealth(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff == nullptr || m_target == nullptr || m_spellInfo == nullptr)
        return;

    const uint32_t spellId = m_spellInfo->getId();

    if (apply)
    {
        //Overkill must proc only if we aren't already stealthed, also refreshing duration.
        if (!m_target->isStealthed() && m_target->hasAurasWithId(58426))
        {
            if (Aura* buff = m_target->getAuraWithId(58427))
            {
                // Spell Overkill - in stealth and 20 seconds after stealth +30% energy regeneration - -1 duration => hacky infinity
                buff->setMaxDuration(-1);
                buff->refreshOrModifyStack();
            }
            else
            {
                m_target->castSpell(m_target, 58427, true);
            }
        }

        if (p_target != nullptr && p_target->hasBgFlag())
        {
            if (const auto battleground = p_target->getBattleground())
            {
                const auto bgType = battleground->getType();
                if (bgType == BattlegroundDef::TYPE_WARSONG_GULCH || bgType == BattlegroundDef::TYPE_EYE_OF_THE_STORM)
                    battleground->HookOnFlagDrop(p_target);
            }
        }

        mPositive = true;
        m_target->addStandStateFlags(UNIT_STAND_FLAGS_CREEP);

        if (p_target != nullptr && !WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
            p_target->addAuraVision(AURA_VISION_STEALTH);

        m_target->removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_STEALTH | AURA_INTERRUPT_ON_INVINCIBLE);
        m_target->modStealthLevel(StealthFlag(aurEff->getEffectMiscValue()), aurEff->getEffectDamage());

        // Hack fix for vanish stuff
        if (p_target != nullptr && isVanishSpell(spellId))
        {
            //\todo: Guard or snapshot the in-range objects set before iterating, as interruptSpellWithSpellType can trigger scripts that invalidate iterators
            for (const auto& iter : m_target->getInRangeObjectsSet())
            {
                if (iter == nullptr || !iter->isCreatureOrPlayer())
                    continue;

                auto* unit = static_cast<Unit*>(iter);
                if (!unit->isAlive())
                    continue;

                if (unit->isCastingSpell())
                {
                    for (uint8_t i = 0; i < CURRENT_SPELL_MAX; ++i)
                    {
                        const auto spellType = static_cast<CurrentSpellType>(i);
                        Spell* curSpell = unit->getCurrentSpell(spellType);
                        if (curSpell != nullptr && curSpell->getUnitTarget() == m_target)
                            unit->interruptSpellWithSpellType(spellType);
                    }
                }

                if (unit->getThreatManager().canHaveThreatList())
                    unit->getThreatManager().clearThreat(m_target);
            }

            m_target->getCombatHandler().clearCombat();

            SpellMechanic mechanicList[] =
            {
                MECHANIC_ROOTED,
                MECHANIC_ENSNARED,
                MECHANIC_NONE,
            };
            m_target->removeAllAurasBySpellMechanic(mechanicList, true);

            p_target->castSpell(p_target, 1784, true);
            p_target->dismount();
        }
    }
    else
    {
        m_target->modStealthLevel(StealthFlag(aurEff->getEffectMiscValue()), -aurEff->getEffectDamage());

        if (!isVanishSpell(spellId))
        {
            m_target->removeStandStateFlags(UNIT_STAND_FLAGS_CREEP);

            if (p_target != nullptr)
            {
                if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
                    p_target->removeAuraVision(AURA_VISION_STEALTH);

                p_target->sendSpellCooldownEventPacket(spellId);

                if (p_target->m_outStealthDamageBonusPeriod && p_target->m_outStealthDamageBonusPct)
                    p_target->m_outStealthDamageBonusTimer = static_cast<uint32_t>(UNIXTIME) + p_target->m_outStealthDamageBonusPeriod;
            }
        }

        if (isStealthSpell(spellId))
        {
            for (const auto& aur : m_target->getPositiveAuraRange())
            {
                if (aur == nullptr || aur->getSpellInfo() == nullptr)
                    continue;

                const auto aurSpellInfo = aur->getSpellInfo();
                if (aurSpellInfo->getEffectApplyAuraName(0) == SPELL_AURA_DUMMY)
                    continue;

                uint32_t durationMs = 0;
                switch (aurSpellInfo->getId())
                {
                    // SPELL_HASH_MASTER_OF_SUBTLETY
                    case 31221: case 31222: case 31223: case 31665: case 31666:
                        durationMs = TimeVarsMs::Second * 6;
                        break;

                    // SPELL_HASH_OVERKILL (only the active buff 58427, not passive talent 58426)
                    case 58427:
                        durationMs = TimeVarsMs::Second * 20;
                        break;

                    default:
                        break;
                }

                if (durationMs != 0)
                {
                    aur->setTimeLeft(durationMs);
                    aur->refreshOrModifyStack();
                }
            }
        }
    }

    if (m_target->IsInWorld())
    {
        if (const auto map = m_target->getWorldMap())
        {
            map->refreshVisibilityForObject(m_target);
            map->queueUnitAwareness(m_target, UnitAwarenessSignal::StealthChanged);
        }
    }
}

void Aura::SpellAuraModStealthDetection(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->modStealthDetection(StealthFlag(aurEff->getEffectMiscValue()), aurEff->getEffectDamage());
    else
        m_target->modStealthDetection(StealthFlag(aurEff->getEffectMiscValue()), -aurEff->getEffectDamage());

    if (m_target->IsInWorld())
        m_target->getWorldMap()->queueUnitAwareness(m_target, UnitAwarenessSignal::DetectionChanged);
}

void Aura::SpellAuraModInvisibility(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff == nullptr || m_target == nullptr || m_spellInfo == nullptr)
        return;

    if (m_spellInfo->getEffect(aurEff->getEffectIndex()) == SPELL_EFFECT_APPLY_FRIEND_AREA_AURA) ///\todo WTF is this crap? TODO clean this
        return;

    mPositive = true;

    const auto amount = apply ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();
    m_target->modInvisibilityLevel(static_cast<InvisibilityFlag>(aurEff->getEffectMiscValue()), amount);

    // Mage Invisibility self visual (pre-MoP)
    if (getSpellId() == 32612 && !WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        if (const auto player = m_target->ToPlayer())
        {
            if (apply)
                player->addAuraVision(AURA_VISION_INVISIBILITY);
            else
                player->removeAuraVision(AURA_VISION_INVISIBILITY);
        }
    }

    if (apply)
        m_target->removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_INVINCIBLE);

    if (m_target->IsInWorld())
    {
        if (const auto map = m_target->getWorldMap())
        {
            map->refreshVisibilityForObject(m_target);
            map->queueUnitAwareness(m_target, UnitAwarenessSignal::InvisibilityChanged);
        }
    }
}

void Aura::SpellAuraModInvisibilityDetection(AuraEffectModifier* aurEff, bool apply)
{
    //Always Positive

    if (aurEff->getEffectMiscValue() < INVIS_FLAG_TOTAL)
    {
        if (apply)
        {
            m_target->modInvisibilityDetection(InvisibilityFlag(aurEff->getEffectMiscValue()), aurEff->getEffectDamage());
            mPositive = true;
        }
        else
            m_target->modInvisibilityDetection(InvisibilityFlag(aurEff->getEffectMiscValue()), -aurEff->getEffectDamage());

        if (m_target->isPlayer())
        {
            if (m_target->IsInWorld())
                m_target->getWorldMap()->refreshVisibilityForObject(m_target);
        }

        if (m_target->IsInWorld())
            m_target->getWorldMap()->queueUnitAwareness(m_target, UnitAwarenessSignal::DetectionChanged);
    }
}

void Aura::SpellAuraModResistance(AuraEffectModifier* aurEff, bool apply)
{
    uint32_t Flag = aurEff->getEffectMiscValue();
    int32_t amt;
    if (apply)
    {
        amt = aurEff->getEffectDamage();
        if (amt < 0)//don't change it
            mPositive = false;
        else
            mPositive = true;
    }
    else
        amt = -aurEff->getEffectDamage();
    Unit* caster = getUnitCaster();
    if (isNegative() && caster != nullptr && m_target->isCreature())
        m_target->getAIInterface()->onHostileAction(caster);

    if (m_target->isPlayer())
    {
        for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; x++)
        {
            if (Flag & (((uint32_t)1) << x))
            {
                if (aurEff->getEffectDamage() > 0)
                    static_cast<Player*>(m_target)->m_flatResistanceModifierPos[x] += amt;
                else
                    static_cast<Player*>(m_target)->m_flatResistanceModifierNeg[x] -= amt;
                static_cast<Player*>(m_target)->calcResistance(x);
            }
        }
    }
    else if (m_target->isCreature())
    {
        for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; x++)
        {
            if (Flag & (((uint32_t)1) << (uint32_t)x))
            {
                static_cast< Creature* >(m_target)->FlatResistanceMod[x] += amt;
                static_cast< Creature* >(m_target)->CalcResistance(x);
            }
        }
    }
}

void Aura::SpellAuraModPacify(AuraEffectModifier* /*aurEff*/, bool apply)
{
    // Can't Attack
    if (apply)
    {
        if (m_spellInfo->getId() == 24937 || m_spellInfo->getId() == 41450) //SPELL_HASH_BLESSING_OF_PROTECTION
            mPositive = true;
        else
            mPositive = false;

        m_target->m_pacified++;
        m_target->addUnitFlags(UNIT_FLAG_PACIFIED);
    }
    else
    {
        m_target->m_pacified--;

        if (m_target->m_pacified == 0)
        {
            m_target->removeUnitFlags(UNIT_FLAG_PACIFIED);
        }
    }
}

void Aura::SpellAuraModRoot(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        // Check Mechanic Immunity
        if (m_target->m_mechanicsDispels[MECHANIC_ROOTED])
        {
            m_flags |= 1 << aurEff->getEffectIndex();
            return;
        }

        mPositive = false;

        //\todo Zyres: is this relly the way this should work?
        m_target->m_rootCounter++;

        if (m_target->m_rootCounter == 1)
            m_target->setControlled(true, UNIT_STATE_ROOTED);

        //warrior talent - second wind triggers on stun and immobilize. This is not used as proc to be triggered always !
        Unit* caster = getUnitCaster();
        if (caster != nullptr)
        {
            caster->eventStunOrImmobilize(m_target);
            m_target->eventStunOrImmobilize(caster, true);
        }

        if (getSpellInfo()->getSchoolMask() & SCHOOL_MASK_FROST && !m_target->m_ascFrozen++)
            m_target->addAuraStateAndAuras(AURASTATE_FLAG_FROZEN);

        ///\todo -Supalosa- TODO: Mobs will attack nearest enemy in range on aggro list when rooted. */
    }
    else if ((m_flags & (1 << aurEff->getEffectIndex())) == 0) //add these checks to mods where immunity can cancel only 1 mod and not whole spell
    {
        //\todo Zyres: is this relly the way this should work?
        m_target->m_rootCounter--;

        if (m_target->m_rootCounter == 0)
            m_target->setControlled(false, UNIT_STATE_ROOTED);

        if (m_target->isCreature())
            m_target->getAIInterface()->onHostileAction(getUnitCaster());

        if (getSpellInfo()->getSchoolMask() & SCHOOL_MASK_FROST && !--m_target->m_ascFrozen)
            m_target->removeAuraStateAndAuras(AURASTATE_FLAG_FROZEN);
    }
}

void Aura::SpellAuraModSilence(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
    {
        m_target->m_silenced++;
        m_target->addUnitFlags(UNIT_FLAG_SILENCED);

        // Interrupt target's current casted spell (either channeled or generic spell with cast time)
        if (m_target->isCastingSpell(false, true))
        {
            if (m_target->getCurrentSpell(CURRENT_CHANNELED_SPELL) != nullptr && m_target->getCurrentSpell(CURRENT_CHANNELED_SPELL)->getCastTimeLeft() > 0)
            {
                m_target->interruptSpellWithSpellType(CURRENT_CHANNELED_SPELL);
            }
            // No need to check cast time for generic spells, checked already in Object::isCastingSpell()
            else if (m_target->getCurrentSpell(CURRENT_GENERIC_SPELL) != nullptr)
            {
                m_target->interruptSpellWithSpellType(CURRENT_GENERIC_SPELL);
            }
        }
    }
    else
    {
        m_target->m_silenced--;

        if (m_target->m_silenced == 0)
        {
            m_target->removeUnitFlags(UNIT_FLAG_SILENCED);
        }
    }
}

void Aura::SpellAuraReflectSpells(AuraEffectModifier* aurEff, bool apply)
{
    m_target->removeReflect(getSpellId(), apply);

    if (apply)
    {
        m_target->m_reflectSpellSchool.emplace_back(std::make_unique<ReflectSpellSchool>(getSpellId(), m_spellInfo->getProcCharges(), -1, aurEff->getEffectDamage(), false));
    }
}

void Aura::SpellAuraModStat(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    const int32_t stat = aurEff->getEffectMiscValue();
    if (stat < -1 || stat >= 5)
        return;

    const int32_t damage = aurEff->getEffectDamage();
    if (apply)
        mPositive = (damage >= 0);

    if (damage == 0)
        return;

    const int32_t val = apply ? damage : -damage;
    const uint8_t startStat = (stat == -1) ? 0 : static_cast<uint8_t>(stat);
    const uint8_t endStat = (stat == -1) ? 5 : startStat + 1;

    if (auto* player = m_target->ToPlayer())
    {
        for (uint8_t x = startStat; x < endStat; ++x)
        {
            if (damage > 0)
                player->m_flatStatModPos[x] += val;
            else
                player->m_flatStatModNeg[x] -= val;

            player->calcStat(x);
        }

        player->updateStats();
        player->updateChances();
    }
    else if (m_target->isCreature())
    {
        auto* creature = static_cast<Creature*>(m_target);
        for (uint8_t x = startStat; x < endStat; ++x)
        {
            creature->FlatStatMod[x] += val;
            creature->CalcStat(x);
        }
    }
}

void Aura::SpellAuraModSkill(AuraEffectModifier* aurEff, bool apply)
{
    if (m_target->isPlayer())
    {
        const auto skillLine = static_cast<uint16_t>(aurEff->getEffectMiscValue());
        const auto amount = static_cast<int16_t>(aurEff->getEffectDamage());
        if (apply)
        {
            if (!p_target->hasSkillLine(skillLine))
            {
                aurEff->setEffectActive(false);
                return;
            }

            mPositive = true;
            static_cast<Player*>(m_target)->modifySkillBonus(skillLine, amount, false);
        }
        else
            static_cast<Player*>(m_target)->modifySkillBonus(skillLine, -amount, false);

        static_cast<Player*>(m_target)->updateStats();
    }
}

void Aura::SpellAuraModIncreaseSpeed(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->m_speedModifier += aurEff->getEffectDamage();
    else
        m_target->m_speedModifier -= aurEff->getEffectDamage();

    m_target->updateSpeed();
}

void Aura::SpellAuraModIncreaseMountedSpeed(AuraEffectModifier* aurEff, bool apply)
{
    if ((getSpellId() == 68768 || getSpellId() == 68769) && p_target != nullptr)
    {
        int32_t newspeed = 0;

        if (p_target->getSkillLineCurrent(SKILL_RIDING, true) >= 150)
            newspeed = 100;
        else if (p_target->getSkillLineCurrent(SKILL_RIDING, true) >= 75)
            newspeed = 60;

        aurEff->setEffectDamage(newspeed); // EffectBasePoints + 1 (59+1 and 99+1)
    }

    if (apply)
    {
        mPositive = true;
        m_target->m_mountedspeedModifier += aurEff->getEffectDamage();
    }
    else
        m_target->m_mountedspeedModifier -= aurEff->getEffectDamage();
    m_target->updateSpeed();
}

void Aura::SpellAuraModCreatureRangedAttackPower(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        for (uint32_t x = 0; x < 11; x++)
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                m_target->m_creatureRangedAttackPowerMod[x + 1] += aurEff->getEffectDamage();
        if (aurEff->getEffectDamage() < 0)
            mPositive = false;
        else
            mPositive = true;
    }
    else
    {
        for (uint32_t x = 0; x < 11; x++)
        {
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
            {
                m_target->m_creatureRangedAttackPowerMod[x + 1] -= aurEff->getEffectDamage();
            }
        }
    }
    m_target->calculateDamage();
}

void Aura::SpellAuraModDecreaseSpeed(AuraEffectModifier* aurEff, bool apply)
{
    //there can not be 2 slow downs only most powerful is applied
    if (apply)
    {
        // Check Mechanic Immunity
        if (m_target->m_mechanicsDispels[MECHANIC_ENSNARED])
        {
            m_flags |= 1 << aurEff->getEffectIndex();
            return;
        }
        switch (m_spellInfo->getId())
        {
            // SPELL_HASH_STEALTH
            case 1784:
            case 1785:
            case 1786:
            case 1787:
            case 8822:
            case 30831:
            case 30991:
            case 31526:
            case 31621:
            case 32199:
            case 32615:
            case 34189:
            case 42347:
            case 42866:
            case 42943:
            case 52188:
            case 58506:
                mPositive = true;
                break;

            // SPELL_HASH_DAZED
            case 1604:
            case 5101:
            case 13496:
            case 15571:
            case 29703:
            case 35955:
            case 50259:
            case 50411:
            case 51372:
                mPositive = false;
                break;

            default:
                /* burlex: this would be better as a if (caster is hostile to target) then effect = negative) */
                if (m_casterGuid != m_target->getGuid())
                    mPositive = false;
                break;
        }

        //let's check Mage talents if we proc anything
        if (m_spellInfo->getSchoolMask() & SCHOOL_MASK_FROST)
        {
            //yes we are freezing the bastard, so can we proc anything on this ?
            Unit* caster = getUnitCaster();
            if (caster != nullptr && caster->isPlayer())
                caster->eventChill(m_target);
            if (m_target->isPlayer() && caster)
                m_target->eventChill(caster, true);
        }
        m_target->speedReductionMap.insert(std::make_pair(m_spellInfo->getId(), aurEff->getEffectDamage()));
        //m_target->m_slowdown=this;
        //m_target->m_speedModifier += aurEff->getEffectDamage();
    }
    else if ((m_flags & (1 << aurEff->getEffectIndex())) == 0) //add these checks to mods where immunity can cancel only 1 mod and not whole spell
    {
        std::map< uint32_t, int32_t >::iterator itr = m_target->speedReductionMap.find(m_spellInfo->getId());
        if (itr != m_target->speedReductionMap.end())
            m_target->speedReductionMap.erase(itr);
        //m_target->m_speedModifier -= aurEff->getEffectDamage();
        //m_target->m_slowdown= NULL;
    }
    if (m_target->getSpeedDecrease())
        m_target->updateSpeed();
}

void Aura::UpdateAuraModDecreaseSpeed(AuraEffectModifier* aurEff)
{
    if (m_target->m_mechanicsDispels[MECHANIC_ENSNARED])
    {
        m_flags |= 1 << aurEff->getEffectIndex();
        return;
    }

    //let's check Mage talents if we proc anything
    if (m_spellInfo->getSchoolMask() & SCHOOL_MASK_FROST)
    {
        //yes we are freezing the bastard, so can we proc anything on this ?
        Unit* caster = getUnitCaster();
        if (caster && caster->isPlayer())
            caster->eventChill(m_target);
        if (m_target->isPlayer() && caster)
            m_target->eventChill(caster, true);
    }
}

void Aura::SpellAuraModIncreaseHealth(AuraEffectModifier* aurEff, bool apply)
{
    int32_t amt;

    if (apply)
    {
        //threat special cases. We should move these to scripted spells maybe
        switch (m_spellInfo->getId())
        {
            case 23782: // Gift of Life
                aurEff->setEffectDamage(1500);
                break;
            case 12976: // Last Stand
                aurEff->setEffectDamage((int32_t)(m_target->getMaxHealth() * 0.3));
                break;
        }
        mPositive = true;
        amt = aurEff->getEffectDamage();
    }
    else
        amt = -aurEff->getEffectDamage();

    if (m_target->isPlayer())
    {
        //maybe we should not adjust hitpoints too but only maximum health
        static_cast< Player* >(m_target)->setHealthFromSpell(static_cast< Player* >(m_target)->getHealthFromSpell() + amt);
        static_cast< Player* >(m_target)->updateStats();
        if (apply)
            m_target->modHealth(amt);
        else
        {
            if ((int32_t)m_target->getHealth() > -amt) //watch it on remove value is negative
                m_target->modHealth(amt);
            else m_target->setHealth(1); //do not kill player but do strip him good
        }
    }
    else
        m_target->modMaxHealth(amt);
}

void Aura::SpellAuraModIncreaseEnergy(AuraEffectModifier* aurEff, bool apply)
{
    mPositive = true;
    //uint32_t powerField,maxField ;
    //uint8_t powerType = m_target->GetPowerType();

    /*if (powerType == POWER_TYPE_MANA) // Mana
    {
    powerField = UNIT_FIELD_POWER1;
    maxField = UNIT_FIELD_MAXPOWER1;
    }
    else if (powerType == POWER_TYPE_RAGE) // Rage
    {
    powerField = UNIT_FIELD_POWER2;
    maxField = UNIT_FIELD_MAXPOWER2;
    }
    else if (powerType == POWER_TYPE_ENERGY) // Energy
    {
    powerField = UNIT_FIELD_POWER4;
    maxField = UNIT_FIELD_MAXPOWER4;
    }
    else // Capt: if we can not use identify the type: do nothing
    return; */

    int32_t amount = apply ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();
    auto modValue = static_cast<PowerType>(aurEff->getEffectMiscValue());
    m_target->modMaxPower(modValue, amount);
    m_target->modPower(modValue, amount);

    if (modValue == 0 && m_target->isPlayer())
    {
        static_cast<Player*>(m_target)->setManaFromSpell(static_cast<Player*>(m_target)->getManaFromSpell() + amount);
    }
}

void Aura::SpellAuraModEffectImmunity(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (m_spellInfo->getId() == 24937)
        mPositive = true;

    if (!apply)
    {
        if (m_spellInfo->getId() == 23333 || m_spellInfo->getId() == 23335 || m_spellInfo->getId() == 34976)
        {
            Player* plr = getPlayerCaster();
            if (plr == nullptr || plr->getBattleground() == nullptr)
                return;

            plr->getBattleground()->HookOnFlagDrop(plr);
        }
    }
}

void Aura::SpellAuraModStateImmunity(AuraEffectModifier* /*aurEff*/, bool /*apply*/)
{
    //%50 chance to dispel 1 magic effect on target
    //23922
}

void Aura::SpellAuraModSchoolImmunity(AuraEffectModifier* aurEff, bool apply)
{
    switch (m_spellInfo->getId())
    {
        //SPELL_HASH_DIVINE_SHIELD
        case 642:
        case 13874:
        case 29382:
        case 33581:
        case 40733:
        case 41367:
        case 54322:
        case 63148:
        case 66010:
        case 67251:
        case 71550:
        //SPELL_HASH_ICE_BLOCK
        case 27619:
        case 36911:
        case 41590:
        case 45438:
        case 45776:
        case 46604:
        case 46882:
        case 56124:
        case 56644:
        case 62766:
        case 65802:
        case 69924:
            {
                if (apply)
                {
                    if (!m_target->isAlive())
                        return;

                    for (const auto& pAura : m_target->getNegativeAuraRange())
                    {
                        if (pAura.get() != this &&
                            pAura != nullptr &&
                            !pAura->isPassive() &&
                            pAura->isNegative() &&
                            !(pAura->getSpellInfo()->getAttributes() & ATTRIBUTES_IGNORE_INVULNERABILITY))
                        {
                            pAura->removeAura();
                        }
                    }
                }
            } break;
    }

    switch (m_spellInfo->getId())
    {
        //SPELL_HASH_DIVINE_SHIELD
        case 642:
        case 13874:
        case 29382:
        case 33581:
        case 40733:
        case 41367:
        case 54322:
        case 63148:
        case 66010:
        case 67251:
        case 71550:
        //SPELL_HASH_BLESSING_OF_PROTECTION
        case 41450:
        //SPELL_HASH_ICE_BLOCK
        case 27619:
        case 36911:
        case 41590:
        case 45438:
        case 45776:
        case 46604:
        case 46882:
        case 56124:
        case 56644:
        case 62766:
        case 65802:
        case 69924:
            {
                if (apply)
                    m_target->removeAllAurasByAuraInterruptFlag(AURA_INTERRUPT_ON_INVINCIBLE);
            } break;
    }

    if (apply)
    {
        //fix me may be negative
        Unit* c = getUnitCaster();
        if (c)
        {
            if (c->isValidAttackableTarget(m_target))
                mPositive = false;
            else mPositive = true;
        }
        else
            mPositive = true;

        sLogger.debug("SpellAuraModSchoolImmunity called with misValue = {:x}", aurEff->getEffectMiscValue());
        m_target->removeAllAurasBySchoolMask(static_cast<SchoolMask>(getSpellInfo()->getSchoolMask()), true, true);
        for (uint8_t i = 0; i < TOTAL_SPELL_SCHOOLS; i++)
        {
            if (aurEff->getEffectMiscValue() & (1 << i))
            {
                m_target->m_schoolImmunityList[i]++;
            }
        }
        m_target->getThreatManager().evaluateSuppressed();
    }
    else
    {
        for (uint8_t i = 0; i < TOTAL_SPELL_SCHOOLS; i++)
        {
            if (aurEff->getEffectMiscValue() & (1 << i) &&
                m_target->m_schoolImmunityList[i] > 0)
            {
                m_target->m_schoolImmunityList[i]--;
            }
        }
    }
}

void Aura::SpellAuraModDmgImmunity(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
        m_target->getThreatManager().evaluateSuppressed();
}

void Aura::SpellAuraModDispelImmunity(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff->getEffectMiscValue() < 10)
    {
        if (apply)
            m_target->m_dispels[aurEff->getEffectMiscValue()]++;
        else
            m_target->m_dispels[aurEff->getEffectMiscValue()]--;

        if (apply)
        {
            for (const auto& aur : m_target->getPositiveAuraRange())
            {
                // HACK FIX FOR: 41425 and 25771
                if (aur && aur->getSpellId() != 41425 && aur->getSpellId() != 25771)
                    if (aur->getSpellInfo()->getDispelType() == (uint32_t)aurEff->getEffectMiscValue())
                        aur->removeAura();
            }
        }
    }
}

void Aura::SpellAuraProcTriggerSpell(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff == nullptr || m_target == nullptr)
        return;

    const auto spellInfo = getSpellInfo();
    if (spellInfo == nullptr)
        return;

    const uint32_t auraSpellId = spellInfo->getId();
    const uint32_t triggerSpellId = spellInfo->getEffectTriggerSpell(aurEff->getEffectIndex());
    if (triggerSpellId == 0)
    {
        sLogger.debug("Warning! trigger spell is null for spell {}", auraSpellId);
        return;
    }

    if (apply)
    {
        // Initialize proc mask
        //\ todo: investigate why blizzard is using random spells in the proc mask
        // for example: druid talent earth and moon should proc from Wrath and Starfire
        // however dbc proc mask has Moonfire and Starfall
        // another example: warrior talent juggernaut should proc from Charge
        // dbc proc mask has Slam

        //groupRelation[0] = getSpellInfo()->getEffectSpellClassMask(aurEff->getEffectIndex(), 0);
        //groupRelation[1] = getSpellInfo()->getEffectSpellClassMask(aurEff->getEffectIndex(), 1);
        //groupRelation[2] = getSpellInfo()->getEffectSpellClassMask(aurEff->getEffectIndex(), 2);

        const auto procChance = spellInfo->getProcChance();
        const auto procFlags = spellInfo->getProcFlags();

        auto* const spellProc = m_target->addProcTriggerSpell(triggerSpellId, auraSpellId, m_casterGuid, procChance, SpellProcFlags(procFlags), EXTRA_PROC_NULL, nullptr, nullptr, this);
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        {
            if (spellProc != nullptr && aurEff->getAuraEffectType() == SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE)
                spellProc->setOverrideEffectDamage(EFF_INDEX_0, aurEff->getEffectDamage());
        }

        sLogger.debugAuraEffect("{} is registering {} chance {} flags {} charges {}", auraSpellId, triggerSpellId, procChance, procFlags, getCharges());
    }
    else
    {
        //\todo: Include auraSpellId when removing proc triggers so expiring auras do not remove procs registered by another aura with the same triggerSpellId
        m_target->removeProcTriggerSpell(triggerSpellId, m_casterGuid);
    }
}

void Aura::SpellAuraProcTriggerDamage(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        DamageProc ds;
        ds.m_damage = aurEff->getEffectDamage();
        ds.m_spellId = getSpellInfo()->getId();
        ds.m_school = getSpellInfo()->getFirstSchoolFromSchoolMask();
        ds.m_flags = m_spellInfo->getProcFlags();
        ds.owner = (void*)this;
        m_target->m_damageShields.push_back(ds);
        sLogger.debug("registering dmg proc {}, school {}, flags {}, charges at least {}", ds.m_spellId, ds.m_school, ds.m_flags, m_spellInfo->getProcCharges());
    }
    else
    {
        for (std::list<struct DamageProc>::iterator i = m_target->m_damageShields.begin(); i != m_target->m_damageShields.end(); ++i)
        {
            if (i->owner == this)
            {
                m_target->m_damageShields.erase(i);
                break;
            }
        }
    }
}

void Aura::SpellAuraTrackCreatures(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            if (p_target->m_trackingSpell != 0)
                p_target->removeAllAurasById(p_target->m_trackingSpell);

            p_target->setTrackCreature((uint32_t)1 << (aurEff->getEffectMiscValue() - 1));
            p_target->m_trackingSpell = getSpellId();
        }
        else
        {
            p_target->m_trackingSpell = 0;
            p_target->setTrackCreature(0);
        }
    }
}

void Aura::SpellAuraTrackResources(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            if (p_target->m_trackingSpell != 0)
                p_target->removeAllAurasById(p_target->m_trackingSpell);

            p_target->setTrackResource((uint32_t)1 << (aurEff->getEffectMiscValue() - 1));
            p_target->m_trackingSpell = getSpellId();
        }
        else
        {
            p_target->m_trackingSpell = 0;
            p_target->setTrackResource(0);
        }
    }
}

void Aura::SpellAuraModParryPerc(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    const int32_t damage = aurEff->getEffectDamage();
    if (apply)
        mPositive = (damage >= 0);

    if (damage == 0)
        return;

    const int32_t amt = apply ? damage : -damage;
    m_target->setParryFromSpell(m_target->getParryFromSpell() + amt);

    if (p_target != nullptr)
        p_target->updateChances();
}

void Aura::SpellAuraModDodgePerc(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    const int32_t damage = aurEff->getEffectDamage();
    if (apply)
        mPositive = (damage >= 0);

    if (damage == 0)
        return;

    const int32_t amt = apply ? damage : -damage;
    m_target->setDodgeFromSpell(m_target->getDodgeFromSpell() + amt);

    if (p_target != nullptr)
        p_target->updateChances();
}

void Aura::SpellAuraModBlockPerc(AuraEffectModifier* aurEff, bool apply)
{
    //if (m_target->getObjectTypeId() == TYPEID_PLAYER)
    {
        int32_t amt;
        if (apply)
        {
            amt = aurEff->getEffectDamage();
            if (amt < 0)
                mPositive = false;
            else
                mPositive = true;
        }
        else
            amt = -aurEff->getEffectDamage();

        m_target->setBlockFromSpell(m_target->getBlockFromSpell() + amt);
        if (p_target != nullptr)
        {
            p_target->updateStats();
        }
    }
}

void Aura::SpellAuraModCritPerc(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (aurEff == nullptr || p_target == nullptr)
        return;

    //\todo: Verify m_toCritChance container semantics (use insert_or_assign on refresh for std::map, or avoid erasing all entries by spellId if std::multimap)
    if (apply)
    {
        const auto spellInfo = getSpellInfo();
        if (spellInfo == nullptr)
            return;

        WeaponModifier md;
        md.value = static_cast<float>(aurEff->getEffectDamage());
        md.wclass = spellInfo->getEquippedItemClass();
        md.subclass = spellInfo->getEquippedItemSubClass();
        p_target->m_toCritChance.emplace(getSpellId(), md);
    }
    else
    {
        p_target->m_toCritChance.erase(getSpellId());
    }

    p_target->updateChances();
}

void Aura::SpellAuraModHitChance(AuraEffectModifier* aurEff, bool apply)
{
    if (!m_target->isCreatureOrPlayer()) return;

    int32_t val = aurEff->getEffectDamage();

    if (apply)
    {
        m_target->setHitFromMeleeSpell(m_target->getHitFromMeleeSpell() + val);
        if (val < 0)
            mPositive = false;
        else
            mPositive = true;
    }
    else
    {
        m_target->setHitFromMeleeSpell(m_target->getHitFromMeleeSpell() - val);
        if (m_target->getHitFromMeleeSpell() < 0)
        {
            m_target->setHitFromMeleeSpell(0);
        }
    }
}

void Aura::SpellAuraModSpellHitChance(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            p_target->setHitFromSpell(p_target->getHitFromSpell() + aurEff->getEffectDamage());
            if (aurEff->getEffectDamage() < 0)
                mPositive = false;
            else
                mPositive = true;
        }
        else
        {
            p_target->setHitFromSpell(p_target->getHitFromSpell() - aurEff->getEffectDamage());
            if (p_target->getHitFromSpell() < 0)
            {
                p_target->setHitFromSpell(0);
            }
        }
    }
}

void Aura::SpellAuraModSpellCritChance(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        int32_t amt;
        if (apply)
        {
            amt = aurEff->getEffectDamage();
            if (amt < 0)
                mPositive = false;
            else
                mPositive = true;
        }
        else
            amt = -aurEff->getEffectDamage();

        p_target->m_spellCritPercentage += amt;
        p_target->setSpellCritFromSpell(p_target->getSpellCritFromSpell() + amt);
        p_target->updateChanceFields();
    }
}

void Aura::SpellAuraIncreaseSwimSpeed(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        if (m_target->isAlive())
            mPositive = true;

        m_target->setSpeedRate(TYPE_SWIM, 0.04722222f * (100 + aurEff->getEffectDamage()), true);
    }
    else
    {
        m_target->setSpeedRate(TYPE_SWIM, m_target->getSpeedRate(TYPE_SWIM, false), false);
    }
}

void Aura::SpellAuraModCratureDmgDone(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            for (uint8_t x = 0; x < 11; x++)
                if (aurEff->getEffectMiscValue() & ((uint32_t)1 << x))
                    p_target->m_increaseDamageByType[x + 1] += aurEff->getEffectDamage();

            aurEff->getEffectDamage() < 0 ? mPositive = false : mPositive = true;
        }
        else
            for (uint8_t x = 0; x < 11; x++)
                if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                    p_target->m_increaseDamageByType[x + 1] -= aurEff->getEffectDamage();
    }
}

void Aura::SpellAuraPacifySilence(AuraEffectModifier* /*aurEff*/, bool apply)
{
    // Can't Attack or Cast Spells
    if (apply)
    {
        if (m_spellInfo->getId() == 24937)
            mPositive = true;
        else
            mPositive = false;

        m_target->m_pacified++;
        m_target->m_silenced++;
        m_target->addUnitFlags(UNIT_FLAG_PACIFIED | UNIT_FLAG_SILENCED);

        if (m_target->isCastingSpell())
        {
            m_target->interruptSpell();
        }
    }
    else
    {
        m_target->m_pacified--;

        if (m_target->m_pacified == 0)
        {
            m_target->removeUnitFlags(UNIT_FLAG_PACIFIED);
        }

        m_target->m_silenced--;

        if (m_target->m_silenced == 0)
        {
            m_target->removeUnitFlags(UNIT_FLAG_SILENCED);
        }
    }
}

void Aura::SpellAuraModScale(AuraEffectModifier* aurEff, bool apply)
{
    float current = m_target->getScale();
    float delta = aurEff->getEffectDamage() / 100.0f;

    m_target->setScale(apply ? (current + current * delta) : current / (1.0f + delta));
}

void Aura::SpellAuraModCastingSpeed(AuraEffectModifier* aurEff, bool apply)
{
    float current = m_target->getModCastSpeed();
    if (apply)
        current -= aurEff->getEffectDamage() / 100.0f;
    else
        current += aurEff->getEffectDamage() / 100.0f;

    m_target->setModCastSpeed(current);
}

bool isFeignDeathResisted(uint32_t playerlevel, uint32_t moblevel)
{
    int fMobRes = 0;
    int diff = 0;

    if (playerlevel < moblevel)
    {
        diff = moblevel - playerlevel;

        if (diff <= 2)
            fMobRes = diff + 4;
        else
            fMobRes = (diff - 2) * 11 + 6;

        if (fMobRes > 100)
            fMobRes = 100;

        if (Util::getRandomUInt(1, 100) < static_cast<uint32_t>(fMobRes))
            return true;
    }

    return false;
}

void Aura::SpellAuraFeignDeath(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (p_target == nullptr)
        return;

    const bool isTbcOrLater = WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC);

    if (apply)
    {
        p_target->eventAttackStop();
        p_target->setDeathState(ALIVE);

        if (isTbcOrLater)
            p_target->addUnitFlags2(UNIT_FLAG2_FEIGN_DEATH);

        p_target->addUnitFlags(UNIT_FLAG_FEIGN_DEATH);
        p_target->addDynamicFlags(U_DYN_FLAG_DEAD);

        //\todo: Restrict resist check and cast interruption to hostile units targeting or in combat with p_target (currently affects allies/critters and interrupts friendly casts)
        // Now get rid of mobs aggro. pTarget->m_combatStatusHandler.AttackersForgetHate() - this works only for already attacking mobs
        for (const auto& itr : p_target->getInRangeObjectsSet())
        {
            if (itr == nullptr || !itr->isCreatureOrPlayer())
                continue;

            auto* unit = static_cast<Unit*>(itr);
            if (!unit->isAlive())
                continue;

            if (isFeignDeathResisted(p_target->getLevel(), unit->getLevel()))
            {
                removeAura();
                return;
            }

            if (unit->isCreature())
                unit->getThreatManager().clearThreat(p_target);

            // If this is a player and targeting us then we interrupt cast
            if (auto* plr = unit->ToPlayer())
            {
                if (plr->isCastingSpell())
                    plr->interruptSpell(); // cancel current casting spell
            }
        }

        // This looks awkward!
        p_target->sendMirrorTimer(MIRROR_TYPE_FIRE, getTimeLeft(), getTimeLeft(), 0xFFFFFFFF);
        p_target->removeUnitFlags(UNIT_FLAG_COMBAT);

        if (const auto session = p_target->getSession())
        {
            SmsgCancelCombat managedPacket;
            session->sendManagedPacket(managedPacket);
        }

        // Send server-side cancel message
        SmsgCancelAutoRepeat repeatPacket(p_target->GetNewGUID());
        PacketBroadcast::sendToSet(*p_target, repeatPacket, false);
    }
    else
    {
        if (isTbcOrLater)
            p_target->removeUnitFlags2(UNIT_FLAG2_FEIGN_DEATH);

        p_target->removeUnitFlags(UNIT_FLAG_FEIGN_DEATH);
        p_target->removeDynamicFlags(U_DYN_FLAG_DEAD);
        p_target->sendStopMirrorTimerPacket(MIRROR_TYPE_FIRE);
    }
}

void Aura::SpellAuraModDisarm(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff == nullptr || m_target == nullptr)
        return;

    enum class UnitFlagField : uint8_t
    {
        Flags1,
        Flags2
    };

    UnitFlagField field = UnitFlagField::Flags1;
    uint32_t flag = 0;

    switch (aurEff->getAuraEffectType())
    {
        case SPELL_AURA_MOD_DISARM:
            field = UnitFlagField::Flags1;
            flag = UNIT_FLAG_DISARMED;
            break;
        case SPELL_AURA_MOD_DISARM_OFFHAND:
            if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                return;
            field = UnitFlagField::Flags2;
            flag = UNIT_FLAG2_DISARM_OFFHAND;
            break;
        case SPELL_AURA_MOD_DISARM_RANGED:
            if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
                return;
            field = UnitFlagField::Flags2;
            flag = UNIT_FLAG2_DISARM_RANGED;
            break;
        default:
            return;
    }

    if (apply)
    {
        if (p_target != nullptr && p_target->isInFeralForm())
            return;

        mPositive = false;
        //\todo: Derive disarm state from active UNIT_FLAG_DISARMED* flags/auras instead of a single boolean that breaks on overlapping or offhand/ranged disarms
        m_target->m_isDisarmed = true;
    }
    else
    {
        m_target->m_isDisarmed = false;
    }

    if (field == UnitFlagField::Flags1)
    {
        if (apply)
            m_target->addUnitFlags(flag);
        else
            m_target->removeUnitFlags(flag);
    }
    else if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        if (apply)
            m_target->addUnitFlags2(flag);
        else
            m_target->removeUnitFlags2(flag);
    }
}

void Aura::SpellAuraModStalked(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
    {
        m_target->m_stalkedByGuid = m_casterGuid;
        mPositive = false;
    }
    else
    {
        m_target->m_stalkedByGuid = 0;
    }
}

void Aura::SpellAuraModPowerCost(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val = (apply) ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();
    if (apply)
    {
        if (val > 0)
            mPositive = false;
        else
            mPositive = true;
    }
    for (uint16_t x = 0; x < 7; x++)
    {
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
        {
            m_target->modPowerCostMultiplier(x, val / 100.0f);
        }
    }
}

void Aura::SpellAuraModPowerCostSchool(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        for (uint16_t x = 1; x < 7; x++)
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                m_target->modPowerCostModifier(x, aurEff->getEffectDamage());
    }
    else
    {
        for (uint16_t x = 1; x < 7; x++)
        {
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
            {
                m_target->modPowerCostModifier(x, -aurEff->getEffectDamage());
            }
        }
    }
}

void Aura::SpellAuraReflectSpellsSchool(AuraEffectModifier* aurEff, bool apply)
{
    m_target->removeReflect(getSpellId(), apply);

    if (apply)
    {
        int32_t school = 0;
        if (m_spellInfo->getAttributes() == 0x400D0 && m_spellInfo->getAttributesEx() == 0)
            school = (int)(log10((float)aurEff->getEffectMiscValue()) / log10((float)2));
        else
            school = m_spellInfo->getFirstSchoolFromSchoolMask();

        m_target->m_reflectSpellSchool.emplace_back(std::make_unique<ReflectSpellSchool>(getSpellId(), 0, school, aurEff->getEffectDamage(), false));
    }
}

void Aura::SpellAuraModLanguage(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->m_modlanguage = aurEff->getEffectMiscValue();
    else
        m_target->m_modlanguage = -1;
}

void Aura::SpellAuraAddFarSight(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
    {
        if (!m_target->isPlayer())
            return;
    }
    else
    {
        if (!m_target->isPlayer())
            return;

        auto* player = static_cast<Player*>(m_target);
        WorldMap* map = player->getWorldMap();
        if (!map)
            return;

        // The generic aura teardown clears PLAYER_FIELD_FARSIGHT afterwards.
        // Cleanup must happen while the old guid still identifies the remote viewer.
        const uint64_t farsightGuid = player->getFarsightGuid();
        map->changeFarsightLocation(player, nullptr);

        // A farsight focus has no purpose once the aura ends. Removing it here also
        // prevents a later generic visibility refresh from re-enabling its canonical
        // viewer/activator interest profile before its duration timer expires.
        if (farsightGuid)
        {
            if (DynamicObject* dyn = player->getWorldMapDynamicObject(farsightGuid);
                dyn && dyn->getDynamicType() == DYNAMIC_OBJECT_FARSIGHT_FOCUS)
            {
                dyn->remove();
            }
        }
    }
}

void Aura::SpellAuraMechanicImmunity(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        if (aurEff->getEffectMiscValue() < TOTAL_SPELL_MECHANICS)
        {
        m_target->m_mechanicsDispels[aurEff->getEffectMiscValue()]++;

        if (aurEff->getEffectMiscValue() != 16 && aurEff->getEffectMiscValue() != 25 && aurEff->getEffectMiscValue() != 19) // don't remove bandages, Power Word and protection effect
        {
            /* Supa's test run of Unit::removeAllAurasBySpellMechanic */
            m_target->removeAllAurasBySpellMechanic(static_cast<SpellMechanic>(aurEff->getEffectMiscValue()), false);

            //Insignia/Medallion of A/H //Every Man for Himself
            if (m_spellInfo->getId() == 42292 || m_spellInfo->getId() == 59752)
            {
                m_target->removeAllAurasBySpellMechanic(sSpellMgr.getCrowdControlMechanicList(true));
            }
        }
        }
        else
            mPositive = false;

        // Demonic Circle hack
        if (m_spellInfo->getId() == 48020 && m_target->isPlayer() && m_target->hasAurasWithId(62388))
        {
            GameObject* obj = m_target->getWorldMapGameObject(m_target->m_objectSlots[0].getRawGuid());

            if (obj != nullptr)
            {
                Player* ptarget = static_cast< Player* >(m_target);

                ptarget->safeTeleport(obj->GetMapId(), obj->GetInstanceID(), LocationVector(obj->GetPositionX(), obj->GetPositionY(), obj->GetPositionZ(), m_target->GetOrientation()));
            }
        }
    }
    else
        m_target->m_mechanicsDispels[aurEff->getEffectMiscValue()]--;
}

void Aura::SpellAuraMounted(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff == nullptr || p_target == nullptr || m_target == nullptr)
        return;

    const auto spellInfo = getSpellInfo();
    if (spellInfo == nullptr)
        return;

    /*Shady: Is it necessary? Stealth should be broken since all spells with Mounted SpellEffect don't have "does not break stealth" flag (except internal Video mount spell).
    So commented, cause we don't need useless checks and hackfixes*/
    /* if (m_target->IsStealth())
    {
    uint32_t id = m_target->m_stealth;
    m_target->m_stealth = 0;
    m_target->removeAllAurasById(id);
    }*/

    if (apply)
    {
        uint32_t creatureEntry = aurEff->getEffectMiscValue();
        uint32_t displayId = 0;
        uint32_t vehicleId = 0;

        mPositive = true;

        if (const auto battleground = p_target->getBattleground())
            battleground->HookOnMount(p_target);

        p_target->dismount();

        if (const auto form = p_target->getShapeShiftForm(); form != 0 && !(form & (FORM_BATTLESTANCE | FORM_DEFENSIVESTANCE | FORM_BERSERKERSTANCE)))
            p_target->removeAllAurasByAuraEffect(SPELL_AURA_MOD_SHAPESHIFT);

        // Festive Holiday Mount
        if (p_target->hasAurasWithId(62061))
        {
            if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC) && spellInfo->hasEffectApplyAuraName(SPELL_AURA_ENABLE_FLIGHT2))
                creatureEntry = 24906;
            else
                creatureEntry = 15665;
        }

        if (const auto* creatureInfo = sMySQLStore.getCreatureProperties(creatureEntry))
        {
            displayId = creatureInfo->Male_DisplayID;
            vehicleId = creatureInfo->vehicleid;

            // Some spells have both a mount aura and a summon effect
            for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
            {
                if (spellInfo->getEffect(i) == SPELL_EFFECT_SUMMON && spellInfo->getEffectMiscValue(i) == aurEff->getEffectMiscValue())
                {
                    displayId = 0;
                    break;
                }
            }
        }

        p_target->setMountSpellId(spellInfo->getId());
        p_target->m_flyingAura = 0;
        p_target->mount(displayId, vehicleId, creatureEntry);
    }
    else
    {
        p_target->setMountVehicleId(0);
        p_target->setMountSpellId(0);
        p_target->m_flyingAura = 0;
        p_target->dismount();
    }

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        const auto capabilityType = static_cast<uint32_t>(spellInfo->getEffectMiscValueB(aurEff->getEffectIndex()));
        if (const auto* mountCapability = m_target->getMountCapability(capabilityType))
        {
            if (mountCapability->speedModSpell != 0)
            {
                if (apply)
                    p_target->castSpell(p_target, mountCapability->speedModSpell, true);
                else
                    p_target->removeAllAurasById(mountCapability->speedModSpell);
            }
        }
    }
}

void Aura::SpellAuraModDamagePercDone(AuraEffectModifier* aurEff, bool apply)
{
    float val = (apply) ? aurEff->getEffectDamage() / 100.0f : -aurEff->getEffectDamage() / 100.0f;

    switch (getSpellId()) //dirty or mb not fix bug with wand specializations
    {
        case 14524:
        case 14525:
        case 14526:
        case 14527:
        case 14528:
            return;
    }
    if (p_target != nullptr)
    {
        if (getSpellInfo()->getEquippedItemClass() == -1) //does not depend on weapon
        {
            for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; x++)
            {
                if (aurEff->getEffectMiscValue() & ((uint32_t)1 << x))
                {
                    // display to client (things that are weapon dependant don't get displayed)
                    p_target->setModDamageDonePct(p_target->getModDamageDonePct(x) + val, x);
                }
            }
        }
        if (aurEff->getEffectMiscValue() & 1)
        {
            if (apply)
            {
                WeaponModifier md;
                md.value = val;
                md.wclass = getSpellInfo()->getEquippedItemClass();
                md.subclass = getSpellInfo()->getEquippedItemSubClass();
                p_target->m_damageDone.insert(std::make_pair(getSpellId(), md));
            }
            else
            {
                std::map< uint32_t, WeaponModifier >::iterator i = p_target->m_damageDone.begin();

                for (; i != p_target->m_damageDone.end(); ++i)
                {
                    if ((*i).first == getSpellId())
                    {
                        p_target->m_damageDone.erase(i);
                        break;
                    }
                }
                p_target->m_damageDone.erase(getSpellId());
            }
        }
    }
    else
    {
        for (uint8_t x = 0; x < 7; x++)
        {
            if (aurEff->getEffectMiscValue() & ((uint32_t)1 << x))
            {
                static_cast<Creature*>(m_target)->ModDamageDonePct[x] += val;
            }
        }
    }
    m_target->calculateDamage();
}

void Aura::SpellAuraModPercStat(AuraEffectModifier* aurEff,bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    const int32_t stat = aurEff->getEffectMiscValue();
    if (stat < -1 || stat >= 5)
        return;

    const int32_t damage = aurEff->getEffectDamage();
    if (apply)
        mPositive = (damage >= 0);

    if (damage == 0)
        return;

    const int32_t val = apply ? damage : -damage;
    const uint8_t startStat = (stat == -1) ? 0 : static_cast<uint8_t>(stat);
    const uint8_t endStat = (stat == -1) ? 5 : startStat + 1;

    if (p_target != nullptr)
    {
        for (uint8_t x = startStat; x < endStat; ++x)
        {
            if (damage > 0)
                p_target->m_statModPctPos[x] += val;
            else
                p_target->m_statModPctNeg[x] -= val;

            p_target->calcStat(x);
        }

        p_target->updateStats();
        p_target->updateChances();
    }
    else if (m_target->isCreature())
    {
        auto* creature = static_cast<Creature*>(m_target);
        for (uint8_t x = startStat; x < endStat; ++x)
        {
            creature->StatModPct[x] += val;
            creature->CalcStat(x);
        }
    }
}

void Aura::SpellAuraSplitDamage(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff == nullptr || m_target == nullptr)
        return;

    const auto spellInfo = getSpellInfo();
    if (spellInfo == nullptr)
        return;

    Object* caster = getCaster();

    // We don't want to split our damage with the owner
    const bool isOwnerAreaAura = !WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC)
        || (spellInfo->getEffect(aurEff->getEffectIndex()) == SPELL_EFFECT_APPLY_OWNER_AREA_AURA);

    if (isOwnerAreaAura && caster != nullptr && caster->isPet() && caster->getGuid() == m_target->getGuid())
        return;

    Unit* source = m_areaAura ? getOwner() : getUnitCaster(); // This is the Unit whose damage we are splitting
    Unit* destination = m_areaAura ? getUnitCaster() : getOwner(); // This is the Unit that shares the beating
    if (source == nullptr || destination == nullptr)
        return;

    if (apply)
    {
        auto ds = std::make_unique<DamageSplitTarget>();
        ds->m_flatDamageSplit = 0;
        ds->m_spellId = spellInfo->getId();
        ds->m_pctDamageSplit = static_cast<float>(aurEff->getEffectMiscValue()) / 100.0f;
        ds->damage_type = static_cast<uint8_t>(aurEff->getAuraEffectType());
        ds->creator = this;
        ds->m_target = destination->getGuid();
        source->m_damageSplitTarget = std::move(ds);
    }
    else if (source->m_damageSplitTarget != nullptr && source->m_damageSplitTarget->creator == this)
    {
        source->m_damageSplitTarget = nullptr;
    }
}

void Aura::EventPeriodicDrink(uint32_t amount)
{
    uint32_t v = m_target->getPower(POWER_TYPE_MANA) + amount;

    v = std::min(v, m_target->getMaxPower(POWER_TYPE_MANA));

    m_target->setPower(POWER_TYPE_MANA, v);
}

void Aura::SpellAuraChannelDeathItem(AuraEffectModifier* aurEff, bool apply)
{
    mPositive = false; //this should always be negative as npcs remove negative auras on death

    if (apply)
    {
        //don't need for now
    }
    else
    {
        if (m_target->isCreatureOrPlayer())
        {
            if (m_target->isCreature() && static_cast<Creature*>(m_target)->GetCreatureProperties()->Type == UNIT_TYPE_CRITTER)
                return;

            if (m_target->isDead())
            {
                Player* pCaster = m_target->getWorldMapPlayer(m_casterGuid);
                if (!pCaster)
                    return;
                /*int32_t delta=pCaster->getLevel()-m_target->getLevel();
                if (abs(delta)>5)
                return;*/

                uint32_t itemid = getSpellInfo()->getEffectItemType(aurEff->getEffectIndex());

                //Warlocks only get Soul Shards from enemies that grant XP or Honor
                if (itemid == 6265 && (pCaster->getLevel() > m_target->getLevel()))
                    if ((pCaster->getLevel() - m_target->getLevel()) > 9)
                        return;


                ItemProperties const* proto = sMySQLStore.getItemProperties(itemid);
                if (pCaster->getItemInterface()->CalculateFreeSlots(proto) > 0)
                {
                    auto itemHolder = sObjectMgr.createItem(itemid, pCaster);
                    if (!itemHolder)
                        return;

                    auto* item = itemHolder.get();
                    item->setCreatorGuid(pCaster->getGuid());
                    const auto [addResult, _] = pCaster->getItemInterface()->AddItemToFreeSlot(std::move(itemHolder));
                    if (!addResult)
                    {
                        pCaster->getItemInterface()->buildInventoryChangeError(nullptr, nullptr, INV_ERR_INVENTORY_FULL);
                        return;
                    }
                    SlotResult* lr = pCaster->getItemInterface()->LastSearchResult();

                    pCaster->sendItemPushResultPacket(true, false, true, lr->ContainerSlot, lr->Slot, 1, item->getEntry(), item->getPropertySeed(), item->getRandomPropertiesId(), pCaster->getItemInterface()->GetItemCount(item->getEntry()), item->getGuid());
                }
            }
        }
    }
}

void Aura::SpellAuraModDamagePercTaken(AuraEffectModifier* aurEff, bool apply)
{
    float val;
    if (apply)
    {
        val = aurEff->getEffectDamage() / 100.0f;
        if (val <= 0)
            mPositive = true;
        else
            mPositive = false;
    }
    else
    {
        val = -aurEff->getEffectDamage() / 100.0f;
    }

    switch (m_spellInfo->getId())   // Ardent Defender it only applys on 20% hp :/
    {
        //SPELL_HASH_ARDENT_DEFENDER
        case 31850:
        case 31851:
        case 31852:
        case 66233:
        case 66235:
            m_target->m_damageTakenPctModOnHP35 += val;
            break;
        default:
            break;
    }

    for (uint32_t x = 0; x < 7; x++)
    {
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
        {
            m_target->m_damageTakenPctMod[x] += val;
        }
    }
}

void Aura::SpellAuraModResistChance(AuraEffectModifier* aurEff, bool apply)
{
    apply ? m_target->m_resistChance = aurEff->getEffectDamage() : m_target->m_resistChance = 0;
}

void Aura::SpellAuraModDetectRange(AuraEffectModifier* aurEff, bool apply)
{
    Unit* m_caster = getUnitCaster();
    if (!m_caster)return;
    if (apply)
    {
        mPositive = false;
        m_caster->setDetectRangeMod(m_target->getGuid(), aurEff->getEffectDamage());
    }
    else
    {
        m_caster->unsetDetectRangeMod(m_target->getGuid());
    }
}

void Aura::SpellAuraPreventsFleeing(AuraEffectModifier* /*aurEff*/, bool /*apply*/)
{
    // Curse of Recklessness
}

void Aura::SpellAuraModUnattackable(AuraEffectModifier* /*aurEff*/, bool /*apply*/)
{
    /*
            Also known as Apply Aura: Mod Unintractable
            Used by: Spirit of Redemption, Divine Intervention, Phase Shift, Flask of Petrification
            It uses one of the UNIT_FIELD_FLAGS, either UNIT_FLAG_NOT_SELECTABLE or UNIT_FLAG_NON_ATTACKABLE
            */
}

void Aura::SpellAuraInterruptRegen(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
        m_target->m_interruptRegen++;
    else
    {
        m_target->m_interruptRegen--;
        if (m_target->m_interruptRegen < 0)
            m_target->m_interruptRegen = 0;
    }
}

void Aura::SpellAuraGhost(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            mPositive = false;
            p_target->setMoveWaterWalk();
        }
        else
        {
            p_target->setMoveLandWalk();
        }
    }
}

void Aura::SpellAuraMagnet(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
    {
        Unit* caster = getUnitCaster();
        if (!caster)
            return;
        mPositive = true;
        m_target->m_magnetCasterGuid = caster->getGuid();
    }
    else
    {
        m_target->m_magnetCasterGuid = 0;
    }
}

void Aura::SpellAuraSkillTalent(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        const auto skillLine = static_cast<uint16_t>(aurEff->getEffectMiscValue());
        const auto amount = static_cast<int16_t>(aurEff->getEffectDamage());

        if (apply)
        {
            if (!p_target->hasSkillLine(skillLine))
            {
                aurEff->setEffectActive(false);
                return;
            }

            mPositive = true;
            p_target->modifySkillBonus(skillLine, amount, true);
        }
        else
            p_target->modifySkillBonus(skillLine, -amount, true);

        p_target->updateStats();
    }
}

void Aura::SpellAuraModAttackPower(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff->getEffectDamage() < 0)
        mPositive = false;
    else
        mPositive = true;
    m_target->modAttackPowerMods(apply ? aurEff->getEffectDamage() : -aurEff->getEffectDamage());
    m_target->calculateDamage();
}

void Aura::SpellAuraVisible(AuraEffectModifier* /*aurEff*/, bool apply)
{
    //Show positive spells on target
    if (apply)
    {
        mPositive = false;
    }
}

void Aura::SpellAuraModResistancePCT(AuraEffectModifier* aurEff, bool apply)
{
    uint32_t Flag = aurEff->getEffectMiscValue();
    int32_t amt;
    if (apply)
    {
        amt = aurEff->getEffectDamage();
        //   if (amt>0)mPositive = true;
        // else mPositive = false;
    }
    else
        amt = -aurEff->getEffectDamage();

    for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; x++)
    {
        if (Flag & (((uint32_t)1) << x))
        {
            if (p_target != nullptr)
            {
                if (aurEff->getEffectDamage() > 0)
                {
                    p_target->m_resistanceModPctPos[x] += amt;
                }
                else
                {
                    p_target->m_resistanceModPctNeg[x] -= amt;
                }
                p_target->calcResistance(x);
            }
            else if (m_target->isCreature())
            {
                static_cast< Creature* >(m_target)->ResistanceModPct[x] += amt;
                static_cast< Creature* >(m_target)->CalcResistance(x);
            }
        }
    }
}

void Aura::SpellAuraModCreatureAttackPower(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        for (uint32_t x = 0; x < 11; x++)
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                m_target->m_creatureAttackPowerMod[x + 1] += aurEff->getEffectDamage();

        if (aurEff->getEffectDamage() > 0)
            mPositive = true;
        else
            mPositive = false;
    }
    else
    {
        for (uint32_t x = 0; x < 11; x++)
        {
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
            {
                m_target->m_creatureAttackPowerMod[x + 1] -= aurEff->getEffectDamage();
            }
        }
    }
    m_target->calculateDamage();
}

void Aura::SpellAuraModTotalThreat(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        if (aurEff->getEffectDamage() < 0)
            mPositive = true;
        else
            mPositive = false;

        m_target->modThreatModifyer(aurEff->getEffectDamage());
    }
    else
        m_target->modThreatModifyer(-(aurEff->getEffectDamage()));
}

void Aura::SpellAuraWaterWalk(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            mPositive = true;
            p_target->setMoveWaterWalk();
        }
        else
        {
            p_target->setMoveLandWalk();
        }
    }
}

void Aura::SpellAuraFeatherFall(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (p_target == nullptr)
        return;

    if (apply)
    {
        mPositive = true;
        p_target->setMoveFeatherFall();
        p_target->m_noFallDamage = true;
    }
    else
    {
        p_target->setMoveNormalFall();
        p_target->m_noFallDamage = false;
    }
}

void Aura::SpellAuraHover(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    if (apply)
    {
        mPositive = true;
        m_target->setMoveHover(true);
        m_target->setHoverHeight(static_cast<float>(aurEff->getEffectDamage()) / 2.0f);
    }
    else
    {
        //\todo: Check if another SPELL_AURA_HOVER aura is still active on m_target before disabling hover movement
        m_target->setMoveHover(false);
        m_target->setHoverHeight(0.0f);
    }
}

void Aura::SendDummyModifierLog(std::map<SpellInfo*, uint32_t>* m, SpellInfo* spellInfo, uint32_t i, bool apply, bool pct)
{
    if (m == nullptr || spellInfo == nullptr)
        return;

    const auto effectIndex = static_cast<uint8_t>(i);
    if (apply)
        m->emplace(spellInfo, i);
    else
        m->erase(spellInfo);

    if (p_target == nullptr)
        return;

    const auto* mask = spellInfo->getEffectSpellClassMask(effectIndex);
    if (mask == nullptr)
        return;

    int32_t v = spellInfo->getEffectBasePoints(effectIndex) + 1;
    if (!apply)
        v = -v;

    const uint8_t type = static_cast<uint8_t>(spellInfo->getEffectMiscValue(effectIndex));
    const bool isCataOrLater = WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata);

    std::vector<std::pair<uint8_t, float>> modValues;
    for (uint8_t bit = 0; bit < SPELL_GROUPS; ++bit)
    {
        const uint32_t groupNum = bit / 32;
        const uint32_t intBit = bit % 32;

        if (((1u << intBit) & mask[groupNum]) != 0)
        {
            if (isCataOrLater)
                modValues.emplace_back(bit, static_cast<float>(v));
            else
                p_target->sendSpellModifierPacket(bit, type, v, pct);
        }
    }

    if (isCataOrLater && !modValues.empty())
        p_target->sendSpellModifierPacket(type, modValues, pct);
}

void Aura::SpellAuraAddClassTargetTrigger(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        uint32_t groupRelation[3], procClassMask[3];

        // Find spell of effect to be triggered
        SpellInfo const* sp = sSpellMgr.getSpellInfo(getSpellInfo()->getEffectTriggerSpell(aurEff->getEffectIndex()));
        if (sp == nullptr)
        {
            sLogger.debug("Warning! class trigger spell is null for spell {}", getSpellInfo()->getId());
            return;
        }

        // Initialize proc class mask
        procClassMask[0] = getSpellInfo()->getEffectSpellClassMask(aurEff->getEffectIndex(), 0);
        procClassMask[1] = getSpellInfo()->getEffectSpellClassMask(aurEff->getEffectIndex(), 1);
        procClassMask[2] = getSpellInfo()->getEffectSpellClassMask(aurEff->getEffectIndex(), 2);

        // Initialize mask
        groupRelation[0] = sp->getEffectSpellClassMask(aurEff->getEffectIndex(), 0);
        groupRelation[1] = sp->getEffectSpellClassMask(aurEff->getEffectIndex(), 1);
        groupRelation[2] = sp->getEffectSpellClassMask(aurEff->getEffectIndex(), 2);

        m_target->addProcTriggerSpell(sp->getId(), getSpellInfo()->getId(), m_casterGuid, getSpellInfo()->getEffectBasePoints(aurEff->getEffectIndex()) + 1, SpellProcFlags(getSpellInfo()->getProcFlags()), EXTRA_PROC_NULL, groupRelation, procClassMask, this);

        sLogger.debugAuraEffect("{} is registering {} chance {} flags {} charges {}", getSpellInfo()->getId(), sp->getId(), getSpellInfo()->getProcChance(), getSpellInfo()->getProcFlags(), getCharges());
    }
    else
    {
        // Find spell of effect to be triggered
        uint32_t spellId = getSpellInfo()->getEffectTriggerSpell(aurEff->getEffectIndex());
        if (spellId == 0)
        {
            sLogger.debug("Warning! trigger spell is null for spell {}", getSpellInfo()->getId());
            return;
        }

        m_target->removeProcTriggerSpell(spellId, m_casterGuid);
    }
}

void Aura::SpellAuraOverrideClassScripts(AuraEffectModifier* aurEff, bool apply)
{
    Player* plr = getPlayerCaster();
    if (plr == nullptr)
        return;

    //misc value is spell to add
    //spell familyname && grouprelation

    //Adding bonus to effect
    switch (aurEff->getEffectMiscValue())
    {
        //----Shatter---
        // Increases crit chance against rooted targets by (Rank * 10)%.
        case 849:
        case 910:
        case 911:
        case 912:
        case 913:
            if (p_target != nullptr)
            {
                int32_t val = (apply) ? (aurEff->getEffectMiscValue() - 908) * 10 : -(aurEff->getEffectMiscValue() - 908) * 10;
                if (aurEff->getEffectMiscValue() == 849)
                    val = (apply) ? 10 : -10;
                p_target->m_rootedCritChanceBonus += val;
            }
            break;
            // ?
        case 3736:
        case 4415:
        case 4418:
        case 4554:
        case 4555:
        case 4953:
        case 5142:
        case 5147:
        case 5148:
        case 6953:
        {
            if (apply)
            {
                MySQLDataStore::SpellOverrideIdMap::iterator itermap = sMySQLStore._spellOverrideIdStore.find(aurEff->getEffectMiscValue());
                if (itermap == sMySQLStore._spellOverrideIdStore.end())
                {
                    sLogger.failure("Unable to find override with overrideid: {}", aurEff->getEffectMiscValue());
                    break;
                }

                std::list<SpellInfo const*>::iterator itrSE = itermap->second->begin();

                SpellOverrideMap::iterator itr = plr->m_spellOverrideMap.find((*itrSE)->getId());

                if (itr != plr->m_spellOverrideMap.end())
                {
                    ScriptOverrideList::iterator itrSO;
                    for (itrSO = itr->second->begin(); itrSO != itr->second->end(); ++itrSO)
                    {
                        if ((*itrSO)->id == (uint32_t)aurEff->getEffectMiscValue())
                        {
                            if ((int32_t)(*itrSO)->damage > aurEff->getEffectDamage())
                            {
                                (*itrSO)->damage = aurEff->getEffectDamage();
                            }
                            return;
                        }
                    }

                    itr->second->emplace_back(std::make_unique<classScriptOverride>(aurEff->getEffectMiscValue(), 0, 0, aurEff->getEffectDamage(), false));
                }
                else
                {
                    auto lst = std::make_shared<ScriptOverrideList>();
                    lst->emplace_back(std::make_unique<classScriptOverride>(aurEff->getEffectMiscValue(), 0, 0, aurEff->getEffectDamage(), false));

                    for (; itrSE != itermap->second->end(); ++itrSE)
                    {
                        plr->m_spellOverrideMap.emplace((*itrSE)->getId(), lst);
                    }
                }
            }
            else
            {
                MySQLDataStore::SpellOverrideIdMap::iterator itermap = sMySQLStore._spellOverrideIdStore.find(aurEff->getEffectMiscValue());
                SpellOverrideMap::iterator itr = plr->m_spellOverrideMap.begin(), itr2;
                while (itr != plr->m_spellOverrideMap.end())
                {
                    std::list<SpellInfo const*>::iterator itrSE = itermap->second->begin();
                    for (; itrSE != itermap->second->end(); ++itrSE)
                    {
                        if (itr->first == (*itrSE)->getId())
                        {
                            itr2 = itr++;
                            plr->m_spellOverrideMap.erase(itr2);
                            break;
                        }
                    }
                    // Check if the loop above got to the end, if so it means the item wasn't found
                    // and the itr wasn't incremented so increment it now.
                    if (itrSE == itermap->second->end())
                        ++itr;
                }
            }
        }
        break;
        /*      case 19421: //hunter : Improved Hunter's Mark
                case 19422:
                case 19423:
                case 19424:
                case 19425:
                {
                //this should actually add a new functionality to the spell and not override it. There is a lot to decode and to be done here
                }break;*/
        case 4992: // Warlock: Soul Siphon
        case 4993:
        {
            if (apply)
                m_target->m_soulSiphon.m_max += aurEff->getEffectDamage();
            else
                m_target->m_soulSiphon.m_max -= aurEff->getEffectDamage();
        }
        break;
        default:
            sLogger.failure("Unknown override report to devs: {}", aurEff->getEffectMiscValue());
    };
}

void Aura::SpellAuraModRangedDamageTaken(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->m_rangedDamageTaken += aurEff->getEffectDamage();
    else
    {
        m_target->m_rangedDamageTaken -= aurEff->getEffectDamage();
        if (m_target->m_rangedDamageTaken < 0)
            m_target->m_rangedDamageTaken = 0;
    }
}

void Aura::SpellAuraModHealing(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val;
    if (apply)
    {
        val = aurEff->getEffectDamage();
        /*if (val>0)
         mPositive = true;
         else
         mPositive = false;*/
    }
    else
        val = -aurEff->getEffectDamage();

    for (uint8_t x = 0; x < 7; x++)
    {
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
        {
            m_target->m_healTakenMod[x] += val;
        }
    }
}

void Aura::SpellAuraModMechanicResistance(AuraEffectModifier* aurEff, bool apply)
{
    //silence=26 ?
    //mecanics=9 ?
    if (apply)
    {
        if (aurEff->getEffectMiscValue() < TOTAL_SPELL_MECHANICS)
        {
            m_target->m_mechanicsResistancesPct[aurEff->getEffectMiscValue()] += aurEff->getEffectDamage();

            if (aurEff->getEffectMiscValue() != MECHANIC_HEALING && aurEff->getEffectMiscValue() != MECHANIC_INVULNARABLE && aurEff->getEffectMiscValue() != MECHANIC_SHIELDED)  // don't remove bandages, Power Word and protection effect
            {
                mPositive = true;
            }
            else
            {
                mPositive = false;
            }
        }
    }
    else
        m_target->m_mechanicsResistancesPct[aurEff->getEffectMiscValue()] -= aurEff->getEffectDamage();
}

void Aura::SpellAuraModHealingPCT(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val;
    if (apply)
    {
        val = aurEff->getEffectDamage();
        if (val < 0)
            mPositive = false;
        else
            mPositive = true;
    }
    else
        val = -aurEff->getEffectDamage();

    for (uint8_t x = 0; x < 7; x++)
    {
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
        {
            m_target->m_healTakenPctMod[x] += ((float)(val)) / 100;
        }
    }
}

void Aura::SpellAuraUntrackable(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
        m_target->addStandStateFlags(UNIT_STAND_FLAGS_UNTRACKABLE);
    else
        m_target->removeStandStateFlags(UNIT_STAND_FLAGS_UNTRACKABLE);
}

void Aura::SpellAuraModRangedAttackPower(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        if (aurEff->getEffectDamage() > 0)
            mPositive = true;
        else
            mPositive = false;
        m_target->modRangedAttackPowerMods(aurEff->getEffectDamage());
    }
    else
        m_target->modRangedAttackPowerMods(-aurEff->getEffectDamage());
    m_target->calculateDamage();
}

void Aura::SpellAuraModMeleeDamageTaken(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        if (aurEff->getEffectDamage() > 0)//does not exist but let it be
            mPositive = false;
        else
            mPositive = true;
        m_target->m_damageTakenMod[0] += aurEff->getEffectDamage();
    }
    else
        m_target->m_damageTakenMod[0] -= aurEff->getEffectDamage();
}

void Aura::SpellAuraModMeleeDamageTakenPct(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        if (aurEff->getEffectDamage() > 0) //does not exist but let it be
            mPositive = false;
        else
            mPositive = true;
        m_target->m_damageTakenPctMod[0] += aurEff->getEffectDamage() / 100.0f;
    }
    else
        m_target->m_damageTakenPctMod[0] -= aurEff->getEffectDamage() / 100.0f;
}

void Aura::SpellAuraRAPAttackerBonus(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->m_rangeAttackPowerModifier += aurEff->getEffectDamage();
    else
        m_target->m_rangeAttackPowerModifier -= aurEff->getEffectDamage();
}

void Aura::SpellAuraModIncreaseSpeedAlways(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        mPositive = true;
        m_target->m_speedModifier += aurEff->getEffectDamage();
    }
    else
        m_target->m_speedModifier -= aurEff->getEffectDamage();

    m_target->updateSpeed();
}

void Aura::SpellAuraModIncreaseEnergyPerc(AuraEffectModifier* aurEff, bool apply)
{
    mPositive = true;

    auto modValue = static_cast<PowerType>(aurEff->getEffectMiscValue());
    if (apply)
    {
        aurEff->setEffectExtraField((m_target->getMaxPower(modValue) * aurEff->getEffectDamage()) / 100);
        m_target->modMaxPower(modValue, aurEff->getEffectExtraField());
        if (p_target != nullptr && aurEff->getEffectMiscValue() == POWER_TYPE_MANA)
            p_target->setManaFromSpell(p_target->getManaFromSpell() + aurEff->getEffectExtraField());
    }
    else
    {
        m_target->modMaxPower(modValue, -aurEff->getEffectExtraField());
        if (p_target != nullptr && aurEff->getEffectMiscValue() == POWER_TYPE_MANA)
            p_target->setManaFromSpell(p_target->getManaFromSpell() - aurEff->getEffectExtraField());
    }
}

void Aura::SpellAuraModIncreaseHealthPerc(AuraEffectModifier* aurEff, bool apply)
{
    mPositive = true;
    if (apply)
    {
        aurEff->setEffectExtraField((m_target->getMaxHealth() * aurEff->getEffectDamage()) / 100);
        m_target->modMaxHealth(aurEff->getEffectExtraField());
        if (p_target != nullptr)
            p_target->setHealthFromSpell(p_target->getHealthFromSpell() + aurEff->getEffectExtraField());
        //  else if (m_target->isPet())
        //      TO< Pet* >(m_target)->SetHealthFromSpell(((Pet*)m_target)->GetHealthFromSpell() + aurEff->getEffectExtraField());
    }
    else
    {
        m_target->modMaxHealth(-aurEff->getEffectExtraField());
        if (m_target->getHealth() > m_target->getMaxHealth())
            m_target->setHealth(m_target->getMaxHealth());
        if (p_target != nullptr)
            p_target->setHealthFromSpell(static_cast<Player*>(m_target)->getHealthFromSpell() - aurEff->getEffectExtraField());
        //  else if (m_target->isPet())
        //      TO< Pet* >(m_target)->SetHealthFromSpell(((Pet*)m_target)->GetHealthFromSpell() - aurEff->getEffectExtraField());
    }
}

void Aura::SpellAuraModManaRegInterrupt(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
            p_target->m_modInterrManaRegenPct += aurEff->getEffectDamage();
        else
            p_target->m_modInterrManaRegenPct -= aurEff->getEffectDamage();

        p_target->updateStats();
    }
}

void Aura::SpellAuraModTotalStatPerc(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    const int32_t stat = aurEff->getEffectMiscValue();
    if (stat < -1 || stat >= 5)
        return;

    const int32_t damage = aurEff->getEffectDamage();
    if (damage == 0)
        return;

    const int32_t val = apply ? damage : -damage;
    const uint8_t startStat = (stat == -1) ? 0 : static_cast<uint8_t>(stat);
    const uint8_t endStat = (stat == -1) ? 5 : startStat + 1;

    if (p_target != nullptr)
    {
        if (stat >= 0 && m_spellInfo != nullptr)
        {
            // Druid Heart of the Wild adds additional bonuses based on shapeshift form
            switch (m_spellInfo->getId())
            {
                // SPELL_HASH_HEART_OF_THE_WILD
                case 17003:
                case 17004:
                case 17005:
                case 17006:
                case 24894:
                    {
                        p_target->eventTalentHearthOfWildChange(false);
                        p_target->setTalentHearthOfWildPCT(apply ? val : 0);
                        p_target->eventTalentHearthOfWildChange(true);
                        break;
                    }
                default:
                    break;
            }
        }

        for (uint8_t x = startStat; x < endStat; ++x)
        {
            if (damage > 0)
                p_target->m_totalStatModPctPos[x] += val;
            else
                p_target->m_totalStatModPctNeg[x] -= val;

            p_target->calcStat(x);
        }

        p_target->updateStats();
        p_target->updateChances();
    }
    else if (m_target->isCreature())
    {
        auto* creature = static_cast<Creature*>(m_target);
        for (uint8_t x = startStat; x < endStat; ++x)
        {
            creature->TotalStatModPct[x] += val;
            creature->CalcStat(x);
        }
    }
}

void Aura::SpellAuraModHaste(AuraEffectModifier* aurEff, bool apply)
{
    //blade flurry - attack a nearby opponent
    switch (m_spellInfo->getId())
    {
        //SPELL_HASH_BLADE_FLURRY
        case 13877:
        case 22482:
        case 33735:
        case 44181:
        case 51211:
        case 65956:
        {
            if (apply)
                m_target->addExtraStrikeTarget(getSpellInfo(), 0);
            else
                m_target->removeExtraStrikeTarget(getSpellInfo());
        } break;
        default:
            break;
    }

    if (aurEff->getEffectDamage() < 0)
        mPositive = false;
    else
        mPositive = true;

    if (apply)
    {
        m_target->modAttackSpeedModifier(MELEE, aurEff->getEffectDamage());
        m_target->modAttackSpeedModifier(OFFHAND, aurEff->getEffectDamage());

        aurEff->setEffectExtraField(m_target->getBaseAttackTime(MELEE) * aurEff->getEffectDamage() / 100);
        if (m_target->isCreature())
            static_cast<Creature*>(m_target)->m_speedFromHaste += aurEff->getEffectExtraField();
    }
    else
    {
        m_target->modAttackSpeedModifier(MELEE, -aurEff->getEffectDamage());
        m_target->modAttackSpeedModifier(OFFHAND, -aurEff->getEffectDamage());

        if (m_target->isCreature())
            static_cast<Creature*>(m_target)->m_speedFromHaste -= aurEff->getEffectExtraField();
    }

    if (m_target->isPlayer())
        static_cast<Player*>(m_target)->updateAttackSpeed();
}

void Aura::SpellAuraForceReaction(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target == nullptr)
        return;

    uint32_t factionId = aurEff->getEffectMiscValue();
    Standing factionRank = Standing(aurEff->getEffectDamage());

    p_target->applyForcedReaction(factionId, factionRank, apply);

    if (p_target->getSession())
    {
        SmsgSetForceReactions managedPacket(p_target->m_forcedReactions);
        p_target->getSession()->sendManagedPacket(managedPacket);
    }
}

void Aura::SpellAuraModRangedHaste(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff->getEffectDamage() < 0)
        mPositive = false;
    else
        mPositive = true;

    if (apply)
        m_target->modAttackSpeedModifier(RANGED, aurEff->getEffectDamage());
    else
        m_target->modAttackSpeedModifier(RANGED, -aurEff->getEffectDamage());

    if (m_target->isPlayer())
        static_cast<Player*>(m_target)->updateAttackSpeed();
}

void Aura::SpellAuraModRangedAmmoHaste(AuraEffectModifier* aurEff, bool apply)
{
    mPositive = true;
    if (p_target == nullptr)
        return;

    if (apply)
        p_target->modAttackSpeedModifier(RANGED, aurEff->getEffectDamage());
    else
        p_target->modAttackSpeedModifier(RANGED, -aurEff->getEffectDamage());

    p_target->updateAttackSpeed();
}

void Aura::SpellAuraModResistanceExclusive(AuraEffectModifier* aurEff, bool apply)
{
    SpellAuraModResistance(aurEff, apply);
}

void Aura::SpellAuraResistPushback(AuraEffectModifier* aurEff, bool apply)
{
    //DK:This is resist for spell casting delay
    //Only use on players for now

    if (p_target != nullptr)
    {
        int32_t val = 0;
        if (apply)
        {
            val = aurEff->getEffectDamage();
            mPositive = true;
        }
        else
            val = -aurEff->getEffectDamage();

        for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; x++)
        {
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
            {
                p_target->m_spellDelayResist[x] += val;
            }
        }
    }
}

void Aura::SpellAuraModShieldBlockPCT(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            p_target->m_modBlockAbsorbValue += (uint32_t)aurEff->getEffectDamage();
        }
        else
        {
            p_target->m_modBlockAbsorbValue -= (uint32_t)aurEff->getEffectDamage();
        }
        p_target->updateStats();
    }
}

void Aura::SpellAuraTrackStealthed(AuraEffectModifier* /*aurEff*/, bool apply)
{
    Unit* c = getUnitCaster();
    if (c == nullptr)
        return;

    c->m_trackStealth = apply;
}

void Aura::SpellAuraModDetectedRange(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target == nullptr)
        return;
    if (apply)
    {
        mPositive = true;
        p_target->m_detectedRange += aurEff->getEffectDamage();
    }
    else
    {
        p_target->m_detectedRange -= aurEff->getEffectDamage();
    }
}

void Aura::SpellAuraSplitDamageFlat(AuraEffectModifier* aurEff, bool apply)
{
    if (m_target->m_damageSplitTarget)
    {
        m_target->m_damageSplitTarget = nullptr;
    }

    if (apply)
    {
        auto ds = std::make_unique<DamageSplitTarget>();
        ds->m_flatDamageSplit = aurEff->getEffectMiscValue();
        ds->m_spellId = getSpellInfo()->getId();
        ds->m_pctDamageSplit = 0;
        ds->damage_type = static_cast<uint8_t>(aurEff->getAuraEffectType());
        ds->creator = (void*)this;
        ds->m_target = m_casterGuid;
        m_target->m_damageSplitTarget = std::move(ds);
        // printf("registering dmg split %u, amount= %u \n",ds->m_spellId, aurEff->getEffectDamage(), aurEff->getEffectMiscValue(), aurEff->getAuraEffect());
    }
}

void Aura::SpellAuraModStealthLevel(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        mPositive = true;
        m_target->modStealthLevel(StealthFlag(aurEff->getEffectMiscValue()), aurEff->getEffectDamage());
    }
    else
        m_target->modStealthLevel(StealthFlag(aurEff->getEffectMiscValue()), -aurEff->getEffectDamage());
}

void Aura::SpellAuraModUnderwaterBreathing(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        // both can be zero (a breath time of zero, an effect of -100 percent): no division then
        const int32_t factor = 1 + aurEff->getEffectDamage() / 100;
        uint32_t m_UnderwaterMaxTimeSaved = p_target->m_underwaterMaxTime;
        if (factor == 0 || m_UnderwaterMaxTimeSaved == 0)
            return;

        if (apply)
            p_target->m_underwaterMaxTime *= factor;
        else
            p_target->m_underwaterMaxTime /= factor;
        p_target->m_underwaterTime *= p_target->m_underwaterMaxTime / m_UnderwaterMaxTimeSaved;
    }
}

void Aura::SpellAuraSafeFall(AuraEffectModifier* aurEff, bool apply)
{
    //FIXME:Find true flag
    if (p_target != nullptr)
    {
        if (apply)
        {
            p_target->m_safeFall += aurEff->getEffectDamage();
        }
        else
        {
            p_target->m_safeFall -= aurEff->getEffectDamage();
        }
    }
}

void Aura::SpellAuraModReputationAdjust(AuraEffectModifier* aurEff, bool apply)
{
    /*mPositive = true;
    bool updateclient = true;
    if (isPassive())
    updateclient = false; // don't update client on passive

    if (m_target->getObjectTypeId()==TYPEID_PLAYER)
    {
    if (apply)
    TO< Player* >(m_target)->modPercAllReputation(aurEff->getEffectDamage(), updateclient);
    else
    TO< Player* >(m_target)->modPercAllReputation(-aurEff->getEffectDamage(), updateclient);
    }*/

    // This is _actually_ "Reputation gains increased by x%."
    // not increase all rep by x%.

    if (p_target != nullptr)
    {
        mPositive = true;
        if (apply)
            p_target->setPctReputationMod(p_target->getPctReputationMod() + aurEff->getEffectDamage());
        else
            p_target->setPctReputationMod(p_target->getPctReputationMod() - aurEff->getEffectDamage());
    }
}

void Aura::SpellAuraNoPVPCredit(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (p_target == nullptr)
        return;

    if (apply)
        p_target->incrementHonorless();
    else
        p_target->decrementHonorless();
}

void Aura::SpellAuraModCritDmgPhysical(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            p_target->m_modPhysCritDmgPct += (uint32_t)aurEff->getEffectDamage();
        }
        else
        {
            p_target->m_modPhysCritDmgPct -= (uint32_t)aurEff->getEffectDamage();
        }
    }
}


void Aura::SpellAuraWaterBreathing(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (p_target != nullptr)
    {
        if (apply)
        {
            mPositive = true;
            p_target->sendStopMirrorTimerPacket(MIRROR_TYPE_BREATH);
            p_target->m_underwaterState = 0;
        }

        p_target->m_isWaterBreathingEnabled = apply;
    }
}

void Aura::SpellAuraAPAttackerBonus(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->m_attackPowerModifier += aurEff->getEffectDamage();
    else
        m_target->m_attackPowerModifier -= aurEff->getEffectDamage();
}


void Aura::SpellAuraModPAttackPower(AuraEffectModifier* aurEff, bool apply)
{
    //!!probably there is a flag or something that will signal if randeg or melee attack power !!! (still missing)
    if (p_target != nullptr)
    {
        if (apply)
        {
            p_target->modAttackPowerMultiplier((float)aurEff->getEffectDamage() / 100.0f);
        }
        else
            p_target->modAttackPowerMultiplier(-(float)aurEff->getEffectDamage() / 100.0f);
        p_target->calculateDamage();
    }
}

void Aura::SpellAuraModRangedAttackPowerPct(AuraEffectModifier* aurEff, bool apply)
{
    if (m_target->isPlayer())
    {
        m_target->modRangedAttackPowerMultiplier(((apply) ? 1 : -1) * (float)aurEff->getEffectDamage() / 100);
        m_target->calculateDamage();
    }
}

void Aura::SpellAuraIncreaseDamageTypePCT(AuraEffectModifier* aurEff, bool apply)
{
    if (m_target->isPlayer())
    {
        if (apply)
        {
            for (uint32_t x = 0; x < 11; x++)
                if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                    static_cast< Player* >(m_target)->m_increaseDamageByTypePct[x + 1] += ((float)(aurEff->getEffectDamage())) / 100;
            if (aurEff->getEffectDamage() < 0)
                mPositive = false;
            else
                mPositive = true;
        }
        else
        {
            for (uint32_t x = 0; x < 11; x++)
            {
                if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                    static_cast< Player* >(m_target)->m_increaseDamageByTypePct[x + 1] -= ((float)(aurEff->getEffectDamage())) / 100;
            }
        }
    }
}

void Aura::SpellAuraIncreaseCricticalTypePCT(AuraEffectModifier* aurEff, bool apply)
{
    if (m_target->isPlayer())
    {
        if (apply)
        {
            for (uint32_t x = 0; x < 11; x++)
                if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                    static_cast< Player* >(m_target)->m_increaseCricticalByTypePct[x + 1] += ((float)(aurEff->getEffectDamage())) / 100;
            if (aurEff->getEffectDamage() < 0)
                mPositive = false;
            else
                mPositive = true;
        }
        else
        {
            for (uint32_t x = 0; x < 11; x++)
            {
                if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                    static_cast< Player* >(m_target)->m_increaseCricticalByTypePct[x + 1] -= ((float)(aurEff->getEffectDamage())) / 100;
            }
        }
    }
}

void Aura::SpellAuraIncreasePartySpeed(AuraEffectModifier* aurEff, bool apply)
{
    if (m_target->isPlayer() && m_target->isAlive() && m_target->getMountDisplayId() == 0)
    {
        if (apply)
        {
            m_target->m_speedModifier += aurEff->getEffectDamage();
        }
        else
        {
            m_target->m_speedModifier -= aurEff->getEffectDamage();
        }
        m_target->updateSpeed();
    }
}

void Aura::SpellAuraIncreaseSpellDamageByAttribute(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val;

    if (apply)
    {
        val = aurEff->getEffectDamage();
        if (val < 0)
            mPositive = false;
        else
            mPositive = true;

        aurEff->setEffectExtraField(val); //we wish to have the same amount when we are removing the spell as when we were applying !
    }
    else
        val = -aurEff->getEffectExtraField();

    uint8_t stat = 3;
    for (uint8_t i = 0; i < 3; i++)
    {
        //bit hacky but it will work with all currently available spells
        if (m_spellInfo->getEffectApplyAuraName(i) == SPELL_AURA_INCREASE_SPELL_HEALING_PCT)
        {
            if (m_spellInfo->getEffectMiscValue(i) < 5)
                stat = static_cast<uint8_t>(m_spellInfo->getEffectMiscValue(i));
            else
                return;
        }
    }

    if (m_target->isPlayer())
    {
        for (uint8_t x = 1; x < TOTAL_SPELL_SCHOOLS; x++)
        {
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
            {
                if (apply)
                {
                    aurEff->setEffectExtraField(Util::float2int32(((float)val / 100) * m_target->getStat(stat)));
                    p_target->modModDamageDonePositive(x, aurEff->getEffectExtraField());
                }
                else
                    p_target->modModDamageDonePositive(x, -aurEff->getEffectExtraField());
            }
        }
        p_target->updateChanceFields();
    }
}

void Aura::SpellAuraModSpellDamageByAP(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val;

    if (apply)
    {
        //!! caster may log out before spell expires on target !
        Unit* pCaster = getUnitCaster();
        if (pCaster == nullptr)
            return;

        val = aurEff->getEffectDamage() * pCaster->getCalculatedAttackPower() / 100;
        if (val < 0)
            mPositive = false;
        else
            mPositive = true;

        aurEff->setEffectExtraField(val); //we wish to have the same amount when we are removing the spell as when we were applying !
    }
    else
        val = -aurEff->getEffectExtraField();

    if (m_target->isPlayer())
    {
        for (uint16_t x = 1; x < 7; x++) //melee damage != spell damage.
            if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                p_target->modModDamageDonePositive(x, val);

        p_target->updateChanceFields();
    }
}

void Aura::SpellAuraIncreaseHealingByAttribute(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (aurEff == nullptr)
        return;

    const int32_t val = aurEff->getEffectDamage();
    if (apply)
        mPositive = (val >= 0);

    const int32_t miscValue = aurEff->getEffectMiscValue();
    if (miscValue < 0 || miscValue >= 5)
    {
        sLogger.failure("Aura::SpellAuraIncreaseHealingByAttribute::Unknown spell attribute type {} in spell {}.", miscValue, getSpellId());
        return;
    }

    if (p_target == nullptr)
        return;

    const auto stat = static_cast<uint8_t>(miscValue);
    p_target->updateChanceFields();

    if (apply)
        aurEff->setEffectExtraField(Util::float2int32((static_cast<float>(val) / 100.0f) * static_cast<float>(p_target->getStat(stat))));

    const int32_t mod = apply ? aurEff->getEffectExtraField() : -aurEff->getEffectExtraField();
    p_target->modModHealingDone(mod);

    for (uint8_t i = 0; i < TOTAL_SPELL_SCHOOLS; ++i)
        p_target->m_healDoneMod[i] += mod;
}

void Aura::SpellAuraModHealingByAP(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    int32_t val = 0;
    if (apply)
    {
        // Caster may log out before spell expires on target
        const Unit* caster = getUnitCaster();
        if (caster == nullptr)
            return;

        val = static_cast<int32_t>((static_cast<int64_t>(aurEff->getEffectDamage()) * caster->getCalculatedAttackPower()) / 100);
        mPositive = (val >= 0);

        // Store applied amount so removal subtracts the exact same value
        aurEff->setEffectExtraField(val);
    }
    else
    {
        val = -aurEff->getEffectExtraField();
    }

    if (val == 0)
        return;

    const auto schoolMask = static_cast<uint32_t>(aurEff->getEffectMiscValue());
    for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; ++x)
    {
        if ((schoolMask & (1u << x)) != 0)
            m_target->m_healDoneMod[x] += val;
    }

    if (p_target != nullptr)
    {
        p_target->modModHealingDone(val);
        p_target->updateChanceFields();
    }
}

void Aura::SpellAuraModHealingDone(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    const int32_t damage = aurEff->getEffectDamage();
    if (apply)
        mPositive = (damage >= 0);

    if (damage == 0)
        return;

    int32_t val = apply ? damage : -damage;

    //\todo: Restrict this TBC 2.3 +Healing/SpellPower conversion (1.88x) to TBC players only; WotLK+ unified Spell Power and creatures can have CLASS_PALADIN
    const uint8_t targetClass = m_target->getClass();
    if (targetClass == DRUID || targetClass == PALADIN || targetClass == SHAMAN || targetClass == PRIEST)
        val = Util::float2int32(static_cast<float>(val) * 1.88f);

    const auto schoolMask = static_cast<uint32_t>(aurEff->getEffectMiscValue());
    for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; ++x)
    {
        if ((schoolMask & (1u << x)) != 0)
            m_target->m_healDoneMod[x] += val;
    }

    if (p_target != nullptr)
    {
        p_target->updateChanceFields();
        p_target->modModHealingDone(val);
    }
}

void Aura::SpellAuraModHealingDonePct(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val;
    if (apply)
    {
        val = aurEff->getEffectDamage();
        if (val < 0)
            mPositive = false;
        else
            mPositive = true;
    }
    else
        val = -aurEff->getEffectDamage();

    for (uint32_t x = 0; x < 7; x++)
    {
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
        {
            m_target->m_healDonePctMod[x] += ((float)(val)) / 100;
        }
    }
}

void Aura::SpellAuraEmphaty(AuraEffectModifier* /*aurEff*/, bool apply)
{
    mPositive = true;
    Player* caster = getPlayerCaster();
    if (caster == nullptr)
        return;

    // Show extra info about beast
    uint32_t dynflags = m_target->getDynamicFlags();
    if (apply)
        dynflags |= U_DYN_FLAG_PLAYER_INFO;

    m_target->BuildFieldUpdatePacket(caster, Version::unitDynamicFlagsIndex(), dynflags);
}

void Aura::SpellAuraModOffhandDamagePCT(AuraEffectModifier* aurEff, bool apply)
{
    //Used only by talents of rogue and warrior;passive,positive
    if (p_target != nullptr)
    {
        if (apply)
        {
            mPositive = true;
            p_target->m_offhandDmgMod *= (100 + aurEff->getEffectDamage()) / 100.0f;
        }
        else
            p_target->m_offhandDmgMod /= (100 + aurEff->getEffectDamage()) / 100.0f;

        p_target->calculateDamage();
    }
}

void Aura::SpellAuraModPenetration(AuraEffectModifier* aurEff, bool apply) // armor penetration & spell penetration
{
    if (aurEff == nullptr || m_target == nullptr || m_spellInfo == nullptr)
        return;

    const uint32_t spellId = m_spellInfo->getId();

    // SPELL_HASH_SERRATED_BLADES
    if (spellId == 14171 || spellId == 14172 || spellId == 14173)
    {
        if (p_target == nullptr)
            return;

        float factor = 0.0f;
        if (spellId == 14171)
            factor = 2.67f;
        else if (spellId == 14172)
            factor = 5.43f;
        else
            factor = 8.0f;

        //\todo: Store applied bonus in aurEff->setEffectExtraField(...) so leveling up while the aura is active does not cause drift on removal
        const float delta = static_cast<float>(m_target->getLevel()) * factor;
        p_target->m_powerCostPctMod[0] += apply ? delta : -delta;
        return;
    }

    const int32_t damage = aurEff->getEffectDamage();
    if (apply)
        mPositive = (damage < 0);

    if (damage == 0)
        return;

    const int32_t signedDamage = apply ? damage : -damage;
    const auto schoolMask = static_cast<uint32_t>(aurEff->getEffectMiscValue());

    for (uint8_t x = 0; x < 7; ++x)
    {
        if ((schoolMask & (1u << x)) != 0)
            m_target->m_powerCostPctMod[x] -= signedDamage;
    }

    if (p_target != nullptr && WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        if ((schoolMask & 124u) != 0)
            p_target->modModTargetResistance(signedDamage);

        if ((schoolMask & 1u) != 0)
            p_target->modModTargetPhysicalResistance(signedDamage);
    }
}

void Aura::SpellAuraIncreaseArmorByPctInt(AuraEffectModifier* aurEff, bool apply)
{
    uint32_t i_Int = m_target->getStat(STAT_INTELLECT);

    int32_t amt = Util::float2int32(i_Int * ((float)aurEff->getEffectDamage() / 100.0f));
    amt *= (!apply) ? -1 : 1;

    for (uint8_t x = 0; x < TOTAL_SPELL_SCHOOLS; x++)
    {
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
        {
            if (p_target != nullptr)
            {
                p_target->m_flatResistanceModifierPos[x] += amt;
                p_target->calcResistance(x);
            }
            else if (m_target->isCreature())
            {
                static_cast< Creature* >(m_target)->FlatResistanceMod[x] += amt;
                static_cast< Creature* >(m_target)->CalcResistance(x);
            }
        }
    }
}

void Aura::SpellAuraReduceAttackerMHitChance(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target == nullptr)
        return;
    if (apply)
        p_target->m_resistHit[MOD_MELEE] += aurEff->getEffectDamage();
    else
        p_target->m_resistHit[MOD_MELEE] -= aurEff->getEffectDamage();
}

void Aura::SpellAuraReduceAttackerRHitChance(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target == nullptr)
        return;
    if (apply)
        p_target->m_resistHit[MOD_RANGED] += aurEff->getEffectDamage();
    else
        p_target->m_resistHit[MOD_RANGED] -= aurEff->getEffectDamage();
}

void Aura::SpellAuraReduceAttackerSHitChance(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target == nullptr)
        return;
    for (uint8_t i = 0; i < TOTAL_SPELL_SCHOOLS; i++)
    {
        if (aurEff->getEffectMiscValue() & (1 << i)) // check school
        {
            // signs reversed intentionally
            if (apply)
                p_target->m_resistHitSpell[i] -= aurEff->getEffectDamage();
            else
                p_target->m_resistHitSpell[i] += aurEff->getEffectDamage();
        }
    }
}

void Aura::SpellAuraLimitSpeed(AuraEffectModifier* aurEff, bool apply)
{
    int32_t amount = (apply) ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();
    m_target->m_maxSpeed += (float)amount;
    m_target->updateSpeed();
}

void Aura::SpellAuraIncreaseTimeBetweenAttacksPCT(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val = (apply) ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();
    float pct_value = -val / 100.0f;
    m_target->modModCastSpeed(pct_value);
}

void Aura::SpellAuraMeleeHaste(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff->getEffectDamage() < 0)
        mPositive = false;
    else
        mPositive = true;

    if (apply)
    {
        m_target->modAttackSpeedModifier(MELEE, aurEff->getEffectDamage());
        m_target->modAttackSpeedModifier(OFFHAND, aurEff->getEffectDamage());
        m_target->modAttackSpeedModifier(RANGED, aurEff->getEffectDamage());
    }
    else
    {
        m_target->modAttackSpeedModifier(MELEE, -aurEff->getEffectDamage());
        m_target->modAttackSpeedModifier(OFFHAND, -aurEff->getEffectDamage());
        m_target->modAttackSpeedModifier(RANGED, -aurEff->getEffectDamage());
    }

    if (m_target->isPlayer())
        static_cast<Player*>(m_target)->updateAttackSpeed();
}

/*
void Aura::SpellAuraIncreaseSpellDamageByInt(AuraEffectModifier* aurEff, bool apply)
{
float val;
if (apply)
{
val = aurEff->getEffectDamage()/100.0f;
if (aurEff->getEffectDamage()>0)
mPositive = true;
else
mPositive = false;
}
else
val =- aurEff->getEffectDamage()/100.0f;

if (m_target->isPlayer())
{
for (uint32_t x=1;x<7;x++)
{
if (aurEff->getEffectMiscValue() & (((uint32_t)1)<<x))
{
TO< Player* >(m_target)->SpellDmgDoneByInt[x]+=val;
}
}
}
}

void Aura::SpellAuraIncreaseHealingByInt(AuraEffectModifier* aurEff, bool apply)
{
float val;
if (apply)
{
val = aurEff->getEffectDamage()/100.0f;
if (val>0)
mPositive = true;
else
mPositive = false;
}
else
val =- aurEff->getEffectDamage()/100.0f;

if (m_target->isPlayer())
{
for (uint32_t x=1;x<7;x++)
{
//  if (aurEff->getEffectMiscValue() & (((uint32_t)1)<<x))
{
TO< Player* >(m_target)->SpellHealDoneByInt[x]+=val;
}
}
}
}
*/

void Aura::SpellAuraIncreaseAllWeaponSkill(AuraEffectModifier* aurEff, bool apply)
{
    if (m_target->isPlayer())
    {
        const auto amount = static_cast<int16_t>(aurEff->getEffectDamage());
        if (apply)
        {
            mPositive = true;
            // TO< Player* >(m_target)->ModSkillBonusType(SKILL_TYPE_WEAPON, aurEff->getEffectDamage());
            //since the frikkin above line does not work we have to do it manually
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_SWORDS, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_AXES, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_BOWS, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_GUNS, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_MACES, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_2H_SWORDS, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_STAVES, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_2H_MACES, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_2H_AXES, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_DAGGERS, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_CROSSBOWS, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_WANDS, amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_POLEARMS, amount, true);
        }
        else
        {
            //  TO< Player* >(m_target)->ModSkillBonusType(SKILL_TYPE_WEAPON, -aurEff->getEffectDamage());
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_SWORDS, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_AXES, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_BOWS, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_GUNS, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_MACES, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_2H_SWORDS, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_STAVES, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_2H_MACES, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_2H_AXES, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_DAGGERS, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_CROSSBOWS, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_WANDS, -amount, true);
            static_cast< Player* >(m_target)->modifySkillBonus(SKILL_POLEARMS, -amount, true);
        }

        static_cast< Player* >(m_target)->updateStats();
    }
}

void Aura::SpellAuraIncreaseHitRate(AuraEffectModifier* aurEff, bool apply)
{
    if (!m_target->isPlayer())
        return;

    static_cast< Player* >(m_target)->modifyBonuses(ITEM_MOD_SPELL_HIT_RATING, aurEff->getEffectDamage(), apply);
    static_cast< Player* >(m_target)->updateStats();
}

void Aura::SpellAuraIncreaseRageFromDamageDealtPCT(AuraEffectModifier* aurEff, bool apply)
{
    if (!m_target->isPlayer())
        return;

    static_cast< Player* >(m_target)->m_rageFromDamageDealt += (apply) ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();
}

void Aura::SpellAuraReduceCritMeleeAttackDmg(AuraEffectModifier* aurEff, bool apply)
{
    signed int val;
    if (apply)
        val = aurEff->getEffectDamage();
    else
        val = -aurEff->getEffectDamage();

    for (uint32_t x = 1; x < 7; x++)
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
            m_target->m_critMeleeDamageTakenPctMod[x] += val / 100.0f;
}

void Aura::SpellAuraReduceCritRangedAttackDmg(AuraEffectModifier* aurEff, bool apply)
{
    signed int val;
    if (apply)
        val = aurEff->getEffectDamage();
    else
        val = -aurEff->getEffectDamage();

    for (uint32_t x = 1; x < 7; x++)
        if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
            m_target->m_critRangedDamageTakenPctMod[x] += val / 100.0f;
}

void Aura::SpellAuraEnableFlight(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        m_target->setMoveCanFly(true);
        m_target->m_flyspeedModifier += aurEff->getEffectDamage();
        m_target->updateSpeed();
        if (m_target->isPlayer())
        {
            static_cast< Player* >(m_target)->m_flyingAura = m_spellInfo->getId();
        }
    }
    else
    {
        m_target->setMoveCanFly(false);
        m_target->m_flyspeedModifier -= aurEff->getEffectDamage();
        m_target->updateSpeed();
        if (m_target->isPlayer())
        {
            static_cast< Player* >(m_target)->m_flyingAura = 0;
        }
    }
}

void Aura::SpellAuraEnableFlightWithUnmountedSpeed(AuraEffectModifier* aurEff, bool apply)
{
    // Used in flight form (only so far)
    if (apply)
    {
        m_target->setMoveCanFly(true);
        m_target->m_flyspeedModifier += aurEff->getEffectDamage();
        m_target->updateSpeed();
        if (m_target->isPlayer())
        {
            static_cast< Player* >(m_target)->m_flyingAura = m_spellInfo->getId();
        }
    }
    else
    {
        m_target->setMoveCanFly(false);
        m_target->m_flyspeedModifier -= aurEff->getEffectDamage();
        m_target->updateSpeed();
        if (m_target->isPlayer())
        {
            static_cast< Player* >(m_target)->m_flyingAura = 0;
        }
    }
}

void Aura::SpellAuraIncreaseMovementAndMountedSpeed(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->m_mountedspeedModifier += aurEff->getEffectDamage();
    else
        m_target->m_mountedspeedModifier -= aurEff->getEffectDamage();
    m_target->updateSpeed();
}

void Aura::SpellAuraIncreaseFlightSpeed(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->m_flyspeedModifier += aurEff->getEffectDamage();
    else
        m_target->m_flyspeedModifier -= aurEff->getEffectDamage();
    m_target->updateSpeed();
}


void Aura::SpellAuraIncreaseRating(AuraEffectModifier* aurEff, bool apply)
{
    int v = apply ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();

    if (!m_target->isPlayer())
        return;

    Player* plr = static_cast< Player* >(m_target);
    for (uint32_t x = 1; x < 24; x++)  //skip x= 0
        if ((((uint32_t)1) << x) & aurEff->getEffectMiscValue())
            plr->modifyBonuses(11 + x, aurEff->getEffectDamage(), apply);

    //MELEE_CRITICAL_AVOIDANCE_RATING + RANGED_CRITICAL_AVOIDANCE_RATING + SPELL_CRITICAL_AVOIDANCE_RATING
    //comes only as combination of them  - ModifyBonuses() not adding them individually anyhow
    if (aurEff->getEffectMiscValue() & (0x0004000 | 0x0008000 | 0x0010000))
        plr->modifyBonuses(ITEM_MOD_RESILIENCE_RATING, aurEff->getEffectDamage(), apply);

    if (aurEff->getEffectMiscValue() & 1)  //weapon skill
    {
        std::map<uint32_t, uint32_t>::iterator i;
        for (uint32_t y = 0; y < 20; y++)
            if (m_spellInfo->getEquippedItemSubClass() & (((uint32_t)1) << y))
            {
                i = static_cast< Player* >(m_target)->m_wratings.find(y);
                if (i == static_cast< Player* >(m_target)->m_wratings.end())    //no prev
                {
                    static_cast< Player* >(m_target)->m_wratings[y] = v;
                }
                else
                {
                    i->second += v;
                    if (i->second == 0)
                        static_cast< Player* >(m_target)->m_wratings.erase(i);
                }
            }
    }

    plr->updateStats();
}

void Aura::SpellAuraRegenManaStatPCT(AuraEffectModifier* aurEff, bool apply)
{
    if (!m_target->isPlayer())
        return;

    if (apply)
        static_cast<Player*>(m_target)->m_modManaRegenFromStat[aurEff->getEffectMiscValue()] += aurEff->getEffectDamage();
    else
        static_cast<Player*>(m_target)->m_modManaRegenFromStat[aurEff->getEffectMiscValue()] -= aurEff->getEffectDamage();

    static_cast<Player*>(m_target)->updateStats();
}

void Aura::SpellAuraSpellHealingStatPCT(AuraEffectModifier* aurEff, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (aurEff == nullptr || m_target == nullptr)
        return;

    auto* player = m_target->ToPlayer();
    if (player == nullptr)
        return;

    //\todo: Support TBC SPELL_AURA_MOD_SPELL_HEALING_OF_STAT_PERCENT vs WotLK+ SPELL_AURA_MOD_CRITICAL_RATING_FROM_STAT using aurEff->getEffectMiscValue() instead of hardcoding STAT_SPIRIT
    if (apply)
    {
        const auto bonus = static_cast<int32_t>((static_cast<int64_t>(player->getStat(STAT_SPIRIT)) * aurEff->getEffectDamage()) / 100);
        aurEff->setEffectExtraField(bonus);
    }

    const int32_t bonus = aurEff->getEffectExtraField();
    if (bonus == 0)
        return;

    player->modifyBonuses(ITEM_MOD_CRITICAL_STRIKE_RATING, bonus, apply);
    player->updateChances();
}

void Aura::SpellAuraAllowFlight(AuraEffectModifier* /*aurEff*/, bool apply)
{
    m_target->setMoveCanFly(apply);
}

void Aura::SpellAuraFinishingMovesCannotBeDodged(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
    {
        if (!m_target->isPlayer())
            return;

        static_cast<Player*>(m_target)->m_finishingMovesDodge = true;
    }
    else
    {
        if (!m_target->isPlayer())
            return;

        static_cast<Player*>(m_target)->m_finishingMovesDodge = false;
    }
}

void Aura::SpellAuraReduceAOEDamageTaken(AuraEffectModifier* aurEff, bool apply)
{
    float val = aurEff->getEffectDamage() / 100.0f;
    if (apply)
    {
        aurEff->setEffectExtraField((int)(m_target->m_AOEDmgMod * val));
        m_target->m_AOEDmgMod += aurEff->getEffectExtraField();
    }
    else
    {
        m_target->m_AOEDmgMod -= aurEff->getEffectExtraField();
    }
}

void Aura::SpellAuraIncreaseMaxHealth(AuraEffectModifier* aurEff, bool apply)
{
    //should only be used by a player
    //and only ever target players
    if (!m_target->isPlayer())
        return;

    int32_t amount;
    if (apply)
        amount = aurEff->getEffectDamage();
    else
        amount = -aurEff->getEffectDamage();

    static_cast<Player*>(m_target)->setHealthFromSpell(static_cast<Player*>(m_target)->getHealthFromSpell() + amount);
    static_cast<Player*>(m_target)->updateStats();
}

void Aura::SpellAuraSpiritOfRedemption(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (!m_target->isPlayer())
        return;

    if (apply)
    {
        m_target->setScale(0.5);
        m_target->setHealth(1);
        SpellInfo const* sorInfo = sSpellMgr.getSpellInfo(27792);
        Spell* sor = sSpellMgr.newSpell(m_target, sorInfo, true, nullptr);
        SpellCastTargets spellTargets(m_target->getGuid());
        sor->prepare(&spellTargets);
    }
    else
    {
        m_target->setScale(1);
        m_target->removeAllAurasById(27792);
        m_target->setHealth(0);
    }
}

void Aura::SpellAuraIncreaseRepGainPct(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target)
    {
        mPositive = true;
        if (apply)
            p_target->setPctReputationMod(p_target->getPctReputationMod() + aurEff->getEffectDamage());
        else
            p_target->setPctReputationMod(p_target->getPctReputationMod() - aurEff->getEffectDamage());
    }
}

void Aura::SpellAuraIncreaseRAPbyStatPct(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        if (aurEff->getEffectDamage() > 0)
            mPositive = true;
        else
            mPositive = false;

        uint8_t modValue = static_cast<uint8_t>(aurEff->getEffectMiscValue());
        aurEff->setEffectExtraField(m_target->getStat(modValue) * aurEff->getEffectDamage() / 100);
        m_target->modRangedAttackPowerMods(aurEff->getEffectExtraField());
    }
    else
        m_target->modRangedAttackPowerMods(-aurEff->getEffectExtraField());

    m_target->calculateDamage();
}

/* not used
void Aura::SpellAuraModRangedDamageTakenPCT(AuraEffectModifier* aurEff, bool apply)
{
if (apply)
m_target->RangedDamageTakenPct += aurEff->getEffectDamage();
else
m_target->RangedDamageTakenPct -= aurEff->getEffectDamage();
}*/

void Aura::SpellAuraModBlockValue(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target != nullptr)
    {
        int32_t amt;
        if (apply)
        {
            amt = aurEff->getEffectDamage();
            if (amt < 0)
                mPositive = false;
            else
                mPositive = true;
        }
        else
        {
            amt = -aurEff->getEffectDamage();
        }
        p_target->m_modBlockValueFromSpells += amt;
        p_target->updateStats();
    }
}

void Aura::SendChannelUpdate(uint32_t time, Object* m_caster)
{
    MsgChannelUpdate sendPacket(m_caster->GetNewGUID(), time);
    PacketBroadcast::sendToSet(*m_caster, sendPacket, true);
}

void Aura::SpellAuraExpertise(AuraEffectModifier* /*aurEff*/, bool /*apply*/)
{
    if (p_target == nullptr)
        return;

    p_target->calcExpertise();
}

void Aura::SpellAuraForceMoveForward(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (m_target == nullptr)
        return;

    if (apply)
        m_target->addUnitFlags2(UNIT_FLAG2_FORCE_MOVE);
    else
        m_target->removeUnitFlags2(UNIT_FLAG2_FORCE_MOVE);
}

void Aura::SpellAuraComprehendLang(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (m_target == nullptr)
        return;

    if (apply)
        m_target->addUnitFlags2(UNIT_FLAG2_COMPREHEND_LANG);
    else
        m_target->removeUnitFlags2(UNIT_FLAG2_COMPREHEND_LANG);
}

void Aura::SpellAuraModPossessPet(AuraEffectModifier* /*aurEff*/, bool apply)
{
    Player* pCaster = getPlayerCaster();
    if (pCaster == nullptr || !pCaster->IsInWorld())
        return;

    if (!m_target->isPet() || m_target->getPlayerOwner() != pCaster)
        return;

    if (apply)
    {
        pCaster->possess(m_target);
        pCaster->speedCheatDelay(getTimeLeft());
    }
    else
    {
        pCaster->unPossess();
    }
}

void Aura::SpellAuraReduceEffectDuration(AuraEffectModifier* aurEff, bool apply)
{
    if (!m_target->isPlayer())
        return;

    int32_t val;
    if (apply)
    {
        mPositive = true;
        val = aurEff->getEffectDamage(); ///\todo Only maximum effect should be used for Silence or Interrupt effects reduction
    }
    else
    {
        val = -aurEff->getEffectDamage();
    }
    if (aurEff->getEffectMiscValue() > 0 && aurEff->getEffectMiscValue() < 28)
    {
        m_target->m_mechanicDurationPctMod[aurEff->getEffectMiscValue()] += val;
    }
}

// Caster = player
// Target = vehicle
void Aura::HandleAuraControlVehicle(AuraEffectModifier* aurEff, bool apply)
{
    if (!getCaster())
        return;

    if (!getCaster()->isCreatureOrPlayer())
        return;

    if ((m_target->isCreature() && !m_target->isVehicle()) || !m_target->getVehicleKit())
        return;

    Unit* caster = static_cast<Unit*>(getCaster());
    auto seatId = static_cast<int8_t>(aurEff->getEffectBaseDamage() - 1);

    if (apply)
    {
        caster->enterVehicle(m_target->getVehicleKit(), seatId);
    }
    else
    {
        if (getSpellId() == 53111) // Devour Humanoid
        {
            if (caster->getObjectTypeId() == TYPEID_UNIT)
                caster->ToCreature()->despawn(0, 0);
        }

        if (seatId == m_target->getVehicleKit()->getSeatForNumberPassenger(caster))
            caster->exitVehicle();
        else if (seatId >= 0)
            m_target->getVehicleKit()->removePassenger(caster);
        else
            caster->exitVehicle();

        // some SPELL_AURA_CONTROL_VEHICLE auras have a dummy effect on the player - remove them
        caster->removeAllAurasById(getSpellId());
    }
}

void Aura::SpellAuraModCombatResultChance(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        switch (aurEff->getEffectMiscValue())
        {
            case 1:
                //m_target->m_CombatResult_Parry += aurEff->getEffectDamage(); // parry?
                break;
            case 2:
                m_target->m_CombatResult_Dodge += aurEff->getEffectDamage();
                break;
        }
    }
    else
    {
        switch (aurEff->getEffectMiscValue())
        {
            case 1:
                //m_target->m_CombatResult_Parry += -aurEff->getEffectDamage(); // parry?
                break;
            case 2:
                m_target->m_CombatResult_Dodge += -aurEff->getEffectDamage();
                break;
        }
    }
}

void Aura::SpellAuraAddHealth(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        mPositive = true;
        m_target->modMaxHealth(aurEff->getEffectDamage());
        m_target->modHealth(aurEff->getEffectDamage());
    }
    else
    {
        m_target->modMaxHealth(-aurEff->getEffectDamage());
        uint32_t maxHealth = m_target->getMaxHealth();
        if (m_target->getHealth() > maxHealth)
            m_target->setMaxHealth(maxHealth);
    }
}

void Aura::SpellAuraRemoveReagentCost(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
        return;

    if (p_target == nullptr)
        return;

    if (apply)
        p_target->addUnitFlags(UNIT_FLAG_NO_REAGANT_COST);
    else
        p_target->removeUnitFlags(UNIT_FLAG_NO_REAGANT_COST);
}

void Aura::SpellAuraBlockMultipleDamage(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target == nullptr)
        return;

    if (apply)
        p_target->m_blockModPct += aurEff->getEffectDamage();
    else
        p_target->m_blockModPct += -aurEff->getEffectDamage();
}

void Aura::SpellAuraModMechanicDmgTakenPct(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
        m_target->m_modDamageTakenByMechPct[aurEff->getEffectMiscValue()] += (float)aurEff->getEffectDamage() / 100;

    else
        m_target->m_modDamageTakenByMechPct[aurEff->getEffectMiscValue()] -= (float)aurEff->getEffectDamage() / 100;
}

void Aura::SpellAuraAllowOnlyAbility(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
        return;

    // Cannot perform any abilities, currently only works on players
    if (p_target == nullptr)
        return;

    if (apply)
        p_target->addPlayerFlags(PLAYER_FLAG_PREVENT_SPELL_CAST);
    else
        p_target->removePlayerFlags(PLAYER_FLAG_PREVENT_SPELL_CAST);
}

void Aura::SpellAuraIncreaseAPbyStatPct(AuraEffectModifier* aurEff, bool apply)
{
    if (apply)
    {
        if (aurEff->getEffectDamage() > 0)
            mPositive = true;
        else
            mPositive = false;

        uint8_t modValue = static_cast<uint8_t>(aurEff->getEffectMiscValue());

        aurEff->setEffectExtraField(m_target->getStat(modValue) * aurEff->getEffectDamage() / 100);
        m_target->modAttackPowerMods(aurEff->getEffectExtraField());
    }
    else
        m_target->modAttackPowerMods(-aurEff->getEffectExtraField());

    m_target->calculateDamage();
}

void Aura::SpellAuraModSpellDamageDOTPct(AuraEffectModifier* aurEff, bool apply)
{
    int32_t val = (apply) ? aurEff->getEffectDamage() : -aurEff->getEffectDamage();

    switch (m_spellInfo->getId())
    {
        //SPELL_HASH_HAUNT
        case 48181:
        case 48184:
        case 48210:
        case 50091:
        case 59161:
        case 59163:
        case 59164:
            m_target->m_DoTPctIncrease[m_spellInfo->getFirstSchoolFromSchoolMask()] += val;
            break;
        default:
        {
            for (uint32_t x = 0; x < 7; x++)
            {
                if (aurEff->getEffectMiscValue() & (((uint32_t)1) << x))
                {
                    m_target->m_DoTPctIncrease[x] += val;
                }
            }
        } break;
    }
}

void Aura::SpellAuraConsumeNoAmmo(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (p_target == nullptr || m_spellInfo == nullptr)
        return;

    if (apply)
    {
        p_target->m_requiresNoAmmo = true;
        return;
    }

    bool other = false;
    const uint32_t spellId = m_spellInfo->getId();

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
    {
        if (spellId == 46699)
        {
            // Unequipping Thori'dal: check if another aura with no-ammo effect is still active
            //\todo: hasAuraWithAuraEffect(SPELL_AURA_CONSUMES_NO_AMMO) matches the expiring Thori'dal aura itself while it is still on p_target during removal (count >= 2 below handles this properly)
            if (p_target->hasAuraWithAuraEffect(SPELL_AURA_CONSUMES_NO_AMMO))
                other = true;
        }
        else if (p_target->getAuraWithId(46699) != nullptr)
        {
            // Thori'dal is still equipped
            other = true;
        }

        // More than 1 aura with no-ammo consumption effect active
        if (p_target->getAuraCountForEffect(SPELL_AURA_CONSUMES_NO_AMMO) >= 2)
            other = true;
    }
    else
    {
        if (spellId != 46699 && p_target->getAuraWithId(46699) != nullptr)
            other = true;
    }

    p_target->m_requiresNoAmmo = other;
}

void Aura::SpellAuraModIgnoreArmorPct(AuraEffectModifier* aurEff, bool apply)
{
    switch (getSpellInfo()->getId())
    {
        case 5530:
        case 12284:
        case 12701:
        case 12702:
        case 12703:
        case 12704:
        case 13709:
        case 13800:
        case 13801:
        case 13802:
        case 13803:
        case 20864:
        case 59224:
            {
                if (apply)
                    m_target->m_ignoreArmorPctMaceSpec += (aurEff->getEffectDamage() / 100.0f);
                else
                    m_target->m_ignoreArmorPctMaceSpec -= (aurEff->getEffectDamage() / 100.0f);
            } break;
        default:
            {
                if (apply)
                    m_target->m_ignoreArmorPct += (aurEff->getEffectDamage() / 100.0f);
                else
                    m_target->m_ignoreArmorPct -= (aurEff->getEffectDamage() / 100.0f);
            } break;
    }
}

void Aura::SpellAuraModBaseHealth(AuraEffectModifier* aurEff, bool apply)
{
    if (!p_target)
        return;

    if (apply)
        aurEff->setEffectExtraField(p_target->getBaseHealth());

    int32_t amt = aurEff->getEffectExtraField() * aurEff->getEffectDamage() / 100;

    if (!apply)
        amt *= -1;

    p_target->setHealthFromSpell(p_target->getHealthFromSpell() + amt);
    p_target->updateStats();
}

void Aura::SpellAuraModAttackPowerOfArmor(AuraEffectModifier* aurEff, bool apply)
{
    /* Need more info about mods, currently it's only for armor
    uint32_t modifier;
    switch(aurEff->getEffectMiscValue()):
    {
    case 1: //Armor
    modifier = UNIT_FIELD_RESISTANCES;
    break;
    }
    */

    if (apply)
    {
        if (aurEff->getEffectDamage() > 0)
            mPositive = true;
        else
            mPositive = false;

        aurEff->setEffectExtraField(m_target->getResistance(SCHOOL_NORMAL) / aurEff->getEffectDamage());
        m_target->modAttackPowerMods(aurEff->getEffectExtraField());
    }
    else
        m_target->modAttackPowerMods(-aurEff->getEffectExtraField());

    m_target->calculateDamage();
}

void Aura::SpellAuraDeflectSpells(AuraEffectModifier* /*aurEff*/, bool /*apply*/)
{
    //Currently used only by Detterence and handled in Spell::DidHit
}

void Aura::SpellAuraPhase(AuraEffectModifier* aurEff, bool apply)
{
    if (aurEff == nullptr || m_target == nullptr || m_spellInfo == nullptr)
        return;

    if (apply && WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
    {
        if (m_target->getAuraCountForEffect(SPELL_AURA_PHASE) > 1)
        {
            if (auto* player = m_target->ToPlayer())
            {
                if (const auto session = player->getSession())
                    session->systemMessage("You can have only one phase aura!");
            }
            removeAura();
            return;
        }
    }

    if (apply)
    {
        const uint8_t effIndex = aurEff->getEffectIndex();
        uint32_t phaseId = 0;

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        {
            // MoP stores the phase ID in MiscValueB
            phaseId = static_cast<uint32_t>(m_spellInfo->getEffectMiscValueB(effIndex));
            sLogger.debug("SpellAuraPhase: spell {} MiscValue {} MiscValueB {} target {}", m_spellInfo->getId(), m_spellInfo->getEffectMiscValue(effIndex), phaseId, m_target->getGuid());
        }
        else
        {
            phaseId = static_cast<uint32_t>(m_spellInfo->getEffectMiscValue(effIndex));
        }

        if (auto* player = m_target->ToPlayer())
            player->setPhase(PHASE_SET, phaseId);
        else
            m_target->setPhase(PHASE_SET, phaseId);
    }
    else
    {
        if (auto* player = m_target->ToPlayer())
            player->setPhase(PHASE_RESET);
        else
            m_target->setPhase(PHASE_RESET);
    }
}

void Aura::SpellAuraCallStabledPet(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (apply)
    {
        Player* pcaster = getPlayerCaster();
        if (pcaster != nullptr && pcaster->getClass() == HUNTER && pcaster->getSession() != nullptr)
            pcaster->getSession()->sendStabledPetList(0);
    }
}

void Aura::SpellAuraConvertRune(AuraEffectModifier* aurEff, bool apply)
{
    if (p_target == nullptr || !p_target->isClassDeathKnight())
        return;

    DeathKnight* dk = static_cast<DeathKnight*>(p_target);

    if (apply)
    {
        for (uint8_t i = 0; i < MAX_RUNES; ++i)
        {
            if (dk->GetRuneType(i) == aurEff->getEffectMiscValue() && !dk->GetRuneIsUsed(i))
            {
                dk->ConvertRune(i, static_cast<uint8_t>(getSpellInfo()->getEffectMiscValueB(aurEff->getEffectIndex())));
            }
        }
    }
    else
    {
        for (uint8_t i = 0; i < MAX_RUNES; ++i)
        {
            if (dk->GetRuneType(i) == getSpellInfo()->getEffectMiscValueB(aurEff->getEffectIndex()))
            {
                dk->ConvertRune(i, dk->GetBaseRuneType(i));
            }
        }
    }
}

void Aura::SpellAuraMirrorImage(AuraEffectModifier* aurEff, bool apply)
{
    if (m_target == nullptr || !m_target->isCreature())
        return;

    if (apply && m_target->isSummon() && m_target->getCreatedByGuid() == getCasterGuid())
    {
        auto* summon = static_cast<Summon*>(m_target);
        if (const Unit* owner = summon->getUnitOwner())
            summon->setDisplayId(owner->getDisplayId());

        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_TBC))
            summon->addUnitFlags2(UNIT_FLAG2_MIRROR_IMAGE);
    }

    SpellAuraMirrorImage2(aurEff, apply);
}

void Aura::SpellAuraMirrorImage2(AuraEffectModifier* /*aurEff*/, bool apply)
{
    if (m_target == nullptr)
        return;

    if (apply && m_target->isSummon() && (m_target->getCreatedByGuid() == getCasterGuid()))
    {
        if (auto* const p = getPlayerCaster())
        {
            Item* item;

            item = p->getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_MAINHAND);
            if (item != nullptr)
                m_target->setVirtualItemSlotOrDisplayId(0, item->getItemProperties()->ItemId);

            item = p->getItemInterface()->GetInventoryItem(EQUIPMENT_SLOT_OFFHAND);
            if (item != nullptr)
                m_target->setVirtualItemSlotOrDisplayId(OFFHAND, item->getItemProperties()->ItemId);
        }
        else if (auto* const unit = getUnitCaster())
        {
            m_target->setVirtualItemSlotOrDisplayId(MELEE, unit->getVirtualItemSlotOrDisplayId(MELEE));
            m_target->setVirtualItemSlotOrDisplayId(OFFHAND, unit->getVirtualItemSlotOrDisplayId(OFFHAND));
            m_target->setVirtualItemSlotOrDisplayId(RANGED, unit->getVirtualItemSlotOrDisplayId(RANGED));
        }
    }
}
