/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Server/Packets/CmsgRequestVehicleSwitchSeat.h"
#include "Server/Packets/CmsgChangeSeatsOnControlledVehicle.h"
#include "Server/Packets/CmsgPlayerVehicleEnter.h"
#include "Server/Packets/CmsgEjectPassenger.h"
#include "Server/WorldSession.h"
#include "Objects/Units/Players/Player.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Objects/Units/Creatures/Vehicle.hpp"
#include "Storage/WDB/WDBStructures.hpp"

using namespace AscEmu::Packets;

void WorldSession::handleDismissVehicle(WorldPacket& recvPacket)
{
    uint64_t vehicleGUID = _player->getCharmGuid();

    if (!vehicleGUID) // something wrong here...
    {
        recvPacket.rfinish(); // prevent warnings spam
        return;
    }

    _player->obj_movement_info.read(recvPacket, getClientProtocol());
    _player->callExitVehicle();
}

void WorldSession::handleRequestVehiclePreviousSeat(WorldPacket& recvPacket)
{
    if (GetPlayer()->getVehicleBase() == nullptr)
    {
        recvPacket.rfinish();
        return;
    }

    auto seat = GetPlayer()->getVehicle()->getSeatForPassenger(GetPlayer());
    if (!seat->canSwitchFromSeat())
    {
        recvPacket.rfinish();
        return;
    }

    GetPlayer()->callChangeSeat(-1, false);
}

void WorldSession::handleRequestVehicleNextSeat(WorldPacket& recvPacket)
{
    if (GetPlayer()->getVehicleBase() == nullptr)
    {
        recvPacket.rfinish();
        return;
    }

    auto seat = GetPlayer()->getVehicle()->getSeatForPassenger(GetPlayer());
    if (!seat->canSwitchFromSeat())
    {
        recvPacket.rfinish();
        return;
    }

    GetPlayer()->callChangeSeat(-1, true);
}

void WorldSession::handleRequestVehicleSwitchSeat(WorldPacket& recvPacket)
{
    Unit* vehicle_base = GetPlayer()->getVehicleBase();
    if (!vehicle_base)
        return;

    if (auto seat = GetPlayer()->getVehicle()->getSeatForPassenger(GetPlayer()))
        if (!seat->canSwitchFromSeat())
            return;

    WoWGuid guid;
    int8_t seatId;

    recvPacket >> guid;
    recvPacket >> seatId;

    if (vehicle_base->getGuid() == guid.getRawGuid())
    {
        GetPlayer()->callChangeSeat(seatId);
    }
    else if (Unit* vehUnit = GetPlayer()->getWorldMapUnit(guid.getRawGuid()))
    {
        if (Vehicle* vehicle = vehUnit->getVehicleKit())
        {
            if (vehicle->hasEmptySeat(seatId))
            {
                vehUnit->handleSpellClick(GetPlayer(), seatId);
            }
        }
    }
}

void WorldSession::handleChangeSeatsOnControlledVehicle(WorldPacket& recvPacket)
{
    Unit* vehicle_base = GetPlayer()->getVehicleBase();
    if (!vehicle_base)
        return;

    auto seat = GetPlayer()->getVehicle()->getSeatForPassenger(GetPlayer());
    if (!seat->canSwitchFromSeat())
        return;

    CmsgChangeSeatsOnControlledVehicle srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    uint64_t accessory = srlPacket.destinationGuid; // accessory guid

    vehicle_base->obj_movement_info = srlPacket.movementInfo;
    int8_t seatId = srlPacket.seat;

    // 3.x names the vehicle the seat is changed on
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata) && vehicle_base->getGuid() != srlPacket.sourceGuid.getRawGuid())
        return;

    if (!accessory)
    {
        GetPlayer()->callChangeSeat(seatId, seatId > 0); // prev/next
    }
    else if (Unit* vehUnit = GetPlayer()->getWorldMapUnit(accessory))
    {
        if (Vehicle* vehicle = vehUnit->getVehicleKit())
            if (vehicle->hasEmptySeat(seatId))
                vehUnit->handleSpellClick(GetPlayer(), seatId);
    }
    else
    {
        if (vehicle_base->getVehicle())
            if (vehicle_base->getVehicle()->hasEmptySeat(seatId))
                vehicle_base->getVehicleBase()->handleSpellClick(GetPlayer(), seatId);
    }
}

void WorldSession::handleRemoveVehiclePassenger(WorldPacket& recvPacket)
{
    Vehicle* vehicle = _player->getVehicleKit();
    if (!vehicle)
    {
        recvPacket.rfinish(); // prevent warnings spam
        return;
    }

    CmsgEjectPassenger srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    if (srlPacket.guid == 0)
        return;

    const auto passengerUnit = _player->getWorldMapUnit(srlPacket.guid);
    if (!passengerUnit)
        return;

    if (!passengerUnit->isOnVehicle(vehicle->getBase()))
        return;

    if (auto seat = vehicle->getSeatForPassenger(passengerUnit))
        if (seat->isEjectable())
            passengerUnit->callExitVehicle();
}

void WorldSession::handleLeaveVehicle(WorldPacket& /*recvPacket*/)
{
    if (Vehicle* vehicle = GetPlayer()->getVehicle())
    {
        if (WDB::Structures::VehicleSeatEntry const* seat = vehicle->getSeatForPassenger(GetPlayer()))
        {
            if (seat->canEnterOrExit())
                GetPlayer()->callExitVehicle();
        }
    }
}

void WorldSession::handleEnterVehicle(WorldPacket& recvPacket)
{
    CmsgPlayerVehicleEnter srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    const auto unit = _player->getWorldMapUnit(srlPacket.guid);
    if (unit == nullptr)
        return;

    if (!_player->isInRange(unit, MAX_INTERACTION_RANGE))
        return;

    if (unit->getVehicleKit() == nullptr)
        return;

    _player->callEnterVehicle(unit);
}
