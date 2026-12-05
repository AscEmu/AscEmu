/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Logging/Logger.hpp"
#include "Management/BattlePets/BattlePetCollection.hpp"
#include "Management/BattlePets/BattlePetMgr.hpp"
#include "Management/ItemInterface.h"
#include "Objects/Item.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Server/Packets/CmsgBattlePetGuid.h"
#include "Server/Packets/CmsgBattlePetModifyName.h"
#include "Server/Packets/CmsgBattlePetQueryName.h"
#include "Server/Packets/CmsgBattlePetSetBattleSlot.h"
#include "Server/Packets/CmsgBattlePetSetFlags.h"
#include "Server/Packets/CmsgUseCritterItem.h"
#include "Server/Packets/SmsgBattlePetError.h"
#include "Server/Packets/SmsgBattlePetJournalLockAcquired.h"
#include "Server/Packets/SmsgQueryBattlePetNameResponse.h"
#include "Server/WorldSession.h"
#include "Storage/WDB/WDBStructures.hpp"
#include "Version/VersionRegistry.hpp"

using namespace AscEmu::Packets;

void WorldSession::handleBattlePetRequestJournal(WorldPacket& /*recvPacket*/)
{
    m_battlePets->sendJournal();
}

void WorldSession::handleBattlePetRequestJournalLock(WorldPacket& /*recvPacket*/)
{
    // one session per account, the lock is always ours
    SmsgBattlePetJournalLockAcquired lockAcquired;
    sendManagedPacket(lockAcquired);
}

void WorldSession::handleBattlePetDeletePet(WorldPacket& recvPacket)
{
    CmsgBattlePetGuid srlPacket(CMSG_BATTLE_PET_DELETE_PET);
    if (!parsePacket(recvPacket, srlPacket))
        return;

    m_battlePets->removePet(srlPacket.petId);
}

void WorldSession::handleBattlePetSummon(WorldPacket& recvPacket)
{
    CmsgBattlePetGuid srlPacket(static_cast<uint16_t>(Version::opcodeIdForHex(recvPacket.getOpcode(), getClientProtocol())));
    if (!parsePacket(recvPacket, srlPacket))
        return;

    m_battlePets->summon(srlPacket.petId);
}

void WorldSession::handleBattlePetSetBattleSlot(WorldPacket& recvPacket)
{
    CmsgBattlePetSetBattleSlot srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    m_battlePets->setSlot(srlPacket.petId, srlPacket.slot);
}

void WorldSession::handleBattlePetModifyName(WorldPacket& recvPacket)
{
    CmsgBattlePetModifyName srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    m_battlePets->rename(srlPacket.petId, srlPacket.name);
}

void WorldSession::handleBattlePetQueryName(WorldPacket& recvPacket)
{
    CmsgBattlePetQueryName srlPacket;
    if (!parsePacket(recvPacket, srlPacket) || _player == nullptr)
        return;

    // the pet belongs to the journal of the player who summoned the companion
    Unit* critter = _player->getWorldMapUnit(srlPacket.unitGuid);
    Player* owner = critter != nullptr ? critter->getPlayerOwner() : nullptr;
    if (owner == nullptr || owner->getSession() == nullptr)
        return;

    std::string name;
    uint64_t timestamp = 0;
    uint32_t creatureId = 0;
    if (!owner->getSession()->getBattlePets().getPetName(srlPacket.petId, name, timestamp, creatureId))
        return;

    const bool allow = !name.empty();
    SmsgQueryBattlePetNameResponse response(srlPacket.petId, creatureId, static_cast<time_t>(timestamp), std::move(name), allow);
    sendManagedPacket(response);
}

void WorldSession::handleBattlePetSetFlags(WorldPacket& recvPacket)
{
    CmsgBattlePetSetFlags srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    m_battlePets->setFlags(srlPacket.petId, srlPacket.flags, srlPacket.apply);
}

void WorldSession::handleBattlePetClearFanfare(WorldPacket& recvPacket)
{
    CmsgBattlePetGuid srlPacket(CMSG_BATTLE_PET_CLEAR_FANFARE);
    if (!parsePacket(recvPacket, srlPacket))
        return;

    m_battlePets->clearFanfare(srlPacket.petId);
}

void WorldSession::handleUseCritterItem(WorldPacket& recvPacket)
{
    CmsgUseCritterItem srlPacket;
    if (!parsePacket(recvPacket, srlPacket) || _player == nullptr)
        return;

    Item* item = _player->getItemInterface()->GetItemByGUID(srlPacket.itemGuid);
    if (item == nullptr)
        return;

    const auto* species = sBattlePetMgr.getSpeciesByItem(item->getItemProperties());
    if (species == nullptr)
        return;

    if (const uint8_t error = m_battlePets->canLearn(species->id))
    {
        SmsgBattlePetError errorPacket(error, species->creatureId);
        sendManagedPacket(errorPacket);
        return;
    }

    if (m_battlePets->learnSpecies(species->id))
        _player->getItemInterface()->RemoveItemAmtByGuid(srlPacket.itemGuid, 1);
}
