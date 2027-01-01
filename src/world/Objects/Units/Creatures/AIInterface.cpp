/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include <cmath>
#include <limits>

#include "AIInterface.h"

#include "MapDefines.h"
#include "VMapFactory.h"
#include "MMapManager.h"
#include "MMapFactory.h"
#include "Objects/Units/Stats.h"
#include "Storage/MySQLDataStore.hpp"
#include "Storage/MySQLStructures.h"
#include "Map/Management/MapMgr.hpp"
#include "Map/Management/MapPartitioning.hpp"
#include "Map/Management/SpawnManager.hpp"
#include "Map/Visibility/SpatialIndex.hpp"
#include "Spell/SpellMgr.hpp"
#include "Macros/AIInterfaceMacros.hpp"
#include "Spell/Definitions/SpellCastTargetFlags.hpp"
#include "Spell/Definitions/SpellRanged.hpp"
#include "Spell/Definitions/LockTypes.hpp"
#include "Spell/Definitions/PowerType.hpp"
#include "Pet.h"
#include "Vehicle.hpp"
#include "Logging/Logger.hpp"
#include "Management/Group.h"
#include "Spell/Definitions/SpellEffects.hpp"
#include "Management/ObjectMgr.hpp"
#include "Map/AreaBoundary.hpp"
#include "Map/Maps/MapScriptInterface.h"
#include "Movement/WaypointManager.h"
#include "Movement/MovementManager.h"
#include "Movement/Spline/MoveSplineInit.h"
#include "Server/Definitions.h"
#include "Server/Script/CreatureAIScript.hpp"
#include "Objects/Units/Creatures/CreatureGroups.h"
#include "Objects/Units/Players/Player.hpp"
#include "Server/EventMgr.h"
#include "Server/World.h"
#include "Server/Script/InstanceScript.hpp"
#include "Spell/Spell.hpp"
#include "Spell/SpellAura.hpp"
#include "Spell/SpellInfo.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Storage/WDB/WDBStructures.hpp"
#include "Utilities/Random.hpp"
#include "Utilities/TimeTracker.hpp"
#include "Utilities/MathConstants.hpp"

// Random and guessed values for Internal Spell cast chance
float spellChanceModifierDispell[12] =
{
    1.4f,   // None
    2.5f,   // Magic
    1.8f,   // Curse
    1.5f,   // Diseas
    1.5f,   // Poison
    1.0f,   // Stealth
    1.0f,   // Invis
    2.8f,   // All
    1.0f,   // Special
    2.0f,   // Frenzy
    1.0f,   // Unk
    1.0f,   // Unk
};

float spellChanceModifierType[12] =
{
    1.0f,    // None
    0.75f,   // Rooted
    0.75f,   // Heal
    0.75f,   // Stun
    0.50f,   // Fear
    0.75f,   // Silence
    0.95f,   // Curse
    0.95f,   // AOE Damage
    0.95f,   // Damage
    0.75f,   // Summon
    1.0f,    // Buff
    1.0f,    // Debuff
};

static inline constexpr uint16_t AI_MAINTENANCE_INTERVAL = 1500;

AIInterface::AIInterface()
    :
    m_fleeTimer(std::make_unique<Util::SmallTimeTracker>(0)),
    m_boundaryCheckTime(std::make_unique<Util::SmallTimeTracker>(2500)),
    mSpellWaitTimer(std::make_unique<Util::SmallTimeTracker>(AISPELL_GLOBAL_COOLDOWN)),
    m_outOfCombatSpellTimer(std::make_unique<Util::SmallTimeTracker>(AISPELL_GLOBAL_COOLDOWN)),
    m_noTargetTimer(std::make_unique<Util::SmallTimeTracker>(3000)),
    m_cannotReachTimer(std::make_unique<Util::SmallTimeTracker>(500)),
    m_maintenanceUpdateTimer(std::make_unique<Util::SmallTimeTracker>(AI_MAINTENANCE_INTERVAL)),
    m_awarenessWarmupTimer(std::make_unique<Util::SmallTimeTracker>(DefaultAwarenessWarmupMs))
{
    m_boundaries.clear();
    m_assistTargets.clear();

    onLoadScripts.clear();
    onCombatStartScripts.clear();
    onAIUpdateScripts.clear();
    onLeaveCombatScripts.clear();
    onDiedScripts.clear();
    onKilledScripts.clear();
    onCallForHelpScripts.clear();
    onDamageTakenScripts.clear();
    onRandomWaypointScripts.clear();
    onFleeScripts.clear();
    onTauntScripts.clear();

    mEmotesOnLoad.clear();
    mEmotesOnCombatStart.clear();
    mEmotesOnLeaveCombat.clear();
    mEmotesOnTargetDied.clear();
    mEmotesOnAIUpdate.clear();
    mEmotesOnDied.clear();
    mEmotesOnDamageTaken.clear();
    mEmotesOnCallForHelp.clear();
    mEmotesOnFlee.clear();
    mEmotesOnRandomWaypoint.clear();
};

AIInterface::~AIInterface()
{
    mLastCastedSpell = nullptr;
    mCurrentSpellTarget = nullptr;
    mCreatureAISpells.clear();
    m_boundaries.clear();
    onLoadScripts.clear();
    onCombatStartScripts.clear();
    onAIUpdateScripts.clear();
    onLeaveCombatScripts.clear();
    onDiedScripts.clear();
    onKilledScripts.clear();
    onCallForHelpScripts.clear();
    onDamageTakenScripts.clear();
    onRandomWaypointScripts.clear();
    onFleeScripts.clear();
    onTauntScripts.clear();

    mEmotesOnLoad.clear();
    mEmotesOnCombatStart.clear();
    mEmotesOnLeaveCombat.clear();
    mEmotesOnTargetDied.clear();
    mEmotesOnAIUpdate.clear();
    mEmotesOnDied.clear();
    mEmotesOnDamageTaken.clear();
    mEmotesOnCallForHelp.clear();
    mEmotesOnFlee.clear();
    mEmotesOnRandomWaypoint.clear();
}

void AIInterface::Init(Unit* un, Unit* owner /*= nullptr*/ )
{
    m_Unit = un;
    m_PetOwner = owner;
}

void AIInterface::initialiseScripts(uint32_t entry)
{
    // Reset AI Spells
    if (mCreatureAISpells.size())
    {
        for (const auto& spell : mCreatureAISpells)
        {
            spell->mCooldownTimer->resetInterval(spell->mCooldown);
            spell->setCastCount(0);
        }
    }

    onLoadScripts.clear();
    onCombatStartScripts.clear();
    onAIUpdateScripts.clear();
    onLeaveCombatScripts.clear();
    onDiedScripts.clear();
    onKilledScripts.clear();
    onCallForHelpScripts.clear();
    onDamageTakenScripts.clear();
    onRandomWaypointScripts.clear();
    onFleeScripts.clear();
    onTauntScripts.clear();

    mEmotesOnLoad.clear();
    mEmotesOnCombatStart.clear();
    mEmotesOnLeaveCombat.clear();
    mEmotesOnTargetDied.clear();
    mEmotesOnAIUpdate.clear();
    mEmotesOnDied.clear();
    mEmotesOnDamageTaken.clear();
    mEmotesOnCallForHelp.clear();
    mEmotesOnFlee.clear();
    mEmotesOnRandomWaypoint.clear();

    m_canCallForHelp = false;
    m_canFlee = false;

    auto scripts = sMySQLStore.getCreatureAiScripts(entry);

    for (const auto& aiScripts : *scripts)
    {
        uint8_t eventId = aiScripts.event;

        // Skip not in Current Difficulty
        if (aiScripts.difficulty != 4 && aiScripts.difficulty != getDifficultyType())
            continue;

        switch (eventId)
        {
            case onLoad:
            {
                onLoadScripts.push_back(aiScripts);
            } break;
            case onEnterCombat:
            {
                onCombatStartScripts.push_back(aiScripts);
            } break;
            case onLeaveCombat:
            {
                onLeaveCombatScripts.push_back(aiScripts);
            } break;
            case onDied:
            {
                onDiedScripts.push_back(aiScripts);
            } break;
            case onTargetDied:
            {
                onKilledScripts.push_back(aiScripts);
            } break;
            case onAIUpdate:
            {
                onAIUpdateScripts.push_back(aiScripts);
            } break;
            case onCallForHelp:
            {
                onCallForHelpScripts.push_back(aiScripts);
                m_canCallForHelp = true;
                m_callForHelpHealth = aiScripts.maxHealth;
            } break;
            case onRandomWaypoint:
            {
                onRandomWaypointScripts.push_back(aiScripts);
            } break;
            case onDamageTaken:
            {
                onDamageTakenScripts.push_back(aiScripts);
            } break;
            case onFlee:
            {
                onFleeScripts.push_back(aiScripts);
                m_canFlee = true;
                m_fleeHealth = aiScripts.maxHealth;

                // Incase we want a custom Flee Timer
                if (aiScripts.misc1)
                    m_fleeDuration = aiScripts.misc1;
                else
                    m_fleeDuration = 10000;
            } break;
            case onTaunt:
            {
                onTauntScripts.push_back(aiScripts);
            } break;
            default:
            {
                sLogger.debugScript("Unhandled event with eventId {}.", eventId);
            } break;
        }
    }

    // Populate Spells
    addSpellFromDatabase(onLoadScripts);
    addSpellFromDatabase(onCombatStartScripts);
    addSpellFromDatabase(onLeaveCombatScripts);
    addSpellFromDatabase(onAIUpdateScripts);
    addSpellFromDatabase(onTauntScripts);
    addSpellFromDatabase(onDiedScripts);
    addSpellFromDatabase(onKilledScripts);
    addSpellFromDatabase(onCallForHelpScripts);
    addSpellFromDatabase(onDamageTakenScripts);
    addSpellFromDatabase(onFleeScripts);

    // Populate Emotes
    addEmoteFromDatabase(onLoadScripts, mEmotesOnLoad);
    addEmoteFromDatabase(onCombatStartScripts, mEmotesOnCombatStart);
    addEmoteFromDatabase(onLeaveCombatScripts, mEmotesOnLeaveCombat);
    addEmoteFromDatabase(onDiedScripts, mEmotesOnDied);
    addEmoteFromDatabase(onKilledScripts, mEmotesOnTargetDied);
    addEmoteFromDatabase(onAIUpdateScripts, mEmotesOnAIUpdate);
    addEmoteFromDatabase(onCallForHelpScripts, mEmotesOnCallForHelp);
    addEmoteFromDatabase(onRandomWaypointScripts, mEmotesOnRandomWaypoint);
    addEmoteFromDatabase(onDamageTakenScripts, mEmotesOnDamageTaken);
    addEmoteFromDatabase(onFleeScripts, mEmotesOnFlee);
    addEmoteFromDatabase(onTauntScripts, mEmotesOnTaunt);
}

void AIInterface::addEmoteFromDatabase(std::vector<MySQLStructure::CreatureAIScripts> const& scripts, definedEmoteVector& emoteVector)
{
    for (const auto& script : scripts)
    {
        if (script.action == actionSendMessage)
        {
            emoteVector.emplace_back(std::make_unique<AI_SCRIPT_SENDMESSAGES>(
                script.textId, script.chance, script.phase, script.maxHealth, 0, script.maxCount
            ));
        }
    }
}

void AIInterface::addSpellFromDatabase(std::vector<MySQLStructure::CreatureAIScripts> const& script)
{
    uint8_t spellCounter = 0;

    // Spell Counting for Automated Canche Calculation when needed
    for (const auto& spell : script)
        if (spell.spellId)
            spellCounter++;

    // Add the Spells into our AISpells Array
    for (const auto& spell : script)
    {
        const auto spellInfo = sSpellMgr.getSpellInfo(spell.spellId);
        float castChance;

        if (spellInfo == nullptr)
        {
            sLogger.debug("Tried to Register Creature AI Spell without a valid Spell Id {}", spell.spellId);
            continue;
        }

        if (spell.chance)
            castChance = spell.chance;
        else
            castChance = ((75.0f / static_cast<float_t>(spellCounter)) * spellChanceModifierDispell[spellInfo->getDispelType()] * spellChanceModifierType[spell.spell_type]);

        sLogger.debugSpell("Spell {} chance {}.", spell.spellId, castChance);

        auto spellCooldown = Util::getRandomUInt(spell.cooldownMin, spell.cooldownMax);
        if (spellCooldown == 0)
            spellCooldown = spellInfo->getSpellDefaultDuration(nullptr);

        // Ready add to our List
        if (hasAISpell(spell.spellId))
            continue;

        // Create AI Spell
        const auto& newAISpell = mCreatureAISpells.emplace_back(std::make_unique<CreatureAISpells>(spellInfo, castChance, spell.target, spellInfo->getSpellDefaultDuration(nullptr), spellCooldown, false, spell.triggered));

        if (spell.textId)
            newAISpell->addDBEmote(spell.textId);

        newAISpell->setMaxCastCount(spell.maxCount);
        newAISpell->scriptType = spell.event;
        newAISpell->spell_type = AI_SpellType(spell.spell_type);
        newAISpell->fromDB = true;

        if (spell.maxHealth)
            newAISpell->setMinMaxPercentHp(spell.minHealth, spell.maxHealth);
    }
}

Unit* AIInterface::getUnit() const
{
    return m_Unit;
}

Unit* AIInterface::getPetOwner() const
{
    return m_PetOwner;
}

Unit* AIInterface::getCurrentTarget() const
{
    return m_currentTarget;
}

void AIInterface::handleEvent(uint32_t event, Unit* pUnit, uint32_t misc1)
{
    if (m_Unit == nullptr)
        return;

    if (event < NUM_AI_EVENTS && AIEventHandlers[event] != NULL)
        (*this.*AIEventHandlers[event])(pUnit, misc1);
}

void AIInterface::update(unsigned long time_passed)
{
    if (m_Unit->isPlayer() || !m_Unit->IsInWorld())
        return;

    // The target is kept as a pointer. A player that logs out, or any unit that is deleted,
    // is not always taken out of here on its way: ask the map whether it is still the same one.
    if (m_currentTarget != nullptr && m_Unit->getWorldMapUnit(m_currentTargetGuid) != m_currentTarget)
        setCurrentTarget(nullptr);

    // Call AIUpdate
    m_Unit->ToCreature()->CallScriptUpdate(time_passed);

    if (!m_Unit->isAIEnabled())
        return;

    _updateAwarenessWarmup(time_passed);

    // A stealth movement event can arrive while the creature is in its 5 second
    // suspicion/distract reaction. Do not lose that event: once the distract
    // generator releases UNIT_STATE_DISTRACTED, schedule exactly one fresh
    // neighborhood evaluation. This remains event-driven and does not reintroduce
    // the old periodic in-range sweep.
    if (m_deferredAwarenessAfterDistract && !m_Unit->hasUnitStateFlag(UNIT_STATE_DISTRACTED))
    {
        m_deferredAwarenessAfterDistract = false;
        requestAwarenessRefresh(UnitAwarenessSignal::ControlStateChanged);
    }

    if (m_canEnterCombat)
    {
        // Idle target discovery is event-driven. The old 1.5s whole-neighborhood
        // sweep is retained only for active flee/assist/combat maintenance.
        const bool needsPeriodicTargetMaintenance =
            m_isEngaged || m_currentTarget != nullptr ||
            m_AiCurrentAgent == AGENT_FLEE ||
            m_Unit->hasUnitStateFlag(UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);

        if (needsPeriodicTargetMaintenance)
        {
            m_maintenanceUpdateTimer->updateTimer(time_passed);
            if (m_maintenanceUpdateTimer->isTimePassed())
            {
                m_maintenanceUpdateTimer->resetInterval(AI_MAINTENANCE_INTERVAL);
                _updateTargets();
            }
        }

        // When we dont Have Any Targets do Nothing
        if (!_updateCurrentTarget())
        {
            // Handle autocasted summon spells that dont require combat
            if (m_Unit->isSummon() && m_Unit->getPlayerOwner() != nullptr)
                updateOutOfCombatSpells(time_passed);
            return;
        }

        // Update Database AI Scripts
        updateAIScript(time_passed);

        // Cast a Spell,Do Ranged or simply Melee
        if (m_Unit->isTotem())
            updateTotem(time_passed);
        else
            updateAgent(time_passed);
    }
    else
    {
        // Wipe targets
        // Remove Combat
        if (m_Unit->isInCombat())
            enterEvadeMode();
    }

    // Timed Emotes
    updateEmotes(time_passed);
}

void AIInterface::updateAIScript(unsigned long time_passed)
{
    mSpellWaitTimer->updateTimer(time_passed);

    // Update Spells
    if (m_Unit->isInCombat() || m_Unit->isPet())
    {
        // Update Internal Spell Timers
        for (const auto& spells : mCreatureAISpells)
        {
            if (!m_Unit->isCastingSpell())
                spells->mCooldownTimer->updateTimer(time_passed);

            spells->mDurationTimer->updateTimer(time_passed);
        }

        UpdateAISpells();
    }

    // On AIUpdate Scripts
    for (auto itr = onAIUpdateScripts.begin(); itr != onAIUpdateScripts.end(); ++itr)
    {
        uint8_t actionId = itr->action;

        switch (actionId)
        {
            case actionPhaseChange:
                if (itr->phase > 0 || itr->phase == internalPhase)
                {
                    if (static_cast<float>(m_Unit->getHealthPct()) <= itr->maxHealth && itr->maxCount)
                    {
                        internalPhase = static_cast<uint8_t>(itr->misc1);

                        itr->maxCount = itr->maxCount - 1U;

                        if (const auto npcScriptText = sMySQLStore.getNpcScriptText(itr->textId))
                        {
                            m_Unit->sendChatMessage(npcScriptText->type, LANG_UNIVERSAL, npcScriptText->text);

                            if (npcScriptText->sound != 0)
                                m_Unit->PlaySoundToSet(npcScriptText->sound);
                        }
                    }
                }
                break;
            default:
                break;
        }
    }

    // Send a Chatmessage from our AI Scripts
    sendStoredText(mEmotesOnAIUpdate, nullptr);
}

void AIInterface::updateEmotes(unsigned long time_passed)
{
    // A creature without timed emotes has no next one. Its timer only keeps it out of the code
    // below while it has not run down, which a long or broken update interval undoes.
    if (timed_emotes == nullptr || timed_emotes->empty())
        return;

    if (!m_Unit->getThreatManager().getCurrentVictim() && m_Unit->isAlive())
    {
        if (timed_emote_expire <= time_passed)    // note that creature might go idle and time_passed might get big next time ...We do not skip emotes because of lost time
        {
            if ((*next_timed_emote)->type == 1)   //standstate
            {
                m_Unit->setStandState(static_cast<uint8_t>((*next_timed_emote)->value));
                m_Unit->setEmoteState(0);
            }
            else if ((*next_timed_emote)->type == 2)   //emotestate
            {
                m_Unit->setEmoteState((*next_timed_emote)->value);
                m_Unit->setStandState(STANDSTATE_STAND);
            }
            else if ((*next_timed_emote)->type == 3)   //oneshot emote
            {
                m_Unit->setEmoteState(0);
                m_Unit->setStandState(STANDSTATE_STAND);
                m_Unit->emote(static_cast<EmoteType>((*next_timed_emote)->value));           // Animation
            }

            if ((*next_timed_emote)->msg.length())
                m_Unit->sendChatMessage((*next_timed_emote)->msg_type, (*next_timed_emote)->msg_lang, (*next_timed_emote)->msg);

            timed_emote_expire = (*next_timed_emote)->expire_after; //should we keep lost time ? I think not
            ++next_timed_emote;

            if (next_timed_emote == timed_emotes->end())
                next_timed_emote = timed_emotes->begin();
        }
        else
        {
            timed_emote_expire -= time_passed;
        }
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// Combat

void AIInterface::combatStart(Unit* target)
{
    if (!m_Unit->getThreatManager().canHaveThreatList())
        return;

    if (m_isEngaged)
    {
        sLogger.debug("AIInterface::onCombatStart called but creature is already inCombat");
        return;
    }

    m_isEngaged = true;

    // dismount if mounted
    if (m_Unit->isCreature() && !(static_cast<Creature*>(m_Unit)->GetCreatureProperties()->typeFlags & CREATURE_FLAG1_FIGHT_MOUNTED))
        m_Unit->dismount();

    // make AI group attack
    if (const auto* group = sMySQLStore.getSpawnGroupDataBySpawn(m_Unit->ToCreature()->getSpawnId()))
    {
        if (WorldMap* map = m_Unit->getWorldMap())
        {
            for (uint32_t spawnId : group->spawns)
            {
                if (Creature* member = map->getSpawnManager().findLiveCreature(spawnId);
                    member && member->isAlive() && member->IsInWorld())
                {
                    member->getAIInterface()->onHostileAction(target, nullptr, false);
                }
            }
        }
    }

    const auto movetype = m_Unit->getMovementManager()->getCurrentMovementGeneratorType();
    if (movetype == WAYPOINT_MOTION_TYPE || movetype == POINT_MOTION_TYPE)
        m_Unit->SetSpawnLocation(m_Unit->GetPosition());

    if (auto* const formation = m_Unit->ToCreature()->getFormation())
        formation->memberEngagingTarget(m_Unit->ToCreature(), target);

    // find assistance
    findFriends(64.0f /* 8 yards */);

    setDefaultBoundary();

    handleEvent(EVENT_ENTERCOMBAT, target, 0);
}

void AIInterface::combatStop()
{
    if (!m_isEngaged)
    {
        sLogger.debugCreatureAi("AIInterface::onCombatStop called but creature is not inCombat");
        return;
    }
    m_isEngaged = false;
    m_isEngagedByAssist = false;

    internalPhase = 0;
    spellEvents.resetEvents();
    m_UnitToFollow = nullptr;
    m_cannotReachTarget = false;

    m_hasCalledForHelp = false;
    m_hasFleed = false;
    m_fleeState = FLEE_NONE;
    m_fleeTimer->resetInterval(0);
    m_AiCurrentAgent = AGENT_NULL;

    m_Unit->getThreatManager().clearAllThreat();
    m_Unit->getThreatManager().removeMeFromThreatLists();

    attackStop();

    m_assistTargets.clear();

    if (!m_disableDynamicBoundary)
        m_boundaries.clear();

    // Remove Instance Combat
    instanceCombatProgress(false);

    // If combat ended without any movement (for example the current victim died),
    // a stationary hostile unit nearby still has to be considered once.
    requestAwarenessRefresh(UnitAwarenessSignal::ControlStateChanged);
}

void AIInterface::onHostileAction(Unit* pUnit, SpellInfo const* spellInfo/* = nullptr*/, bool ignoreThreatRedirects/* = false*/)
{
    // Do not aggro self
    if (m_Unit == pUnit)
        return;

    // The one who did it can be gone: an aura that ends after its caster has logged out or left
    // the map reports a hostile action without a caster. A unit that is on its way out of the
    // world (logout, change of map) is still found by its guid for a moment: it has no threat
    // lists any more.
    if (pUnit == nullptr || !pUnit->IsInWorld() || pUnit->getWorldMap() != m_Unit->getWorldMap())
        return;

    // setAllowedToEnterCombat(false) only gated our own proactive target-acquisition tick
    // (see update() above) - a hostile spell landing on this unit still reached here and started
    // combat regardless. Scripts that mark an NPC as never-attackable (e.g. a quest-flavor NPC a
    // player can legitimately target with a utility spell) need this path blocked too.
    if (!m_canEnterCombat)
        return;

    const auto wasEngaged = m_isEngaged;

    if (m_Unit->getThreatManager().canHaveThreatList())
    {
        // Add initial threat
        m_Unit->getThreatManager().addThreat(pUnit, 0.0f, spellInfo, true, ignoreThreatRedirects);
    }
    else if (m_Unit->isPet() && m_currentTarget == nullptr)
    {
        // Make pet react to attacker
        if (m_reactState == REACT_AGGRESSIVE || m_reactState == REACT_DEFENSIVE)
            attackStartIfCan(pUnit);
    }

    // Update combat for pure creatures only
    if (m_Unit->getPlayerOwner() == nullptr)
        m_Unit->getCombatHandler().onHostileAction(pUnit);

    // Let players know that creature has aggroed them
    // Pure creature targets do not need this
    if (pUnit->getPlayerOwnerOrSelf() != nullptr)
        pUnit->getCombatHandler().takeCombatAction(m_Unit);

    // Send hostile action event if unit was already engaged
    // no need to send this if unit just started combat
    if (wasEngaged)
        handleEvent(EVENT_HOSTILEACTION, pUnit, 0);
}

AIInterface::TrackedUnit& AIInterface::TrackedUnit::operator=(Unit* unit)
{
    ptr = unit;
    guid = unit != nullptr ? unit->getGuid() : 0;
    return *this;
}

void AIInterface::setCurrentTarget(Unit* pUnit)
{
    m_currentTarget = pUnit;
    m_currentTargetGuid = pUnit != nullptr ? pUnit->getGuid() : 0;
}

void AIInterface::setAwarenessWarmup(uint32_t delayMs)
{
    m_awarenessWarmupMs = delayMs;

    if (m_awarenessWarmupPending)
        m_awarenessWarmupTimer->resetInterval(delayMs);
}

void AIInterface::armAwarenessWarmup()
{
    m_automaticAwarenessActive = false;
    m_awarenessWarmupPending = true;
    m_awarenessWarmupTimer->resetInterval(m_awarenessWarmupMs);

    // Immediate mode still defers the actual neighborhood callbacks to the map's
    // awareness queue, so scripts never run from inside ObjectFactory attach.
    if (m_awarenessWarmupMs == 0)
    {
        m_awarenessWarmupPending = false;
        m_automaticAwarenessActive = true;
    }
}

void AIInterface::_updateAwarenessWarmup(unsigned long timePassed)
{
    if (!m_awarenessWarmupPending || !m_Unit || !m_Unit->IsInWorld() || !m_Unit->isAlive())
        return;

    if (m_awarenessWarmupMs != 0)
    {
        m_awarenessWarmupTimer->updateTimer(timePassed);
        if (!m_awarenessWarmupTimer->isTimePassed())
            return;
    }

    m_awarenessWarmupPending = false;
    m_automaticAwarenessActive = true;
    requestAwarenessRefresh(UnitAwarenessSignal::WarmupComplete);
}

bool AIInterface::_isObservableUnit(Unit* unit) const
{
    if (!unit || unit == m_Unit || !m_Unit || !m_Unit->IsInWorld() || !unit->IsInWorld())
        return false;

    if (!m_Unit->isAlive() || !unit->isAlive())
        return false;

    if (unit->getWorldMap() != m_Unit->getWorldMap())
        return false;

    if (!m_Unit->canSee(unit))
        return false;

    if (worldConfig.terrainCollision.isCollisionEnabled && !m_Unit->IsWithinLOSInMap(unit))
        return false;

    return true;
}

bool AIInterface::_canAutomaticallyAcquireTarget() const
{
    return m_Unit && m_automaticAwarenessActive && m_canEnterCombat && !m_isEngaged && m_currentTarget == nullptr &&
        m_reactState == REACT_AGGRESSIVE &&
        !m_Unit->hasUnitFlags(UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE) &&
        !m_Unit->hasUnitStateFlag(UNIT_STATE_STUNNED | UNIT_STATE_FLEEING | UNIT_STATE_CONFUSED | UNIT_STATE_POLYMORPHED | UNIT_STATE_EVADING);
}

void AIInterface::_notifyObservationScript(Unit* unit, UnitAwarenessSignal reason)
{
    if (!m_Unit || !m_Unit->isCreature())
        return;

    Creature* creature = m_Unit->ToCreature();
    if (creature && creature->GetScript())
        creature->GetScript()->OnUnitObserved(unit, reason);
}

void AIInterface::requestAwarenessRefresh(UnitAwarenessSignal reason)
{
    if (!m_Unit || !m_Unit->IsInWorld() || !m_Unit->getWorldMap())
        return;

    m_Unit->getWorldMap()->queueUnitAwareness(m_Unit, reason);
}

void AIInterface::_tryStealthSuspicion(Unit* unit)
{
    if (!unit || !unit->isPlayer() || !unit->isStealthed() || !m_Unit || !m_Unit->isCreature())
        return;

    if (!m_automaticAwarenessActive || !m_Unit->IsInWorld() || !unit->IsInWorld() || m_Unit->getWorldMap() != unit->getWorldMap())
        return;

    if (m_isEngaged || m_currentTarget != nullptr || m_reactState != REACT_AGGRESSIVE ||
        m_Unit->hasUnitStateFlag(UNIT_STATE_CONFUSED | UNIT_STATE_STUNNED | UNIT_STATE_FLEEING | UNIT_STATE_EVADING) ||
        !m_Unit->isHostileTo(unit) || !canOwnerAttackUnit(unit, false))
        return;

    // Do not stack another DistractMovementGenerator while the existing alert is
    // running. Remember that something relevant happened and perform one refresh
    // when the current distract state ends instead of silently dropping the event.
    if (m_Unit->hasUnitStateFlag(UNIT_STATE_DISTRACTED))
    {
        m_deferredAwarenessAfterDistract = true;
        return;
    }

    // Aggro distance remains a single dynamic calculation and therefore keeps all
    // level, aura, mining, elite and range modifiers in one place. Stealth merely
    // decides whether the unit sits in the narrow suspicion band before normal
    // detection/aggro becomes possible.
    const float aggroRange = calcAggroRange(unit);
    if (!m_Unit->canNoticeStealthed(unit, aggroRange))
        return;

    m_Unit->SendAIReaction();
    m_Unit->getMovementManager()->moveDistract(5000, m_Unit->getAbsoluteAngle(unit));
}

void AIInterface::considerObservedUnit(Unit* unit, UnitAwarenessSignal reason)
{
    if (!m_automaticAwarenessActive || !m_Unit || !unit || unit == m_Unit)
        return;

    if (!m_Unit->IsInWorld() || !unit->IsInWorld() || !m_Unit->isAlive() || !unit->isAlive())
        return;

    WorldMap* map = m_Unit->getWorldMap();
    if (!map || unit->getWorldMap() != map)
        return;

    Creature* ownerCreature = m_Unit->ToCreature();
    const bool hasObservationScript = ownerCreature && ownerCreature->GetScript();
    const bool canAcquire = _canAutomaticallyAcquireTarget();

    // If this AI cannot currently acquire a target and no script consumes the
    // observation hook, avoid visibility/LOS work altogether. Stealth suspicion
    // remains independent so an eligible aggressive creature can still react to
    // a stealthed player before normal visibility succeeds.
    if (!canAcquire && !hasObservationScript)
    {
        _tryStealthSuspicion(unit);
        return;
    }

    bool potentialAutoTarget = false;
    if (canAcquire && m_Unit->isHostileTo(unit))
    {
        const float aggroRange = calcAggroRange(unit);
        if (aggroRange > 0.0f && m_Unit->GetDistance2dSq(unit) <= aggroRange * aggroRange &&
            (m_Unit->canFly() || m_Unit->getDistanceZ(unit) <= (3 + m_Unit->getMeleeRange(unit))))
        {
            // Run attackability/accessibility/script vetoes before canSee()/LOS.
            // requireVisibility=false deliberately leaves the expensive visibility
            // test for the final stage below.
            potentialAutoTarget = canOwnerAttackUnit(unit, false);
        }
    }

    // Observation scripts still preserve the old semantics: every actually
    // observable nearby unit is reported, regardless of hostility or aggro range.
    // Without such a script, only a viable automatic target needs canSee()/LOS.
    if (!hasObservationScript && !potentialAutoTarget)
    {
        _tryStealthSuspicion(unit);
        return;
    }

    if (!_isObservableUnit(unit))
    {
        _tryStealthSuspicion(unit);
        return;
    }

    const WoWGuid observedGuid = unit->GetNewGUID();

    if (hasObservationScript)
    {
        _notifyObservationScript(unit, reason);

        // Scripts may synchronously change combat/world state or transfer/despawn
        // either unit. Re-resolve before continuing with automatic acquisition.
        if (!m_Unit->IsInWorld() || m_Unit->getWorldMap() != map)
            return;

        unit = map->getUnit(observedGuid);
        if (!unit || !unit->IsInWorld() || unit->getWorldMap() != map || !unit->isAlive() || !_canAutomaticallyAcquireTarget())
            return;

        if (!m_Unit->isHostileTo(unit))
            return;

        const float aggroRange = calcAggroRange(unit);
        if (aggroRange <= 0.0f || m_Unit->GetDistance2dSq(unit) > aggroRange * aggroRange)
            return;

        if (!m_Unit->canFly() && m_Unit->getDistanceZ(unit) > (3 + m_Unit->getMeleeRange(unit)))
            return;

        if (!canOwnerAttackUnit(unit, false) || !_isObservableUnit(unit))
            return;
    }

    onHostileAction(unit);
}


void AIInterface::findFriends(float sqrtRange)
{
    auto* const currentTarget = m_currentTarget != nullptr
        ? m_currentTarget
        : m_AiCurrentAgent == AGENT_FLEE ? _selectCurrentTarget() : nullptr;
    if (!m_Unit->IsInWorld() || currentTarget == nullptr)
        return;

    // Quick check - neutral mob cannot call for assist
    // TODO: maybe not on periodical pulses, but what if they use call for help or flee agent
    if (!m_Unit->isHostileTo(currentTarget))
        return;

    const float assistRange = std::sqrt(std::max(0.0f, sqrtRange));
    std::vector<Creature*> helpers;
    helpers.reserve(16);
    m_Unit->getWorldMap()->getSpatialIndex().collectObjectsInRange<Creature>(m_Unit->GetPosition(), assistRange, helpers);

    for (Creature* helper : helpers)
    {
        if (!helper || helper == m_Unit || !helper->IsInWorld() || helper->getWorldMap() != m_Unit->getWorldMap())
            continue;

        if (isAlreadyAssisting(helper) || helper->getAIInterface()->isAlreadyAssisting(m_Unit))
            continue;

        if (m_Unit->getDistanceSq(helper) > sqrtRange)
            continue;

        // Helper must be hostile to current target. Neutral mobs cannot assist
        // other neutral mobs.
        if (!helper->isHostileTo(currentTarget))
            continue;

        if (!helper->getAIInterface()->canOwnerAssistUnit(m_Unit))
            continue;

        if (worldConfig.terrainCollision.isCollisionEnabled && !m_Unit->IsWithinLOSInMap(helper))
            continue;

        m_assistTargets.insert(helper->getGuid());

        if (!helper->isInCombat())
        {
            helper->getAIInterface()->setEngagedByAssist();
            helper->getAIInterface()->onHostileAction(currentTarget);
        }
    }
}

bool AIInterface::canOwnerAttackUnit(Unit* pUnit, bool requireVisibility) const
{
    if (pUnit == nullptr)
        return false;

    if (!m_Unit->isAlive() || !pUnit->isAlive())
        return false;

    if (m_Unit->isInEvadeMode())
        return false;

    if (const auto* const creatureTarget = pUnit->ToCreature())
    {
        if (creatureTarget->GetCreatureProperties()->Type == UNIT_TYPE_NONCOMBAT_PET)
            return false;

        if (creatureTarget->isInEvadeMode())
            return false;
    }

    if (const auto* const plrTarget = pUnit->ToPlayer())
    {
        if (plrTarget->isOnTaxi())
            return false;
    }

    if (!m_Unit->isValidAttackableTarget(pUnit, nullptr, requireVisibility))
        return false;

    if (!pUnit->isInAccessiblePlaceFor(m_Unit->ToCreature()))
        return false;

    // Script Interface Function
    if (m_Unit->ToCreature()->GetScript() != nullptr)
    {
        if (!m_Unit->ToCreature()->GetScript()->canAttackTarget(pUnit))
            return false;
    }

    if (pUnit->hasUnitFlags(UNIT_FLAG_FEIGN_DEATH) || pUnit->hasUnitFlags2(UNIT_FLAG2_FEIGN_DEATH))
    {
        // Guards can detect feign death
        // TODO: other than guards can also detect but its based on chance
        if (!isGuard())
            return false;
    }

    if (!m_Unit->isCharmed())
    {
        if (m_Unit->getWorldMap()->getBaseMap()->isInstanceMap())
            return true;

        if (!(m_Unit->ToCreature()->GetCreatureProperties()->typeFlags & CREATURE_FLAG1_BOSS) != 0 || m_Unit->hasAuraWithAuraEffect(SPELL_AURA_MOD_TAUNT))
            return true;
    }

    // Keep this in sync with the spatial awareness query. Automatic creature
    // aggro is capped at 45 yards and the shared range adds a 5-yard margin.
    const float awarenessSearchRange = std::min<float>(
        m_Unit->getWorldMap()->getVisibilityDistance(), AIConstants::AutomaticAwarenessSearchRange);

    if (auto* const unit = m_Unit->getUnitOwner())
    {
        return pUnit->IsWithinDistInMap(unit, awarenessSearchRange);
    }
    else
    {
        // include sizes for huge npcs
        float distance = awarenessSearchRange + m_Unit->getCombatReach() + pUnit->getCombatReach();

        // to prevent creatures in air ignore attacks because distance is already too high...
        if (m_Unit->ToCreature()->getMovementTemplate().isFlightAllowed())
            return pUnit->isInDist2d(m_Unit->GetSpawnPosition(), distance);
        else
            return pUnit->isInDist(m_Unit->GetSpawnPosition(), distance);
    }
}

bool AIInterface::canOwnerAssistUnit(Unit const* pUnit) const
{
    if (pUnit == nullptr)
        return false;

    if (!m_Unit->isAlive())
        return false;

    // Already in combat
    if (m_isEngaged)
        return false;

    if (m_Unit->isInEvadeMode())
        return false;

    const auto* const creatureTarget = pUnit->ToCreature();
    if (creatureTarget != nullptr)
    {
        // TODO: is this necessary check? dont think mobs are looking for friends in evade mode
        if (creatureTarget->isInEvadeMode())
            return false;
    }

    if (m_reactState != REACT_AGGRESSIVE)
        return false;

    // Summons will only assist master
    if (m_Unit->getUnitOwner() != nullptr)
        return false;

    // Must be same faction
    if (m_Unit->getFactionTemplate() != pUnit->getFactionTemplate())
        return false;

    const auto* const creatureUnit = m_Unit->ToCreature();
    if (creatureUnit != nullptr)
    {
        // Beasts can only assist same family beasts
        if (creatureUnit->GetCreatureProperties()->Type == UNIT_TYPE_BEAST)
        {
            if (creatureTarget == nullptr)
                return false;
            if (creatureTarget->GetCreatureProperties()->Type != UNIT_TYPE_BEAST)
                return false;
            if (creatureTarget->GetCreatureProperties()->Family != creatureUnit->GetCreatureProperties()->Family)
                return false;
        }
    }

    if (!pUnit->isValidAssistableTarget(m_Unit))
        return false;

    return true;
}

bool AIInterface::isAlreadyAssisting(Unit const* helper) const
{
    return helper != nullptr && m_assistTargets.find(helper->getGuid()) != m_assistTargets.cend();
}

bool AIInterface::isEngaged() const { return m_isEngaged; }
void AIInterface::setEngagedByAssist() { m_isEngagedByAssist = true; }

void AIInterface::enterEvadeMode(Unit* killer/* = nullptr*/)
{
    if (m_Unit->isInEvadeMode())
        return;

    // Player pets should not evade but instead stop attacking and return to owner
    if (m_Unit->isPet() && m_Unit->getPlayerOwner() != nullptr)
    {
        attackStop();
        // TODO: not correct, if pet is at stay, it should return to stay location
        dynamic_cast<Pet*>(m_Unit)->setPetAction(PET_ACTION_FOLLOW);
        m_PetOwner = m_Unit->getUnitOwner();
        handleEvent(EVENT_FOLLOWOWNER, nullptr, 0);
    }

    combatStop();

    if (!m_Unit->isAlive())
    {
        handleEvent(EVENT_UNITDIED, killer != nullptr ? killer : m_Unit, 0);
        return;
    }

    handleEvent(EVENT_LEAVECOMBAT, m_Unit, 0);

    // Clear tagger on evade
    // Reset it here instead of combatStop so it's not called on unit death
    m_Unit->setTaggerGuid(nullptr);

    if (m_Unit->isAlive())
    {
        if (m_Unit->getUnitOwner() == nullptr)
        {
            m_Unit->addUnitStateFlag(UNIT_STATE_EVADING);
            // an evading creature of the world comes back with full health
            m_Unit->setHealth(m_Unit->getMaxHealth());
        }

        m_Unit->getMovementManager()->moveTargetedHome();
    }
}

bool AIInterface::canReachTarget() const { return !m_cannotReachTarget; }
void AIInterface::setCannotReachTarget(bool cannotReach)
{
    if (cannotReach == m_cannotReachTarget)
        return;

    m_cannotReachTarget = cannotReach;
    m_cannotReachTimer->resetInterval(5000);
}

void AIInterface::addBoundary(std::unique_ptr<AreaBoundary const> boundary, bool overrideDefault/* = false*/, bool reverseBoundary /*= false*/)
{
    if (boundary == nullptr)
        return;

    if (overrideDefault && !m_disableDynamicBoundary)
    {
        // On first custom boundary, clear existing default/dynamic boundaries
        m_boundaries.clear();
        m_disableDynamicBoundary = true;
    }

    m_boundaries.push_back(std::move(boundary));
    m_reverseBoundary = reverseBoundary;
    // Check boundary on next update
    m_boundaryCheckTime->resetInterval(0);
}

void AIInterface::setDefaultBoundary()
{
    if (m_disableDynamicBoundary)
        return;

    // A unit that is hit in the pass it leaves the world has no map any more (crash under load:
    // Player::_eventAttack -> Unit::strike -> eventHostileAction on a creature being removed).
    const WorldMap* map = m_Unit->IsInWorld() ? m_Unit->getWorldMap() : nullptr;
    if (map == nullptr)
        return;

    // Do net set default boundaries to creatures in raids or dungeons
    // Mobs and bosses will chase players to instance portal unless custom boundaries are set
    if (map->getBaseMap()->isInstanceMap())
        return;

    if (m_Unit->isSummon())
        return;

    // Clear existing boundaries
    m_boundaries.clear();

    // Default boundary 50 yards
    addBoundary(std::make_unique<CircleBoundary>(m_Unit->GetPosition(), 50.0f));
}

bool AIInterface::isWithinBoundary() const
{
    return isWithinBoundary(m_Unit->GetPosition());
}

bool AIInterface::isWithinBoundary(LocationVector const& pos) const
{
    if (m_boundaries.empty())
        return true;

    for (const auto& boundary : m_boundaries)
    {
        if (!boundary->isWithinBoundary(pos))
            return m_reverseBoundary ? true : false;
    }

    return m_reverseBoundary ? false : true;
}

bool AIInterface::isIgnoringCreatureCombat() const { return m_Unit->hasUnitFlags(UNIT_FLAG_IGNORE_CREATURE_COMBAT); }
bool AIInterface::isIgnoringPlayerCombat() const { return m_Unit->hasUnitFlags(UNIT_FLAG_IGNORE_PLAYER_COMBAT); }

void AIInterface::setIgnoreCreatureCombat(bool apply)
{
    if (apply)
        m_Unit->addUnitFlags(UNIT_FLAG_IGNORE_CREATURE_COMBAT);
    else
        m_Unit->removeUnitFlags(UNIT_FLAG_IGNORE_CREATURE_COMBAT);
}

void AIInterface::setIgnorePlayerCombat(bool apply)
{
    if (apply)
        m_Unit->addUnitFlags(UNIT_FLAG_IGNORE_PLAYER_COMBAT);
    else
        m_Unit->removeUnitFlags(UNIT_FLAG_IGNORE_PLAYER_COMBAT);
}

bool AIInterface::isAllowedToEnterCombat() const { return m_canEnterCombat; }

void AIInterface::setReactState(ReactStates state)
{
    if (m_reactState == state)
        return;

    m_reactState = state;
    requestAwarenessRefresh(UnitAwarenessSignal::ControlStateChanged);
}

void AIInterface::setAllowedToEnterCombat(bool value)
{
    if (m_canEnterCombat == value)
        return;

    setIgnoreCreatureCombat(!value);
    setIgnorePlayerCombat(!value);
    m_canEnterCombat = value;

    if (value)
        requestAwarenessRefresh(UnitAwarenessSignal::ControlStateChanged);
}

void AIInterface::_updateTargets()
{
    // While fleeing creature searches for friend from larger radius every 1.5s
    if (m_AiCurrentAgent == AGENT_FLEE)
    {
        _findFriendWhileFleeing();
        return;
    }
    // Do not update target while confused or fleeing but try find friends
    else if (m_Unit->hasUnitStateFlag(UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
    {
        findFriends(64.0f /* 8 yards */);
        return;
    }

    // Idle hostile target discovery is event-driven. This periodic path now only
    // maintains flee/assist/combat state.

    if (m_isEngaged || m_currentTarget != nullptr)
    {
        if (_canEvade())
        {
            enterEvadeMode();
            return;
        }

        findFriends(64.0f /* 8 yards */);

        // Clear Assist Targets
        if (m_assistTargets.size())
        {
            for (auto i = m_assistTargets.begin(); i != m_assistTargets.end();)
            {
                auto i2 = i++;
                const Unit* helper = m_Unit->getWorldMapUnit(*i2);
                if (helper == nullptr ||
                    helper->event_GetCurrentInstanceId() != m_Unit->event_GetCurrentInstanceId() ||
                    helper->GetMapId() != m_Unit->GetMapId() ||
                    !helper->isAlive() || m_Unit->getDistanceSq(helper) >= 2500.0f ||
                    helper->isInEvadeMode() || !helper->isInSamePhase(m_Unit))
                {
                    m_assistTargets.erase(i2);
                }
            }
        }
    }
}

bool AIInterface::_updateCurrentTarget()
{
    if (!m_isEngaged && m_currentTarget == nullptr)
        return false;

    if (!m_Unit->isAlive())
    {
        combatStop();
        return false;
    }

    if (m_reactState != REACT_PASSIVE || (m_Unit->isSummon() && m_Unit->getPlayerOwner() != nullptr))
    {
        auto* const victim = _selectCurrentTarget();
        if (!canOwnerAttackUnit(victim))
        {
            // Something has made current target no longer attackable
            enterEvadeMode();
            return false;
        }

        // Someone else has become primary target, attack it
        if (victim != m_currentTarget)
            attackStartUnsafe(victim);

        return m_currentTarget != nullptr;
    }
    else if (!m_Unit->isInCombat())
    {
        enterEvadeMode();
        return false;
    }
    else if (m_currentTarget != nullptr)
    {
        attackStop();
    }

    return true;
}

Unit* AIInterface::_selectCurrentTarget() const
{
    Unit* victim = nullptr;
    if (m_Unit->getThreatManager().canHaveThreatList())
        victim = m_Unit->getThreatManager().getCurrentVictim();
    else
        victim = m_currentTarget;

    return victim;
}

bool AIInterface::_canEvade() const
{
    // Already evading
    if (m_Unit->isInEvadeMode())
        return false;

    // If unit cant find path to target wait 4 seconds before evading
    if (m_cannotReachTarget && !m_Unit->getWorldMap()->getBaseMap()->isRaid())
    {
        m_cannotReachTimer->updateTimer(AI_MAINTENANCE_INTERVAL);
        if (m_cannotReachTimer->isTimePassed())
            return true;
    }

    if (m_currentTarget == nullptr)
    {
        // passive units never pick a target - they stay in combat as long as one of their attackers is still fighting
        if (m_reactState == REACT_PASSIVE)
        {
            for (ThreatReference const* ref : m_Unit->getThreatManager().getModifiableThreatList())
            {
                Unit const* attacker = ref->getVictim();
                if (ref->isAvailable() && attacker != nullptr && attacker->isAlive() && attacker->getCombatHandler().isInCombat())
                    return false;
            }
        }

        // If current target does not exist wait 3 seconds before evading
        m_noTargetTimer->updateTimer(AI_MAINTENANCE_INTERVAL);
        if (m_noTargetTimer->isTimePassed())
        {
            m_noTargetTimer->resetInterval(3000);
            return true;
        }
    }
    else
    {
        // If current target is not in same map
        if (m_currentTarget->GetMapId() != m_Unit->GetMapId())
            return true;
    }

    // Leash: out of instances a creature of the world (no owner, no summon) gives up when it is farther than LeashYards
    // plus its melee reach from its spawn point. The default boundary does not do that: it is put anew around the
    // creature at each of its own attack starts and each hit it takes, so a chase never ended.
    if (m_currentTarget != nullptr && m_Unit->isCreature() && m_Unit->getUnitOwner() == nullptr && !m_Unit->isSummon() &&
        !m_Unit->getWorldMap()->getBaseMap()->isInstanceMap())
    {
        constexpr float LeashYards = 60.0f;
        const float reach = LeashYards + m_Unit->getMeleeRange(m_currentTarget);
        const float fromSpawnSq = m_Unit->GetSpawnPosition().distance2DSq(m_Unit->GetPosition());
        if (fromSpawnSq > reach * reach)
            return true;
    }

    // Check boundaries every 3 seconds
    m_boundaryCheckTime->updateTimer(AI_MAINTENANCE_INTERVAL);
    if (m_boundaryCheckTime->isTimePassed())
    {
        if (!isWithinBoundary(m_Unit->GetPosition()))
        {
            m_boundaryCheckTime->resetInterval(3000);
            return true;
        }
    }

    return false;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Combat AI

void AIInterface::attackStartIfCan(Unit* target)
{
    if (!canOwnerAttackUnit(target))
        return;

    attackStartUnsafe(target);
}

void AIInterface::attackStartUnsafe(Unit* target)
{
    if (target == nullptr)
        return;

    if (auto* creatureUnit = m_Unit->ToCreature())
    {
        if (creatureUnit->GetScript() != nullptr && creatureUnit->GetScript()->onAttackStart(target))
            return;
    }

    if (m_currentTarget != nullptr)
    {
        if (m_currentTarget == target)
        {
            // Creature is already melee attacking this target
            if (m_Unit->hasUnitStateFlag(UNIT_STATE_MELEE_ATTACKING))
                return;
        }
        else
        {
            // Creature is already attacking someone else
            m_Unit->interruptSpellWithSpellType(CURRENT_MELEE_SPELL);
            // TODO: should this be sent since we are switching target?
            m_Unit->smsg_AttackStop(target);
        }
    }

    setCurrentTarget(target);
    m_Unit->setTargetGuid(target->getGuid());

    // updateAgent will set this correctly later
    m_Unit->addUnitStateFlag(UNIT_STATE_MELEE_ATTACKING);

    const auto wasEngaged = m_isEngaged;
    onHostileAction(target, nullptr, true);

    if (wasEngaged)
        m_Unit->smsg_AttackStart(target);

    if (m_Unit->isPet() && m_Unit->getPlayerOwner() != nullptr)
        m_Unit->addUnitFlags(UNIT_FLAG_PET_IN_COMBAT);

    // Clear distracted state on attacking
    if (m_Unit->hasUnitStateFlag(UNIT_STATE_DISTRACTED))
    {
        m_Unit->removeUnitStateFlag(UNIT_STATE_DISTRACTED);
        m_Unit->getMovementManager()->clear();
    }
    m_Unit->getMovementManager()->moveChase(target);
}

void AIInterface::attackStop()
{
    if (m_currentTarget == nullptr)
        return;

    auto* const target = m_currentTarget;
    auto const targetGuid = m_Unit->getTargetGuid();

    m_currentTarget = nullptr;
    m_Unit->setTargetGuid(0);
    m_Unit->removeUnitStateFlag(UNIT_STATE_MELEE_ATTACKING);

    if (targetGuid != 0 && m_Unit->getWorldMap() && m_Unit->getWorldMapObject(targetGuid))
    {
        m_Unit->smsg_AttackStop(target);
    }

    if (m_Unit->isPet() && m_Unit->getPlayerOwner() != nullptr)
        m_Unit->removeUnitFlags(UNIT_FLAG_PET_IN_COMBAT);
}

//////////////////////////////////////////////////////////////////////////////////////////
// Agent AI

bool AIInterface::canFlee() const
{
    if (!m_canFlee)
        return false;

    // Already fled once
    if (m_hasFleed)
        return false;

    if (static_cast<float>(m_Unit->getHealthPct()) > m_fleeHealth)
        return false;

    if (m_Unit->hasAuraWithAuraEffect(SPELL_AURA_PREVENTS_FLEEING))
        return false;

    return true;
}

void AIInterface::setCanFlee(bool value) { m_canFlee = value; }

void AIInterface::stopFleeing()
{
    m_reactState = REACT_AGGRESSIVE;
    m_fleeTimer->resetInterval(0);
    findFriends(100.0f /* 10 yards */);
}

bool AIInterface::canCallForHelp() const
{
    if (!m_canCallForHelp)
        return false;

    // Already called for help once
    if (m_hasCalledForHelp)
        return false;

    if (static_cast<float>(m_Unit->getHealthPct()) > m_callForHelpHealth)
        return false;

    return true;
}

void AIInterface::setCanCallForHelp(bool value) { m_canCallForHelp = value; }
void AIInterface::setCallForHelpHealth(float health) { m_callForHelpHealth = health; }

void AIInterface::handleAgentFlee(uint32_t p_time)
{
    if (m_Unit->isInEvadeMode())
        return;

    auto* const creatureUnit = m_Unit->ToCreature();
    if (creatureUnit == nullptr)
        return;

    m_fleeTimer->updateTimer(p_time);
    if (m_fleeTimer->isTimePassed() && m_hasFleed)
    {
        m_Unit->setControlled(false, UNIT_STATE_FLEEING);
        m_AiCurrentAgent = AGENT_NULL;
        m_fleeState = FLEE_NONE;
    }

    if (m_hasFleed)
        return;

    m_fleeTimer->resetInterval(m_fleeDuration);

    if (m_Unit->IsInWorld() && creatureUnit->GetScript())
        creatureUnit->GetScript()->OnFlee(m_currentTarget);

    // On Flee Scripts
    for (const auto& onFleeScript : onFleeScripts)
    {
        if (onFleeScript.action == actionSpell)
        {
            castAISpell(onFleeScript.spellId);
        }
    }

    // Send a Chatmessage from our AI Scripts or general "%s attempts to run away in fear!"
    if (!mEmotesOnFlee.empty())
        sendStoredText(mEmotesOnFlee, m_Unit);
    else
        creatureUnit->SendScriptTextChatMessage(9670, m_Unit);

    // Creature starts fleeing movement generator and periodically tries to find a friend nearby
    // If friend is found, creature will stop fleeing and run towards that friend
    if (!_findFriendWhileFleeing())
    {
        m_fleeState = FLEE_RANDOM_MOVE;
        m_Unit->setControlled(true, UNIT_STATE_FLEEING);
    }

    m_hasFleed = true;
}

void AIInterface::handleAgentCallForHelp()
{
    if (m_hasCalledForHelp)
        return;

    if (m_Unit->isCreature())
    {
        // On Call for Help Scripts
        for (const auto& onCallForHelpScript : onCallForHelpScripts)
        {
            if (onCallForHelpScript.action == actionSpell)
            {
                castAISpell(onCallForHelpScript.spellId);
            }
        }

        // Send a Chatmessage from our AI Scripts
        sendStoredText(mEmotesOnCallForHelp, m_Unit);
    }

    if (m_Unit->IsInWorld() && m_Unit->isCreature() && static_cast<Creature*>(m_Unit)->GetScript())
        static_cast<Creature*>(m_Unit)->GetScript()->OnCallForHelp();

    // TODO: possibly make the range customizable in creature_ai_scripts if need different radiuses
    findFriends(225.0f /* 15 yards */);

    m_hasCalledForHelp = true;
}

bool AIInterface::_findFriendWhileFleeing()
{
    // Already found a friend
    if (m_fleeState == FLEE_SEEK_ASSIST)
        return false;

    // Radius seems very small in Classic but going with 15 yards
    const float fleeRadius = 15.0f;

    // m_currentTarget is nullptr at this point
    auto* const currentTarget = _selectCurrentTarget();
    Creature* helper = nullptr;
    float distance = 999999.0f;
    m_Unit->getWorldMap()->getSpatialIndex().forEachObjectInRangeReadOnly<Creature>(m_Unit->GetPosition(), fleeRadius, [&](Creature* candidate)
    {
        if (candidate == nullptr || candidate == m_Unit)
            return;

        if (isAlreadyAssisting(candidate) || candidate->getAIInterface()->isAlreadyAssisting(m_Unit))
            return;

        const auto distToHelper = m_Unit->getDistanceSq(candidate);
        if (distToHelper > (fleeRadius * fleeRadius))
            return;

        if (candidate->isInCombat())
            return;

        if (!candidate->isHostileTo(currentTarget))
            return;

        if (!candidate->getAIInterface()->canOwnerAssistUnit(m_Unit))
            return;

        if (worldConfig.terrainCollision.isCollisionEnabled && !m_Unit->IsWithinLOSInMap(candidate))
            return;

        // Find the closest candidate
        if (distToHelper > distance)
            return;

        distance = distToHelper;
        helper = candidate;
    });

    if (helper == nullptr)
        return false;

    // Only remove fleeing movement generator and run towards helper
    m_fleeState = FLEE_SEEK_ASSIST;
    m_Unit->sendChatMessage(CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, "Found helper");
    m_Unit->getMovementManager()->remove(FLEEING_MOTION_TYPE);
    // Try position unit 5 yards away from helper
    auto helperLoc = helper->GetPosition();
    helper->GetPoint(helper->getAbsoluteAngle(m_Unit), 5.0f, helperLoc.x, helperLoc.y, helperLoc.z);
    m_Unit->getMovementManager()->moveSeekAssistance(helperLoc);
    return true;
}

//////////////////////////////////////////////////////////////////////////////////////////
// Spells
CreatureAISpellsArray const& AIInterface::getCreatureAISpells() const
{
    return mCreatureAISpells;
}

CreatureAISpells* AIInterface::getAISpell(uint32_t spellId) const
{
    const auto itr = std::find_if(mCreatureAISpells.cbegin(), mCreatureAISpells.cend(), [spellId](const auto& aiSpell) {
        return aiSpell->mSpellInfo->getId() == spellId;
    });
    return itr != mCreatureAISpells.cend() ? itr->get() : nullptr;
}

CreatureAISpells* AIInterface::addAISpell(uint32_t spellId, float castChance, uint32_t targetType, uint32_t durationInSec/* = 0*/, uint32_t cooldownInSec/* = 0*/, bool forceRemove/* = false*/, bool isTriggered/* = false*/)
{
    const auto spellInfo = sSpellMgr.getSpellInfo(spellId);
    if (spellInfo == nullptr)
    {
        sLogger.failure("AIInterface::addAISpell : Tried to create AI spell with invalid spell id {}", spellId);

        // Scripts set up what they get back without a check (range, emotes, timers). A spell
        // that this client version does not have must not crash the map that loads the
        // creature: the script gets a spell that is never cast.
        return mUnusedAISpells.emplace_back(std::make_unique<CreatureAISpells>(
            nullptr, 0.0f, targetType, 0, 0, forceRemove, isTriggered)).get();
    }

    auto spellDuration = durationInSec * 1000;
    if (spellDuration == 0)
        spellDuration = spellInfo->getSpellDefaultDuration(nullptr);

    const auto spellCooldown = cooldownInSec * 1000;

    const auto& newAISpell = mCreatureAISpells.emplace_back(std::make_unique<CreatureAISpells>(
        spellInfo, castChance, targetType, spellDuration, spellCooldown, forceRemove, isTriggered
    ));

    newAISpell->setdurationTimer(spellDuration);
    newAISpell->setCooldownTimer(spellCooldown);

    return newAISpell.get();
}

void AIInterface::removeAISpell(uint32_t spellId)
{
    // the spell that is being cast is still looked at when the cast ends:
    // it must not be the one that is deleted here
    if (mLastCastedSpell != nullptr && mLastCastedSpell->mSpellInfo->getId() == spellId)
        mLastCastedSpell = nullptr;

    std::erase_if(mCreatureAISpells, [spellId](const auto& spell) {
        return spell->mSpellInfo->getId() == spellId;
    });
}

void AIInterface::updateOutOfCombatSpells(unsigned long time_passed)
{
    mSpellWaitTimer->updateTimer(time_passed);
    m_outOfCombatSpellTimer->updateTimer(time_passed);
    if (!m_outOfCombatSpellTimer->isTimePassed() || !mSpellWaitTimer->isTimePassed())
        return;

    for (const auto& aiSpell : mCreatureAISpells)
    {
        // cleanup exeeded spells
        if (_cleanUpExpiredAISpell(aiSpell.get()))
            continue;
        // Only self or function target spells
        if (aiSpell->mTargetType != TARGET_SELF && aiSpell->mTargetType != TARGET_FUNCTION)
            continue;
        // Skip spells with cooldown longer than duration
        if (aiSpell->mCooldown > 0 && aiSpell->mDuration < aiSpell->mCooldown)
            continue;
        // Check chance
        if (!Util::checkChance(aiSpell->mCastChance))
            continue;

        auto* const spellTarget = aiSpell->mTargetType == TARGET_SELF ?
            m_Unit :
            aiSpell->getTargetFunction();
        if (spellTarget == nullptr)
            continue;

        // Check if target has this aura with full effects
        auto allEffectsOnTarget = false;
        for (uint8_t i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (aiSpell->mSpellInfo->doesEffectApplyAura(i))
            {
                const auto effName = aiSpell->mSpellInfo->getEffectApplyAuraName(i);
                auto foundAurEff = false;
                for (const auto& aurEff : spellTarget->getAuraEffectList(static_cast<AuraEffect>(effName)))
                {
                    const auto* aur = aurEff->getAura();
                    if (aur->getSpellId() != aiSpell->mSpellInfo->getId())
                        continue;
                    if (aur->getCasterGuid() == m_Unit->getGuid())
                    {
                        foundAurEff = true;
                        break;
                    }
                }

                allEffectsOnTarget = foundAurEff;
                // This effect was not on target
                if (!allEffectsOnTarget)
                    break;
            }
        }
        if (allEffectsOnTarget)
            continue;

        // Spell/aura may be casted
        // TODO: make one function castAIspell that sets cooldowns etc and removes duplicate code
        // also need to handle cast result
        mCurrentSpellTarget = spellTarget;
        mLastCastedSpell = aiSpell.get();
        m_Unit->castSpell(spellTarget, aiSpell->mSpellInfo, aiSpell->mIsTriggered);
        mSpellWaitTimer->resetInterval(AISPELL_GLOBAL_COOLDOWN);
        break;
    }

    m_outOfCombatSpellTimer->resetInterval(AISPELL_GLOBAL_COOLDOWN);
}

bool AIInterface::_cleanUpExpiredAISpell(CreatureAISpells const* aiSpell) const
{
    // stop spells and remove aura in case of duration
    if (aiSpell->mDurationTimer->isTimePassed() && aiSpell->mForceRemoveAura)
    {
        m_Unit->interruptSpell(aiSpell->mSpellInfo->getId());
        m_Unit->removeAllAurasById(aiSpell->mSpellInfo->getId());
        return true;
    }

    return false;
}

SpellCastResult AIInterface::castAISpell(CreatureAISpells* aiSpell)
{
    Unit* target = getCurrentTarget();
    SpellCastResult castResult = SPELL_FAILED_ERROR;
    switch (aiSpell->mTargetType)
    {
        case TARGET_SELF:
        case TARGET_VARIOUS:
        {
            castResult = getUnit()->castSpell(getUnit(), aiSpell->mSpellInfo, aiSpell->mIsTriggered);
            mLastCastedSpell = aiSpell;
        } break;
        case TARGET_ATTACKING:
        {
            castResult = getUnit()->castSpell(target, aiSpell->mSpellInfo, aiSpell->mIsTriggered);
            mCurrentSpellTarget = target;
            mLastCastedSpell = aiSpell;
        } break;
        case TARGET_SOURCE:
            castResult = getUnit()->castSpellLoc(getUnit()->GetPosition(), aiSpell->mSpellInfo, aiSpell->mIsTriggered);
            mLastCastedSpell = aiSpell;
            break;
        case TARGET_DESTINATION:
        {
            // a script can ask for this before there is a target (or after it is gone)
            if (target == nullptr)
                break;

            castResult = getUnit()->castSpellLoc(target->GetPosition(), aiSpell->mSpellInfo, aiSpell->mIsTriggered);
            mCurrentSpellTarget = target;
            mLastCastedSpell = aiSpell;
        } break;
        case TARGET_RANDOM_FRIEND:
        case TARGET_RANDOM_SINGLE:
        case TARGET_RANDOM_DESTINATION:
        {
            castResult = castSpellOnRandomTarget(aiSpell);
            mLastCastedSpell = aiSpell;
        } break;
        case TARGET_CLOSEST:
        {
            mCurrentSpellTarget = getBestUnitTarget(TargetFilter_Closest);
            mLastCastedSpell = aiSpell;
            castResult = getUnit()->castSpell(mCurrentSpellTarget, aiSpell->mSpellInfo, aiSpell->mIsTriggered);
        } break;
        case TARGET_FURTHEST:
        {
            mCurrentSpellTarget = getBestUnitTarget(TargetFilter_InRangeOnly, 0.0f, 30.0f);
            mLastCastedSpell = aiSpell;
            castResult = getUnit()->castSpell(mCurrentSpellTarget, aiSpell->mSpellInfo, aiSpell->mIsTriggered);
        } break;
        case TARGET_CUSTOM:
        {
            // nos custom target set, no spell cast.
            if (aiSpell->getCustomTarget() != nullptr)
            {
                mCurrentSpellTarget = aiSpell->getCustomTarget();
                mLastCastedSpell = aiSpell;
                castResult = getUnit()->castSpell(mCurrentSpellTarget, aiSpell->mSpellInfo, aiSpell->mIsTriggered);
            }
        } break;
        case TARGET_FUNCTION:
        {
            if (aiSpell->getTargetFunction() != nullptr)
            {
                mCurrentSpellTarget = aiSpell->getTargetFunction();

                if (mCurrentSpellTarget)
                {
                    mLastCastedSpell = aiSpell;
                    castResult = getUnit()->castSpell(mCurrentSpellTarget, aiSpell->mSpellInfo, aiSpell->mIsTriggered);
                }
            }
        } break;
        default:
            return castResult;
    }

    // Temp code to set cooldown -Appled
    aiSpell->mDurationTimer->resetInterval(aiSpell->mDuration);
    aiSpell->mCooldownTimer->resetInterval(aiSpell->mCooldown);
    return castResult;
}

SpellCastResult AIInterface::castAISpell(uint32_t aiSpellId)
{
    CreatureAISpells* aiSpell = nullptr;

    // Lets find the stored Spellinfo
    for (const auto& spell : mCreatureAISpells)
        if (spell->mSpellInfo && spell->mSpellInfo->getId() == aiSpellId)
            aiSpell = spell.get();

    // when no valid Spell is found return
    if (!aiSpell)
        return SPELL_FAILED_ERROR;

    return castAISpell(aiSpell);
}

bool AIInterface::hasAISpell(CreatureAISpells* aiSpell)
{
    // Lets find the stored Spellinfo
    for (const auto& spell : mCreatureAISpells)
        if (spell->mSpellInfo && spell->mSpellInfo->getId() == aiSpell->mSpellInfo->getId())
            return true;

    return false;
}

bool AIInterface::hasAISpell(uint32_t SpellId)
{
    // Lets find the stored Spellinfo
    for (const auto& spell : mCreatureAISpells)
        if (spell->mSpellInfo && spell->mSpellInfo->getId() == SpellId)
            return true;

    return false;
}

SpellCastResult AIInterface::castSpellOnRandomTarget(CreatureAISpells* AiSpell)
{
    if (AiSpell == nullptr)
        return SPELL_FAILED_ERROR;

    // helper for following code
    bool isTargetRandFriend = (AiSpell->mTargetType == TARGET_RANDOM_FRIEND ? true : false);

    // if we already cast a spell, do not set/cast another one!
    if (!getUnit()->isCastingSpell()
        && getUnit()->getAIInterface()->getCurrentTarget())
    {
        // set up targets in range by position, relation and hp range
        std::vector<Unit*> possibleUnitTargets;

        for (const auto& inRangeObject : getUnit()->getInRangeObjectsSet())
        {
            if (((isTargetRandFriend && getUnit()->isFriendlyTo(inRangeObject))
                || (!isTargetRandFriend && getUnit()->isHostileTo(inRangeObject) && inRangeObject != getUnit())) && inRangeObject->isCreatureOrPlayer())
            {
                Unit* inRangeTarget = static_cast<Unit*>(inRangeObject);

                // the current target counts without threat: a player that only runs away has none
                if (
                    inRangeTarget->isAlive() && AiSpell->isDistanceInRange(std::sqrt(getUnit()->GetDistance2dSq(inRangeTarget)))
                    && ((AiSpell->isHpInPercentRange(inRangeTarget->getHealthPct()) && isTargetRandFriend)
                        || ((inRangeTarget == getUnit()->getAIInterface()->getCurrentTarget() || getUnit()->getThreatManager().getThreat(inRangeTarget) > 0) && getUnit()->isHostileTo(inRangeTarget))))
                {
                    possibleUnitTargets.push_back(inRangeTarget);
                }
            }
        }

        // add us as a friendly target.
        if (AiSpell->isHpInPercentRange(getUnit()->getHealthPct()) && isTargetRandFriend)
            possibleUnitTargets.push_back(getUnit());

        // no targets in our range for hp range and firendly targets
        if (possibleUnitTargets.empty())
            return SPELL_FAILED_BAD_IMPLICIT_TARGETS;

        // get a random target
        uint32_t randomIndex = Util::getRandomUInt(0, static_cast<uint32_t>(possibleUnitTargets.size() - 1));
        Unit* randomTarget = possibleUnitTargets[randomIndex];

        if (randomTarget == nullptr)
            return SPELL_FAILED_BAD_IMPLICIT_TARGETS;

        SpellCastResult castResult = SPELL_FAILED_ERROR;
        switch (AiSpell->mTargetType)
        {
            case TARGET_RANDOM_FRIEND:
            case TARGET_RANDOM_SINGLE:
            {
                castResult = getUnit()->castSpell(randomTarget, AiSpell->mSpellInfo, AiSpell->mIsTriggered);
                mCurrentSpellTarget = randomTarget;
            } break;
            case TARGET_RANDOM_DESTINATION:
                castResult = getUnit()->castSpellLoc(randomTarget->GetPosition(), AiSpell->mSpellInfo, AiSpell->mIsTriggered);
                break;
        }

        possibleUnitTargets.clear();
        return castResult;
    }

    return SPELL_FAILED_ERROR;
}

void AIInterface::eventAiInterfaceParamsetFinish()
{
    if (timed_emotes && timed_emotes->begin() != timed_emotes->end())
    {
        next_timed_emote = timed_emotes->begin();
        timed_emote_expire = (*next_timed_emote)->expire_after;
    }
}

void AIInterface::updateAgent(uint32_t p_time)
{
    if (getUnit()->isCreature() && static_cast<Creature*>(getUnit())->GetCreatureProperties()->Type == UNIT_TYPE_CRITTER && static_cast<Creature*>(getUnit())->GetType() != CREATURE_TYPE_GUARDIAN)
        return;

    if (getUnit()->getWorldMap() == nullptr)
        return;

    if (getUnit()->isCastingSpell())
        return;

    if (!getCurrentTarget())
        return;

    spellEvents.updateEvents(p_time, AGENT_SPELL);

    if (getUnit()->hasUnitStateFlag(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_POLYMORPHED | UNIT_STATE_EVADING))
        return;

    // Do not update combat if unit is feared
    // but update if the fear is self caused by on low health fleeing
    if (getUnit()->hasUnitStateFlag(UNIT_STATE_FLEEING) && m_fleeTimer->getExpireTime() <= 0)
        return;

    // Selects Current Agent Type For Unit
    uint32_t spellId = spellEvents.getFinishedEvent();
    selectCurrentAgent(getCurrentTarget(), spellId);

    // Handle Different Agent Types
    switch (getCurrentAgent())
    {
        case AGENT_MELEE:
        {
            handleAgentMelee();
        } break;
        case AGENT_RANGED:
        {
            handleAgentRanged();
        } break;
        case AGENT_SPELL:
        {
            handleAgentSpell(spellId);
        } break;
        case AGENT_FLEE:
        {
            handleAgentFlee(p_time);
        } break;
        case AGENT_CALLFORHELP:
        {
            handleAgentCallForHelp();
        } break;
        default:
            break;
    }
}

void AIInterface::handleAgentMelee()
{
    if (getUnit()->isWithinMeleeRange(getCurrentTarget())) // Target is in Range -> Attack
    {
        bool infront = getUnit()->isInFront(getCurrentTarget());

        if (!infront) // set InFront
        {
            //prevent mob from rotating while stunned
            if (!getUnit()->isStunned())
            {
                getUnit()->setFacingToObject(getCurrentTarget());
                infront = true;
            }
        }
        else
        {
            // Mainhand
            if (getUnit()->isAttackReady(MELEE))
            {
                getUnit()->resetAttackTimer(MELEE);
                if (getUnit()->getOnMeleeSpell() != 0)
                    getUnit()->castOnMeleeSpell();
                else
                    getUnit()->strike(getCurrentTarget(), MELEE, NULL, 0, 0, 0, false, false);

                if (getUnit()->canDualWield())
                {
                    // NPCs always seem to wait 50% of attack timer before doing attack on other hand
                    const auto halfAttackSpeed = static_cast<uint32_t>(getUnit()->getBaseAttackTime(OFFHAND) * getUnit()->getAttackSpeedModifier(OFFHAND) * 0.5f);
                    const auto msTime = Util::getMSTime();
                    if (getUnit()->getAttackTimer(OFFHAND) < msTime || (getUnit()->getAttackTimer(OFFHAND) - msTime) < halfAttackSpeed)
                        getUnit()->setAttackTimer(OFFHAND, halfAttackSpeed);
                }
            }

            // Offhand
            if (getUnit()->canDualWield() && getUnit()->isAttackReady(OFFHAND))
            {
                getUnit()->resetAttackTimer(OFFHAND);
                getUnit()->strike(getCurrentTarget(), OFFHAND, NULL, 0, 0, 0, false, false);

                // NPCs always seem to wait 50% of attack timer before doing attack on other hand
                const auto halfAttackSpeed = static_cast<uint32_t>(getUnit()->getBaseAttackTime(MELEE) * getUnit()->getAttackSpeedModifier(MELEE) * 0.5f);
                const auto msTime = Util::getMSTime();
                if (getUnit()->getAttackTimer(MELEE) < msTime || (getUnit()->getAttackTimer(MELEE) - msTime) < halfAttackSpeed)
                    getUnit()->setAttackTimer(MELEE, halfAttackSpeed);
            }
        }
    }
}

void AIInterface::handleAgentRanged()
{
    float combatReach[2]; // Calculate Combat Reach
    float distance = m_Unit->CalcDistance(getCurrentTarget());

    combatReach[0] = 8.0f;
    combatReach[1] = 30.0f;

    if (distance >= combatReach[0] && distance <= combatReach[1]) // Target is in Range -> Attack
    {
        if (m_Unit->isAttackReady(RANGED) && !getUnit()->isInEvadeMode())
        {
            bool infront = m_Unit->isInFront(getCurrentTarget());

            if (!infront) // set InFront
            {
                //prevent mob from rotating while stunned
                if (!m_Unit->isStunned())
                {
                    getUnit()->setFacingToObject(getCurrentTarget());
                    infront = true;
                }
            }

            if (infront)
            {
                m_Unit->setAttackTimer(RANGED, m_Unit->getBaseAttackTime(RANGED));
                SpellInfo const* info = sSpellMgr.getSpellInfo(SPELL_RANGED_GENERAL);
                if (info)
                {
                    Spell* sp = sSpellMgr.newSpell(m_Unit, info, false, NULL);
                    SpellCastTargets targets(getCurrentTarget()->getGuid());
                    sp->prepare(&targets);
                }
            }
        }
    }
}

void AIInterface::handleAgentSpell(uint32_t spellId)
{
    auto AIspell = getSpell(spellId);
    bool canCastSpell = false;

    if (AIspell->agent == AGENT_SPELL)
    {
        if (AIspell->spellType == STYPE_BUFF)
        {
            // cast the buff at requested percent only if we don't have it already
            if (Util::checkChance(AIspell->procChance))
            {
                if (!m_Unit->hasAurasWithId(AIspell->spell->getId()))
                {
                    canCastSpell = true;
                }
            }
        }
        else
        {
            // cast the spell at requested percent.
            if (Util::checkChance(AIspell->procChance))
            {
                //focus/mana requirement
                switch (AIspell->spell->getPowerType())
                {
                    case POWER_TYPE_MANA:
                        {
                            if (m_Unit->getPower(POWER_TYPE_MANA) > AIspell->spell->getManaCost())
                                canCastSpell = true;
                        }
                        break;
                    case POWER_TYPE_FOCUS:
                        {
                            if (m_Unit->getPower(POWER_TYPE_FOCUS) > AIspell->spell->getManaCost())
                                canCastSpell = true;
                        }
                        break;
                    default:
                        break;
                }
            }
        }
    }

    const auto maxRange = getSpellEntry(spellId)->getMaxRange();
    if (canCastSpell && (maxRange == 0.0f || getUnit()->isWithinCombatRange(getCurrentTarget(), maxRange)))
    {
        SpellInfo const* spellInfo = getSpellEntry(spellId);
        auto targettype = AIspell->spelltargetType;
        SpellCastTargets targets = setSpellTargets(spellInfo, getCurrentTarget(), targettype);

        switch (targettype)
        {
            case TTYPE_CASTER:
            case TTYPE_SINGLETARGET:
            {
                castSpell(getUnit(), spellInfo, targets);
            }
            break;
            case TTYPE_SOURCE:
            {
                getUnit()->castSpellLoc(targets.getSource(), spellInfo, true);
            }
            break;
            case TTYPE_DESTINATION:
            {
                getUnit()->castSpellLoc(targets.getDestination(), spellInfo, true);
            }
            break;
            default:
                sLogger.failure("AI Agents: Targettype of AI agent spell {} for creature {} not set", spellInfo->getId(), static_cast<Creature*>(getUnit())->GetCreatureProperties()->Id);
        }
    }
    uint32_t casttime = (getCastTime(sSpellCastTimesStore.lookupEntry(AIspell->spell->getCastingTimeIndex())) ? getCastTime(sSpellCastTimesStore.lookupEntry(AIspell->spell->getCastingTimeIndex())) : 500);
    const auto cooldown = static_cast<int32_t>(AIspell->cooldown ? AIspell->cooldown : 500);
    // Delay all Spells by our casttime
    spellEvents.delayAllEvents(casttime, AGENT_SPELL);
    // Re add Spell to scheduler
    spellEvents.addEvent(spellId, cooldown, AGENT_SPELL);
}

void AIInterface::selectCurrentAgent(Unit* target, uint32_t spellid)
{
    // If mob is currently fleeing
    if (m_fleeTimer->getExpireTime() > 0)
    {
        setCurrentAgent(AGENT_FLEE);
        return;
    }

    if (this->isMeleeDisabled() && getCurrentAgent() == AGENT_MELEE)
        setCurrentAgent(AGENT_NULL);

    if (this->isRangedDisabled() && getCurrentAgent() == AGENT_RANGED)
        setCurrentAgent(AGENT_NULL);

    if (this->isCastDisabled() && getCurrentAgent() == AGENT_SPELL)
        setCurrentAgent(AGENT_NULL);

    if (target != nullptr && target->isAlive() && !getUnit()->isInEvadeMode())
    {
        if (canFlee())
        {
            setCurrentAgent(AGENT_FLEE);
            return;
        }
        else if (canCallForHelp())
        {
            setCurrentAgent(AGENT_CALLFORHELP);
            return;
        }

        if (spellid)
        {
            AI_Spell* m_nextSpell = getSpell(spellid);
            if (m_nextSpell->agent != AGENT_NULL)
            {
                setCurrentAgent(AI_Agent(m_nextSpell->agent));
            }
            else if (!isMeleeDisabled())
            {
                setCurrentAgent(AGENT_MELEE);
            }
        }
        else if (!isMeleeDisabled())
        {
            setCurrentAgent(AGENT_MELEE);
        }

        if (getCurrentAgent() == AGENT_RANGED || getCurrentAgent() == AGENT_MELEE)
        {
            if (m_canRangedAttack && !isRangedDisabled())
            {
                setCurrentAgent(AGENT_MELEE);
                if (target->isPlayer())
                {
                    float dist = m_Unit->getDistanceSq(target);
                    if (target->hasUnitMovementFlag(MOVEFLAG_ROOTED) || dist >= 64.0f)
                    {
                        setCurrentAgent(AGENT_RANGED);
                    }
                }
                else if (target->m_canMove == false || m_Unit->getDistanceSq(target) >= 64.0f)
                {
                    setCurrentAgent(AGENT_RANGED);
                }
            }
            else if (!isMeleeDisabled())
            {
                setCurrentAgent(AGENT_MELEE);
            }
        }
    }
}

void AIInterface::addSpellToList(std::unique_ptr<AI_Spell> sp)
{
    if (!sp || !sp->spell)
        return;

    m_spells.push_back(std::move(sp));
}

void AIInterface::initializeSpells()
{
    if (m_spells.size())
    {
        for (auto itr = m_spells.begin(); itr != m_spells.end(); ++itr)
        {
            const auto cooldown = static_cast<int32_t>((*itr)->cooldown);
            uint32_t spellid = (*itr)->spell->getId();
            spellEvents.addEvent(spellid, cooldown, AGENT_SPELL);
        }
    }
}

AI_Spell* AIInterface::getSpell(uint32_t entry)
{
    if (m_spells.size())
    {
        for (const auto& aiSpell : m_spells)
        {
            if (aiSpell->spell->getId() == entry)
                return aiSpell.get();
        }
    }
    return nullptr;
}

void AIInterface::setNextSpell(uint32_t spellId)
{
    if (getSpell(spellId))
        spellEvents.addEvent(spellId, 1);
}

void AIInterface::removeNextSpell(uint32_t spellId)
{
    if (getSpell(spellId))
        spellEvents.removeEvent(spellId);
}

void AIInterface::castSpell(Unit* caster, SpellInfo const* spellInfo, SpellCastTargets targets)
{
    if (spellInfo != nullptr)
    {
        if (isCastDisabled())
            return;

        sLogger.debugSpell("AIInterface::castSpell: Unit {} casting spell {} on target {}.", caster->getEntry(),
            spellInfo->getId(), std::to_string(targets.getUnitTargetGuid()));

        //i wonder if this will lead to a memory leak :S
        Spell* nspell = sSpellMgr.newSpell(caster, spellInfo, false, nullptr);
        nspell->prepare(&targets);
    }
    else
    {
        sLogger.failure("AIInterface::castSpell tried to cast invalid spell!");
    }
}

SpellInfo const* AIInterface::getSpellEntry(uint32_t spellId)
{
    const auto spellInfo = sSpellMgr.getSpellInfo(spellId);

    if (!spellInfo)
    {
        sLogger.failure("WORLD: unknown spell id {}", spellId);
        return NULL;
    }

    return spellInfo;
}

SpellCastTargets AIInterface::setSpellTargets(SpellInfo const* /*spellInfo*/, Unit* target,uint8_t targettype) const
{
    SpellCastTargets targets;
    targets.setGameObjectTarget(0);
    targets.setUnitTarget(target ? target->getGuid() : 0);
    targets.setItemTarget(0);
    targets.setSource(m_Unit->GetPosition());
    targets.setDestination(m_Unit->GetPosition());
    
    if (targettype == TTYPE_SINGLETARGET)
    {
        targets.setTargetMask(TARGET_FLAG_UNIT);
    }
    else if (targettype == TTYPE_SOURCE)
    {
        targets.setTargetMask(TARGET_FLAG_SOURCE_LOCATION);
    }
    else if (targettype == TTYPE_DESTINATION)
    {
        targets.setTargetMask(TARGET_FLAG_DEST_LOCATION);
        if (target)
        {
            targets.setDestination(target->GetPosition());
        }
    }
    else if (targettype == TTYPE_CASTER)
    {
        targets.setTargetMask(TARGET_FLAG_UNIT);
        targets.setUnitTarget(m_Unit->getGuid());
    }

    return targets;
}

float AIInterface::calcCombatRange(Unit* target, bool ranged)
{
    if (!target || !m_Unit)
        return 0.0f;

    float range = m_Unit->getCombatRange(target);
    if (ranged)
        range += 5.0f;

    return range;
}

float AIInterface::calcAggroRange(Unit* target)
{
    if (!target || !m_Unit)
        return 0.0f;

    const float minRadius = AIConstants::MinAutomaticAggroRange;
    const float maxRadius = AIConstants::MaxAutomaticAggroRange;

    int32_t levelDifference = getUnit()->getLevel() - target->getLevel();

    // The aggro radius for creatures with equal level as the player is 20 yards.
    // The combatreach should not get taken into account for the distance so we drop it from the range (see Supremus as expample, its a Big Model with a big CombatReach)
    float baseAggroDistance = 20.0f - getUnit()->getCombatReach();

    // + - 1 yard for each level difference between player and creature
    float aggroRadius = baseAggroDistance + float(levelDifference);

    // SPELL_AURA_MOD_DETECT_RANGE
    const auto modDetectRange = static_cast<float_t>(target->getDetectRangeMod(m_Unit->getGuid()));
    aggroRadius += modDetectRange;
    if (target->isPlayer())
    {
        aggroRadius += static_cast<float_t>(dynamic_cast<Player*>(target)->m_detectedRange);
    }

    // Check to see if the target is a player mining a node
    bool isMining = false;
    if (target->isPlayer())
    {
        if (target->isCastingSpell())
        {
            // If nearby miners weren't spotted already we'll give them a little surprise.
            Spell* sp = target->getCurrentSpell(CURRENT_GENERIC_SPELL);
            if (sp != nullptr && sp->getSpellInfo()->getEffect(0) == SPELL_EFFECT_OPEN_LOCK && sp->getSpellInfo()->getEffectMiscValue(0) == LOCKTYPE_MINING)
            {
                isMining = true;
            }
        }
    }

    // If the target is of a much higher level the aggro range must be scaled down, unless the target is mining a nearby resource node
    if (levelDifference > 8 && !isMining)
    {
        aggroRadius += aggroRadius * static_cast<float_t>((levelDifference - 8) * 5 / 100);
    }

    // the rank of a creature does not change how far it sees: an elite, a rare and a boss
    // notice a player of their level at the same 20 yards as any other creature

    // The aggro range of creatures with higher levels than the total player level for the expansion should get the maxlevel treatment
    // This makes sure that creatures such as bosses wont have a bigger aggro range than the rest of the npc's
    // The following code is used for blizzlike behaivior such as skippable bosses
    if (getUnit()->getLevel() > worldConfig.player.playerGeneratedInformationByLevelCap)
        aggroRadius = baseAggroDistance + float(worldConfig.player.playerGeneratedInformationByLevelCap - target->getLevel());

    // Make sure that we wont go over the total range limits
    if (aggroRadius > maxRadius)
        aggroRadius = maxRadius;
    else if (aggroRadius < minRadius)
        aggroRadius = minRadius;

    // world.conf - Rates.CreatureAggro: 1 is the range of the game, 0 means no creature
    // attacks because somebody comes near
    return aggroRadius * worldConfig.getFloatRate(RATE_CREATURE_AGGRO);
}



void AIInterface::updateTotem(uint32_t p_time)
{
    if (totemspell != nullptr)
    {
        if (p_time >= m_totemspelltimer)
        {
            Spell* pSpell = sSpellMgr.newSpell(m_Unit, totemspell, true, 0);
            Unit* nextTarget = getCurrentTarget();
            if (nextTarget == NULL ||
                (!m_Unit->getWorldMapUnit(nextTarget->getGuid()) ||
                    !nextTarget->isAlive() ||
                    !(m_Unit->isInRange(nextTarget->GetPosition(), pSpell->getSpellInfo()->custom_base_range_or_radius_sqr)) ||
                    !m_Unit->isValidAttackableTarget(nextTarget, pSpell->getSpellInfo())
                    )
                )
            {
                //we set no target and see if we managed to fid a new one
                m_currentTarget = nullptr;
                //something happened to our target, pick another one
                SpellCastTargets targets(0);
                pSpell->GenerateTargets(&targets);
                if (targets.getTargetMask() & TARGET_FLAG_UNIT)
                    setCurrentTarget(getUnit()->getWorldMapUnit(targets.getUnitTargetGuid()));
            }
            nextTarget = getCurrentTarget();
            if (nextTarget)
            {
                SpellCastTargets targets(nextTarget->getGuid());
                pSpell->prepare(&targets);
                // need proper cooldown time!
                m_totemspelltimer = m_totemspelltime;
            }
            else
            {
                delete pSpell;
                pSpell = nullptr;
            }
        }
        else
        {
            m_totemspelltimer -= p_time;
        }
    }
    else
    {
        sLogger.failure("AIInterface::updateTotem tried to update invalid totemspell");
    }
}

void AIInterface::setCreatureProtoDifficulty(uint32_t entry)
{
    if (getDifficultyType() != 0)
    {
        uint32_t creature_difficulty_entry = sMySQLStore.getCreatureDifficulty(entry, getDifficultyType());
        auto properties_difficulty = sMySQLStore.getCreatureProperties(creature_difficulty_entry);
        Creature* creature = static_cast<Creature*>(m_Unit);
        if (properties_difficulty != nullptr)
        {
            if (!properties_difficulty->isTrainingDummy && !getUnit()->isVehicle())
            {
                getUnit()->getAIInterface()->setAllowedToEnterCombat(true);
            }

            getUnit()->setSpeedRate(TYPE_WALK, properties_difficulty->walk_speed, false);
            getUnit()->setSpeedRate(TYPE_RUN, properties_difficulty->run_speed, false);
            getUnit()->setSpeedRate(TYPE_FLY, properties_difficulty->fly_speed, false);

            getUnit()->setScale(properties_difficulty->Scale);

            uint32_t health = properties_difficulty->MinHealth + Util::getRandomUInt(properties_difficulty->MaxHealth - properties_difficulty->MinHealth);

            getUnit()->setMaxHealth(health);
            getUnit()->setHealth(health);
            getUnit()->setBaseHealth(health);

            getUnit()->setMaxPower(POWER_TYPE_MANA, properties_difficulty->Mana);
            getUnit()->setBaseMana(properties_difficulty->Mana);
            getUnit()->setPower(POWER_TYPE_MANA, properties_difficulty->Mana);

            getUnit()->setLevel(properties_difficulty->MinLevel + (Util::getRandomUInt(properties_difficulty->MaxLevel - properties_difficulty->MinLevel)));

            for (uint8_t i = 0; i < TOTAL_SPELL_SCHOOLS; ++i)
            {
                getUnit()->setResistance(i, properties_difficulty->Resistances[i]);
            }

            getUnit()->setBaseAttackTime(MELEE, properties_difficulty->AttackTime);

            getUnit()->setMinDamage(properties_difficulty->MinDamage);
            getUnit()->setMaxDamage(properties_difficulty->MaxDamage);

            getUnit()->setBaseAttackTime(RANGED, properties_difficulty->RangedAttackTime);
            getUnit()->setMinRangedDamage(properties_difficulty->RangedMinDamage);
            getUnit()->setMaxRangedDamage(properties_difficulty->RangedMaxDamage);


            getUnit()->setFaction(properties_difficulty->Faction);

            if (!(getUnit()->m_factionEntry->reputationIndex == -1 && getUnit()->m_factionTemplate->hostileMask == 0 && getUnit()->m_factionTemplate->friendlyMask == 0))
            {
                m_Unit->getAIInterface()->setCanCallForHelp(true);
            }

            if (properties_difficulty->CanRanged == 1)
                getUnit()->getAIInterface()->m_canRangedAttack = true;
            else
                getUnit()->m_aiInterface->m_canRangedAttack = false;

            getUnit()->setBoundingRadius(properties_difficulty->BoundingRadius);

            getUnit()->setCombatReach(properties_difficulty->CombatReach);

            getUnit()->setNpcFlags(properties_difficulty->NPCFLags);

            // resistances
            for (uint8_t j = 0; j < TOTAL_SPELL_SCHOOLS; ++j)
            {
                getUnit()->m_baseResistance[j] = getUnit()->getResistance(j);
            }

            for (uint8_t j = 0; j < STAT_COUNT; ++j)
            {
                getUnit()->m_baseStats[j] = getUnit()->getStat(j);
            }

            getUnit()->m_baseDamage[0] = getUnit()->getMinDamage();
            getUnit()->m_baseDamage[1] = getUnit()->getMaxDamage();
            getUnit()->m_baseOffhandDamage[0] = getUnit()->getMinOffhandDamage();
            getUnit()->m_baseOffhandDamage[1] = getUnit()->getMaxOffhandDamage();
            getUnit()->m_baseRangedDamage[0] = getUnit()->getMinRangedDamage();
            getUnit()->m_baseRangedDamage[1] = getUnit()->getMaxRangedDamage();

            creature->BaseAttackType = properties_difficulty->attackSchool;

            /*  // Dont was Used in old AIInterface left the code here if needed at other Date
            if (properties_difficulty->guardtype == GUARDTYPE_CITY)
                getUnit()->getAIInterface()->setGuard(true);
            else
                getUnit()->getAIInterface()->setGuard(false);*/

            if (properties_difficulty->guardtype == GUARDTYPE_NEUTRAL)
                getUnit()->getAIInterface()->setGuard(true);
            else
                getUnit()->getAIInterface()->setGuard(false);

            if (getUnit()->isVehicle())
            {
                getUnit()->createVehicleKit(properties_difficulty->Id, properties_difficulty->vehicleid);
                getUnit()->addNpcFlags(UNIT_NPC_FLAG_SPELLCLICK);
                getUnit()->setAItoUse(false);
            }

            if (properties_difficulty->rooted)
                getUnit()->setMoveRoot(true);
        }
    }
}

uint8_t AIInterface::getDifficultyType()
{
    uint8_t difficulty_type;

    InstanceMap* instance = sMapMgr.findInstanceMap(m_Unit->GetInstanceID());
    if (instance != nullptr)
        difficulty_type = instance->getDifficulty();
    else
        difficulty_type = 0;    // standard MODE_NORMAL / MODE_NORMAL_10MEN

    return difficulty_type;
}

void AIInterface::eventForceRedirected(Unit* /*pUnit*/, uint32_t /*misc1*/) { }

void AIInterface::eventHostileAction(Unit* /*pUnit*/, uint32_t /*misc1*/)
{
    // On hostile action, set new default boundary
    setDefaultBoundary();

    // Assist targets are chained with this owner
    for (const uint64_t helperGuid : m_assistTargets)
    {
        const Unit* helper = m_Unit->getWorldMapUnit(helperGuid);
        if (helper != nullptr && helper->getAIInterface() != nullptr)
            helper->getAIInterface()->setDefaultBoundary();
    }
}

void AIInterface::eventWander(Unit* /*pUnit*/, uint32_t /*misc1*/) { }

void AIInterface::eventUnwander(Unit* /*pUnit*/, uint32_t /*misc1*/) { }

void AIInterface::eventFear(Unit* pUnit, uint32_t /*misc1*/)
{
    if (pUnit == nullptr)
        return;

    if (m_Unit->IsInWorld() && m_Unit->isCreature() && static_cast<Creature*>(m_Unit)->GetScript() != nullptr)
        static_cast<Creature*>(m_Unit)->GetScript()->OnFear(pUnit, 0);

    getUnit()->setControlled(true, UNIT_STATE_FLEEING);
}

void AIInterface::eventUnfear(Unit* /*pUnit*/, uint32_t /*misc1*/)
{
    if (getUnit()->isInEvadeMode())
        return;

    getUnit()->setControlled(false, UNIT_STATE_FLEEING);
}

void AIInterface::eventFollowOwner(Unit* /*pUnit*/, uint32_t /*misc1*/)
{
    getUnit()->getMovementManager()->clear();
    getUnit()->getMovementManager()->moveFollow(getPetOwner(), PET_FOLLOW_DIST, getUnit()->getFollowAngle());
}

void AIInterface::eventDamageTaken(Unit* pUnit, uint32_t misc1)
{
    if (getUnit()->isInEvadeMode())
        return;

    if (pUnit == nullptr)
        return;

    if (m_Unit->isCreature())
    {
        // On Damage Taken Scripts
        for (auto onDamageTakenScript : onDamageTakenScripts)
        {
            if (onDamageTakenScript.action == actionSpell)
            {
                castAISpell(onDamageTakenScript.spellId);
            } 
        }

        // Send a Chatmessage from our AI Scripts
        sendStoredText(mEmotesOnDamageTaken, pUnit);
    }

    pUnit->removeAllAurasById(24575);

    if (m_Unit->IsInWorld() && m_Unit->isCreature() && static_cast<Creature*>(m_Unit)->GetScript() != nullptr)
        static_cast<Creature*>(m_Unit)->GetScript()->OnDamageTaken(pUnit, misc1);
}

void AIInterface::eventEnterCombat(Unit* pUnit, uint32_t /*misc1*/)
{
    if (pUnit == nullptr || pUnit->isDead() || m_Unit->isDead())
        return;

    /* send the message */
    if (m_Unit->isCreature())
    {
        if (const auto creature = dynamic_cast<Creature*>(m_Unit))
        {
            if (creature->IsInWorld() && m_Unit->isCreature() && creature->GetScript())
            {
                creature->GetScript()->_internalOnCombatStart(pUnit);
                creature->GetScript()->OnCombatStart(pUnit);
            }

            if (m_Unit->getWorldMap() && m_Unit->getWorldMap()->getScript())
            {
                // set encounter state = InProgress
                uint32_t i = 0;
                for (const auto& boss : m_Unit->getWorldMap()->getScript()->getBosses())
                {
                    if (m_Unit->getEntry() == boss.entry)
                        if (m_Unit->getWorldMap() && m_Unit->getWorldMap()->getScript())
                            m_Unit->getWorldMap()->getScript()->setBossState(i, InProgress);

                    i++;
                }
            }

            MySQLStructure::CreatureSpawn spawnTemplate{};
            if (creature->getWorldMap() &&
                creature->getWorldMap()->getSpawnManager().getCreatureSpawnTemplate(creature->getGuid(), spawnTemplate) &&
                (spawnTemplate.channel_target_go || spawnTemplate.channel_target_creature))
            {
                m_Unit->setChannelSpellId(0);
                m_Unit->setChannelObjectGuid(0);
            }
        }

        // Enter Combat Scripts
        for (auto onCombatStartScript : onCombatStartScripts)
        {
            if (onCombatStartScript.action == actionSpell)
            {
                castAISpell(onCombatStartScript.spellId);
            }
        }

        // Send a Chatmessage from our AI Scripts
        sendStoredText(mEmotesOnCombatStart, pUnit);
    }

    // Stop the emote - change to fight emote
    m_Unit->setEmoteState(EMOTE_STATE_READY1H);

    // Instance Combat
    instanceCombatProgress(true);

    // Init Spells
    initializeSpells();

    // If the Player is in A Group add all Players to the Threat List
    initGroupThreat(pUnit);

    // Send attack sound if not assisting
    if (getUnit()->isCreature() && !m_isEngagedByAssist)
        getUnit()->SendAIReaction();

    // Put mob into combat animation. Take out weapons and start to look serious :P
    m_Unit->smsg_AttackStart(pUnit);
}

void AIInterface::instanceCombatProgress(bool activate)
{
    if (getUnit()->getWorldMap() && getUnit()->getWorldMap()->getBaseMap()->isRaid())
    {
        if (getUnit()->isCreature())
        {
            if (static_cast<Creature*>(getUnit())->GetCreatureProperties()->Rank == ELITE_WORLDBOSS)
            {
                if (activate)
                    getUnit()->getWorldMap()->addCombatInProgress(getUnit()->getGuid());
                else
                    getUnit()->getWorldMap()->removeCombatInProgress(getUnit()->getGuid());
            }
        }
    }
}

void AIInterface::initGroupThreat(Unit* target)
{
    if (target->isPlayer() && dynamic_cast<Player*>(target)->isInGroup())
    {
        const auto group = dynamic_cast<Player*>(target)->getGroup();

        group->Lock();
        for (uint32_t i = 0; i < group->GetSubGroupCount(); i++)
        {
            for (const auto& itr : group->GetSubGroup(i)->getGroupMembers())
            {
                Player* pGroupGuy = sObjectMgr.getPlayer(itr->guid);
                if (pGroupGuy && pGroupGuy->isAlive() && m_Unit->getWorldMap() == pGroupGuy->getWorldMap() && pGroupGuy->getDistanceSq(target) <= 40 * 40) //50 yards for now. lets see if it works
                {
                    m_Unit->getThreatManager().addThreat(pGroupGuy, 0.0f, nullptr, true, true);
                }
            }
        }
        group->Unlock();
    }
}

void AIInterface::eventLeaveCombat(Unit* /*pUnit*/, uint32_t /*misc1*/)
{
    if (m_Unit->isCreature())
    {
        if (m_Unit->isDead())
            m_Unit->removeAllAuras();
        else
            m_Unit->removeAllNegativeAuras();
    }

    // restart emote
    if (m_Unit->isCreature())
    {
        Creature* creature = static_cast<Creature*>(m_Unit);

        if (creature->original_emotestate)
            m_Unit->setEmoteState(creature->original_emotestate);
        else
            m_Unit->setEmoteState(EMOTE_ONESHOT_NONE);

        MySQLStructure::CreatureSpawn spawnTemplate{};
        if (creature->getWorldMap() &&
            creature->getWorldMap()->getSpawnManager().getCreatureSpawnTemplate(creature->getGuid(), spawnTemplate))
        {
            if (spawnTemplate.channel_target_go)
                sEventMgr.AddEvent(creature, &Creature::ChannelLinkUpGO, spawnTemplate.channel_target_go, EVENT_CREATURE_CHANNEL_LINKUP, 1000, 5, 0);

            if (spawnTemplate.channel_target_creature)
                sEventMgr.AddEvent(creature, &Creature::ChannelLinkUpCreature, spawnTemplate.channel_target_creature, EVENT_CREATURE_CHANNEL_LINKUP, 1000, 5, 0);
        }

        // Leave Combat Scripts
        for (auto onLeaveCombatScript : onLeaveCombatScripts)
        {
            if (onLeaveCombatScript.action == actionSpell)
            {
                castAISpell(onLeaveCombatScript.spellId);
            }
        }

        // Send a Chatmessage from our AI Scripts
        sendStoredText(mEmotesOnLeaveCombat, nullptr);
    }

    if (m_Unit->isCreature() && m_Unit->isAlive())
    {
        if (m_Unit->getWorldMap() && m_Unit->getWorldMap()->getScript())
        {
            // Reset Instance Data
            // set encounter state back to NotStarted
            uint32_t i = 0;
            for (const auto boss : m_Unit->getWorldMap()->getScript()->getBosses())
            {
                if (m_Unit->getEntry() == boss.entry)
                    if (m_Unit->getWorldMap() && m_Unit->getWorldMap()->getScript())
                        m_Unit->getWorldMap()->getScript()->setBossState(i, NotStarted);

                i++;
            }
        }

        // Respawn all Npcs from Current Group if needed
        auto data = sMySQLStore.getSpawnGroupDataBySpawn(getUnit()->ToCreature()->getSpawnId());
        if (data && data->spawnFlags & SPAWFLAG_FLAG_FULLPACK)
        {
            if (!m_Unit->getWorldMap()->isUnloadPending())
            {
                for (uint32_t spawnId : data->spawns)
                {
                    if (Creature* member = m_Unit->getWorldMap()->getSpawnManager().findLiveCreature(spawnId);
                        member && !member->isAlive())
                    {
                        member->despawn(0, 1000);
                    }
                }
            }
        }

        // Remount if mounted
        Creature* creature = static_cast<Creature*>(m_Unit);
        MySQLStructure::CreatureSpawn spawnTemplate{};
        if (creature->getWorldMap() &&
            creature->getWorldMap()->getSpawnManager().getCreatureSpawnTemplate(creature->getGuid(), spawnTemplate))
        {
            m_Unit->setMountDisplayId(spawnTemplate.MountedDisplayID);
        }
    }

    initialiseScripts(getUnit()->getEntry());

    // when this leads to errors remove
    if (m_Unit->getWorldMap() && m_Unit->getWorldMap()->isUnloadPending())
        return;

    if (m_Unit->IsInWorld() && m_Unit->isCreature() && dynamic_cast<Creature*>(m_Unit)->GetScript())
    {
        dynamic_cast<Creature*>(m_Unit)->GetScript()->_internalOnCombatStop();
        dynamic_cast<Creature*>(m_Unit)->GetScript()->OnCombatStop(getUnit());
        dynamic_cast<Creature*>(m_Unit)->GetScript()->InitOrReset();
    }
}

void AIInterface::eventUnitDied(Unit* pUnit, uint32_t /*misc1*/)
{
    if (pUnit == nullptr)
        return;

    // pUnit is the killer, the auras to drop are those of the dead unit
    m_Unit->removeAllNegativeAuras();

    if (m_Unit->IsInWorld() && m_Unit->isCreature() && dynamic_cast<Creature*>(m_Unit)->GetScript())
    {
        dynamic_cast<Creature*>(m_Unit)->GetScript()->_internalOnDied(pUnit);
        dynamic_cast<Creature*>(m_Unit)->GetScript()->OnDied(pUnit);
    }

    if (m_Unit->isCreature())
    {
        // Died Scripts
        for (auto onDiedScript : onDiedScripts)
        {
            switch (onDiedScript.action)
            {
                case actionSpell:
                {
                    castAISpell(onDiedScript.spellId);
                }
                break;
                default:
                    break;
            }
        }

        // Send a Chatmessage from our AI Scripts
        sendStoredText(mEmotesOnDied, pUnit);

        initialiseScripts(getUnit()->getEntry());

        // Script Hook for Summon Died
        if (Summon* summon = getUnit()->ToSummon())
        {
            if (Unit* summoner = summon->getUnitOwner())
            {
                if (summoner->ToCreature() && summoner->IsInWorld() && summoner->ToCreature()->GetScript())
                    dynamic_cast<Creature*>(summoner)->GetScript()->OnSummonDies(m_Unit->ToCreature(), pUnit);
            }
        }

        if (m_Unit->getWorldMap() && m_Unit->getWorldMap()->getScript())
            m_Unit->getWorldMap()->getScript()->OnCreatureDeath(dynamic_cast<Creature*>(m_Unit), pUnit);
    }

    m_Unit->setMountDisplayId(0);

    InstanceMap* pInstance = nullptr;
    auto unitMapMgr = m_Unit->getWorldMap();
    if (unitMapMgr)
    {
        pInstance = unitMapMgr->getInstance();

        if (m_Unit->isCreature() && !m_Unit->isPet() && pInstance)
        {
            Creature* pCreature = static_cast<Creature*>(m_Unit);

            if (pInstance->isRaidOrHeroicDungeon())
            {
                if (pCreature->isDungeonBoss())
                    pInstance->permBindAllPlayers();
            }
            else
            {
                // the reset time is set but not added to the scheduler
                // until the players leave the instance
                const auto now = Util::getTimeNow();
                time_t resettime = now + 2 * HOUR;
                if (InstanceSaved* save = sInstanceMgr.getInstanceSave(pCreature->GetInstanceID()))
                    if (save->getResetTime() < resettime)
                        save->setResetTime(resettime);
            }

            if (unitMapMgr->getScript())
            {
                // Set Instance Data
                // set encounter state to Performed
                uint32_t i = 0;
                for (const auto boss : unitMapMgr->getScript()->getBosses())
                {
                    if (m_Unit->getEntry() == boss.entry)
                    {
                        if (unitMapMgr->getScript())
                            unitMapMgr->getScript()->setBossState(i, Performed);
                    }
                    i++;
                }
            }

            // Killed Group checks
            auto spawnGroupData = sMySQLStore.getSpawnGroupDataBySpawn(pCreature->getSpawnId());

            // Spawn Group Handling
            if (spawnGroupData && spawnGroupData->groupId)
            {
                bool killed = true;
                for (uint32_t spawnId : spawnGroupData->spawns)
                {
                    if (!unitMapMgr->getSpawnManager().getRespawnTime(SPAWN_TYPE_CREATURE, spawnId))
                    {
                        killed = false;
                        break;
                    }
                }

                if (killed)
                {
                    if (unitMapMgr->getScript())
                        unitMapMgr->getScript()->OnSpawnGroupKilled(spawnGroupData->groupId);
                }
            }
        }

        if (unitMapMgr->getBaseMap()->isRaid())
        {
            if (m_Unit->isCreature())
            {
                if (dynamic_cast<Creature*>(m_Unit)->GetCreatureProperties()->Rank == 3)
                    unitMapMgr->removeCombatInProgress(m_Unit->getGuid());
            }
        }
    }
}

void AIInterface::eventOnLoad()
{
    // On Load Scripts
    if (onLoadScripts.size())
    {
        for (auto onLoadScript : onLoadScripts)
        {
            switch (onLoadScript.action)
            {
                case actionSpell:
                {
                    castAISpell(onLoadScript.spellId);
                }
                    break;
                default:
                    break;
            }
        }

        // Send a Chatmessage from our AI Scripts
        sendStoredText(mEmotesOnLoad, nullptr);
    }
}

void AIInterface::eventOnTargetDied(Object* /*pKiller*/)
{
    // Killed Scripts
    for (auto onKilledScript : onKilledScripts)
    {
        switch (onKilledScript.action)
        {
            case actionPhaseChange:
            {
                if (onKilledScript.phase > 0 || onKilledScript.phase == internalPhase)
                {
                    if (float(getUnit()->getHealthPct()) <= onKilledScript.maxHealth && onKilledScript.maxCount)
                    {
                        internalPhase = static_cast<uint8_t>(onKilledScript.misc1);

                        onKilledScript.maxCount = onKilledScript.maxCount - 1U;

                        MySQLStructure::NpcScriptText const* npcScriptText = sMySQLStore.getNpcScriptText(onKilledScript.textId);
                        if (npcScriptText != nullptr)
                        {
                            getUnit()->sendChatMessage(npcScriptText->type, LANG_UNIVERSAL, npcScriptText->text);

                            if (npcScriptText->sound != 0)
                                getUnit()->PlaySoundToSet(npcScriptText->sound);
                        }
                    }
                }
            }
                break;
            case actionSpell:
            {
                castAISpell(onKilledScript.spellId);
            }
                break;
            default:
                break;
        }
    }

    // Send a Chatmessage from our AI Scripts
    sendStoredText(mEmotesOnTargetDied, nullptr);
}

void AIInterface::eventOnTaunt(Unit* pUnit)
{
    for (auto onTauntScript : onTauntScripts)
    {
        switch (onTauntScript.action)
        {
            case actionSpell:
            {
                castAISpell(onTauntScript.spellId);
            } break;

            case actionPhaseChange:
            {
                if (onTauntScript.phase > 0 || onTauntScript.phase == internalPhase)
                {
                    if (float(getUnit()->getHealthPct()) <= onTauntScript.maxHealth && onTauntScript.maxCount)
                    {
                        internalPhase = static_cast<uint8_t>(onTauntScript.misc1);

                        onTauntScript.maxCount = onTauntScript.maxCount - 1U;

                        MySQLStructure::NpcScriptText const* npcScriptText = sMySQLStore.getNpcScriptText(onTauntScript.textId);
                        if (npcScriptText != nullptr)
                        {
                            getUnit()->sendChatMessage(npcScriptText->type, LANG_UNIVERSAL, npcScriptText->text);

                            if (npcScriptText->sound != 0)
                                getUnit()->PlaySoundToSet(npcScriptText->sound);
                        }
                    }
                }
            } break;

            default:
                break;
        }
    }

    // Send a Chatmessage from our AI Scripts
    sendStoredText(mEmotesOnTaunt, pUnit);
}

void AIInterface::initializeReactState()
{
    if (getUnit()->isTotem() || getUnit()->isCritter() || getUnit()->isTrainingDummy())
        setReactState(REACT_PASSIVE);
    else
        setReactState(REACT_AGGRESSIVE);
}

void AIInterface::movementInform(uint32_t type, uint32_t id)
{
    sendStoredText(mEmotesOnRandomWaypoint, nullptr);
    if (m_Unit->IsInWorld() && m_Unit->isCreature() && static_cast<Creature*>(m_Unit)->GetScript())
        static_cast<Creature*>(m_Unit)->GetScript()->OnReachWP(type, id);
}

void AIInterface::eventChangeFaction(Unit* ForceAttackersToHateThisInstead)
{
    getUnit()->getThreatManager().removeMeFromThreatLists();

    //we need a new assist list
    m_assistTargets.clear();

    //Clear targettable
    if (ForceAttackersToHateThisInstead == nullptr)
    {
        for (const auto& itr : m_Unit->getInRangeObjectsSet())
        {
            if (itr && itr->isCreatureOrPlayer() && static_cast<Unit*>(itr)->getAIInterface())
            {
                static_cast<Unit*>(itr)->getThreatManager().clearThreat(m_Unit);
            }
        }
    }
    else
    {
        for (const auto& itr : m_Unit->getInRangeObjectsSet())
        {
            if (itr && itr->isCreatureOrPlayer())   //this guy will join me in fight since I'm telling him "sorry i was controlled"
            {
                static_cast<Unit*>(itr)->getThreatManager().addThreat(ForceAttackersToHateThisInstead, 10.0f);   //just aping to be bale to hate him in case we got nothing else
                static_cast<Unit*>(itr)->getThreatManager().clearThreat(m_Unit);
            }
        }

        getUnit()->getThreatManager().addThreat(ForceAttackersToHateThisInstead, 0.0f);
    }
}

bool AIInterface::moveTo(float x, float y, float z, float /*o = 0.0f*/, bool running/*= false*/)
{
    if (m_Unit->isRooted() || m_Unit->isStunned())
    {
        m_Unit->stopMoving() ; //Just Stop
        return false;
    }

    MovementMgr::MoveSplineInit init(m_Unit);
    init.MoveTo(x, y, z);
    if (running)
        init.SetWalk(false);
    else
        init.SetWalk(true);

    m_Unit->getMovementManager()->launchMoveSpline(std::move(init));

    return true;
}

void AIInterface::calcDestinationAndMove(Unit* target, float dist)
{
    if (m_Unit->isRooted() || m_Unit->isStunned())
    {
        m_Unit->stopMoving(); //Just Stop
        return;
    }

    float newx, newy, newz;

    if (target != nullptr)
    {
        newx = target->GetPositionX();
        newy = target->GetPositionY();
        newz = target->GetPositionZ();

        //avoid eating bandwidth with useless movement packets when target did not move since last position
        //this will work since it turned into a common myth that when you pull mob you should not move :D
        if (abs(m_lasttargetPosition.x - newx) < MIN_WALK_DISTANCE
            && abs(m_lasttargetPosition.y - newy) < MIN_WALK_DISTANCE)
            return;

        m_lasttargetPosition.x = newx;
        m_lasttargetPosition.y = newy;

        float angle = m_Unit->calcAngle(m_Unit->GetPositionX(), m_Unit->GetPositionY(), newx, newy) * AscEmu::Math::PiF / 180.0f;
        float x = dist * cosf(angle);
        float y = dist * sinf(angle);

        if (target->isPlayer() && static_cast<Player*>(target)->isMoving())
        {
            // cater for moving player vector based on orientation
            x -= cosf(target->GetOrientation());
            y -= sinf(target->GetOrientation());
        }

        newx -= x;
        newy -= y;
    }
    else
    {
        newx = m_Unit->GetPositionX();
        newy = m_Unit->GetPositionY();
        newz = m_Unit->GetPositionZ();
    }

    MovementMgr::MoveSplineInit init(m_Unit);
    init.MoveTo(newx, newy, newz);
    init.SetWalk(true);
    m_Unit->getMovementManager()->launchMoveSpline(std::move(init));
}

//////////////////////////////////////////////////////////////////////////////////////////
// Waypoint functions
bool AIInterface::hasWayPoints()
{
    if (getUnit()->ToCreature()->getWaypointPath())
        return true;
    else
        return false;
}

uint32_t AIInterface::getCurrentWayPointId()
{
    return getUnit()->ToCreature()->getCurrentWaypointInfo().first;
}

uint32_t AIInterface::getWayPointsCount()
{
    if (hasWayPoints() && sWaypointMgr->getPath(getUnit()->ToCreature()->getWaypointPath()))
        return static_cast<uint32_t>(sWaypointMgr->getPath(getUnit()->ToCreature()->getWaypointPath())->nodes.size());
    else
        return 0;
}

void AIInterface::setWayPointToMove(uint32_t waypointId)
{
    auto _path = sWaypointMgr->getPath(getUnit()->ToCreature()->getWaypointPath());
    WaypointNode const &waypoint = _path->nodes[waypointId];

    MovementMgr::MoveSplineInit init(getUnit());
    init.MoveTo(waypoint.x, waypoint.y, waypoint.z);

    //! Accepts angles such as 0.00001 and -0.00001, 0 must be ignored, default value in waypoint table
    if (waypoint.orientation && waypoint.delay)
        init.SetFacing(waypoint.orientation);

    switch (waypoint.moveType)
    {
    case WAYPOINT_MOVE_TYPE_LAND:
        init.SetAnimation(ANIMATION_FLAG_GROUND);
        break;
    case WAYPOINT_MOVE_TYPE_TAKEOFF:
        init.SetAnimation(ANIMATION_FLAG_HOVER);
        break;
    case WAYPOINT_MOVE_TYPE_RUN:
        init.SetWalk(false);
        break;
    case WAYPOINT_MOVE_TYPE_WALK:
        init.SetWalk(true);
        break;
    default:
        break;
    }

    init.Launch();
}

bool AIInterface::activateShowWayPoints(Player* player, bool /*showBackwards*/)
{
    if (sWaypointMgr->getPath(getUnit()->ToCreature()->getWaypointPath()) == nullptr)
        return false;

    auto mWayPointMap = sWaypointMgr->getPath(getUnit()->ToCreature()->getWaypointPath());

    if (mShowWayPoints == true)
        return false;

    mShowWayPoints = true;

    for (auto &wayPoint : mWayPointMap->nodes)
    {
        Creature* targetCreature = static_cast<Creature*>(getUnit());

        Creature* wpCreature = new Creature((uint64_t)HIGHGUID_TYPE_WAYPOINT << 32 | wayPoint.id);
        wpCreature->CreateWayPoint(wayPoint.id, player->GetMapId(), wayPoint.x, wayPoint.y, wayPoint.z, 0);
        wpCreature->SetCreatureProperties(targetCreature->GetCreatureProperties());
        wpCreature->setEntry(1);
        wpCreature->setScale(0.5f);

        const uint32_t displayId = getUnit()->getNativeDisplayId();

        wpCreature->setDisplayId(displayId);

        wpCreature->setLevel(wayPoint.id);
        wpCreature->setNpcFlags(UNIT_NPC_FLAG_NONE);
        wpCreature->setFaction(player->getFactionTemplate());
        wpCreature->setMaxHealth(1);
        wpCreature->setHealth(1);

        ByteBuffer buf(3000);
        uint32_t count = wpCreature->buildCreateUpdateBlockForPlayer(&buf, player);
        player->getUpdateMgr().pushCreationData(&buf, count);

        wpCreature->setMoveRoot(true);

        delete wpCreature;
    }
    return true;
}

bool AIInterface::isShowWayPointsActive()
{
    return mShowWayPoints;
}

bool AIInterface::hideWayPoints(Player* player)
{
    auto mWayPointMap = sWaypointMgr->getPath(getUnit()->ToCreature()->getWaypointPath());

    if (mWayPointMap == nullptr)
        return false;

    if (mShowWayPoints != true)
        return false;

    mShowWayPoints = false;

    for (auto &wayPoint : mWayPointMap->nodes)
    {
        uint64_t guid = ((uint64_t)HIGHGUID_TYPE_WAYPOINT << 32) | wayPoint.id;
        WoWGuid wowguid(guid);
        player->getUpdateMgr().pushOutOfRangeGuid(wowguid);
    }
    return true;
}

void AIInterface::waypointStarted(uint32_t nodeId, uint32_t pathId)
{
    if (getUnit()->ToCreature() && getUnit()->ToCreature()->GetScript())
        getUnit()->ToCreature()->GetScript()->waypointStarted(nodeId, pathId);
}

void AIInterface::waypointReached(uint32_t nodeId, uint32_t pathId)
{
    if (getUnit()->ToCreature() && getUnit()->ToCreature()->GetScript())
        getUnit()->ToCreature()->GetScript()->waypointReached(nodeId, pathId);
}

void AIInterface::waypointPathEnded(uint32_t nodeId, uint32_t pathId)
{
    if (getUnit()->ToCreature() && getUnit()->ToCreature()->GetScript())
        getUnit()->ToCreature()->GetScript()->waypointPathEnded(nodeId, pathId);
}

bool AIInterface::canCreatePath(float x, float y, float z)
{
    //make sure current spline is updated
    MMAP::MMapManager* mmap = MMAP::MMapFactory::createOrGetMMapManager();
    dtNavMesh* nav = const_cast<dtNavMesh*>(mmap->GetNavMesh(m_Unit->GetMapId()));
    dtNavMeshQuery* nav_query = const_cast<dtNavMeshQuery*>(mmap->GetNavMeshQuery(m_Unit->GetMapId(), m_Unit->GetInstanceID(), MapPartitioning::currentQuerySlot()));
    //NavMeshData* nav = CollideInterface.GetNavMesh(m_Unit->GetMapId());

    if (nav == nullptr)
        return false;

    float start[VERTEX_SIZE] = { m_Unit->GetPositionY(), m_Unit->GetPositionZ(), m_Unit->GetPositionX() };
    float end[VERTEX_SIZE] = { y, z, x };
    float extents[VERTEX_SIZE] = { 3.0f, 5.0f, 3.0f };
    float closest_point[VERTEX_SIZE] = { 0.0f, 0.0f, 0.0f };

    dtQueryFilter filter;
    filter.setIncludeFlags(NAV_GROUND | NAV_WATER | NAV_MAGMA_SLIME);

    dtPolyRef startref, endref;

    if (dtStatusFailed(nav_query->findNearestPoly(start, extents, &filter, &startref, closest_point)))
        return false;

    if (dtStatusFailed(nav_query->findNearestPoly(end, extents, &filter, &endref, closest_point)))
        return false;

    if (startref == 0 || endref == 0)
        return false;

    dtPolyRef path[256];
    int pathcount;

    if (dtStatusFailed(nav_query->findPath(startref, endref, start, end, &filter, path, &pathcount, 256)))
        return false;

    if (pathcount == 0 || path[pathcount - 1] != endref)
        return false;

    float points[MAX_PATH_LENGTH * 3];
    uint32_t pointcount;
    bool usedoffmesh;

    if (dtStatusFailed(findSmoothPath(start, end, path, pathcount, points, &pointcount, usedoffmesh, MAX_PATH_LENGTH, nav, nav_query, filter)))
        return false;

    return true;
}

dtStatus AIInterface::findSmoothPath(const float* startPos, const float* endPos, const dtPolyRef* polyPath, const uint32_t polyPathSize, float* smoothPath, uint32_t* smoothPathSize, bool & usedOffmesh, const uint32_t maxSmoothPathSize, dtNavMesh* mesh, dtNavMeshQuery* query, dtQueryFilter & filter)
{
    *smoothPathSize = 0;
    uint32_t nsmoothPath = 0;
    usedOffmesh = false;

    dtPolyRef polys[MAX_PATH_LENGTH];
    memcpy(polys, polyPath, sizeof(dtPolyRef)*polyPathSize);
    uint32_t npolys = polyPathSize;

    float iterPos[VERTEX_SIZE], targetPos[VERTEX_SIZE];
    if (dtStatusFailed(query->closestPointOnPolyBoundary(polys[0], startPos, iterPos)))
        return DT_FAILURE | DT_OUT_OF_MEMORY;

    if (dtStatusFailed(query->closestPointOnPolyBoundary(polys[npolys - 1], endPos, targetPos)))
        return DT_FAILURE | DT_OUT_OF_MEMORY;

    dtVcopy(&smoothPath[nsmoothPath * VERTEX_SIZE], iterPos);
    nsmoothPath++;

    // Move towards target a small advancement at a time until target reached or
    // when ran out of memory to store the path.
    while (npolys && nsmoothPath < maxSmoothPathSize)
    {
        // Find location to steer towards.
        float steerPos[VERTEX_SIZE];
        unsigned char steerPosFlag;
        dtPolyRef steerPosRef = 0;

        if (!getSteerTarget(iterPos, targetPos, SMOOTH_PATH_SLOP, polys, npolys, steerPos, steerPosFlag, steerPosRef, query))
            break;

        bool endOfPath = (steerPosFlag & DT_STRAIGHTPATH_END) != 0;
        bool offMeshConnection = (steerPosFlag & DT_STRAIGHTPATH_OFFMESH_CONNECTION) != 0;

        // Find movement delta.
        float delta[VERTEX_SIZE];
        dtVsub(delta, steerPos, iterPos);
        float len = dtMathSqrtf(dtVdot(delta, delta));
        // If the steer target is end of path or off-mesh link, do not move past the location.
        if ((endOfPath || offMeshConnection) && len < SMOOTH_PATH_STEP_SIZE)
            len = 1.0f;
        else
            len = SMOOTH_PATH_STEP_SIZE / len;

        float moveTgt[VERTEX_SIZE];
        dtVmad(moveTgt, iterPos, delta, len);

        // Move
        float result[VERTEX_SIZE];
        const static uint32_t MAX_VISIT_POLY = 16;
        dtPolyRef visited[MAX_VISIT_POLY];

        uint32_t nvisited = 0;
        query->moveAlongSurface(polys[0], iterPos, moveTgt, &filter, result, visited, (int*)&nvisited, MAX_VISIT_POLY);
        npolys = fixupCorridor(polys, npolys, MAX_PATH_LENGTH, visited, nvisited);

        query->getPolyHeight(visited[nvisited - 1], result, &result[1]);
        dtVcopy(iterPos, result);

        // Handle end of path and off-mesh links when close enough.
        if (endOfPath && inRangeYZX(iterPos, steerPos, SMOOTH_PATH_SLOP, 2.0f))
        {
            // Reached end of path.
            dtVcopy(iterPos, targetPos);
            if (nsmoothPath < maxSmoothPathSize)
            {
                dtVcopy(&smoothPath[nsmoothPath * VERTEX_SIZE], iterPos);
                nsmoothPath++;
            }
            break;
        }
        else if (offMeshConnection && inRangeYZX(iterPos, steerPos, SMOOTH_PATH_SLOP, 2.0f))
        {
            // Reached off-mesh connection.
            usedOffmesh = true;

            // Advance the path up to and over the off-mesh connection.
            dtPolyRef prevRef = 0;
            dtPolyRef polyRef = polys[0];
            uint32_t npos = 0;
            while (npos < npolys && polyRef != steerPosRef)
            {
                prevRef = polyRef;
                polyRef = polys[npos];
                npos++;
            }

            for (uint32_t i = npos; i < npolys; ++i)
            {
                polys[i - npos] = polys[i];
            }

            npolys -= npos;

            // Handle the connection.
            float startPos2[VERTEX_SIZE], endPos2[VERTEX_SIZE];
            if (!dtStatusFailed(mesh->getOffMeshConnectionPolyEndPoints(prevRef, polyRef, startPos2, endPos2)))
            {
                if (nsmoothPath < maxSmoothPathSize)
                {
                    dtVcopy(&smoothPath[nsmoothPath * VERTEX_SIZE], startPos2);
                    nsmoothPath++;
                }
                // Move position at the other side of the off-mesh link.
                dtVcopy(iterPos, endPos2);
                query->getPolyHeight(polys[0], iterPos, &iterPos[1]);
            }
        }

        // Store results.
        if (nsmoothPath < maxSmoothPathSize)
        {
            dtVcopy(&smoothPath[nsmoothPath * VERTEX_SIZE], iterPos);
            nsmoothPath++;
        }
    }

    *smoothPathSize = nsmoothPath;

    // this is most likely loop
    return nsmoothPath < maxSmoothPathSize ? DT_SUCCESS : DT_FAILURE;
}

bool AIInterface::getSteerTarget(const float* startPos, const float* endPos, const float minTargetDist, const dtPolyRef* path, const uint32_t pathSize, float* steerPos, unsigned char & steerPosFlag, dtPolyRef & steerPosRef, dtNavMeshQuery* query)
{
    // Find steer target.
    static const int32_t MAX_STEER_POINTS = 3;
    float steerPath[MAX_STEER_POINTS * VERTEX_SIZE];
    unsigned char steerPathFlags[MAX_STEER_POINTS];
    dtPolyRef steerPathPolys[MAX_STEER_POINTS];
    uint32_t nsteerPath = 0;
    dtStatus dtResult = query->findStraightPath(startPos, endPos, path, static_cast<int32_t>(pathSize),
        steerPath, steerPathFlags, steerPathPolys, (int*)&nsteerPath, MAX_STEER_POINTS);
    if (!nsteerPath || dtStatusFailed(dtResult))
        return false;

    // Find vertex far enough to steer to.
    uint32_t ns = 0;
    while (ns < nsteerPath)
    {
        // Stop at Off-Mesh link or when point is further than slop away.
        if ((steerPathFlags[ns] & DT_STRAIGHTPATH_OFFMESH_CONNECTION) || !inRangeYZX(&steerPath[ns * VERTEX_SIZE], startPos, minTargetDist, 1000.0f))
        {
            break;
        }

        ns++;
    }
    // Failed to find good point to steer to.
    if (ns >= nsteerPath)
        return false;

    dtVcopy(steerPos, &steerPath[ns * VERTEX_SIZE]);
    steerPos[1] = startPos[1];  // keep Z value
    steerPosFlag = steerPathFlags[ns];
    steerPosRef = steerPathPolys[ns];

    return true;
}

uint32_t AIInterface::fixupCorridor(dtPolyRef* path, const uint32_t npath, const uint32_t maxPath, const dtPolyRef* visited, const uint32_t nvisited)
{
    int32_t furthestPath = -1;
    int32_t furthestVisited = -1;

    // Find furthest common polygon.
    for (auto i = static_cast<int32_t>(npath) - 1; i >= 0; --i)
    {
        bool found = false;
        for (auto j = static_cast<int32_t>(nvisited) - 1; j >= 0; --j)
        {
            if (path[i] == visited[j])
            {
                furthestPath = i;
                furthestVisited = j;
                found = true;
            }
        }

        if (found)
            break;
    }

    // If no intersection found just return current path.
    if (furthestPath == -1 || furthestVisited == -1)
        return npath;

    // Concatenate paths.

    // Adjust beginning of the buffer to include the visited.
    uint32_t req = nvisited - furthestVisited;
    uint32_t orig = uint32_t(furthestPath + 1) < npath ? furthestPath + 1 : npath;
    uint32_t size = npath - orig > 0 ? npath - orig : 0;
    if (req + size > maxPath)
        size = maxPath - req;

    if (size)
        memmove(path + req, path + orig, size * sizeof(dtPolyRef));

    // Store visited
    for (uint32_t i = 0; i < req; ++i)
    {
        path[i] = visited[(nvisited - 1) - i];
    }

    return req + size;
}

CreatureAISpells::CreatureAISpells(SpellInfo const* spellInfo, float castChance, uint32_t targetType, uint32_t duration, uint32_t cooldown, bool forceRemove, bool isTriggered) :
    mDurationTimer(std::make_unique<Util::SmallTimeTracker>(0)), mCooldownTimer(std::make_unique<Util::SmallTimeTracker>(0))
{
    mSpellInfo = spellInfo;
    mCastChance = castChance;
    mTargetType = targetType;
    mDuration = duration;

    mCooldown = cooldown;
    mForceRemoveAura = forceRemove;
    mIsTriggered = isTriggered;

    mMaxStackCount = 1;
    mCastCount = 0;
    mMaxCount = 0;

    scriptType = onAIUpdate;

    mMinPositionRangeToCast = 0.0f;
    mMaxPositionRangeToCast = 0.0f;

    mMinHpRangeToCast = 0;
    mMaxHpRangeToCast = 100;

    spell_type = STYPE_NULL;

    if (mSpellInfo != nullptr)
    {
        mMinPositionRangeToCast = mSpellInfo->getMinRange();
        mMaxPositionRangeToCast = mSpellInfo->getMaxRange();
    }

    mAttackStopTimer = 0;

    mCustomTargetCreature = nullptr;
}

void CreatureAISpells::setdurationTimer(uint32_t durationTimer)
{
    mDurationTimer->resetInterval(durationTimer);
}

void CreatureAISpells::setCooldownTimer(uint32_t cooldownTimer)
{
    mCooldownTimer->resetInterval(cooldownTimer);
}

void CreatureAISpells::addDBEmote(uint32_t textId)
{
    MySQLStructure::NpcScriptText const* npcScriptText = sMySQLStore.getNpcScriptText(textId);
    if (npcScriptText != nullptr)
        addEmote(npcScriptText->text, npcScriptText->type, npcScriptText->sound);
    else
        sLogger.debug("A script tried to add a spell emote with {}! Id is not available in table npc_script_text.", textId);
}

void CreatureAISpells::addEmote(std::string pText, uint8_t pType, uint32_t pSoundId)
{
    if (!pText.empty() || pSoundId)
        mAISpellEmote.emplace_back(AISpellEmotes(pText, pType, pSoundId));
}

void CreatureAISpells::sendRandomEmote(Unit* creatureAI)
{
    if (!mAISpellEmote.empty() && creatureAI != nullptr)
    {
        sLogger.debug("AISpellEmotes::sendRandomEmote() : called");

        uint32_t randomUInt = (mAISpellEmote.size() > 1) ? Util::getRandomUInt(static_cast<uint32_t>(mAISpellEmote.size() - 1)) : 0;
        creatureAI->sendChatMessage(mAISpellEmote[randomUInt].mType, LANG_UNIVERSAL, mAISpellEmote[randomUInt].mText);

        if (mAISpellEmote[randomUInt].mSoundId != 0)
            creatureAI->PlaySoundToSet(mAISpellEmote[randomUInt].mSoundId);
    }
}

void CreatureAISpells::setMaxStackCount(uint32_t stackCount)
{
    mMaxStackCount = stackCount;
}

uint32_t CreatureAISpells::getMaxStackCount() const
{
    return mMaxStackCount;
}

void CreatureAISpells::setMaxCastCount(uint32_t castCount)
{
    mMaxCount = castCount;
}

uint32_t CreatureAISpells::getMaxCastCount() const
{
    return mMaxCount;
}

uint32_t CreatureAISpells::getCastCount() const
{
    return mCastCount;
}

bool CreatureAISpells::isDistanceInRange(float targetDistance) const
{
    if (targetDistance >= mMinPositionRangeToCast && targetDistance <= mMaxPositionRangeToCast)
        return true;

    return false;
}

void CreatureAISpells::setMinMaxDistance(float minDistance, float maxDistance)
{
    mMinPositionRangeToCast = minDistance;
    mMaxPositionRangeToCast = maxDistance;
}

bool CreatureAISpells::isHpInPercentRange(float targetHp) const
{
    if (targetHp >= mMinHpRangeToCast && targetHp <= mMaxHpRangeToCast)
        return true;

    return false;
}

void CreatureAISpells::setMinMaxPercentHp(float minHp, float maxHp)
{
    mMinHpRangeToCast = minHp;
    mMaxHpRangeToCast = maxHp;
}

void CreatureAISpells::setAvailableForScriptPhase(std::vector<uint32_t> phaseVector)
{
    for (const auto& phase : phaseVector)
    {
        mPhaseList.push_back(phase);
    }
}

bool CreatureAISpells::isAvailableForScriptPhase(uint32_t scriptPhase)
{
    if (mPhaseList.empty())
        return true;

    for (const auto& availablePhase : mPhaseList)
    {
        if (availablePhase == scriptPhase)
            return true;
    }

    return false;
}

void CreatureAISpells::setAttackStopTimer(uint32_t attackStopTime)
{
    mAttackStopTimer = attackStopTime;
}

uint32_t CreatureAISpells::getAttackStopTimer()
{
    return mAttackStopTimer;
}

void CreatureAISpells::setAnnouncement(std::string announcement)
{
    mAnnouncement = announcement;
}

void CreatureAISpells::sendAnnouncement(Unit* pUnit)
{
    if (!mAnnouncement.empty() && pUnit != nullptr)
    {
        sLogger.debug("AISpellEmotes::sendAnnouncement() : called");

        pUnit->sendChatMessage(CHAT_MSG_RAID_BOSS_EMOTE, LANG_UNIVERSAL, mAnnouncement);
    }
}

void CreatureAISpells::setCustomTarget(Unit* targetCreature)
{
    mCustomTargetCreature = targetCreature;
}

Unit* CreatureAISpells::getCustomTarget()
{
    return mCustomTargetCreature;
}

void AIInterface::UpdateAISpells()
{
    if (mLastCastedSpell)
    {
        if (!mSpellWaitTimer->isTimePassed())
        {
            // spell has a min/max range
            if (!getUnit()->isCastingSpell() && (mLastCastedSpell->mMaxPositionRangeToCast > 0.0f || mLastCastedSpell->mMinPositionRangeToCast > 0.0f))
            {
                // the target of the last cast can be gone by now (logged out, deleted)
                if (mCurrentSpellTarget != nullptr && getUnit()->getWorldMapUnit(mCurrentSpellTarget.guid) != mCurrentSpellTarget.ptr)
                    mCurrentSpellTarget = nullptr;

                // if we have a current target and spell is not triggered
                if (mCurrentSpellTarget != nullptr && !mLastCastedSpell->mIsTriggered)
                {
                    // interrupt spell if we are not in  required range
                    const float targetDistance = getUnit()->GetPosition().distance2DSq({ mCurrentSpellTarget->GetPositionX(), mCurrentSpellTarget->GetPositionY() });
                    if (!mLastCastedSpell->isDistanceInRange(targetDistance))
                    {
                        sLogger.debugScript("Target outside of spell range ({})! Min: {} Max: {}, distance to Target: {}.", mLastCastedSpell->mSpellInfo->getId(), mLastCastedSpell->mMinPositionRangeToCast, mLastCastedSpell->mMaxPositionRangeToCast, targetDistance);
                        getUnit()->interruptSpell();
                        mLastCastedSpell = nullptr;
                        mCurrentSpellTarget = nullptr;
                    }
                }
            }
        }
        else
        {
            // spell gets not interupted after casttime(duration) so we can send the emote.
            mLastCastedSpell->sendRandomEmote(getUnit());

            // spell sucessfully castet increase cast Amount
            mLastCastedSpell->increaseCastCount();

            // override attack stop timer if needed
            if (mLastCastedSpell->getAttackStopTimer() != 0)
                getUnit()->setAttackTimer(MELEE, mLastCastedSpell->getAttackStopTimer());

            mLastCastedSpell = nullptr;
            mCurrentSpellTarget = nullptr;
        }
    }

    // cleanup exeeded spells
    for (const auto& AISpell : mCreatureAISpells)
    {
        if (AISpell != nullptr)
        {
            _cleanUpExpiredAISpell(AISpell.get());
        }
    }

    // cast one spell and check if spell is done (duration)
    if (mSpellWaitTimer->isTimePassed())
    {
        CreatureAISpells* usedSpell = nullptr;

        // Shuffle Around our Spells to randomize the cast
        if (mCreatureAISpells.size() > 1)
        {
            Util::randomShuffleVector(mCreatureAISpells);
        }

        for (const auto& AISpell : mCreatureAISpells)
        {
            if (AISpell != nullptr)
            {
                // not on AIUpdate skip
                if (AISpell->scriptType != onAIUpdate)
                    continue;

                // spell was casted before, check if the wait time is done
                if (!AISpell->mCooldownTimer->isTimePassed())
                    continue;

                // check if creature has Mana/Power required to cast
                if(AISpell->mSpellInfo->getPowerType() == POWER_TYPE_MANA)
                {
                    if (AISpell->mSpellInfo->getManaCost() > m_Unit->getPower(POWER_TYPE_MANA))
                        continue;
                }

                if (AISpell->mSpellInfo->getPowerType() == POWER_TYPE_FOCUS)
                {
                    if (AISpell->mSpellInfo->getManaCost() > m_Unit->getPower(POWER_TYPE_FOCUS))
                        continue;
                }

                // is bound to a specific phase (all greater than 0) if creature has a scripted AI then use its phase
                if (getUnit()->ToCreature()->GetScript())
                {
                    if (!AISpell->isAvailableForScriptPhase(getUnit()->ToCreature()->GetScript()->getScriptPhase()))
                        continue;
                }
                else
                {
                    if (!AISpell->isAvailableForScriptPhase(internalPhase))
                        continue;
                }

                // max Spell cast amount
                if (AISpell->getMaxCastCount() && AISpell->getMaxCastCount() <= AISpell->getCastCount())
                    continue;

                // aura stacking
                if (getUnit()->getAuraCountForId(AISpell->mSpellInfo->getId()) >= AISpell->getMaxStackCount())
                    continue;

                // hp range
                if (!AISpell->isHpInPercentRange(getUnit()->getHealthPct()) && AISpell->mTargetType != TARGET_RANDOM_FRIEND)
                    continue;

                // Check if spell requires current target
                if (getCurrentTarget() == nullptr && (AISpell->mTargetType == TARGET_ATTACKING || AISpell->mTargetType == TARGET_DESTINATION))
                    continue;

                // no random chance (cast in script)
                if (AISpell->mCastChance == 0.0f)
                    continue;

                // do not cast any spell while stunned/feared/silenced/charmed/confused
                if (getUnit()->hasUnitStateFlag(UNIT_STATE_STUNNED | UNIT_STATE_FLEEING | UNIT_STATE_IN_FLIGHT | UNIT_STATE_CHARMED | UNIT_STATE_CONFUSED))
                    break;

                // random chance for shuffeld array should do the job
                if (Util::checkChance(AISpell->mCastChance))
                {
                    usedSpell = AISpell.get();
                    break;
                }
                else
                {
                    // When we dont had a canche to cast then add the default 1.5sec cooldown for the next cycle
                    AISpell->setCooldownTimer(1500);
                    continue;
                }
            }
        }

        if (usedSpell != nullptr)
        {
            Unit* target = getCurrentTarget();
            switch (usedSpell->mTargetType)
            {
                case TARGET_SELF:
                case TARGET_VARIOUS:
                {
                    getUnit()->castSpell(getUnit(), usedSpell->mSpellInfo, usedSpell->mIsTriggered);
                    mLastCastedSpell = usedSpell;
                } break;
                case TARGET_ATTACKING:
                {
                    getUnit()->castSpell(target, usedSpell->mSpellInfo, usedSpell->mIsTriggered);
                    mCurrentSpellTarget = target;
                    mLastCastedSpell = usedSpell;
                } break;
                case TARGET_DESTINATION:
                {
                    getUnit()->castSpellLoc(target->GetPosition(), usedSpell->mSpellInfo, usedSpell->mIsTriggered);
                    mCurrentSpellTarget = target;
                    mLastCastedSpell = usedSpell;
                } break;
                case TARGET_SOURCE:
                {
                    getUnit()->castSpellLoc(getUnit()->GetPosition(), usedSpell->mSpellInfo, usedSpell->mIsTriggered);
                    mLastCastedSpell = usedSpell;
                } break;
                case TARGET_RANDOM_FRIEND:
                case TARGET_RANDOM_SINGLE:
                case TARGET_RANDOM_DESTINATION:
                {
                    castSpellOnRandomTarget(usedSpell);
                    mLastCastedSpell = usedSpell;
                } break;
                // TODO: missing TARGET_CLOSEST and TARGET_FURTHEST
                case TARGET_CUSTOM:
                {
                    // nos custom target set, no spell cast.
                    if (usedSpell->getCustomTarget() != nullptr)
                    {
                        mCurrentSpellTarget = usedSpell->getCustomTarget();
                        mLastCastedSpell = usedSpell;
                        getUnit()->castSpell(mCurrentSpellTarget, usedSpell->mSpellInfo, usedSpell->mIsTriggered);
                    }
                } break;
                case TARGET_FUNCTION:
                {
                    if (usedSpell->getTargetFunction() != nullptr)
                    {
                        mCurrentSpellTarget = usedSpell->getTargetFunction();

                        if (mCurrentSpellTarget)
                        {
                            mLastCastedSpell = usedSpell;
                            getUnit()->castSpell(mCurrentSpellTarget, usedSpell->mSpellInfo, usedSpell->mIsTriggered);
                        }
                    }
                }
                default:
                    break;
            }

            // send announcements on casttime beginn
            usedSpell->sendAnnouncement(getUnit());

            // reset cast wait timer
            const auto spellCastTime = getCastTime(sSpellCastTimesStore.lookupEntry(usedSpell->mSpellInfo->getCastingTimeIndex()));
            mSpellWaitTimer->resetInterval(std::max(AISPELL_GLOBAL_COOLDOWN, spellCastTime));

            // reset spell timers to cleanup exceeded spells
            usedSpell->mDurationTimer->resetInterval(usedSpell->mDuration);
            usedSpell->mCooldownTimer->resetInterval(usedSpell->mCooldown);
        }
    }
}

Unit* AIInterface::getBestPlayerTarget(TargetFilter pTargetFilter, float pMinRange, float pMaxRange)
{
    // Build the potential target list directly from the player spatial bucket.
    UnitArray TargetArray;
    const float legacySearchRange = static_cast<float>(std::max<int>(1, static_cast<int>(worldConfig.server.mapCellNumber))) * visibility::Cell::Size;
    const float searchRange = ((pTargetFilter & TargetFilter_InRangeOnly) && pMaxRange > 0.0f) ? pMaxRange : legacySearchRange;

    getUnit()->getWorldMap()->getSpatialIndex().forEachObjectInRangeReadOnly<Player>(getUnit()->GetPosition(), searchRange, [&](Player* player)
    {
        if (player != nullptr && isValidUnitTarget(player, pTargetFilter, pMinRange, pMaxRange))
            TargetArray.push_back(player);
    });

    return getBestTargetInArray(TargetArray, pTargetFilter);
}

Unit* AIInterface::getBestUnitTarget(TargetFilter pTargetFilter, float pMinRange, float pMaxRange)
{
    // Build the potential target list directly from unit spatial buckets.
    UnitArray TargetArray;
    const float legacySearchRange = static_cast<float>(std::max<int>(1, static_cast<int>(worldConfig.server.mapCellNumber))) * visibility::Cell::Size;
    const float searchRange = ((pTargetFilter & TargetFilter_InRangeOnly) && pMaxRange > 0.0f) ? pMaxRange : legacySearchRange;

    getUnit()->getWorldMap()->getSpatialIndex().forEachUnitInRangeReadOnly(getUnit()->GetPosition(), searchRange, [&](Unit* candidate)
    {
        if (candidate == nullptr || candidate == getUnit())
            return;

        if (!(pTargetFilter & TargetFilter_Friendly) && !getUnit()->isHostileTo(candidate))
            return;

        if (isValidUnitTarget(candidate, pTargetFilter, pMinRange, pMaxRange))
            TargetArray.push_back(candidate);
    });

    if ((pTargetFilter & TargetFilter_Friendly) && isValidUnitTarget(getUnit(), pTargetFilter))
        TargetArray.push_back(getUnit());    //add self as possible friendly target

    return getBestTargetInArray(TargetArray, pTargetFilter);
}

Unit* AIInterface::getBestTargetInArray(UnitArray & pTargetArray, TargetFilter pTargetFilter)
{
    //only one possible target, return it
    if (pTargetArray.size() == 1)
        return pTargetArray[0];

    //closest unit if requested
    if (pTargetFilter & TargetFilter_Closest)
        return getNearestTargetInArray(pTargetArray);

    //second most hated if requested
    if (pTargetFilter & TargetFilter_SecondMostHated)
        return getSecondMostHatedTargetInArray(pTargetArray);

    //random unit in array
    return (pTargetArray.size() > 1) ? pTargetArray[Util::getRandomUInt((uint32_t)pTargetArray.size() - 1)] : nullptr;
}

Unit* AIInterface::getNearestTargetInArray(UnitArray& pTargetArray)
{
    Unit* NearestUnit = nullptr;

    float Distance, NearestDistance = 99999;
    for (const auto& UnitIter : pTargetArray)
    {
        if (UnitIter != nullptr)
        {
            Distance = getUnit()->CalcDistance(static_cast<Unit*>(UnitIter));
            if (Distance < NearestDistance)
            {
                NearestDistance = Distance;
                NearestUnit = UnitIter;
            }
        }
    }

    return NearestUnit;
}

Unit* AIInterface::getSecondMostHatedTargetInArray(UnitArray & pTargetArray)
{
    Unit* MostHatedUnit = nullptr;
    Unit* TargetUnit = nullptr;
    Unit* CurrentTarget = static_cast<Unit*>(getCurrentTarget());
    uint32_t Threat = 0;
    uint32_t HighestThreat = 0;

    for (const auto& UnitIter : pTargetArray)
    {
        if (UnitIter != nullptr)
        {
            TargetUnit = static_cast<Unit*>(UnitIter);
            if (TargetUnit != CurrentTarget)
            {
                Threat = static_cast<uint32_t>(getUnit()->getThreatManager().getThreat(TargetUnit));
                if (Threat > HighestThreat)
                {
                    MostHatedUnit = TargetUnit;
                    HighestThreat = Threat;
                }
            }
        }
    }

    return MostHatedUnit;
}

bool AIInterface::isValidUnitTarget(Object* pObject, TargetFilter pFilter, float pMinRange, float pMaxRange)
{
    if (!pObject->isCreatureOrPlayer())
        return false;

    if (pObject->GetInstanceID() != getUnit()->GetInstanceID())
        return false;

    Unit* UnitTarget = static_cast<Unit*>(pObject);
    //Skip dead (if required), feign death or invisible targets
    if (pFilter & TargetFilter_Corpse)
    {
        if (UnitTarget->isAlive() || !UnitTarget->isCreature() || static_cast<Creature*>(UnitTarget)->GetCreatureProperties()->Rank == ELITE_WORLDBOSS)
            return false;
    }
    else if (!UnitTarget->isAlive())
        return false;

    if (UnitTarget->isPlayer() && static_cast<Player*>(UnitTarget)->m_isGmInvisible)
        return false;

    if (UnitTarget->hasUnitFlags(UNIT_FLAG_FEIGN_DEATH))
        return false;

    // if we apply target filtering
    if (pFilter != TargetFilter_None)
    {
        // units not on threat list
        if ((pFilter & TargetFilter_Aggroed) && getUnit()->getThreatManager().getThreat(UnitTarget) == 0)
            return false;

        // current attacking target if requested
        if ((pFilter & TargetFilter_NotCurrent) && UnitTarget == getCurrentTarget())
            return false;

        // only wounded targets if requested
        if ((pFilter & TargetFilter_Wounded) && UnitTarget->getHealthPct() >= 99)
            return false;

        // targets not in melee range if requested
        if ((pFilter & TargetFilter_InMeleeRange) && !getUnit()->isWithinMeleeRange(UnitTarget))
            return false;

        // targets not in strict range if requested
        if ((pFilter & TargetFilter_InRangeOnly) && (pMinRange > 0 || pMaxRange > 0))
        {
            float Range = getUnit()->CalcDistance(UnitTarget);
            if (pMinRange > 0 && Range < pMinRange)
                return false;

            if (pMaxRange > 0 && Range > pMaxRange)
                return false;
        }

        // targets not in Line Of Sight if requested
        if ((~pFilter & TargetFilter_IgnoreLineOfSight) && !getUnit()->IsWithinLOSInMap(UnitTarget))
            return false;

        // hostile/friendly
        if ((~pFilter & TargetFilter_Corpse) && (pFilter & TargetFilter_Friendly))
        {
            if (!UnitTarget->getCombatHandler().isInCombat())
                return false; // not-in-combat targets if friendly

            if (getUnit()->isHostileTo(UnitTarget) || getUnit()->getThreatManager().getThreat(UnitTarget) > 0)
                return false;
        }

        if ((pFilter & TargetFilter_Current) && UnitTarget != getCurrentTarget())
            return false;
    }

    return true;
}

void AIInterface::sendStoredText(definedEmoteVector& store, Unit* target)
{
    float randomChance = Util::getRandomFloat(100.0f);

    // Shuffle Around our textIds to randomize it
    if (!store.empty())
    {
        if (store.size() > 1)
            Util::randomShuffleVector(store);

        for (const auto& mEmotes : store)
        {
            if (mEmotes->phase && mEmotes->phase != internalPhase)
                continue;

            if (mEmotes->healthPrecent && static_cast<float>(getUnit()->getHealthPct()) > mEmotes->healthPrecent)
                continue;

            if (mEmotes->maxCount && mEmotes->count == mEmotes->maxCount)
                continue;

            if (randomChance < mEmotes->canche)
            {
                MySQLStructure::NpcScriptText const* npcScriptText = sMySQLStore.getNpcScriptText(mEmotes->textId);
                if (npcScriptText != nullptr)
                {
                    getUnit()->sendChatMessage(npcScriptText->type, LANG_UNIVERSAL, npcScriptText->text, target, 0);

                    if (npcScriptText->sound != 0)
                        getUnit()->PlaySoundToSet(npcScriptText->sound);
                }

                ++mEmotes->count;

                break;
            }
        }
    }
}