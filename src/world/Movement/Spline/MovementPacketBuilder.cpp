/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "MovementPacketBuilder.h"
#include "Logging/Logger.hpp"
#include "Network/ByteBuffer.hpp"
#include "MoveSpline.h"
#include "Objects/Units/Unit.hpp"

namespace MovementMgr {

inline void operator<<(ByteBuffer& b, Vector3 const& v)
{
    b << v.x << v.y << v.z;
}

inline void operator>>(ByteBuffer& b, Vector3& v)
{
    b >> v.x >> v.y >> v.z;
}

enum MonsterMoveType
{
    MonsterMoveNormal       = 0,
    MonsterMoveStop         = 1,
    MonsterMoveFacingSpot   = 2,
    MonsterMoveFacingTarget = 3,
    MonsterMoveFacingAngle  = 4
};

namespace
{
    // 1.x and 2.x splines have no animation and no parabolic part, their packets no leading byte
    bool hasSplineEffects(WoW::Expansion expansion)
    {
        return expansion != WoW::Expansion::_Vanilla && expansion != WoW::Expansion::_TBC;
    }

    // up to 3.x the smooth splines send every point, later clients the uncompressed ones
    bool hasLegacyPathLayout(WoW::Expansion expansion)
    {
        return !hasSplineEffects(expansion) || expansion == WoW::Expansion::_WotLK;
    }
}

void PacketBuilder::WriteCommonMonsterMovePart(MoveSpline const& move_spline, ByteBuffer& data, WoW::ClientProtocol const& protocol)
{
    const bool hasEffects = hasSplineEffects(protocol.expansion);

    MoveSplineFlag splineflags = move_spline.splineflags;
    if (hasEffects)
        data << uint8_t(0);
    data << move_spline.spline.getPoint(move_spline.spline.first());
    data << move_spline.GetId();

    switch (splineflags & MoveSplineFlag::Mask_Final_Facing)
    {
    case MoveSplineFlag::Final_Target:
        data << uint8_t(MonsterMoveFacingTarget);
        data << move_spline.facing.target;
        break;
    case MoveSplineFlag::Final_Angle:
        data << uint8_t(MonsterMoveFacingAngle);
        data << move_spline.facing.angle;
        break;
    case MoveSplineFlag::Final_Point:
        data << uint8_t(MonsterMoveFacingSpot);
        data << move_spline.facing.f.x << move_spline.facing.f.y << move_spline.facing.f.z;
        break;
    default:
        data << uint8_t(MonsterMoveNormal);
        break;
    }

    // 4.x: a cyclic spline carries the enter cycle flag, the client drops the first point after the first cycle
    if (!hasLegacyPathLayout(protocol.expansion))
        splineflags.setFlag(MoveSplineFlag::Enter_Cycle, move_spline.isCyclic());

    // the facing and the done state are no part of the flags here
    MoveSplineFlag sentFlags = splineflags;
    sentFlags.removeFlag(MoveSplineFlag::Mask_Final_Facing | MoveSplineFlag::Done);
    data << uint32_t(toClientSplineFlags(sentFlags, protocol.expansion));
    if (hasEffects && splineflags.hasFlag(MoveSplineFlag::Animation))
    {
        data << uint8_t(splineflags.getAnimationTier());
        data << move_spline.effect_start_time;
    }
    data << move_spline.Duration();
    if (hasEffects && splineflags.hasFlag(MoveSplineFlag::Parabolic))
    {
        data << move_spline.vertical_acceleration;
        data << move_spline.effect_start_time;
    }
}

void PacketBuilder::WriteStopMovement(G3D::Vector3 const& pos, uint32_t splineId, ByteBuffer& data, WoW::ClientProtocol const& protocol)
{
    if (hasSplineEffects(protocol.expansion))
        data << uint8_t(0);
    data << pos;
    data << splineId;
    data << uint8_t(MonsterMoveStop);
}

void WriteLinearPath(Spline<int32_t> const& spline, ByteBuffer& data)
{
    if (spline.getPointCount() < 3)
        sLogger.failure("WriteLinearPath: size of points is < 3, this will lead to issues!");

    uint32_t last_idx = static_cast<uint32_t>(spline.getPointCount() - 3);
    G3D::Vector3 const* real_path = &spline.getPoint(1);

    data << last_idx;
    data << real_path[last_idx]; // destination
    if (last_idx > 1)
    {
        G3D::Vector3 middle = (real_path[0] + real_path[last_idx]) / 2.f;
        G3D::Vector3 offset;
        // first and last points already appended
        for (uint32_t i = 1; i < last_idx; ++i)
        {
            offset = middle - real_path[i];
            data.appendPackXYZ(offset.x, offset.y, offset.z);
        }
    }
}

void WriteCatmullRomPath(Spline<int32_t> const& spline, ByteBuffer& data)
{
    if (spline.getPointCount() < 3)
        sLogger.failure("WriteCatmullRomPath: size of points is < 3, this will lead to issues!");

    uint32_t count = static_cast<uint32_t>(spline.getPointCount() - 3);
    data << count;
    data.append<G3D::Vector3>(&spline.getPoint(2), count);
}

void WriteCatmullRomCyclicPath(Spline<int32_t> const& spline, ByteBuffer& data, bool legacyLayout)
{
    if (legacyLayout)
    {
        if (spline.getPointCount() < 4)
            sLogger.failure("WriteCatmullRomCyclicPath: size of points is < 3, this will lead to issues!");

        uint32_t count = static_cast<uint32_t>(spline.getPointCount() - 4);
        data << count;
        data.append<Vector3>(&spline.getPoint(2), count);
        return;
    }

    if (spline.getPointCount() < 3)
        sLogger.failure("WriteCatmullRomCyclicPath: size of points is < 3, this will lead to issues!");

    uint32_t count = static_cast<uint32_t>(spline.getPointCount() - 3);
    data << count + 1;
    data << spline.getPoint(1); // fake point, client will erase it from the spline after first cycle done
    data.append<Vector3>(&spline.getPoint(1), count);
}

void PacketBuilder::WriteMonsterMove(MoveSpline const& move_spline, ByteBuffer& data, WoW::ClientProtocol const& protocol)
{
    WriteCommonMonsterMovePart(move_spline, data, protocol);

    const bool legacyLayout = hasLegacyPathLayout(protocol.expansion);
    const Spline<int32_t>& spline = move_spline.spline;
    MoveSplineFlag splineflags = move_spline.splineflags;
    const uint32_t allPointsMask = legacyLayout ? uint32_t(MoveSplineFlag::Flying | MoveSplineFlag::Catmullrom) : uint32_t(MoveSplineFlag::UncompressedPath);
    if (splineflags.hasFlag(allPointsMask))
    {
        if (splineflags.hasFlag(MoveSplineFlag::Cyclic))
            WriteCatmullRomCyclicPath(spline, data, legacyLayout);
        else
            WriteCatmullRomPath(spline, data);
    }
    else
    {
        WriteLinearPath(spline, data);
    }
}

void PacketBuilder::WriteCreate(MoveSpline const& move_spline, ByteBuffer& data)
{
    const WoW::Expansion expansion = WoW::getServerExpansion();
    const bool hasEffects = hasSplineEffects(expansion);
    MoveSplineFlag const& splineFlags = move_spline.splineflags;

    data << uint32_t(toClientSplineFlagsWithTier(splineFlags, expansion));

    if (splineFlags.hasFlag(MoveSplineFlag::Final_Angle))
    {
        data << move_spline.facing.angle;
    }
    else if (splineFlags.hasFlag(MoveSplineFlag::Final_Target))
    {
        data << move_spline.facing.target;
    }
    else if (splineFlags.hasFlag(MoveSplineFlag::Final_Point))
    {
        data << move_spline.facing.f.x << move_spline.facing.f.y << move_spline.facing.f.z;
    }

    data << move_spline.timePassed();
    data << move_spline.Duration();
    data << move_spline.GetId();
    if (hasEffects)
    {
        data << float(1.f);                                             // splineInfo.duration_mod; added in 3.1
        data << float(1.f);                                             // splineInfo.duration_mod_next; added in 3.1

        data << move_spline.vertical_acceleration;                      // added in 3.1
        data << move_spline.effect_start_time;                          // added in 3.1
    }
    uint32_t nodes = static_cast<uint32_t>(move_spline.getPath().size());
    data << nodes;
    data.append<G3D::Vector3>(&move_spline.getPath()[0], nodes);
    if (hasEffects)
        data << uint8_t(move_spline.spline.mode());                     // added in 3.1
    data << (move_spline.isCyclic() ? G3D::Vector3::zero() : move_spline.FinalDestination());
}

void PacketBuilder::WriteCreateData(MoveSpline const& moveSpline, ByteBuffer& data)
{
    // 5.x has its own block
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        WriteCreateDataMop(moveSpline, data);
        return;
    }

    if (!moveSpline.Finalized())
    {
        MoveSplineFlag splineFlags = moveSpline.splineflags;

        if ((splineFlags & MoveSplineFlag::Parabolic) && moveSpline.effect_start_time < moveSpline.Duration())
            data << moveSpline.vertical_acceleration;   // added in 3.1

        data << moveSpline.timePassed();

        const uint32_t finalFacing = splineFlags & MoveSplineFlag::Mask_Final_Facing;
        if (finalFacing == MoveSplineFlag::Final_Angle)
            data << moveSpline.facing.angle;
        else if (finalFacing == MoveSplineFlag::Final_Target)
        {
            WoWGuid facingGuid = moveSpline.facing.target;
            data.writeByteSeq(facingGuid[5]);
            data.writeByteSeq(facingGuid[3]);
            data.writeByteSeq(facingGuid[7]);
            data.writeByteSeq(facingGuid[1]);
            data.writeByteSeq(facingGuid[6]);
            data.writeByteSeq(facingGuid[4]);
            data.writeByteSeq(facingGuid[2]);
            data.writeByteSeq(facingGuid[0]);
        }

        uint32_t nodes = static_cast<uint32_t>(moveSpline.getPath().size());
        for (uint32_t i = 0; i < nodes; ++i)
        {
            data << float(moveSpline.getPath()[i].z);
            data << float(moveSpline.getPath()[i].x);
            data << float(moveSpline.getPath()[i].y);
        }

        if (finalFacing == MoveSplineFlag::Final_Point)
            data << moveSpline.facing.f.x << moveSpline.facing.f.z << moveSpline.facing.f.y;

        data << float(1.f);                             // splineInfo.duration_mod_next; added in 3.1
        data << moveSpline.Duration();
        if (splineFlags & (MoveSplineFlag::Parabolic | MoveSplineFlag::Animation))
            data << moveSpline.effect_start_time;       // added in 3.1

        data << float(1.f);                             // splineInfo.duration_mod; added in 3.1
    }

    if (!moveSpline.isCyclic())
    {
        Vector3 destination = moveSpline.FinalDestination();
        data << float(destination.z);
        data << float(destination.x);
        data << float(destination.y);
    }
    else
        data << Vector3::zero();

    data << moveSpline.GetId();
}

void PacketBuilder::WriteCreateBits(MoveSpline const& moveSpline, ByteBuffer& data)
{
    // 5.x has its own block
    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
    {
        WriteCreateBitsMop(moveSpline, data);
        return;
    }

    if (!data.writeBit(!moveSpline.Finalized()))
        return;

    data.writeBits(uint8_t(moveSpline.spline.mode()), 2);
    data.writeBit(moveSpline.splineflags & (MoveSplineFlag::Parabolic | MoveSplineFlag::Animation));
    data.writeBits(moveSpline.getPath().size(), 22);

    switch (moveSpline.splineflags & MoveSplineFlag::Mask_Final_Facing)
    {
        case MoveSplineFlag::Final_Target:
            {
                WoWGuid targetGuid = moveSpline.facing.target;
                data.writeBits(2, 2);
                data.writeBit(targetGuid[4]);
                data.writeBit(targetGuid[3]);
                data.writeBit(targetGuid[7]);
                data.writeBit(targetGuid[2]);
                data.writeBit(targetGuid[6]);
                data.writeBit(targetGuid[1]);
                data.writeBit(targetGuid[0]);
                data.writeBit(targetGuid[5]);
                break;
            }
        case MoveSplineFlag::Final_Angle:
            data.writeBits(0, 2);
            break;
        case MoveSplineFlag::Final_Point:
            data.writeBits(1, 2);
            break;
        default:
            data.writeBits(3, 2);
            break;
    }

    data.writeBit((moveSpline.splineflags & MoveSplineFlag::Parabolic) && moveSpline.effect_start_time < moveSpline.Duration());
    data.writeBits(toClientSplineFlagsWithTier(moveSpline.splineflags, WoW::Expansion::_Cata), 25);
}

void PacketBuilder::WriteCreateDataMop(MoveSpline const& moveSpline, ByteBuffer& data)
{
    if (!moveSpline.Finalized())
    {
        MoveSplineFlag splineFlags = moveSpline.splineflags;
        MonsterMoveType type;
        switch (moveSpline.splineflags & MoveSplineFlag::Mask_Final_Facing)
        {
            case MoveSplineFlag::Final_Target:
                type = MonsterMoveFacingTarget;
            case MoveSplineFlag::Final_Angle:
                type = MonsterMoveFacingAngle;
            case MoveSplineFlag::Final_Point:
                type = MonsterMoveFacingSpot;
            default:
                type = MonsterMoveNormal;
        }

        data << moveSpline.timePassed();
        data << float(1.f);                             // splineInfo.duration_mod_next; added in 3.1
        data << float(1.f);                             // splineInfo.duration_mod; added in 3.1

        uint32_t nodes = static_cast<uint32_t>(moveSpline.getPath().size());
        for (uint32_t i = 0; i < nodes; ++i)
        {
            data << float(moveSpline.getPath()[i].x);
            data << float(moveSpline.getPath()[i].z);
            data << float(moveSpline.getPath()[i].y);
        }

        if ((splineFlags & MoveSplineFlag::Parabolic) && moveSpline.effect_start_time < moveSpline.Duration())
            data << moveSpline.vertical_acceleration;   // added in 3.1

        data << uint8_t(type);

        if (type == MonsterMoveFacingAngle)
            data << float(moveSpline.facing.angle);

        if (type == MonsterMoveFacingSpot)
            data << moveSpline.facing.f.x << moveSpline.facing.f.z << moveSpline.facing.f.y;

        if ((splineFlags & MoveSplineFlag::Parabolic) && moveSpline.effect_start_time < moveSpline.Duration())
            data << float(moveSpline.vertical_acceleration);   // added in 3.1

        data << moveSpline.Duration();
    }

    Vector3 destination = moveSpline.isCyclic() ? Vector3::zero() : moveSpline.FinalDestination();

    data << float(destination.x);
    data << float(destination.z);
    data << moveSpline.GetId();
    data << float(destination.y);
}

void PacketBuilder::WriteCreateBitsMop(MoveSpline const& moveSpline, ByteBuffer& data)
{
    if (!data.writeBit(!moveSpline.Finalized()))
        return;

    data.writeBit(moveSpline.splineflags & (MoveSplineFlag::Parabolic | MoveSplineFlag::Animation));
    data.writeBit((moveSpline.splineflags & MoveSplineFlag::Parabolic) && moveSpline.effect_start_time < moveSpline.Duration());
    data.writeBit(0);
    data.writeBits(moveSpline.getPath().size(), 20);
    data.writeBits(uint8_t(moveSpline.spline.mode()), 2);
    data.writeBits(toClientSplineFlagsWithTier(moveSpline.splineflags, WoW::Expansion::_Mop), 25);
}


// 5.4.8: bit packed monster move with the guid, the transport and the seat of the mover
void WriteLinearPathMop(Spline<int32_t> const& spline, ByteBuffer& data)
{
    uint32_t last_idx = static_cast<uint32_t>(spline.getPointCount() - 3);
    G3D::Vector3 const* real_path = &spline.getPoint(1);

    if (last_idx > 0)
    {
        G3D::Vector3 middle = (real_path[0] + real_path[last_idx]) / 2.f;
        G3D::Vector3 offset;
        for (uint32_t i = 0; i < last_idx; ++i)
        {
            offset = middle - real_path[i];
            data.appendPackXYZ(offset.x, offset.y, offset.z);
        }
    }
}

void WriteUncompressedPathMop(Spline<int32_t> const& spline, ByteBuffer& data)
{
    for (int i = 1; i < static_cast<int>(spline.getPointCount()) - 1; ++i)
        data << spline.getPoint(i).y << spline.getPoint(i).x << spline.getPoint(i).z;
}

void WriteUncompressedCyclicPathMop(Spline<int32_t> const& spline, ByteBuffer& data)
{
    data << spline.getPoint(1).y << spline.getPoint(1).x << spline.getPoint(1).z; // fake point, client will erase it from the spline after first cycle done
    for (int i = 1; i < static_cast<int>(spline.getPointCount()) - 3; ++i)
        data << spline.getPoint(i).y << spline.getPoint(i).x << spline.getPoint(i).z;
}

void PacketBuilder::WriteStopMovementMop(G3D::Vector3 const& pos, uint32_t splineId, ByteBuffer& data, Unit* unit)
{
    bool const hasVehicle = unit->getVehicle() != nullptr;
    WoWGuid guid = unit->getGuid();
    WoWGuid transport = unit->getTransGuid();

    data << float(pos.z);
    data << float(pos.x);
    data << uint32_t(splineId);
    data << float(pos.y);
    data << float(unit->GetTransOffsetY());
    data << float(unit->GetTransOffsetZ());
    data << float(unit->GetTransOffsetX());

    data.writeBit(1); // Parabolic speed
    data.writeBit(guid[0]);
    data.writeBits(uint32_t(MonsterMoveStop), 3);
    data.writeBit(1);
    data.writeBit(1);
    data.writeBit(!hasVehicle);
    data.writeBits(0, 20);
    data.writeBit(1);
    data.writeBit(guid[3]);
    data.writeBit(1);
    data.writeBit(1);
    data.writeBit(1);
    data.writeBit(1);
    data.writeBit(guid[7]);
    data.writeBit(guid[4]);
    data.writeBit(1);
    data.writeBit(guid[5]);
    data.writeBits(0, 22); // WP count
    data.writeBit(guid[6]);
    data.writeBit(0); // Fake bit
    data.writeBit(transport[7]);
    data.writeBit(transport[1]);
    data.writeBit(transport[3]);
    data.writeBit(transport[0]);
    data.writeBit(transport[6]);
    data.writeBit(transport[4]);
    data.writeBit(transport[5]);
    data.writeBit(transport[2]);
    data.writeBit(0); // Send no block
    data.writeBit(0);
    data.writeBit(guid[2]);
    data.writeBit(guid[1]);

    data.flushBits();

    data.writeByteSeq(guid[1]);
    data.writeByteSeq(transport[6]);
    data.writeByteSeq(transport[4]);
    data.writeByteSeq(transport[1]);
    data.writeByteSeq(transport[7]);
    data.writeByteSeq(transport[0]);
    data.writeByteSeq(transport[3]);
    data.writeByteSeq(transport[5]);
    data.writeByteSeq(transport[2]);
    data.writeByteSeq(guid[5]);
    data.writeByteSeq(guid[3]);
    data.writeByteSeq(guid[6]);
    data.writeByteSeq(guid[0]);
    if (hasVehicle)
        data << uint8_t(unit->GetTransSeat());
    data.writeByteSeq(guid[7]);
    data.writeByteSeq(guid[2]);
    data.writeByteSeq(guid[4]);
}

void PacketBuilder::WriteMonsterMoveMop(MoveSpline const& moveSpline, ByteBuffer& data, Unit* unit)
{
    bool const hasVehicle = unit->getVehicle() != nullptr;
    WoWGuid guid = unit->getGuid();
    WoWGuid transport = unit->getTransGuid();
    const uint32_t clientFlags = toClientSplineFlagsWithTier(moveSpline.splineflags, WoW::Expansion::_Mop);
    const bool cyclic = moveSpline.splineflags.hasFlag(MoveSplineFlag::Cyclic);

    MonsterMoveType type;
    switch (moveSpline.splineflags & MoveSplineFlag::Mask_Final_Facing)
    {
        case MoveSplineFlag::Final_Target: type = MonsterMoveFacingTarget; break;
        case MoveSplineFlag::Final_Angle:  type = MonsterMoveFacingAngle;  break;
        case MoveSplineFlag::Final_Point:  type = MonsterMoveFacingSpot;   break;
        default:                           type = MonsterMoveNormal;      break;
    }

    bool const hasParabolicSpeed = (moveSpline.splineflags & MoveSplineFlag::Parabolic) != 0 &&
        moveSpline.effect_start_time < moveSpline.Duration();
    bool const hasParabolicTime = (moveSpline.splineflags & (MoveSplineFlag::Parabolic | MoveSplineFlag::Animation)) != 0;

    G3D::Vector3 const& firstPoint = moveSpline.spline.getPoint(moveSpline.spline.first());
    data << float(firstPoint.z);
    data << float(firstPoint.x);
    data << uint32_t(moveSpline.GetId());
    data << float(firstPoint.y);
    data << float(unit->GetTransOffsetY());
    data << float(unit->GetTransOffsetZ());
    data << float(unit->GetTransOffsetX());

    data.writeBit(!hasParabolicSpeed);
    data.writeBit(guid[0]);
    data.writeBits(uint32_t(type), 3);

    if (type == MonsterMoveFacingTarget)
    {
        WoWGuid targetGuid = moveSpline.facing.target;
        data.writeBit(targetGuid[6]);
        data.writeBit(targetGuid[4]);
        data.writeBit(targetGuid[3]);
        data.writeBit(targetGuid[0]);
        data.writeBit(targetGuid[5]);
        data.writeBit(targetGuid[7]);
        data.writeBit(targetGuid[1]);
        data.writeBit(targetGuid[2]);
    }

    data.writeBit(!hasParabolicTime);
    data.writeBit(1);
    data.writeBit(!hasVehicle);

    uint32_t const uncompressedSplineCount = moveSpline.splineflags & MoveSplineFlag::UncompressedPath
        ? (cyclic
            ? static_cast<uint32_t>(moveSpline.spline.getPointCount() - 3)
            : static_cast<uint32_t>(moveSpline.spline.getPointCount() - 2))
        : 1;
    data.writeBits(uncompressedSplineCount, 20);

    data.writeBit(!clientFlags);
    data.writeBit(guid[3]);
    data.writeBit(1);
    data.writeBit(1);
    data.writeBit(1);
    data.writeBit(!moveSpline.Duration());
    data.writeBit(guid[7]);
    data.writeBit(guid[4]);
    data.writeBit(1);
    data.writeBit(guid[5]);

    int32_t const compressedSplineCount = moveSpline.splineflags & MoveSplineFlag::UncompressedPath
        ? 0
        : static_cast<int32_t>(moveSpline.spline.getPointCount() - 3);
    data.writeBits(compressedSplineCount, 22);

    data.writeBit(guid[6]);
    data.writeBit(0); // Fake bit

    data.writeBit(transport[7]);
    data.writeBit(transport[1]);
    data.writeBit(transport[3]);
    data.writeBit(transport[0]);
    data.writeBit(transport[6]);
    data.writeBit(transport[4]);
    data.writeBit(transport[5]);
    data.writeBit(transport[2]);

    data.writeBit(0);
    data.writeBit(0);
    data.writeBit(guid[2]);
    data.writeBit(guid[1]);

    data.flushBits();

    if (compressedSplineCount)
        WriteLinearPathMop(moveSpline.spline, data);

    data.writeByteSeq(guid[1]);
    data.writeByteSeq(transport[6]);
    data.writeByteSeq(transport[4]);
    data.writeByteSeq(transport[1]);
    data.writeByteSeq(transport[7]);
    data.writeByteSeq(transport[0]);
    data.writeByteSeq(transport[3]);
    data.writeByteSeq(transport[5]);
    data.writeByteSeq(transport[2]);

    if (moveSpline.splineflags & MoveSplineFlag::UncompressedPath)
    {
        if (cyclic)
            WriteUncompressedCyclicPathMop(moveSpline.spline, data);
        else
            WriteUncompressedPathMop(moveSpline.spline, data);
    }
    else
    {
        G3D::Vector3 const& point = moveSpline.spline.getPoint(static_cast<int>(moveSpline.spline.getPointCount()) - 2);
        data << point.y << point.x << point.z;
    }

    if (type == MonsterMoveFacingTarget)
    {
        WoWGuid targetGuid = moveSpline.facing.target;
        data.writeByteSeq(targetGuid[5]);
        data.writeByteSeq(targetGuid[7]);
        data.writeByteSeq(targetGuid[0]);
        data.writeByteSeq(targetGuid[4]);
        data.writeByteSeq(targetGuid[3]);
        data.writeByteSeq(targetGuid[2]);
        data.writeByteSeq(targetGuid[6]);
        data.writeByteSeq(targetGuid[1]);
    }

    data.writeByteSeq(guid[5]);

    if (hasParabolicSpeed)
        data << float(moveSpline.vertical_acceleration);

    if (hasParabolicTime)
        data << uint32_t(moveSpline.effect_start_time);

    if (type == MonsterMoveFacingAngle)
        data << float(moveSpline.facing.angle);

    data.writeByteSeq(guid[3]);

    if (clientFlags)
        data << uint32_t(clientFlags);

    data.writeByteSeq(guid[6]);

    if (type == MonsterMoveFacingSpot)
        data << moveSpline.facing.f.x << moveSpline.facing.f.y << moveSpline.facing.f.z;

    data.writeByteSeq(guid[0]);
    if (hasVehicle)
        data << uint8_t(unit->GetTransSeat());
    data.writeByteSeq(guid[7]);
    data.writeByteSeq(guid[2]);
    data.writeByteSeq(guid[4]);

    if (moveSpline.Duration())
        data << uint32_t(moveSpline.Duration());
}

namespace
{
    // spline flags from 6.x on: the path flags are shared with 4.x, animation and parabolic moved up, the
    // facing and the animation tier are separate fields
    uint32_t legionSplineFlags(MoveSplineFlag const& flags)
    {
        constexpr uint32_t sharedMask = 0x007FFFF8;             // falling slow .. uncompressed path
        constexpr uint32_t legionAnimation = 0x02000000;
        constexpr uint32_t legionParabolic = 0x04000000;

        MoveSplineFlag shared = flags;
        shared.removeFlag(MoveSplineFlag::Done);
        if (flags.hasFlag(MoveSplineFlag::Cyclic))
            shared.setFlag(MoveSplineFlag::Enter_Cycle);

        uint32_t result = toClientSplineFlags(shared, WoW::Expansion::_Cata) & sharedMask;
        if (flags.hasFlag(MoveSplineFlag::Animation))
            result |= legionAnimation;
        if (flags.hasFlag(MoveSplineFlag::Parabolic))
            result |= legionParabolic;
        return result;
    }

    // the spline block after the mover: id, destination, 7.x: teleport, tolerance, then the movement spline
    void writeMonsterSplineHeaderLegion(ByteBuffer& data, uint32_t splineId, uint8_t stopDistanceTolerance, WoW::ClientProtocol const& protocol)
    {
        data << uint32_t(splineId);
        // destination, gone in 10.x
        if (!protocol.isMainlineAtLeast(WoW::Expansion::_Dragonflight))
        {
            data << float(0.0f);
            data << float(0.0f);
            data << float(0.0f);
        }
        // 6.x and 12.x send these bits behind the spline
        if (!protocol.isWoD() && !protocol.isMidnight())
        {
            data.writeBit(false);                                   // cross realm teleport
            if (protocol.isTheWarWithin())
                data.writeBit(false);                               // 11.x: stop use face direction
            data.writeBits(stopDistanceTolerance, 3);
        }
    }

    // 12.x: the teleport, stop use face direction and stop style bits follow the movement spline, then the
    // position of the mover closes the packet
    void writeMonsterSplineTailMidnight(ByteBuffer& data, uint8_t stopDistanceTolerance, G3D::Vector3 const& position)
    {
        data.writeBit(false);                                   // cross realm teleport
        data.writeBit(false);                                   // stop use face direction
        data.writeBits(stopDistanceTolerance, 3);
        data.flushBits();
        data << float(position.x);
        data << float(position.y);
        data << float(position.z);
    }

    // 6.x closes the packet with the teleport bit and the stop tolerance: 2 for a spline without flags
    void writeMonsterSplineTailWoD(ByteBuffer& data, uint32_t splineFlags)
    {
        data.writeBit(false);                                   // cross realm teleport
        data.writeBits(splineFlags != 0 ? 0 : 2, 2);
        data.flushBits();
    }

    void writeTransportOfMoverLegion(ByteBuffer& data, Unit* unit, uint32_t realmId)
    {
        const WoWGuid transportGuid(unit->getTransGuid());
        data << transportGuid.toGuid128(realmId, unit->GetMapId());
        data << int8_t(transportGuid.isEmpty() ? -1 : unit->GetTransSeat());
    }
}

void PacketBuilder::WriteMonsterMoveLegion(MoveSpline const& moveSpline, ByteBuffer& data, Unit* unit, WoW::ClientProtocol const& protocol)
{
    const uint32_t realmId = protocol.realmId;
    const bool fromBfA = protocol.isMainlineAtLeast(WoW::Expansion::_BfA);
    const bool fromShadowlands = protocol.isMainlineAtLeast(WoW::Expansion::_Shadowlands);
    const bool fromTheWarWithin = protocol.isMainlineAtLeast(WoW::Expansion::_TheWarWithin);

    MonsterMoveType type;
    switch (moveSpline.splineflags & MoveSplineFlag::Mask_Final_Facing)
    {
        case MoveSplineFlag::Final_Target: type = MonsterMoveFacingTarget; break;
        case MoveSplineFlag::Final_Angle:  type = MonsterMoveFacingAngle;  break;
        case MoveSplineFlag::Final_Point:  type = MonsterMoveFacingSpot;   break;
        default:                           type = MonsterMoveNormal;      break;
    }

    // the face field of 7.3.5: none, spot, target, angle
    uint8_t face = 0;
    switch (type)
    {
        case MonsterMoveFacingSpot:   face = 1; break;
        case MonsterMoveFacingTarget: face = 2; break;
        case MonsterMoveFacingAngle:  face = 3; break;
        default: break;
    }

    G3D::Vector3 const& firstPoint = moveSpline.spline.getPoint(moveSpline.spline.first());
    data << unit->GetNewGUID().toGuid128(realmId, unit->GetMapId());
    // 12.x sends the position last
    if (!protocol.isMidnight())
    {
        data << float(firstPoint.x);
        data << float(firstPoint.y);
        data << float(firstPoint.z);
    }

    writeMonsterSplineHeaderLegion(data, moveSpline.GetId(), 0, protocol);

    const bool parabolic = moveSpline.splineflags.hasFlag(MoveSplineFlag::Parabolic);
    const bool animation = moveSpline.splineflags.hasFlag(MoveSplineFlag::Animation);
    const bool cyclic = moveSpline.splineflags.hasFlag(MoveSplineFlag::Cyclic);
    const bool uncompressed = moveSpline.splineflags.hasFlag(MoveSplineFlag::UncompressedPath);

    // the points: the whole path uncompressed, otherwise the last point and the packed offsets of the others
    const uint32_t pointCount = static_cast<uint32_t>(moveSpline.spline.getPointCount());
    uint32_t points = 0;
    uint32_t packedDeltas = 0;
    if (uncompressed)
    {
        points = pointCount - 3 + (cyclic ? 1 : 0);
    }
    else
    {
        points = 1;
        const uint32_t lastIdx = pointCount - 3;
        packedDeltas = lastIdx > 1 ? lastIdx - 1 : 0;
    }

    const auto writeFacing = [&]()
    {
        switch (type)
        {
            case MonsterMoveFacingSpot:
                data << moveSpline.facing.f.x << moveSpline.facing.f.y << moveSpline.facing.f.z;
                break;
            case MonsterMoveFacingTarget:
                data << float(0.0f);                                  // face direction
                data << WoWGuid(moveSpline.facing.target).toGuid128(realmId, unit->GetMapId());
                break;
            case MonsterMoveFacingAngle:
                data << float(moveSpline.facing.angle);
                break;
            default:
                break;
        }
    };

    const auto writePoints = [&]()
    {
        if (uncompressed)
        {
            if (cyclic)
            {
                data << moveSpline.spline.getPoint(1);                // the client erases it after the first cycle
                for (uint32_t i = 1; i < pointCount - 2; ++i)
                    data << moveSpline.spline.getPoint(i);
            }
            else
            {
                for (uint32_t i = 2; i < pointCount - 1; ++i)
                    data << moveSpline.spline.getPoint(i);
            }
        }
        else
        {
            const uint32_t lastIdx = pointCount - 3;
            G3D::Vector3 const* realPath = &moveSpline.spline.getPoint(1);

            data << realPath[lastIdx];

            if (lastIdx > 1)
            {
                G3D::Vector3 middle = (realPath[0] + realPath[lastIdx]) / 2.f;
                for (uint32_t i = 1; i < lastIdx; ++i)
                {
                    G3D::Vector3 offset = middle - realPath[i];
                    data.appendPackXYZ(offset.x, offset.y, offset.z);
                }
            }
        }
    };

    const auto writeJumpExtra = [&]()
    {
        if (!parabolic)
            return;

        data << float(moveSpline.vertical_acceleration);              // jump gravity
        data << uint32_t(moveSpline.effect_start_time);               // start time
        data << uint32_t(0);                                          // duration
    };

    const uint32_t splineFlags = legionSplineFlags(moveSpline.splineflags);

    data << uint32_t(splineFlags);
    // up to 8.x the animation tier is a field, later it goes through the tier transition block
    if (!fromShadowlands)
    {
        data << uint8_t(animation ? moveSpline.splineflags.getAnimationTier() : 0);
        data << uint32_t(animation ? moveSpline.effect_start_time : 0);   // tier transition start
    }
    if (fromTheWarWithin)
        data << uint8_t(face);                                        // 11.x: the face as byte behind the flags
    data << int32_t(0);                                               // elapsed
    data << uint32_t(moveSpline.Duration());
    if (fromBfA)
    {
        data << uint32_t(0);                                          // fade object time
    }
    else
    {
        data << float(parabolic ? moveSpline.vertical_acceleration : 0.0f);
        data << uint32_t(parabolic ? moveSpline.effect_start_time : 0);   // special time
    }

    if (protocol.isWoD())
    {
        // 6.x: the counts are fields, the points come before the facing and the packet ends with the tolerance
        data << int32_t(points);
        data << uint8_t(0);                                           // mode
        data << uint8_t(0);                                           // vehicle exit voluntary
        writeTransportOfMoverLegion(data, unit, realmId);
        data << int32_t(packedDeltas);

        writePoints();

        data.writeBits(face, 2);
        data.writeBit(false);                                         // spline filter
        data.flushBits();

        writeFacing();
        writeMonsterSplineTailWoD(data, splineFlags);
    }
    else if (fromTheWarWithin)
    {
        // 11.x: the facing follows the transport, the bit field carries the taxi smoothing and turn data bits
        data << uint8_t(0);                                           // mode
        writeTransportOfMoverLegion(data, unit, realmId);

        writeFacing();

        data.writeBits(points, 16);
        data.writeBit(false);                                         // vehicle exit voluntary
        data.writeBit(false);                                         // taxi smoothing
        data.writeBits(packedDeltas, 16);
        data.writeBit(false);                                         // spline filter
        data.writeBit(false);                                         // spell effect extra data
        data.writeBit(parabolic);                                     // jump extra data
        data.writeBit(false);                                         // turn data
        data.writeBit(false);                                         // animation tier transition
        data.writeBit(false);                                         // unknown block
        data.flushBits();

        writePoints();
        writeJumpExtra();

        if (protocol.isMidnight())
            writeMonsterSplineTailMidnight(data, 0, firstPoint);
    }
    else if (fromShadowlands)
    {
        // 9.x and 10.x: the vehicle exit and the interpolation are bits behind the point count
        data << uint8_t(0);                                           // mode
        writeTransportOfMoverLegion(data, unit, realmId);

        data.writeBits(face, 2);
        data.writeBits(points, 16);
        data.writeBit(false);                                         // vehicle exit voluntary
        data.writeBit(false);                                         // interpolate
        data.writeBits(packedDeltas, 16);
        data.writeBit(false);                                         // spline filter
        data.writeBit(false);                                         // spell effect extra data
        data.writeBit(parabolic);                                     // jump extra data
        data.writeBit(false);                                         // animation tier transition
        data.writeBit(false);                                         // unknown block
        data.flushBits();

        writeFacing();
        writePoints();
        writeJumpExtra();
    }
    else
    {
        // 7.x and 8.x, the jump extra data came with 8.x
        data << uint8_t(0);                                           // mode
        data << uint8_t(0);                                           // vehicle exit voluntary
        writeTransportOfMoverLegion(data, unit, realmId);

        data.writeBits(face, 2);
        data.writeBits(points, 16);
        data.writeBits(packedDeltas, 16);
        data.writeBit(false);                                         // spline filter
        data.writeBit(false);                                         // spell effect extra data
        if (fromBfA)
            data.writeBit(parabolic);                                 // jump extra data
        data.flushBits();

        writeFacing();
        writePoints();

        if (fromBfA)
            writeJumpExtra();
    }
}

// 6.x+: the spline of a moving unit inside the create block: id, destination, then the movement spline with the
// elapsed time, so a unit seen on its way keeps pace and animation from the first frame
void PacketBuilder::WriteCreateLegion(MoveSpline const& moveSpline, ByteBuffer& data, Unit* unit, uint32_t realmId)
{
    // the create block is written for the expansion the server runs
    const WoW::ClientProtocol protocol{.expansion = WoW::getServerExpansion()};

    data << uint32_t(moveSpline.GetId());

    G3D::Vector3 destination;
    if (!moveSpline.isCyclic())
        destination = moveSpline.FinalDestination();
    else if (moveSpline.spline.getPointCount() > 1)
        destination = moveSpline.spline.getPoint(moveSpline.spline.last() - 1);
    data << float(destination.x);
    data << float(destination.y);
    data << float(destination.z);

    const bool hasSplineMove = !moveSpline.Finalized();
    data.writeBit(hasSplineMove);
    data.flushBits();
    if (!hasSplineMove)
        return;

    uint8_t face = 0;
    switch (moveSpline.splineflags & MoveSplineFlag::Mask_Final_Facing)
    {
        case MoveSplineFlag::Final_Point:  face = 1; break;
        case MoveSplineFlag::Final_Target: face = 2; break;
        case MoveSplineFlag::Final_Angle:  face = 3; break;
        default: break;
    }
    const auto writeFacing = [&]()
    {
        switch (face)
        {
            case 1:
                data << float(moveSpline.facing.f.x) << float(moveSpline.facing.f.y) << float(moveSpline.facing.f.z);
                break;
            case 2:
                data << WoWGuid(moveSpline.facing.target).toGuid128(realmId, unit->GetMapId());
                break;
            case 3:
                data << float(moveSpline.facing.angle);
                break;
            default:
                break;
        }
    };
    const auto writePoints = [&]()
    {
        for (const auto& point : moveSpline.getPath())
            data << float(point.x) << float(point.y) << float(point.z);
    };
    const bool parabolic = moveSpline.splineflags.hasFlag(MoveSplineFlag::Parabolic);
    // only the 6.x and 7.x blocks carry the animation and special time values
    const bool animation = moveSpline.splineflags.hasFlag(MoveSplineFlag::Animation);
    const bool specialTime = parabolic && moveSpline.effect_start_time < moveSpline.Duration();
    const uint32_t splineFlags = legionSplineFlags(moveSpline.splineflags);
    const uint32_t pointCount = static_cast<uint32_t>(moveSpline.getPath().size());
    const auto writeJumpExtra = [&]()
    {
        if (!parabolic)
            return;
        data << float(moveSpline.vertical_acceleration);
        data << uint32_t(moveSpline.effect_start_time);
        data << uint32_t(0);                                          // duration override
    };

    if (protocol.isWoD())
    {
        // 6.x: the bit field leads, the counts are fields
        data.writeBits(splineFlags, 28);
        data.writeBits(face, 2);
        data.writeBit(parabolic || animation);                        // jump gravity
        data.writeBit(specialTime);
        data.writeBits(uint8_t(moveSpline.spline.mode()), 2);
        data.writeBit(false);                                         // filter keys
        data.flushBits();
        data << uint32_t(moveSpline.timePassed());
        data << uint32_t(moveSpline.Duration());
        data << float(1.0f);                                          // duration modifier
        data << float(1.0f);                                          // next duration modifier
        data << uint32_t(pointCount);
        writeFacing();
        if (parabolic || animation)
            data << float(moveSpline.vertical_acceleration);
        if (specialTime)
            data << uint32_t(moveSpline.effect_start_time);
        writePoints();
        return;
    }

    data << uint32_t(splineFlags);
    if (protocol.isMidnight())
        data << uint8_t(face);                                        // 12.x: the face as byte behind the flags
    data << int32_t(moveSpline.timePassed());
    data << uint32_t(moveSpline.Duration());
    data << float(1.0f);                                              // duration modifier
    data << float(1.0f);                                              // next duration modifier
    if (protocol.isMidnight())
        writeFacing();
    else
        data.writeBits(face, 2);

    if (protocol.isLegion())
    {
        data.writeBit(parabolic || animation);                        // jump gravity
        data.writeBit(specialTime);
        data.writeBits(pointCount, 16);
        data.writeBits(uint8_t(moveSpline.spline.mode()), 2);
        data.writeBit(false);                                         // spline filter
        data.writeBit(false);                                         // spell effect extra data
        data.flushBits();
        writeFacing();
        if (parabolic || animation)
            data << float(moveSpline.vertical_acceleration);
        if (specialTime)
            data << uint32_t(moveSpline.effect_start_time);
        writePoints();
        return;
    }

    data.writeBit(false);                                             // fade object time
    data.writeBits(pointCount, 16);
    if (protocol.isBfA())
        data.writeBits(uint8_t(moveSpline.spline.mode()), 2);
    data.writeBit(false);                                             // spline filter
    data.writeBit(false);                                             // spell effect extra data
    data.writeBit(parabolic);                                         // jump extra data
    if (protocol.isTheWarWithinOrLater())
        data.writeBit(false);                                         // turn data
    if (!protocol.isBfA())
    {
        data.writeBit(false);                                         // animation tier transition
        data.writeBit(false);                                         // 9.x: unknown block, 12.x: spell visual data
    }
    data.flushBits();
    if (!protocol.isMidnight())
        writeFacing();
    writePoints();
    writeJumpExtra();
}

void PacketBuilder::WriteStopMovementLegion(G3D::Vector3 const& pos, uint32_t splineId, ByteBuffer& data, Unit* unit, WoW::ClientProtocol const& protocol)
{
    const uint32_t realmId = protocol.realmId;
    const bool fromBfA = protocol.isMainlineAtLeast(WoW::Expansion::_BfA);
    const bool fromShadowlands = protocol.isMainlineAtLeast(WoW::Expansion::_Shadowlands);
    const bool fromTheWarWithin = protocol.isMainlineAtLeast(WoW::Expansion::_TheWarWithin);

    data << unit->GetNewGUID().toGuid128(realmId, unit->GetMapId());
    // 12.x sends the position last
    if (!protocol.isMidnight())
    {
        data << float(pos.x);
        data << float(pos.y);
        data << float(pos.z);
    }

    writeMonsterSplineHeaderLegion(data, splineId, 2, protocol);

    data << uint32_t(0);                                              // flags
    if (!fromShadowlands)
    {
        data << uint8_t(0);                                           // animation tier
        data << uint32_t(0);                                          // tier transition start
    }
    if (fromTheWarWithin)
        data << uint8_t(0);                                           // face
    data << int32_t(0);                                               // elapsed
    data << uint32_t(0);                                              // move time
    if (fromBfA)
    {
        data << uint32_t(0);                                          // fade object time
    }
    else
    {
        data << float(0.0f);                                          // jump gravity
        data << uint32_t(0);                                          // special time
    }

    if (protocol.isWoD())
    {
        data << int32_t(0);                                           // points
        data << uint8_t(0);                                           // mode
        data << uint8_t(0);                                           // vehicle exit voluntary
        writeTransportOfMoverLegion(data, unit, realmId);
        data << int32_t(0);                                           // packed deltas

        data.writeBits(0, 2);                                         // face
        data.writeBit(false);                                         // spline filter
        data.flushBits();

        writeMonsterSplineTailWoD(data, 0);
    }
    else if (fromTheWarWithin)
    {
        data << uint8_t(0);                                           // mode
        writeTransportOfMoverLegion(data, unit, realmId);

        data.writeBits(0, 16);                                        // points
        data.writeBit(false);                                         // vehicle exit voluntary
        data.writeBit(false);                                         // taxi smoothing
        data.writeBits(0, 16);                                        // packed deltas
        data.writeBit(false);                                         // spline filter
        data.writeBit(false);                                         // spell effect extra data
        data.writeBit(false);                                         // jump extra data
        data.writeBit(false);                                         // turn data
        data.writeBit(false);                                         // animation tier transition
        data.writeBit(false);                                         // unknown block
        data.flushBits();

        if (protocol.isMidnight())
            writeMonsterSplineTailMidnight(data, 2, pos);
    }
    else if (fromShadowlands)
    {
        data << uint8_t(0);                                           // mode
        writeTransportOfMoverLegion(data, unit, realmId);

        data.writeBits(0, 2);                                         // face
        data.writeBits(0, 16);                                        // points
        data.writeBit(false);                                         // vehicle exit voluntary
        data.writeBit(false);                                         // interpolate
        data.writeBits(0, 16);                                        // packed deltas
        data.writeBit(false);                                         // spline filter
        data.writeBit(false);                                         // spell effect extra data
        data.writeBit(false);                                         // jump extra data
        data.writeBit(false);                                         // animation tier transition
        data.writeBit(false);                                         // unknown block
        data.flushBits();
    }
    else
    {
        data << uint8_t(0);                                           // mode
        data << uint8_t(0);                                           // vehicle exit voluntary
        writeTransportOfMoverLegion(data, unit, realmId);

        data.writeBits(0, 2);                                         // face
        data.writeBits(0, 16);                                        // points
        data.writeBits(0, 16);                                        // packed deltas
        data.writeBit(false);                                         // spline filter
        data.writeBit(false);                                         // spell effect extra data
        if (fromBfA)
            data.writeBit(false);                                     // jump extra data
        data.flushBits();
    }
}

void PacketBuilder::WriteSplineSync(MoveSpline const& move_spline, ByteBuffer& data)
{
    data << (float)move_spline.timePassed() / move_spline.Duration();
}
} // namespace MovementMgr
