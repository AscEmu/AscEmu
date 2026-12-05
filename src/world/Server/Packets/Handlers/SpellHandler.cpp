/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Logging/Logger.hpp"
#include "Management/Battleground/Battleground.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Spell/SpellMgr.hpp"
#include "Spell/SpellAura.hpp"
#include "Objects/Units/Creatures/Pet.h"
#include "Objects/Units/Creatures/Summons/Summon.hpp"
#include "Objects/Units/Creatures/AIInterface.h"
#include "Objects/Units/Creatures/Summons/SummonHandler.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Server/WorldSession.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/PacketBroadcast.hpp"
#include "Server/Packets/CmsgCastSpell.h"
#include "Server/Packets/CmsgPetCastSpell.h"
#include "Server/Packets/CmsgSpellClick.h"
#include "Server/Packets/CmsgRequestCategoryCooldowns.h"
#include "Server/Packets/SmsgSpellPrepare.h"
#include "Server/Packets/SmsgSetProjectilePosition.h"
#include "Spell/Spell.hpp"
#include "Spell/SpellInfo.hpp"
#include "Storage/WDB/WDBStores.hpp"
#include "Storage/WDB/WDBStructures.hpp"

using namespace AscEmu::Packets;

void WorldSession::handleSpellClick(WorldPacket& recvPacket)
{
    if (!_player->isAlive())
        return;

    CmsgSpellClick srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    Unit* unitTarget = _player->getWorldMapUnit(srlPacket.guid.getRawGuid());
    if (!unitTarget || !unitTarget->IsInWorld() || !unitTarget->isCreature())
        return;

    if (!_player->isInRange(unitTarget, MAX_INTERACTION_RANGE))
        return;

    if (srlPacket.tryAutoDismount && _player->isMounted())
        _player->dismount();

    unitTarget->handleSpellClick(_player);

    // TODO: move this Lightwell 'script' to SpellScript or CreatureScript...
    // For future reference; seems like the Lightwell npc should actually cast spell 60123 on click
    // and this 60123 spell has Script Effect, where should be determined which rank of the Lightwell Renew needs to be casted (switch (GetCaster()->getCreatedBySpellId())...)

    // Commented this out for now, it's not even working -Appled
    /*const uint32_t lightWellCharges = 59907;
    if (creatureTarget->removeAllAurasById(lightWellCharges))
    {
        uint32_t lightWellRenew[] =
        {
            7001,
            27873,
            27874,
            28276,
            48084,
            48085,
            0
        };

        if (!_player->hasAurasWithId(lightWellRenew))
        {
            if (SpellClickSpell const* clickSpell = sMySQLStore.getSpellClickSpell(creatureTarget->getEntry()))
            {
                creatureTarget->castSpell(_player, clickSpell->SpellID, true);
            }
            else
            {
                sChatHandler.BlueSystemMessage(this, "NPC Id %u (%s) has no spellclick spell associated with it.", creatureTarget->GetCreatureProperties()->Id, creatureTarget->GetCreatureProperties()->Name.c_str());
                sLogger.failure("Spellclick packet received for creature {} but there is no spell associated with it.", creatureTarget->getEntry());
                return;
            }

            if (!creatureTarget->hasAurasWithId(lightWellCharges))
            {
                creatureTarget->Despawn(0, 0);
            }
            return;
        }
    }*/
}

const SpellInfo* WorldSession::getSpellInfo(uint32_t _spellId) const
{
    const auto spellInfo = sSpellMgr.getSpellInfo(_spellId);
    if (spellInfo == nullptr)
    {
        sLogger.failure("Unknown spell id {} in handleCastSpellOpcode().", _spellId);
        return nullptr;
    }

    // Check does player have the spell
    if (!_player->hasSpell(_spellId))
    {
        sCheatLog.writefromsession(_player->getSession(), "WORLD: Player {} tried to cast spell {} but player does not have it.", _player->getGuidLow(), _spellId);
        sLogger.info("WORLD: Player {} tried to cast spell {} but player does not have it.", _player->getGuidLow(), _spellId);
        return nullptr;
    }

    // Check is player trying to cast a passive spell
    if (spellInfo->isPassive())
    {
        sCheatLog.writefromsession(_player->getSession(), "WORLD: Player {} tried to cast passive spell {}, ignored.", _player->getGuidLow(), _spellId);
        sLogger.info("WORLD: Player {} tried to cast passive spell {}, ignored.", _player->getGuidLow(), _spellId);
        return nullptr;
    }

    // Check are we already casting this autorepeat spell
    if (spellInfo->isRangedAutoRepeat() && _player->getCurrentSpell(CURRENT_AUTOREPEAT_SPELL) != nullptr
       && spellInfo == _player->getCurrentSpell(CURRENT_AUTOREPEAT_SPELL)->getSpellInfo())
    {
        return nullptr;
    }

    // TODO: move this check to new Spell::prepare() and clean it
    if (_player->isCastingSpell(true, true, spellInfo->getId() == 75))
    {
        _player->sendCastFailedPacket(_spellId, SPELL_FAILED_SPELL_IN_PROGRESS, 0, 0);
        return nullptr;
    }

    return spellInfo;
}

void WorldSession::handleCastSpellOpcode(WorldPacket& recvPacket)
{
    CmsgCastSpell srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    // 7.x and later: the client waits for the cast id of the server before it accepts start, go or failure of its cast
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Legion))
    {
        SmsgSpellPrepare spellPrepare(srlPacket.clientCastGuid, _player->getGuid(), srlPacket.spellId);
        sendManagedPacket(spellPrepare);
    }

    const auto spellInfo = getSpellInfo(srlPacket.spellId);
    if (spellInfo == nullptr)
        return;

    if (srlPacket.targets.getTargetMask() == TARGET_SELF)
        srlPacket.targets.setUnitTarget(_player->getGuid());

    Spell* spell = sSpellMgr.newSpell(_player, spellInfo, false, nullptr);
    spell->extra_cast_number = srlPacket.castCount;

    // sent from 4.x on, 0 before
    spell->m_glyphslot = srlPacket.glyphSlot;

    // Some spell cast packets include more data
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        // A location the request did not carry defaults to the caster for the missile math below. The
        // 6.x and later clients play the impact at a destination they are sent, so the defaults stay out
        // of the target flags there and the cast packets name only the targets of the request.
        uint32_t const requestedTargetMask = srlPacket.targets.getTargetMask();
        if (!srlPacket.hasSrcLocation)
        {
            if (_player->getTransGuid())
                srlPacket.targets.setSource({_player->GetTransOffsetX(), _player->GetTransOffsetY(), _player->GetTransOffsetZ()});
            else
                srlPacket.targets.setSource(_player->GetPosition());
        }

        if (!srlPacket.hasDestLocation)
        {
            if (_player->getTransGuid())
                srlPacket.targets.setDestination({_player->GetTransOffsetX(), _player->GetTransOffsetY(), _player->GetTransOffsetZ()});
            else
                srlPacket.targets.setDestination(_player->GetPosition());
        }

        if (getClientProtocol().expansion >= WoW::Expansion::_WoD)
            srlPacket.targets.setTargetMask(requestedTargetMask);

        if (srlPacket.hasDestLocation)
        {
            LocationVector const spellDestination = srlPacket.targets.getDestination();
            LocationVector const spellSource = srlPacket.targets.getSource();
            float const deltaX = spellDestination.x - spellSource.x; // Calculate change of x position
            float const deltaY = spellDestination.y - spellSource.y; // Calculate change of y position

            uint32_t travelTime = 0;
            if ((srlPacket.projectilePitch != AscEmu::Math::QuarterPiF) && (srlPacket.projectilePitch != -AscEmu::Math::QuarterPiF)) // No division by zero
            {
                // Calculate projectile's travel time by using Pythagorean theorem to get distance from delta X and delta Y, and divide that with the projectile's velocity
                travelTime = static_cast<uint32_t>((sqrtf(deltaX * deltaX + deltaY * deltaY) / (cosf(srlPacket.projectilePitch) * srlPacket.projectileSpeed)) * 1000);
            }

            spell->m_missilePitch = srlPacket.projectilePitch;
            spell->m_missileTravelTime = travelTime;
        }
        else if (spellInfo->getSpeed() > 0.0f)
        {
            // Client didn't send explicit ground-target coordinates (plain "cast on selected unit").
            // Real Mop protocol still computes the missile travel time server-side from caster-to-target
            // distance in this case - without it the client never animates the missile flying to the target.
            const auto unitTarget = _player->getWorldMapUnit(srlPacket.targets.getUnitTargetGuid());
            if (unitTarget != nullptr && unitTarget != _player)
            {
                float dist = sqrtf(_player->getDistanceSq(unitTarget));
                if (dist < 5.0f)
                    dist = 5.0f;

                spell->m_missileTravelTime = static_cast<uint32_t>((dist / spellInfo->getSpeed()) * 1000);
            }
        }
    }
    else if (srlPacket.hasAdditionalData)
    {
        LocationVector const spellDestination = srlPacket.targets.getDestination();
        LocationVector const spellSource = srlPacket.targets.getSource();
        float const deltaX = spellDestination.x - spellSource.x; // Calculate change of x position
        float const deltaY = spellDestination.y - spellSource.y; // Calculate change of y position

        uint32_t travelTime = 0;
        if ((srlPacket.projectilePitch != AscEmu::Math::QuarterPiF) && (srlPacket.projectilePitch != -AscEmu::Math::QuarterPiF)) // No division by zero
        {
            // Calculate projectile's travel time by using Pythagorean theorem to get distance from delta X and delta Y, and divide that with the projectile's velocity
            travelTime = static_cast<uint32_t>((sqrtf(deltaX * deltaX + deltaY * deltaY) / (cosf(srlPacket.projectilePitch) * srlPacket.projectileSpeed)) * 1000);
        }

        if (srlPacket.hasMovementData)
        {

            recvPacket.setOpcode(recvPacket.read<uint16_t>()); // MSG_MOVE_STOP
            handleMovementOpcodes(recvPacket);
        }

        spell->m_missilePitch = srlPacket.projectilePitch;
        spell->m_missileTravelTime = travelTime;
    }

    spell->prepare(&srlPacket.targets);
}

void WorldSession::handleCancelCastOpcode(WorldPacket& recvPacket)
{
    uint32_t spellId = 0;
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Legion))
    {
        // cast guid, spell
        WoWGuid128 castGuid;
        recvPacket >> castGuid >> spellId;
    }
    else if (WoW::isServerExpansion(WoW::Expansion::_WoD))
    {
        // spell, cast count
        recvPacket >> spellId;
        recvPacket.readSkip<uint8_t>();
    }
    else if (WoW::isServerExpansion(WoW::Expansion::_Mop))
    {
        uint8_t counter = 0;

        bool hasCounter = !recvPacket.readBit();
        bool hasSpellId = !recvPacket.readBit();

        recvPacket.flushBits();

        if (hasSpellId)
            recvPacket >> spellId;

        if (hasCounter)
            recvPacket >> counter;
    }
    else
    {
        // 3.x and 4.x: a counter that increments with every cancel, unused
        if (WoW::isServerExpansionAtLeast(WoW::Expansion::_WotLK))
            recvPacket.readSkip<uint8_t>();
        recvPacket >> spellId;
    }

    if (_player->isCastingSpell())
    {
        _player->interruptSpell(spellId, false);
    }
}

void WorldSession::handleCancelAuraOpcode(WorldPacket& recvPacket)
{
    uint32_t spellId;
    recvPacket >> spellId;

    const auto spellInfo = sSpellMgr.getSpellInfo(spellId);
    if (spellInfo == nullptr)
        return;

    if (spellInfo->getAttributes() & ATTRIBUTES_CANT_CANCEL)
        return;

    // You can't cancel a passive aura
    if (spellInfo->isPassive())
        return;

    // You can't cancel an aura which is from a channeled spell, unless you are currently channeling it
    if (spellInfo->isChanneled())
    {
        if (_player->getCurrentSpell(CURRENT_CHANNELED_SPELL) != nullptr)
        {
            if (_player->getCurrentSpell(CURRENT_CHANNELED_SPELL)->getSpellInfo()->getId() == spellId)
                _player->interruptSpellWithSpellType(CURRENT_CHANNELED_SPELL);
        }

        return;
    }

    Aura* spellAura = _player->getAuraWithId(spellId);
    if (spellAura == nullptr)
        return;

    // You can't cancel negative auras
    if (spellAura->isNegative())
        return;

    spellAura->removeAura();
}

void WorldSession::handleCancelChannellingOpcode(WorldPacket& recvPacket)
{
    recvPacket.readSkip<uint32_t>(); // Spell Id, unused

    _player->interruptSpellWithSpellType(CURRENT_CHANNELED_SPELL);
}

void WorldSession::handleCancelAutoRepeatSpellOpcode(WorldPacket& /*recvPacket*/)
{
    _player->interruptSpellWithSpellType(CURRENT_AUTOREPEAT_SPELL);
}

void WorldSession::handlePetCastSpell(WorldPacket& recvPacket)
{
    CmsgPetCastSpell srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    const auto spellInfo = sSpellMgr.getSpellInfo(srlPacket.spellId);
    if (spellInfo == nullptr)
        return;

    if (_player->getPet() == nullptr && _player->getCharmGuid() == 0)
    {
        sLogger.failure("Received opcode but player {} has no pet.", _player->getGuidLow());
        return;
    }

    Unit* petUnit = _player->getWorldMapUnit(srlPacket.petGuid);
    if (petUnit == nullptr)
    {
        sLogger.failure("Pet entity cannot be found for player {}.", _player->getGuidLow());
        return;
    }

    if (spellInfo->isPassive())
        return;

    // If pet is summoned by player
    if (_player->getPet() == petUnit)
    {
        // Check does the pet have the spell
        if (!dynamic_cast<Pet*>(petUnit)->hasSpell(srlPacket.spellId))
            return;
    }
    // If pet is charmed or possessed by player
    else if (_player->getCharmGuid() == srlPacket.petGuid)
    {
        bool found = false;
        for (const auto& aiSpell : petUnit->getAIInterface()->m_spells)
        {
            if (aiSpell->spell->getId() == srlPacket.spellId)
            {
                found = true;
                break;
            }
        }

        if (!found && petUnit->isCreature())
        {
            Creature* petCreature = dynamic_cast<Creature*>(petUnit);
            if (petCreature->GetCreatureProperties()->spelldataid != 0)
            {
                if (const auto creatureSpellData = sCreatureSpellDataStore.lookupEntry(petCreature->GetCreatureProperties()->spelldataid))
                {
                    for (uint8_t i = 0; i < 3; ++i)
                    {
                        if (creatureSpellData->spells[i] == srlPacket.spellId)
                        {
                            found = true;
                            break;
                        }
                    }
                }
            }

            if (!found)
            {
                for (uint8_t i = 0; i < 4; ++i)
                {
                    if (petCreature->GetCreatureProperties()->AISpells[i] == srlPacket.spellId)
                    {
                        found = true;
                        break;
                    }
                }
            }
        }

        if (!found)
            return;
    }
    else
    {
        sLogger.failure("Pet doesn't belong to player {}", _player->getGuidLow());
        return;
    }

    if (srlPacket.targets.getTargetMask() == TARGET_SELF)
        srlPacket.targets.setUnitTarget(srlPacket.petGuid);

    Spell* spell = sSpellMgr.newSpell(petUnit, spellInfo, false, nullptr);
    spell->extra_cast_number = srlPacket.castCount;

    // Some spell cast packets include more data
    if (srlPacket.hasAdditionalData)
    {
        LocationVector const spellDestination = srlPacket.targets.getDestination();
        LocationVector const spellSource = srlPacket.targets.getSource();
        float const deltaX = spellDestination.x - spellSource.x; // Calculate change of x position
        float const deltaY = spellDestination.y - spellSource.y; // Calculate change of y position

        uint32_t travelTime = 0;
        if ((srlPacket.projectilePitch != AscEmu::Math::QuarterPiF) && (srlPacket.projectilePitch != -AscEmu::Math::QuarterPiF)) // No division by zero
        {
            // Calculate projectile's travel time by using Pythagorean theorem to get distance from delta X and delta Y, and divide that with the projectile's velocity
            travelTime = static_cast<uint32_t>((sqrtf(deltaX * deltaX + deltaY * deltaY) / (cosf(srlPacket.projectilePitch) * srlPacket.projectileSpeed)) * 1000);
        }

        if (srlPacket.hasMovementData)
        {
            recvPacket.setOpcode(recvPacket.read<uint16_t>()); // MSG_MOVE_STOP
            handleMovementOpcodes(recvPacket);
        }

        spell->m_missilePitch = srlPacket.projectilePitch;
        spell->m_missileTravelTime = travelTime;
    }

    spell->prepare(&srlPacket.targets);
}

void WorldSession::handleCancelTotem(WorldPacket& recvPacket)
{
    uint8_t totemSlot;
    recvPacket >> totemSlot;

    // Clientside slot is zero indexed
    totemSlot += 1;
    if (totemSlot >= MAX_SUMMON_SLOT)
    {
        sLogger.failure("Player {} tried to cancel totem from out of range slot {}, ignored.", _player->getGuidLow(), totemSlot);
        return;
    }

    const auto summon = _player->getSummonInterface()->getSummonInSlot(static_cast<SummonSlot>(totemSlot));
    if (summon != nullptr)
        summon->unSummon();
}

void WorldSession::handleUpdateProjectilePosition(WorldPacket& recvPacket)
{
    uint64_t casterGuid;
    uint32_t spellId;
    uint8_t castCount;
    float x, y, z; // Projectile hit location

    recvPacket >> casterGuid >> spellId >> castCount >> x >> y >> z;

    Unit* caster = _player->getWorldMapUnit(casterGuid);
    if (caster == nullptr)
        return;

    Spell* curSpell = _player->findCurrentCastedSpellBySpellId(spellId);
    if (curSpell == nullptr || !curSpell->m_targets.hasDestination())
        return;

    // Relocate spell
    curSpell->m_targets.setDestination(LocationVector(x, y, z));

    SmsgSetProjectilePosition managedPacket(casterGuid, castCount, x, y, z);
    PacketBroadcast::sendToSet(*caster, managedPacket, true);
}

void WorldSession::handleRequestCategoryCooldownsOpcode(WorldPacket& recvPacket)
{
    CmsgRequestCategoryCooldowns srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    _player->sendSpellCategoryCooldowns();
}
