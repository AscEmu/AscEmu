/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "MoveSplineInit.h"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Creatures/Vehicle.hpp"
#include "Objects/Units/Creatures/AIInterface.h"
#include "MoveSpline.h"
#include "MovementPacketBuilder.h"
#include "Objects/Units/Unit.hpp"
#include "Objects/Transporter.hpp"
#include "Network/WorldPacket.hpp"
#include "Movement/PathGenerator.h"
#include "Server/Opcodes.hpp"
#include "Server/PacketBroadcast.hpp"
#include "Server/Packets/SmsgMonsterMoveSpline.h"

using namespace AscEmu::Packets;

namespace MovementMgr {
    UnitSpeedType SelectSpeedType(uint32_t moveFlags)
    {
        if (moveFlags & MOVEFLAG_FLYING)
        {
            if (moveFlags & MOVEFLAG_MOVE_BACKWARD)
                return TYPE_FLY_BACK;
            else
                return TYPE_FLY;
        }
        else if (moveFlags & MOVEFLAG_SWIMMING)
        {
            if (moveFlags & MOVEFLAG_MOVE_BACKWARD)
                return TYPE_SWIM_BACK;
            else
                return TYPE_SWIM;
        }
        else if (moveFlags & MOVEFLAG_WALK)
        {
            return TYPE_WALK;
        }
        else if (moveFlags & MOVEFLAG_MOVE_BACKWARD)
        {
            return TYPE_RUN_BACK;
        }

        // Flying creatures use MOVEFLAG_CAN_FLY or MOVEFLAG_DISABLE_GRAVITY
        // Run speed is their default flight speed.
        return TYPE_RUN;
    }

    int32_t MoveSplineInit::Launch()
    {
        MoveSpline& move_spline = *unit->movespline;

        // Elevators also use MOVEFLAG_TRANSPORT, but we do not keep track of their position changes
#if VERSION_STRING <= WotLK
        bool transport = unit->hasUnitMovementFlag(MOVEFLAG_TRANSPORT) && unit->getTransGuid();
#else
        bool transport = unit->getTransGuid() != 0;
#endif
        Location real_position;
        // there is a big chance that current position is unknown if current state is not finalized, need compute it
        // this also allows CalculatePath spline position and update map position in much greater intervals
        // Don't compute for transport movement if the unit is in a motion between two transports
        if (!move_spline.Finalized() && move_spline.onTransport == transport)
        {
            real_position = move_spline.ComputePosition();
        }
        else
        {
            LocationVector const pos = transport ? unit->obj_movement_info.transport_position : unit->GetPosition();
            real_position.x = pos.getPositionX();
            real_position.y = pos.getPositionY();
            real_position.z = pos.getPositionZ();
            real_position.orientation = unit->GetOrientation();
        }

        // should i do the things that user should do? - no.
        if (args.path.empty())
            return 0;

        // corrent first vertex
        args.path[0] = real_position;
        args.initialOrientation = real_position.orientation;
        move_spline.onTransport = transport;

#if VERSION_STRING == WotLK
        args.flags.enter_cycle = args.flags.cyclic;
#endif

        uint32_t moveFlags = unit->obj_movement_info.getMovementFlags();
#if VERSION_STRING <= TBC
        moveFlags |= MOVEFLAG_SPLINE_ENABLED;
        moveFlags = (moveFlags & ~(MOVEFLAG_MOVE_BACKWARD)) | MOVEFLAG_MOVE_FORWARD;
#elif VERSION_STRING == WotLK
        moveFlags |= MOVEFLAG_SPLINE_ENABLED;

        if (!args.flags.backward)
            moveFlags = (moveFlags & ~(MOVEFLAG_MOVE_BACKWARD)) | MOVEFLAG_MOVE_FORWARD;
        else
            moveFlags = (moveFlags & ~(MOVEFLAG_MOVE_FORWARD)) | MOVEFLAG_MOVE_BACKWARD;
#else
        moveFlags |= MOVEFLAG_MOVE_FORWARD;
#endif

        if (!args.flags.falling)
            moveFlags &= ~MOVEFLAG_FALLING;

        if (moveFlags & MOVEFLAG_ROOTED)
            moveFlags &= ~MOVEFLAG_MOVING_MASK;

        // a creature carries the walk flag of its spline, so the create block shows a walking unit as walking right away
        if (unit->isCreature())
        {
            if (args.walk)
                moveFlags |= MOVEFLAG_WALK;
            else
                moveFlags &= ~MOVEFLAG_WALK;
        }

        if (!args.HasVelocity)
        {
            // If spline is initialized with SetWalk method it only means we need to select
            // walk move speed for it but not add walk flag to unit
            uint32_t moveFlagsForSpeed = moveFlags;
            if (args.walk)
                moveFlagsForSpeed |= MOVEFLAG_WALK;
            else
                moveFlagsForSpeed &= ~MOVEFLAG_WALK;

            args.velocity = unit->getSpeedRate(SelectSpeedType(moveFlagsForSpeed), true);

            // TODO: move this in Unit::updateSpeed, very hacky to do in splines -Appled
            if (unit->isCreature() && !unit->isSummon() && unit->m_playerControler == nullptr && !unit->isVehicle() && !unit->isInEvadeMode())
            {
                // Bosses that can be slowed will also slow down when hp drops low
                if (!unit->hasSpellImmunity(SPELL_IMMUNITY_SLOW))
                {
                    // Units that are below 30% hp will start gradually slow their speed
                    const auto speedReductionPct = std::min(0.0f, (1.66f * (unit->getHealthPct() - 30.0f)));
                    if (speedReductionPct < 0.0f)
                        args.velocity *= (1.0f + (speedReductionPct / 100.0f));
                }
            }
        }

#if VERSION_STRING > TBC
        // limit the speed in the same way the client does
        args.velocity = std::min(args.velocity, args.flags.catmullrom || args.flags.flying ? 50.0f : std::max(28.0f, unit->getSpeedRate(TYPE_RUN,  true) * 4.0f));
#endif

        if (!args.Validate(unit))
            return 0;

        unit->obj_movement_info.flags = moveFlags;
        move_spline.Initialize(args);

        SmsgMonsterMoveSpline managedPacket(unit, transport, &move_spline);
        PacketBroadcast::sendToSet(*unit, managedPacket, true);

        return move_spline.Duration();
    }

    void MoveSplineInit::Stop()
    {
        MoveSpline& move_spline = *unit->movespline;

        // No need to stop if we are not moving
        if (move_spline.Finalized())
            return;

#if VERSION_STRING <= WotLK
        bool transport = unit->hasUnitMovementFlag(MOVEFLAG_TRANSPORT) && unit->getTransGuid();
#else
        bool transport = unit->getTransGuid() != 0;
#endif

        Location loc;
        if (move_spline.onTransport == transport)
        {
            loc = move_spline.ComputePosition();
        }
        else
        {
            LocationVector const pos = transport ? unit->obj_movement_info.transport_position : unit->GetPosition();
            loc.x = pos.getPositionX();
            loc.y = pos.getPositionY();
            loc.z = pos.getPositionZ();
            loc.orientation = unit->GetOrientation();
        }

        args.flags = MoveSplineFlag::Done;

#if VERSION_STRING <= WotLK
        unit->obj_movement_info.removeMovementFlag(MOVEFLAG_SPLINE_FORWARD_ENABLED);
#else
        unit->obj_movement_info.removeMovementFlag(MOVEFLAG_MOVE_FORWARD);
#endif
        move_spline.onTransport = transport;
        move_spline.Initialize(args);

        SmsgMonsterMoveSpline managedPacket(unit, transport, loc, args.splineId);
        PacketBroadcast::sendToSet(*unit, managedPacket, true);
    }

#if VERSION_STRING <= TBC
    MoveSplineInit::MoveSplineInit(Unit* m) : unit(m)
    {
        args.splineId = splineIdGen.NewId();
        // Elevators also use MOVEFLAG_TRANSPORT, but we do not keep track of their position changes
        args.TransformForTransport = unit->hasUnitMovementFlag(MOVEFLAG_TRANSPORT) && unit->getTransGuid();
        // mix existing state into new
        args.walk = unit->hasUnitMovementFlag(MOVEFLAG_WALK);
        // a spline is flown by creatures that can fly, hover, are flying or have gravity disabled, MOVEFLAG_CAN_FLY alone is enough for creatures
        args.flags.flying = unit->obj_movement_info.hasMovementFlag(MovementFlags(MOVEFLAG_CAN_FLY | MOVEFLAG_HOVER | MOVEFLAG_FLYING | MOVEFLAG_DISABLEGRAVITY));
    }
#endif

#if VERSION_STRING == WotLK
    MoveSplineInit::MoveSplineInit(Unit* m) : unit(m)
    {
        args.splineId = splineIdGen.NewId();
        // Elevators also use MOVEFLAG_TRANSPORT, but we do not keep track of their position changes
        args.TransformForTransport = unit->hasUnitMovementFlag(MOVEFLAG_TRANSPORT) && unit->getTransGuid();
        // mix existing state into new
        args.flags.canswim = unit->canSwim();
        args.walk = unit->hasUnitMovementFlag(MOVEFLAG_WALK);
        // creatures with MOVEFLAG_CAN_FLY (flight type CanFly) fly their splines as well, not only those with gravity disabled
        args.flags.flying = unit->obj_movement_info.hasMovementFlag(MovementFlags(MOVEFLAG_CAN_FLY | MOVEFLAG_FLYING | MOVEFLAG_DISABLEGRAVITY));
    }
#endif

#if VERSION_STRING >= Cata
    MoveSplineInit::MoveSplineInit(Unit* m) : unit(m)
    {
        args.splineId = splineIdGen.NewId();
        // Elevators also use MOVEMENTFLAG_ONTRANSPORT, but we do not keep track of their position changes
        args.TransformForTransport = unit->getTransGuid() != 0;
        // mix existing state into new
        args.flags.walkmode = unit->obj_movement_info.hasMovementFlag(MOVEFLAG_WALK);
        // creatures with MOVEFLAG_CAN_FLY (flight type CanFly) fly their splines as well, not only those with gravity disabled
        args.flags.flying = unit->obj_movement_info.hasMovementFlag(MovementFlags(MOVEFLAG_CAN_FLY | MOVEFLAG_DISABLEGRAVITY));
        args.flags.smoothGroundPath = true; // enabled by default, CatmullRom mode or client config "pathSmoothing" will disable this
    }
#endif

    MoveSplineInit::~MoveSplineInit() = default;

    void MoveSplineInit::SetFacing(Vector3 const& spot)
    {
        TransportPathTransform transform(unit, args.TransformForTransport);
        Vector3 finalSpot = transform(spot);
        args.facing.f.x = finalSpot.x;
        args.facing.f.y = finalSpot.y;
        args.facing.f.z = finalSpot.z;
        args.flags.EnableFacingPoint();
    }

    void MoveSplineInit::SetFacing(Unit const* target)
    {
        args.flags.EnableFacingTarget();
        args.facing.target = target->getGuid();
    }

    void MoveSplineInit::SetFacing(float angle)
    {
        if (args.TransformForTransport)
        {
            if (Unit* vehicle = unit->getVehicleBase())
                angle -= vehicle->GetOrientation();
            else if (Transporter* transport = unit->GetTransport())
                angle -= transport->GetOrientation();
        }

        args.facing.angle = G3D::wrap(angle, 0.f, (float)G3D::twoPi());
        args.flags.EnableFacingAngle();
    }

    void MoveSplineInit::MovebyPath(PointsArray const& controls, int32_t path_offset)
    {
        args.path_Idx_offset = path_offset;
        args.path.resize(controls.size());
        std::transform(controls.begin(), controls.end(), args.path.begin(), TransportPathTransform(unit, args.TransformForTransport));
    }

    void MoveSplineInit::MoveTo(float x, float y, float z, bool generatePath, bool forceDestination)
    {
        MoveTo(G3D::Vector3(x, y, z), generatePath, forceDestination);
    }

    void MoveSplineInit::MoveTo(Vector3 const& dest, bool generatePath, bool forceDestination)
    {
        if (generatePath)
        {
            PathGenerator path(unit);
            bool result = path.calculatePath(dest.x, dest.y, dest.z, forceDestination);
            if (result && !(path.getPathType() & PATHFIND_NOPATH))
            {
                MovebyPath(path.getPath());
                return;
            }
        }

        args.path_Idx_offset = 0;
        args.path.resize(2);
        TransportPathTransform transform(unit, args.TransformForTransport);
        args.path[1] = transform(dest);
    }

    Vector3 TransportPathTransform::operator()(Vector3 input)
    {
        if (_transformForTransport)
        {
            if (TransportBase* vehicle = _owner->getVehicle())
            {
                vehicle->calculatePassengerOffset(input.x, input.y, input.z);
            }
            else if (TransportBase* transport = _owner->GetTransport())
            {
                transport->calculatePassengerOffset(input.x, input.y, input.z);
            }
        }
        return input;
    }
} // namespace MovementMgr
