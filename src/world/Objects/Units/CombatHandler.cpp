/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "CombatHandler.hpp"
#include "Players/Player.hpp"
#include "Server/Script/ScriptMgr.hpp"
#include "Unit.hpp"
#include "UnitDefines.hpp"
#include "Creatures/AIInterface.h"
#include "Creatures/Summons/Summon.hpp"
#include "Creatures/Summons/SummonHandler.hpp"
#include "Server/Script/HookInterface.hpp"
#include "Utilities/Util.hpp"

#include <vector>

CombatHandler::CombatHandler(Unit* owner) : m_owner(owner)
{}

void CombatHandler::onHostileAction(Unit* victim, bool skipInitialDelay/* = false*/)
{
    if (victim == nullptr || !victim->IsInWorld())
        return;

    {
        std::lock_guard<std::mutex> guard(m_mutexCombat);
        _initiateCombatWith(victim);

        if (!skipInitialDelay)
        {
            m_combatBatchAttackingTargets.insert(std::make_pair(victim->getGuid(), BatchTargetInfo(victim, false)));
            return;
        }
    }

    // Without the lock, see updateCombat()
    const auto msTime = Util::getMSTime();
    _checkPvpFlags(victim, false);
    _combatAction(victim, msTime, false, true);
}

void CombatHandler::onFriendlyAction(Unit* target, bool skipInitialDelay/* = false*/)
{
    if (target == nullptr || !target->IsInWorld())
        return;

    // If target is not in combat, unit should not get in combat either
    if (!target->getCombatHandler().isInCombat())
        return;

    {
        std::lock_guard<std::mutex> guard(m_mutexCombat);
        _initiateCombatWith(target);

        if (!skipInitialDelay)
        {
            m_combatBatchAttackingTargets.insert(std::make_pair(target->getGuid(), BatchTargetInfo(target, true)));
            return;
        }
    }

    // Without the lock, see updateCombat()
    const auto msTime = Util::getMSTime();
    _checkPvpFlags(target, true);
    _combatAction(target, msTime, true, true);
}

void CombatHandler::takeCombatAction(Unit* initiater, bool friendlyCombat/* = false*/, bool skipInitialDelay/* = false*/)
{
    if (initiater == nullptr || !initiater->IsInWorld())
        return;

    {
        std::lock_guard<std::mutex> guard(m_mutexCombat);
        initiater->getCombatHandler()._notifyOnCombatInitiated(getOwner());

        if (friendlyCombat)
            return;

        if (!skipInitialDelay)
        {
            m_combatBatchAttackedByTargets.insert(std::make_pair(initiater->getGuid(), BatchTargetInfo(initiater, false)));
            return;
        }
    }

    // Without the lock, see updateCombat()
    _combatAction(initiater, Util::getMSTime(), false, false);
}

void CombatHandler::clearCombat()
{
    std::lock_guard<std::mutex> guard(m_mutexCombat);

    _leaveCombat();
    m_combatBatchAttackingTargets.clear();
    m_combatBatchAttackedByTargets.clear();
    m_combatInitiatedWith.clear();
}

void CombatHandler::onRemoveFromWorld()
{
    // Clear this unit from all in range units combat map to avoid crashes when removed from world
    for (const auto& obj : getOwner()->getInRangeObjectsSet())
    {
        if (obj == nullptr || !obj->isCreatureOrPlayer())
            continue;

        dynamic_cast<Unit*>(obj)->getCombatHandler().onUnitRemovedFromWorld(getOwner()->getGuid());
    }

    clearCombat();
}

void CombatHandler::onUnitRemovedFromWorld(uint64_t guid)
{
    std::lock_guard<std::mutex> guard(m_mutexCombat);

    // No need to remove from player combat map
    m_combatBatchAttackingTargets.erase(guid);
    m_combatBatchAttackedByTargets.erase(guid);
    m_combatInitiatedWith.erase(guid);
}

bool CombatHandler::isInCombat() const
{
    return m_inCombat;
}

bool CombatHandler::isInCombatWithPlayer(Player const* player) const
{
    if (!isInCombat())
        return false;

    std::lock_guard<std::mutex> guard(m_mutexPlayerCombat);
    return m_combatPlayerTargets.find(player->getGuid()) != m_combatPlayerTargets.end();
}

bool CombatHandler::isInPreCombatWithUnit(Unit const* player) const
{
    std::lock_guard<std::mutex> guard(m_mutexCombat);
    return m_combatBatchAttackingTargets.find(player->getGuid()) != m_combatBatchAttackingTargets.end();
}

void CombatHandler::updateCombat(uint32_t msTime)
{
    auto diff = msTime - m_lastCombatUpdateTime;
    if (diff >= COMBAT_BATCH_INTERVAL)
    {
        m_lastCombatUpdateTime = msTime;

        // Make sure unit cannot leave combat in the same update tick he got it
        auto hadCombatAction = false;

        // The work on an entry is done without the lock: it can come back to this handler (a player
        // that attacks a flagged target makes the guards around hostile, and they put the player in
        // combat) or go to the handler of the owner. An entry stays in its list until it is done,
        // the other side looks it up with isInPreCombatWithUnit().
        const auto takeBatch = [this](auto const& batch)
        {
            std::lock_guard<std::mutex> guard(m_mutexCombat);
            return std::vector(batch.cbegin(), batch.cend());
        };

        const auto finishEntry = [this](auto& batch, uint64_t guid)
        {
            std::lock_guard<std::mutex> guard(m_mutexCombat);
            batch.erase(guid);
        };

        // Unit is attacking or healing these targets
        for (const auto& [guid, entry] : takeBatch(m_combatBatchAttackingTargets))
        {
            // Make sure target still exists: found again by its guid. The stored pointer can
            // belong to a unit that was destroyed since (crash with 5000 players).
            auto* const target = getOwner()->IsInWorld() ? getOwner()->getWorldMapUnit(guid) : nullptr;
            if (target != nullptr && target == entry.unit && target->IsInWorld())
            {
                _checkPvpFlags(target, entry.isFriendly);
                _combatAction(target, msTime, entry.isFriendly, true);
                hadCombatAction = true;
            }

            finishEntry(m_combatBatchAttackingTargets, guid);
        }

        // Unit is being attacked or healed by these targets
        for (const auto& [guid, entry] : takeBatch(m_combatBatchAttackedByTargets))
        {
            // Make sure attacker still exists (by its guid, see above)
            auto* const attacker = getOwner()->IsInWorld() ? getOwner()->getWorldMapUnit(guid) : nullptr;
            if (attacker != nullptr && attacker == entry.unit && attacker->IsInWorld())
            {
                // Special pvp case - neither attacker or victim should enter in combat
                // if attacker managed to clear combat right after attack
                // i.e. if rogue casts vanish right after ambush but before combat batch,
                // neither rogue or victim should enter in combat and rogue should be able to sap target
                const bool attackerLeft = getOwner()->isPlayer() && attacker->isPlayer() &&
                    !attacker->getCombatHandler().isInPreCombatWithUnit(getOwner()) &&
                    !attacker->getCombatHandler().isInCombatWithPlayer(dynamic_cast<Player*>(getOwner()));

                if (!attackerLeft)
                {
                    _combatAction(attacker, msTime, false, false);
                    hadCombatAction = true;
                }
            }

            finishEntry(m_combatBatchAttackedByTargets, guid);
        }

        if (m_justEnteredInCombat)
        {
            m_justEnteredInCombat = false;

            // The unit that started the combat can have left the world since the batch was
            // filled. Then nobody is told: the combat ends by its own timers.
            Unit* const enteringCombatWith = getOwner()->getWorldMapUnit(m_enterCombatInfo.enteringCombatWithGuid);
            if (enteringCombatWith != nullptr)
            {
                if (getOwner()->isPlayer())
                    sHookInterface.OnEnterCombat(dynamic_cast<Player*>(getOwner()), enteringCombatWith);

                if (getOwner()->isCreature() && getOwner()->getAIInterface())
                    getOwner()->getAIInterface()->combatStart(enteringCombatWith);

                // If summons get in combat master will also get in combat
                // However if master gets in combat summons won't get in combat if kept on passive
                _notifyOwner(m_enterCombatInfo.isFriendly, enteringCombatWith, m_enterCombatInfo.initiatingCombat);
            }
        }

        if (!isInCombat() || hadCombatAction)
            return;

        std::lock_guard<std::mutex> guard(m_mutexCombat);
        if (!m_combatInitiatedWith.empty())
        {
            for (auto itr = m_combatInitiatedWith.begin(); itr != m_combatInitiatedWith.end();)
            {
                // First check, set time
                if (itr->second == 0)
                {
                    itr->second = msTime;
                    ++itr;
                    continue;
                }

                // If creature is in this container for over 4.5 seconds it can be assumed that the combat is bugged
                // Remove creature from map and try clear combat in next update
                diff = msTime - itr->second;
                if (diff >= PVP_COMBAT_LEAVE_MIN_TIME)
                {
                    itr = m_combatInitiatedWith.erase(itr);
                    continue;
                }
                else
                {
                    ++itr;
                }
            }

            return;
        }

        // Creatures are simple; if threat list is empty then leave combat, else stay in combat
        if (getOwner()->isCreature() && getOwner()->getPlayerOwner() == nullptr)
        {
            if (getOwner()->getThreatManager().isThreatListEmpty())
                _leaveCombat();

            return;
        }

        // At this point owner is either player or player controlled creature (pet, summon etc)
        // If player or pet has threat with something => stay in combat
        if (!getOwner()->getThreatManager().getThreatenedByMeList().empty())
            return;

        // Owner is not in combat with creatures
        // Check if owner is still in combat with other players or pets
        if (!m_combatPlayerTargets.empty())
            return;

        // Check if any of owner's summons is in combat
        for (const auto* summon : getOwner()->getSummonInterface()->getSummons())
        {
            if (summon->isInCombat())
                return;
        }

        // Owner can leave combat
        _leaveCombat();
    }

    // Update pvp combat
    diff = msTime - m_lastPvPCombatUpdateTime;
    if (diff >= PVP_COMBAT_TIMER_PULSE)
    {
        std::lock_guard<std::mutex> guard(m_mutexCombat);

        // Timer must keep going even if unit is not in combat
        _updatePvpCombat(msTime);
        m_lastPvPCombatUpdateTime = msTime;
    }
}

Unit* CombatHandler::getOwner() const
{
    return m_owner;
}

void CombatHandler::_enterCombat(bool initiatingCombat, Unit* enteringCombatWith, bool friendlyTarget)
{
    if (m_inCombat)
        return;

    getOwner()->addUnitFlags(UNIT_FLAG_COMBAT);
    m_inCombat = true;

    m_enterCombatInfo.enteringCombatWithGuid = enteringCombatWith != nullptr ? enteringCombatWith->getGuid() : 0;
    m_enterCombatInfo.isFriendly = friendlyTarget;
    m_enterCombatInfo.initiatingCombat = initiatingCombat;
    m_justEnteredInCombat = true;
}

void CombatHandler::_leaveCombat()
{
    if (!m_inCombat)
        return;

    getOwner()->removeUnitFlags(UNIT_FLAG_COMBAT);
    m_inCombat = false;

    // Potion cooldown starts when combat ends
    if (getOwner()->isPlayer())
        dynamic_cast<Player*>(getOwner())->updatePotionCooldown();

    std::lock_guard<std::mutex> guard(m_mutexPlayerCombat);
    m_combatPlayerTargets.clear();
}

void CombatHandler::_combatAction(Unit* target, uint32_t msTime, bool friendlyAction, bool initiatingCombat)
{
    _resetPvpCombatTimer(msTime, target);

    // Set owner in combat
    // Victim is set in combat when spell lands on target or damage is done
    if (!isInCombat())
        _enterCombat(initiatingCombat, target, friendlyAction);
    else
        _notifyOwner(friendlyAction, target, initiatingCombat);
}

void CombatHandler::_initiateCombatWith(Unit* enteringCombatWith)
{
    if (enteringCombatWith->getPlayerOwnerOrSelf() != nullptr)
        return;

    m_combatInitiatedWith.insert(std::make_pair(enteringCombatWith->getGuid(), 0U));
}

void CombatHandler::_notifyOnCombatInitiated(Unit* initiatedCombatWith)
{
    if (initiatedCombatWith->getPlayerOwnerOrSelf() != nullptr)
        return;

    m_combatInitiatedWith.erase(initiatedCombatWith->getGuid());
}

void CombatHandler::_notifyOwner(bool friendlyAction, Unit* enteringCombatWith, bool initiatingCombat)
{
    // If unit has an owner, the owner should also get in combat
    auto* const owner = getOwner()->getUnitOwner();
    if (owner == nullptr || owner == getOwner())
        return;

    if (enteringCombatWith->isPlayer() && owner->hasUnitFlags(UNIT_FLAG_IGNORE_PLAYER_COMBAT))
        return;

    if (enteringCombatWith->isCreature() && enteringCombatWith->getPlayerOwner() == nullptr)
    {
        if (owner->hasUnitFlags(UNIT_FLAG_IGNORE_CREATURE_COMBAT))
            return;
    }

    if (owner->hasUnitFlags(UNIT_FLAG_NON_ATTACKABLE))
        return;

    // Skip combat delay for owner as it was already delayed for this unit
    if (initiatingCombat)
        owner->getCombatHandler()._combatAction(enteringCombatWith, Util::getMSTime(), friendlyAction, true);
    else
        owner->getCombatHandler().takeCombatAction(enteringCombatWith, false, true);
}

void CombatHandler::_checkPvpFlags(Unit* target, bool friendlyAction)
{
    const auto playerOwner = getOwner()->getPlayerOwnerOrSelf();
    if (playerOwner == nullptr)
        return;

    if (target->isPvpFlagSet())
    {
        if (getOwner()->isPet())
        {
            if (!getOwner()->isPvpFlagSet())
                playerOwner->togglePvP();

            if (!friendlyAction)
                playerOwner->aggroPvPGuards();
        }
        else
        {
            if (!playerOwner->isPvpFlagSet())
                playerOwner->togglePvP();

            if (!friendlyAction)
                playerOwner->aggroPvPGuards();
        }
    }
}

void CombatHandler::_updatePvpCombat(uint32_t msTime)
{
    if (!isInCombat())
        return;

    std::lock_guard<std::mutex> guard(m_mutexPlayerCombat);
    for (auto itr = m_combatPlayerTargets.cbegin(); itr != m_combatPlayerTargets.cend();)
    {
        const auto combatDiff = msTime - itr->second;
        if (combatDiff >= PVP_COMBAT_LEAVE_MIN_TIME)
        {
            // Last hostile action with this target was over 4.5 seconds ago
            itr = m_combatPlayerTargets.erase(itr);
        }
        else
        {
            ++itr;
        }
    }
}

void CombatHandler::_resetPvpCombatTimer(uint32_t msTime, Unit* victim)
{
    // No need to check if unit is also creature
    if (victim->getPlayerOwnerOrSelf() == nullptr)
        return;

    std::lock_guard<std::mutex> guard(m_mutexPlayerCombat);
    auto itr = m_combatPlayerTargets.find(victim->getGuid());
    if (itr != m_combatPlayerTargets.end())
    {
        itr->second = msTime;
        return;
    }

    m_combatPlayerTargets.insert(std::make_pair(victim->getGuid(), msTime));
}
