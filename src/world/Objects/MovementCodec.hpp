/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "MovementInfo.hpp"
#include "MovementDefines.hpp"
#include "MovementDescriptors.hpp"
#include "Logging/Logger.hpp"
#include "Server/World.h"
#include "Version/VersionRegistry.hpp"

template <WoW::Expansion Version>
class MovementCodec
{
public:
    static constexpr WoW::Expansion expansion = Version;

    static void read(ByteBuffer& buffer, MovementInfo& movementInfo, uint32_t opcode)
    {
        unsetState(movementInfo);

        for (MovementStep const& step : getDescriptor(opcode, true))
        {
            if (step.op == MovementOp::End)
                break;

            if (!checkCondition(step.cond, movementInfo))
                continue;

            if (!checkReadCondition(step.cond, movementInfo))
                continue;

            executeReadStep(buffer, movementInfo, step.op, opcode);
        }
    }

    static bool hasDescriptor(uint32_t opcode, bool read)
    {
        return !isUnknownDescriptor(getDescriptor(opcode, read));
    }

    static void write(ByteBuffer& data, MovementInfo movementInfo, uint32_t opcode, bool withGuid = true)
    {
        setState(movementInfo);
        setClientFlags(movementInfo);

        for (MovementStep const& step : getDescriptor(opcode, false))
        {
            if (step.op == MovementOp::End)
                break;

            if (!checkCondition(step.cond, movementInfo))
                continue;

            if (!checkWriteCondition(step.cond, movementInfo, withGuid))
                continue;

            executeWriteStep(data, movementInfo, step.op);
        }

        data.flushBits();
    }

private:
    //unset all states to false for read
    static void unsetState(MovementInfo& movementInfo)
    {
        movementInfo.hasTransportData = false;
        movementInfo.hasMovementFlags = false;
        movementInfo.hasMovementFlags2 = false;
        movementInfo.status_info = {};
    }

    //set states based on data for write
    static void setState(MovementInfo& movementInfo)
    {
        if constexpr (Version == WoW::Expansion::_Vanilla || Version == WoW::Expansion::_TBC || Version == WoW::Expansion::_WotLK)
        {
            movementInfo.hasTransportData = (movementInfo.flags & MOVEFLAG_TRANSPORT) != 0;
        }
        else
        {
            movementInfo.hasTransportData = !movementInfo.transport_guid.isEmpty();
        }

        movementInfo.hasMovementFlags = movementInfo.flags != 0;
        movementInfo.hasMovementFlags2 = movementInfo.flags2 != 0;
        movementInfo.status_info.hasFallDirection = movementInfo.hasMovementFlag(MOVEFLAG_FALLING);
        movementInfo.status_info.hasFallData = movementInfo.status_info.hasFallDirection || movementInfo.fall_time != 0;
        movementInfo.status_info.hasSplineElevation = movementInfo.hasMovementFlag(MovementFlags(MOVEFLAG_SPLINE_ELEVATION));
        movementInfo.status_info.hasTransportTime2 = movementInfo.hasTransportData && movementInfo.transport_time2 != 0;
        movementInfo.status_info.hasTimeStamp = movementInfo.update_time;
        movementInfo.status_info.hasTransportTime3 = false;
        movementInfo.status_info.hasOrientation = movementInfo.position.o != 0;

        if constexpr (Version == WoW::Expansion::_Vanilla)
        {
            // the 1.x client only reads what its flags announce: no pitch in the air, no jump after the landing
            movementInfo.status_info.hasPitch = movementInfo.hasMovementFlag(MOVEFLAG_SWIMMING);
            movementInfo.status_info.hasFallData = movementInfo.status_info.hasFallDirection;
        }
        else if constexpr (Version == WoW::Expansion::_TBC)
        {
            // same for 2.x, but it has a pitch in the air
            movementInfo.status_info.hasPitch = movementInfo.hasMovementFlag(MovementFlags(MOVEFLAG_SWIMMING | MOVEFLAG_FLYING));
            movementInfo.status_info.hasFallData = movementInfo.status_info.hasFallDirection;
        }
        else
        {
            movementInfo.status_info.hasPitch = 
                movementInfo.hasMovementFlag(MovementFlags(MOVEFLAG_SWIMMING | MOVEFLAG_FLYING)) ||
                movementInfo.hasMovementFlag2(MOVEFLAG2_ALLOW_PITCHING);
        }
    }

    // the copy that gets written carries the flag values of the client
    static void setClientFlags(MovementInfo& movementInfo)
    {
        movementInfo.flags = toClientMovementFlags(movementInfo.flags, Version);
        movementInfo.flags2 = toClientMovementFlags2(movementInfo.flags2, Version);
        movementInfo.hasMovementFlags = movementInfo.flags != 0;
        movementInfo.hasMovementFlags2 = movementInfo.flags2 != 0;
    }

    static void flushForAlignedWrite(ByteBuffer& data)
    {
        data.flushBits();
    }

    static bool checkCondition(Cond cond, MovementInfo const& movementInfo)
    {
        switch (cond)
        {
            case Cond::Always:             return true;
            case Cond::HasTransport:       return movementInfo.hasTransportData;
            case Cond::HasFallData:        return movementInfo.status_info.hasFallData;

            case Cond::HasFallDirection:   return movementInfo.status_info.hasFallDirection;
            case Cond::HasOrientation:     return movementInfo.status_info.hasOrientation;
            case Cond::HasPitch:           return movementInfo.status_info.hasPitch;
            case Cond::HasSplineElevation: return movementInfo.status_info.hasSplineElevation;
            case Cond::HasTimestamp:       return movementInfo.status_info.hasTimeStamp;
            case Cond::HasMovementFlags:   return movementInfo.hasMovementFlags;
            case Cond::HasMovementFlags2:  return movementInfo.hasMovementFlags2;
            case Cond::HasTransportTime2:  return movementInfo.status_info.hasTransportTime2;
            case Cond::HasTransportTime3:  return movementInfo.status_info.hasTransportTime3;
            case Cond::HasCount:           return movementInfo.hasCount;
            case Cond::HasInertia:         return movementInfo.hasInertia;
            case Cond::HasStandingOnGameObject: return movementInfo.hasStandingOnGameObject;
            case Cond::HasAdvFlying:       return movementInfo.hasAdvFlying;
            case Cond::HasDriveStatus:     return movementInfo.hasDriveStatus;

            case Cond::NoReadOptWrite:     return true;
            case Cond::ReadOptWrite:       return true;
            case Cond::IsTransportPresent: return true;
        }

        return false;
    }

    static bool checkReadCondition(Cond cond, [[maybe_unused]] MovementInfo const& movementInfo)
    {
        switch (cond)
        {
            case Cond::NoReadOptWrite:     return false;
            case Cond::ReadOptWrite:       return true;
            default:                       return true;
        }
    }

    static bool checkWriteCondition(Cond cond, [[maybe_unused]] MovementInfo const& movementInfo, bool withGuid)
    {
        switch (cond)
        {
            case Cond::NoReadOptWrite:     return withGuid;
            case Cond::ReadOptWrite:       return withGuid;
            default:                       return true;
        }
    }

    static bool isUnknownDescriptor(std::span<MovementStep const> descriptor)
    {
        return descriptor.data() == UnknownDescriptor.data() &&
            descriptor.size() == UnknownDescriptor.size();
    }

    static void executeReadStep(ByteBuffer& buffer, MovementInfo& movementInfo, MovementOp op, uint32_t opcode)
    {
        switch (op)
        {
            case MovementOp::End:
                break;

            case MovementOp::Guid: buffer >> movementInfo.guid; break;
            case MovementOp::GuidBit0: movementInfo.guid[0] = buffer.readBit(); break;
            case MovementOp::GuidBit1: movementInfo.guid[1] = buffer.readBit(); break;
            case MovementOp::GuidBit2: movementInfo.guid[2] = buffer.readBit(); break;
            case MovementOp::GuidBit3: movementInfo.guid[3] = buffer.readBit(); break;
            case MovementOp::GuidBit4: movementInfo.guid[4] = buffer.readBit(); break;
            case MovementOp::GuidBit5: movementInfo.guid[5] = buffer.readBit(); break;
            case MovementOp::GuidBit6: movementInfo.guid[6] = buffer.readBit(); break;
            case MovementOp::GuidBit7: movementInfo.guid[7] = buffer.readBit(); break;

            case MovementOp::GuidByte0: buffer.readByteSeq(movementInfo.guid[0]); break;
            case MovementOp::GuidByte1: buffer.readByteSeq(movementInfo.guid[1]); break;
            case MovementOp::GuidByte2: buffer.readByteSeq(movementInfo.guid[2]); break;
            case MovementOp::GuidByte3: buffer.readByteSeq(movementInfo.guid[3]); break;
            case MovementOp::GuidByte4: buffer.readByteSeq(movementInfo.guid[4]); break;
            case MovementOp::GuidByte5: buffer.readByteSeq(movementInfo.guid[5]); break;
            case MovementOp::GuidByte6: buffer.readByteSeq(movementInfo.guid[6]); break;
            case MovementOp::GuidByte7: buffer.readByteSeq(movementInfo.guid[7]); break;

            case MovementOp::Flags:
            {
                if constexpr (Version == WoW::Expansion::_Shadowlands || Version == WoW::Expansion::_Dragonflight || Version == WoW::Expansion::_TheWarWithin || Version == WoW::Expansion::_Midnight)
                {
                    buffer >> movementInfo.flags;
                }
                else if constexpr (Version >= WoW::Expansion::_Cata)
                {
                    movementInfo.flags = buffer.readBits(30);
                }
                else
                {
                    buffer >> movementInfo.flags;
                    movementInfo.flags = fromClientMovementFlags(movementInfo.flags, Version);

                    movementInfo.hasTransportData =
                        (movementInfo.flags & MOVEFLAG_TRANSPORT) != 0;

                    movementInfo.status_info.hasFallDirection =
                        movementInfo.hasMovementFlag(MOVEFLAG_FALLING);

                    movementInfo.status_info.hasFallData =
                        movementInfo.status_info.hasFallDirection;

                    movementInfo.status_info.hasSplineElevation =
                        movementInfo.hasMovementFlag(MovementFlags(MOVEFLAG_SPLINE_ELEVATION));

                    if constexpr (Version == WoW::Expansion::_Vanilla)
                    {
                        movementInfo.status_info.hasPitch = movementInfo.hasMovementFlag(MOVEFLAG_SWIMMING);
                    }
                }
            } break;

            case MovementOp::Flags2:
            {
                if constexpr (MovementVersionTraits<Version>::hasFlags2)
                {
                    if constexpr (MovementVersionTraits<Version>::flags2IsBitPacked)
                    {
                        movementInfo.flags2 = static_cast<uint16_t>(
                            buffer.readBits(MovementVersionTraits<Version>::flags2BitWidth));
                    }
                    else
                    {
                        if constexpr (MovementVersionTraits<Version>::flags2BitWidth == 8)
                        {
                            uint8_t tempFlags2 = 0;
                            buffer >> tempFlags2;
                            movementInfo.flags2 = static_cast<uint16_t>(tempFlags2);
                        }
                        else if constexpr (MovementVersionTraits<Version>::flags2BitWidth == 32)
                        {
                            uint32_t tempFlags2 = 0;
                            buffer >> tempFlags2;
                            movementInfo.flags2 = static_cast<uint16_t>(tempFlags2);
                        }
                        else
                        {
                            buffer >> movementInfo.flags2;
                        }
                    }

                    movementInfo.flags2 = fromClientMovementFlags2(movementInfo.flags2, Version);

                    if constexpr (Version == WoW::Expansion::_TBC ||
                        Version == WoW::Expansion::_WotLK)
                    {
                        movementInfo.status_info.hasPitch =
                            movementInfo.hasMovementFlag(
                                MovementFlags(MOVEFLAG_SWIMMING | MOVEFLAG_FLYING)) ||
                            (Version != WoW::Expansion::_TBC && movementInfo.hasMovementFlag2(MOVEFLAG2_ALLOW_PITCHING));

                        if constexpr (Version == WoW::Expansion::_WotLK)
                        {
                            movementInfo.status_info.hasTransportTime2 =
                                movementInfo.hasTransportData &&
                                movementInfo.hasMovementFlag2(MOVEFLAG2_INTERPOLATED_MOVE);
                        }
                    }
                }
            } break;

            case MovementOp::PosX:            buffer >> movementInfo.position.x; break;
            case MovementOp::PosY:            buffer >> movementInfo.position.y; break;
            case MovementOp::PosZ:            buffer >> movementInfo.position.z; break;
            case MovementOp::Orientation:     buffer >> movementInfo.position.o; break;
            case MovementOp::Timestamp:       buffer >> movementInfo.update_time; break;
            case MovementOp::Pitch:           buffer >> movementInfo.pitch_rate; break;
            case MovementOp::FallTime:        buffer >> movementInfo.fall_time; break;
            case MovementOp::SplineElevation: buffer >> movementInfo.spline_elevation; break;

            case MovementOp::JumpVelocity: buffer >> movementInfo.jump_info.velocity; break;
            case MovementOp::JumpSin:      buffer >> movementInfo.jump_info.sinAngle; break;
            case MovementOp::JumpCos:      buffer >> movementInfo.jump_info.cosAngle; break;
            case MovementOp::JumpXYSpeed:  buffer >> movementInfo.jump_info.xyspeed; break;

            case MovementOp::CollisionHeight: buffer >> movementInfo.collisionHeight; break;

            case MovementOp::TGuid:
            {
                if constexpr (Version == WoW::Expansion::_Vanilla || Version == WoW::Expansion::_TBC)
                {
                    // all eight bytes, not packed
                    uint64_t transportGuid = 0;
                    buffer >> transportGuid;
                    movementInfo.transport_guid = WoWGuid(transportGuid);
                }
                else
                {
                    buffer >> movementInfo.transport_guid;
                }
            } break;
            case MovementOp::TGuidBit0: movementInfo.transport_guid[0] = buffer.readBit(); break;
            case MovementOp::TGuidBit1: movementInfo.transport_guid[1] = buffer.readBit(); break;
            case MovementOp::TGuidBit2: movementInfo.transport_guid[2] = buffer.readBit(); break;
            case MovementOp::TGuidBit3: movementInfo.transport_guid[3] = buffer.readBit(); break;
            case MovementOp::TGuidBit4: movementInfo.transport_guid[4] = buffer.readBit(); break;
            case MovementOp::TGuidBit5: movementInfo.transport_guid[5] = buffer.readBit(); break;
            case MovementOp::TGuidBit6: movementInfo.transport_guid[6] = buffer.readBit(); break;
            case MovementOp::TGuidBit7: movementInfo.transport_guid[7] = buffer.readBit(); break;

            case MovementOp::TGuidByte0: buffer.readByteSeq(movementInfo.transport_guid[0]); break;
            case MovementOp::TGuidByte1: buffer.readByteSeq(movementInfo.transport_guid[1]); break;
            case MovementOp::TGuidByte2: buffer.readByteSeq(movementInfo.transport_guid[2]); break;
            case MovementOp::TGuidByte3: buffer.readByteSeq(movementInfo.transport_guid[3]); break;
            case MovementOp::TGuidByte4: buffer.readByteSeq(movementInfo.transport_guid[4]); break;
            case MovementOp::TGuidByte5: buffer.readByteSeq(movementInfo.transport_guid[5]); break;
            case MovementOp::TGuidByte6: buffer.readByteSeq(movementInfo.transport_guid[6]); break;
            case MovementOp::TGuidByte7: buffer.readByteSeq(movementInfo.transport_guid[7]); break;

            case MovementOp::TPosX:        buffer >> movementInfo.transport_position.x; break;
            case MovementOp::TPosY:        buffer >> movementInfo.transport_position.y; break;
            case MovementOp::TPosZ:        buffer >> movementInfo.transport_position.z; break;
            case MovementOp::TOrientation: buffer >> movementInfo.transport_position.o; break;
            case MovementOp::TTime:        buffer >> movementInfo.transport_time; break;
            case MovementOp::TTime2:       buffer >> movementInfo.transport_time2; break;
            case MovementOp::TTime3:       buffer >> movementInfo.transport_time3; break;
            case MovementOp::TSeat:        buffer >> movementInfo.transport_seat; break;

            case MovementOp::HasTransport:       movementInfo.hasTransportData = buffer.readBit(); break;
            case MovementOp::HasFallData:        movementInfo.status_info.hasFallData = buffer.readBit(); break;
            case MovementOp::HasFallDirection:   movementInfo.status_info.hasFallDirection = buffer.readBit(); break;
            case MovementOp::HasOrientation:     movementInfo.status_info.hasOrientation = !buffer.readBit(); break;
            case MovementOp::HasPitch:           movementInfo.status_info.hasPitch = !buffer.readBit(); break;
            case MovementOp::HasSpline:          movementInfo.status_info.hasSpline = buffer.readBit(); break;
            case MovementOp::HasSplineElevation: movementInfo.status_info.hasSplineElevation = !buffer.readBit(); break;
            case MovementOp::HasTimestamp:       movementInfo.status_info.hasTimeStamp = !buffer.readBit(); break;
            case MovementOp::HasMovementFlags:   movementInfo.hasMovementFlags = !buffer.readBit(); break;
            case MovementOp::HasMovementFlags2:  movementInfo.hasMovementFlags2 = !buffer.readBit(); break;
            case MovementOp::HasTransportTime2:  movementInfo.status_info.hasTransportTime2 = buffer.readBit(); break;
            case MovementOp::HasTransportTime3:  movementInfo.status_info.hasTransportTime3 = buffer.readBit(); break;
            case MovementOp::HasCount:           movementInfo.hasCount = !buffer.readBit(); break;

            case MovementOp::ForcesCount:
            {
                movementInfo.forcesCount = buffer.readBits(22);
                sLogger.debugMove("{} : ForcesCount is {}.", ::Version::opcodeNameForHex(opcode, Version), movementInfo.forcesCount);
            } break;

            case MovementOp::Count:
            {
                uint32_t counter;
                buffer >> counter;
                //buffer.readSkip<uint32_t>();
                sLogger.debugMove("MovementCodec::executeReadStep: {} : Count is {}.", ::Version::opcodeNameForHex(opcode, Version), counter);
            } break;

            case MovementOp::NewSpeed: buffer >> movementInfo.newSpeed; break;

            case MovementOp::SkipForcesCountUInt32:
            {
                for (uint32_t i = 0; i < movementInfo.forcesCount; ++i)
                {
                    uint32_t force;
                    buffer >> force;
                    //buffer.readSkip<uint32_t>();
                    sLogger.debugMove("MovementCodec::executeReadStep: {} : SkipForcesCountUInt32 {} is {}.", ::Version::opcodeNameForHex(opcode, Version), i, force);
                }
            } break;

            case MovementOp::SkipBit:
                {
                    uint8_t bit = buffer.readBit();
                    sLogger.debugMove("MovementCodec::executeReadStep: {} : SkipBit is {}.", ::Version::opcodeNameForHex(opcode, Version), bit);
                } break;

            case MovementOp::SkipUInt32:
                {
                    uint32_t uint;
                    buffer >> uint;
                    //buffer.readSkip<uint32_t>();
                    sLogger.debugMove("MovementCodec::executeReadStep: {} : SkipUInt32 is {}.", ::Version::opcodeNameForHex(opcode, Version), uint);
                } break;

            case MovementOp::Guid128:
                {
                    // the map of map bound movers is kept for the answer
                    WoWGuid128 moverGuid;
                    buffer >> moverGuid;
                    movementInfo.guid = WoWGuid::fromGuid128(moverGuid);
                    movementInfo.mapId = moverGuid.getMapId();
                } break;

            case MovementOp::TGuid128:
                {
                    WoWGuid128 transportGuid;
                    buffer >> transportGuid;
                    movementInfo.transport_guid = WoWGuid::fromGuid128(transportGuid);
                } break;

            case MovementOp::RemovedForcesCount: buffer >> movementInfo.forcesCount; break;

            case MovementOp::RemovedForces:
                {
                    for (uint32_t i = 0; i < movementInfo.forcesCount && !buffer.hadReadFailure(); ++i)
                    {
                        WoWGuid128 forceGuid;
                        buffer >> forceGuid;
                    }
                } break;

            case MovementOp::Flags3:
                {
                    uint32_t flags3 = 0;
                    buffer >> flags3;
                } break;

            case MovementOp::Flags64:
                {
                    uint64_t flags64 = 0;
                    buffer >> flags64;
                    movementInfo.flags = static_cast<uint32_t>(flags64 & 0xFFFFFFFF);
                    movementInfo.flags2 = movementFlags2From64(flags64);
                } break;

            case MovementOp::GravityModifier:
                {
                    float gravityModifier = 0.0f;
                    buffer >> gravityModifier;
                } break;

            case MovementOp::HasInertia: movementInfo.hasInertia = buffer.readBit(); break;

            case MovementOp::SkipInertia:
                {
                    WoWGuid128 inertiaGuid;
                    float force = 0.0f;
                    uint32_t lifetime = 0;
                    buffer >> inertiaGuid >> force >> force >> force >> lifetime;
                } break;

            case MovementOp::SkipInertiaId:
                {
                    int32_t inertiaId = 0;
                    float force = 0.0f;
                    uint32_t lifetime = 0;
                    buffer >> inertiaId >> force >> force >> force >> lifetime;
                } break;

            case MovementOp::HasStandingOnGameObject: movementInfo.hasStandingOnGameObject = buffer.readBit(); break;

            case MovementOp::SkipStandingOnGameObject:
                {
                    WoWGuid128 gameObjectGuid;
                    buffer >> gameObjectGuid;
                } break;

            case MovementOp::HasAdvFlying: movementInfo.hasAdvFlying = buffer.readBit(); break;

            case MovementOp::SkipAdvFlying:
                {
                    float velocity = 0.0f;
                    buffer >> velocity >> velocity;
                } break;

            case MovementOp::HasDriveStatus: movementInfo.hasDriveStatus = buffer.readBit(); break;

            case MovementOp::SkipDriveStatus:
                {
                    float value = 0.0f;
                    buffer >> value >> value;               // speed, movement angle
                    buffer.readBit();                       // accelerating
                    buffer.readBit();                       // drifting
                    buffer.resetBitPos();
                } break;

            case MovementOp::AlignBits: buffer.resetBitPos(); break;
            default:
                break;
        }
    }

    static void executeWriteStep(ByteBuffer& data, MovementInfo const& movementInfo, MovementOp op)
    {
        switch (op)
        {
            case MovementOp::End:
                break;

            case MovementOp::Guid: data << movementInfo.guid; break;
            case MovementOp::GuidBit0: data.writeBit(movementInfo.guid[0]); break;
            case MovementOp::GuidBit1: data.writeBit(movementInfo.guid[1]); break;
            case MovementOp::GuidBit2: data.writeBit(movementInfo.guid[2]); break;
            case MovementOp::GuidBit3: data.writeBit(movementInfo.guid[3]); break;
            case MovementOp::GuidBit4: data.writeBit(movementInfo.guid[4]); break;
            case MovementOp::GuidBit5: data.writeBit(movementInfo.guid[5]); break;
            case MovementOp::GuidBit6: data.writeBit(movementInfo.guid[6]); break;
            case MovementOp::GuidBit7: data.writeBit(movementInfo.guid[7]); break;

            case MovementOp::GuidByte0: data.writeByteSeq(movementInfo.guid[0]); break;
            case MovementOp::GuidByte1: data.writeByteSeq(movementInfo.guid[1]); break;
            case MovementOp::GuidByte2: data.writeByteSeq(movementInfo.guid[2]); break;
            case MovementOp::GuidByte3: data.writeByteSeq(movementInfo.guid[3]); break;
            case MovementOp::GuidByte4: data.writeByteSeq(movementInfo.guid[4]); break;
            case MovementOp::GuidByte5: data.writeByteSeq(movementInfo.guid[5]); break;
            case MovementOp::GuidByte6: data.writeByteSeq(movementInfo.guid[6]); break;
            case MovementOp::GuidByte7: data.writeByteSeq(movementInfo.guid[7]); break;

            case MovementOp::Flags:
            {
                if constexpr (Version == WoW::Expansion::_Shadowlands || Version == WoW::Expansion::_Dragonflight || Version == WoW::Expansion::_TheWarWithin || Version == WoW::Expansion::_Midnight)
                    data << movementInfo.flags;
                else if constexpr (Version >= WoW::Expansion::_Cata)
                    data.writeBits(movementInfo.flags, 30);
                else
                    data << movementInfo.flags;
            } break;

            case MovementOp::Flags2:
            {
                if constexpr (MovementVersionTraits<Version>::hasFlags2)
                {
                    if constexpr (MovementVersionTraits<Version>::flags2IsBitPacked)
                    {
                        data.writeBits(movementInfo.flags2, MovementVersionTraits<Version>::flags2BitWidth);
                    }
                    else
                    {
                        if constexpr (MovementVersionTraits<Version>::flags2BitWidth == 8)
                            data << static_cast<uint8_t>(movementInfo.flags2);
                        else if constexpr (MovementVersionTraits<Version>::flags2BitWidth == 32)
                            data << static_cast<uint32_t>(movementInfo.flags2);
                        else
                            data << movementInfo.flags2;
                    }
                }
            } break;

            case MovementOp::PosX:            data << movementInfo.position.x; break;
            case MovementOp::PosY:            data << movementInfo.position.y; break;
            case MovementOp::PosZ:            data << movementInfo.position.z; break;
            case MovementOp::Orientation:     data << LocationVector::normalizeOrientation(movementInfo.position.o); break;
            case MovementOp::Timestamp:       data << Util::getMSTime(); break;
            case MovementOp::Pitch:           data << movementInfo.pitch_rate; break;
            case MovementOp::FallTime:        data << movementInfo.fall_time; break;
            case MovementOp::SplineElevation: data << movementInfo.spline_elevation; break;

            case MovementOp::JumpVelocity: data << movementInfo.jump_info.velocity; break;
            case MovementOp::JumpSin:      data << movementInfo.jump_info.sinAngle; break;
            case MovementOp::JumpCos:      data << movementInfo.jump_info.cosAngle; break;
            case MovementOp::JumpXYSpeed:  data << movementInfo.jump_info.xyspeed; break;

            case MovementOp::CollisionHeight: data << movementInfo.collisionHeight; break;

            case MovementOp::TGuid:
            {
                if constexpr (Version == WoW::Expansion::_Vanilla || Version == WoW::Expansion::_TBC)
                    data << uint64_t(movementInfo.transport_guid.getRawGuid());
                else
                    data << movementInfo.transport_guid;
            } break;
            case MovementOp::TGuidBit0: data.writeBit(movementInfo.transport_guid[0]); break;
            case MovementOp::TGuidBit1: data.writeBit(movementInfo.transport_guid[1]); break;
            case MovementOp::TGuidBit2: data.writeBit(movementInfo.transport_guid[2]); break;
            case MovementOp::TGuidBit3: data.writeBit(movementInfo.transport_guid[3]); break;
            case MovementOp::TGuidBit4: data.writeBit(movementInfo.transport_guid[4]); break;
            case MovementOp::TGuidBit5: data.writeBit(movementInfo.transport_guid[5]); break;
            case MovementOp::TGuidBit6: data.writeBit(movementInfo.transport_guid[6]); break;
            case MovementOp::TGuidBit7: data.writeBit(movementInfo.transport_guid[7]); break;

            case MovementOp::TGuidByte0: data.writeByteSeq(movementInfo.transport_guid[0]); break;
            case MovementOp::TGuidByte1: data.writeByteSeq(movementInfo.transport_guid[1]); break;
            case MovementOp::TGuidByte2: data.writeByteSeq(movementInfo.transport_guid[2]); break;
            case MovementOp::TGuidByte3: data.writeByteSeq(movementInfo.transport_guid[3]); break;
            case MovementOp::TGuidByte4: data.writeByteSeq(movementInfo.transport_guid[4]); break;
            case MovementOp::TGuidByte5: data.writeByteSeq(movementInfo.transport_guid[5]); break;
            case MovementOp::TGuidByte6: data.writeByteSeq(movementInfo.transport_guid[6]); break;
            case MovementOp::TGuidByte7: data.writeByteSeq(movementInfo.transport_guid[7]); break;

            case MovementOp::TPosX:        data << movementInfo.transport_position.x; break;
            case MovementOp::TPosY:        data << movementInfo.transport_position.y; break;
            case MovementOp::TPosZ:        data << movementInfo.transport_position.z; break;
            case MovementOp::TOrientation: data << LocationVector::normalizeOrientation(movementInfo.transport_position.o); break;
            case MovementOp::TTime:        data << movementInfo.transport_time; break;
            case MovementOp::TTime2:       data << movementInfo.transport_time2; break;
            case MovementOp::TTime3:       data << movementInfo.transport_time3; break;
            case MovementOp::TSeat:        data << movementInfo.transport_seat; break;

            case MovementOp::HasTransport:       data.writeBit(movementInfo.hasTransportData); break;
            case MovementOp::HasFallData:        data.writeBit(movementInfo.status_info.hasFallData); break;
            case MovementOp::HasFallDirection:   data.writeBit(movementInfo.status_info.hasFallDirection); break;
            case MovementOp::HasOrientation:     data.writeBit(!movementInfo.status_info.hasOrientation); break;
            case MovementOp::HasPitch:           data.writeBit(!movementInfo.status_info.hasPitch); break;
            case MovementOp::HasSpline:          data.writeBit(movementInfo.status_info.hasSpline); break;
            case MovementOp::HasSplineElevation: data.writeBit(!movementInfo.status_info.hasSplineElevation); break;
            case MovementOp::HasTimestamp:       data.writeBit(!movementInfo.status_info.hasTimeStamp); break;
            case MovementOp::HasMovementFlags:   data.writeBit(!movementInfo.hasMovementFlags); break;
            case MovementOp::HasMovementFlags2:  data.writeBit(!movementInfo.hasMovementFlags2); break;
            case MovementOp::HasTransportTime2:  data.writeBit(movementInfo.status_info.hasTransportTime2); break;
            case MovementOp::HasTransportTime3:  data.writeBit(movementInfo.status_info.hasTransportTime3); break;
            case MovementOp::HasCount:           data.writeBit(!movementInfo.hasCount); break;

            case MovementOp::ForcesCount: data.writeBits(0, 22); break;

            case MovementOp::Count: data << static_cast<uint32_t>(0); break;
            case MovementOp::NewSpeed: data << movementInfo.newSpeed; break;

            case MovementOp::SkipForcesCountUInt32:
                {
                    //for (uint32_t i = 0; i < movementInfo.forcesCount; ++i)
                    //    data << uint32_t(0);
                } break;

            case MovementOp::WriteBit0: data.writeBit(0); break;
            case MovementOp::WriteBit1: data.writeBit(1); break;
            case MovementOp::WriteUInt32_0: data << static_cast<uint32_t>(0); break;
            case MovementOp::WriteUInt8_1: data << static_cast<uint8_t>(1); break;
            case MovementOp::WriteFloat1: data << static_cast<float>(1.0f); break;
            case MovementOp::FlushBits: data.flushBits(); break;

            case MovementOp::Guid128: data << movementInfo.guid.toGuid128(worldConfig.getGuidRealmId(), movementInfo.mapId); break;
            case MovementOp::TGuid128: data << movementInfo.transport_guid.toGuid128(worldConfig.getGuidRealmId(), movementInfo.mapId); break;
            case MovementOp::RemovedForcesCount: data << static_cast<uint32_t>(0); break;
            case MovementOp::RemovedForces: break;
            case MovementOp::Flags3:      data << uint32_t(0); break;
            case MovementOp::Flags64:     data << movementFlags64(movementInfo.flags, movementInfo.flags2); break;
            case MovementOp::GravityModifier: data << float(1.0f); break;
            case MovementOp::HasInertia:  data.writeBit(false); break;
            case MovementOp::SkipInertia: break;
            case MovementOp::SkipInertiaId: break;
            case MovementOp::HasStandingOnGameObject: data.writeBit(false); break;
            case MovementOp::SkipStandingOnGameObject: break;
            case MovementOp::HasAdvFlying: data.writeBit(false); break;
            case MovementOp::SkipAdvFlying: break;
            case MovementOp::HasDriveStatus: data.writeBit(false); break;
            case MovementOp::SkipDriveStatus: break;
            case MovementOp::AlignBits: data.flushBits(); break;
            default:
                break;
        }
    }

    static std::span<MovementStep const> getDescriptor(uint32_t opcode, bool read)
    {
        if constexpr (Version == WoW::Expansion::_Vanilla)
            return getClassicMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_TBC)
            return getTbcMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_WotLK)
            return getWotlkMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_Cata)
            return getCataMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_WoD)
            return getWoDMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_Legion)
            return getLegionMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_BfA)
            return getBfAMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_Shadowlands)
            return getShadowlandsMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_Dragonflight)
            return getDragonflightMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_TheWarWithin)
            return getTheWarWithinMovementDescriptor(opcode, read);
        else if constexpr (Version == WoW::Expansion::_Midnight)
            return getMidnightMovementDescriptor(opcode, read);
        else
            return getMopMovementDescriptor(opcode, read);
    }
};
