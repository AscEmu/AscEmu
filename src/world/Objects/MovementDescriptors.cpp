/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "MovementDescriptors.hpp"
#include "Version/VersionRegistry.hpp"

namespace
{
    static constexpr MovementStep kUnknownDescriptorStorage[] =
    {
        { MovementOp::End }
    };

    static constexpr std::array ClassicDefaultMovement
    {
        MovementStep{ MovementOp::Guid, Cond::NoReadOptWrite },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array ClassicForceSpeedChangeACK
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },

        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array LegacyForceSpeedChange
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array ClassicMoveSetSpeed
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array LegacySplineSetSpeed
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array LegacySetUnsetMoveDescriptor
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array LegacySplineSetUnsetMoveDescriptor
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array TBCDefaultMovement
    {
        MovementStep{ MovementOp::Guid, Cond::NoReadOptWrite },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array TBCForceSpeedChangeACK
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },

        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array TBCWotLKForceSpeedChange
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::WriteUInt8_1 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };
    static constexpr std::array TBCMoveSetSpeed
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array WotLKDefaultMovement
    {
        MovementStep{ MovementOp::Guid, Cond::ReadOptWrite },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array WotLKForceSpeedChangeACK
    {
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },

        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array WotLKMoveSetSpeed
    {
        MovementStep{ MovementOp::Guid },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },

        MovementStep{ MovementOp::TGuid, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },

        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::FallTime },

        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallData },

        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_CAST_SPELL_CMSG_PET_CAST_SPELL_CMSG_USE_ITEMDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_CHNG_TRANSPORTDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_FALL_LANDDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_FALL_RESETDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_JUMPDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_SET_CAN_FLY_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_MOVE_ROOT_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_MOVE_UNROOT_ACKDescriptor
    {
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_FEATHER_FALL_ACKDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_HOVER_ACKDescriptor
    {
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_WATER_WALK_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_FACINGDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_PITCHDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_RUN_MODEDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_WALK_MODEDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_SPLINE_DONEDescriptor
    {
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_BACKWARDDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_FORWARDDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_STRAFE_LEFTDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_STRAFE_RIGHTDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_TURN_LEFTDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_TURN_RIGHTDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_STOPDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_STOP_STRAFEDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_STOP_TURNDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_ASCENDDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_DESCENDDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_SWIMDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_STOP_SWIMDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_STOP_ASCENDDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_PITCH_DOWNDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_START_PITCH_UPDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_STOP_PITCHDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_HEARTBEATDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_KNOCK_BACK_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_WALK_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_RUN_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_SWIM_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },

        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },

        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },

        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },

        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },

        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },

        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    [[maybe_unused]] static constexpr std::array CataCMSG_FORCE_TURN_RATE_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_FLIGHT_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTimestamp },

        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },

        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },

        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },

        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },

        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },

        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    [[maybe_unused]] static constexpr std::array CataCMSG_FORCE_PITCH_RATE_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_WALK_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },

        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_RUN_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },

        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_RUN_BACK_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },

        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_SWIM_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },

        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_SWIM_BACK_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },

        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_TURN_RATE_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },

        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_FLIGHT_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },

        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_FLIGHT_BACK_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },

        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_PITCH_RATE_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },

        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_WALK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit6 },
        MovementStep{ MovementOp::TGuidBit3 },
        MovementStep{ MovementOp::TGuidBit2 },
        MovementStep{ MovementOp::TGuidBit0 },
        MovementStep{ MovementOp::TGuidBit4 },
        MovementStep{ MovementOp::TGuidBit7 },
        MovementStep{ MovementOp::TGuidBit1 },
        MovementStep{ MovementOp::TGuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasFallDirection },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_RUN_SPEEDDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_RUN_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::PosZ },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_SWIM_SPEEDDescriptor
    {
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_SWIM_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },

        MovementStep{ MovementOp::End }
    };

    [[maybe_unused]] static constexpr std::array CataMSG_MOVE_SET_TURN_RATEDescriptor
    {
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_FLIGHT_SPEEDDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte3 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataMSG_MOVE_SET_FLIGHT_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::WriteBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },

        MovementStep{ MovementOp::End }
    };

    [[maybe_unused]] static constexpr std::array CataMSG_MOVE_SET_PITCH_RATEDescriptor
    {
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_WALK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_RUN_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_RUN_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_SWIM_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_SWIM_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_TURN_RATEDescriptor
    {
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_FLIGHT_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_FLIGHT_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_SET_PITCH_RATEDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte4 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_UNSET_CAN_FLYDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_SET_CAN_FLYDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_MOVE_ROOTDescriptor
    {
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_FORCE_MOVE_UNROOTDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_GRAVITY_DISABLEDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_GRAVITY_ENABLEDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_SET_HOVERDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_UNSET_HOVERDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_NORMAL_FALLDescriptor
    {
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_FEATHER_FALLDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_LAND_WALKDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_WATER_WALKDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_WATER_WALKDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_LAND_WALKDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_FEATHER_FALLDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_NORMAL_FALLDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_SET_HOVERDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_UNSET_HOVERDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_SET_FLYINGDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_UNSET_FLYINGDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_ROOTDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_UNROOTDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_START_SWIMDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_STOP_SWIMDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_GRAVITY_DISABLEDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_GRAVITY_ENABLEDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_SET_WALK_MODEDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_SPLINE_MOVE_SET_RUN_MODEDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_NOT_ACTIVE_MOVERDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_DISMISS_CONTROLLED_VEHICLEDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataCMSG_MOVE_SET_CAN_FLYDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    [[maybe_unused]] static constexpr std::array MopCMSG_CAST_SPELL_CMSG_PET_CAST_SPELL_CMSG_USE_ITEMDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_CHNG_TRANSPORTDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_FALL_LANDDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_FALL_RESETDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_JUMPDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_SET_CAN_FLY_ACKDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_MOVE_ROOT_ACKDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_MOVE_UNROOT_ACKDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_FEATHER_FALL_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_HOVER_ACKDescriptor
    {
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_WATER_WALK_ACKDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_FACINGDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_PITCHDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_RUN_MODEDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_WALK_MODEDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_SPLINE_DONEDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_BACKWARDDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_FORWARDDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_STRAFE_LEFTDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_STRAFE_RIGHTDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_TURN_LEFTDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_TURN_RIGHTDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_STOPDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_STOP_STRAFEDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_STOP_TURNDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_ASCENDDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_DESCENDDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_SWIMDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_STOP_SWIMDescriptor
    {
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_STOP_ASCENDDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_PITCH_DOWNDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_START_PITCH_UPDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_STOP_PITCHDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_HEARTBEATDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_KNOCK_BACK_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_WALK_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },

        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_RUN_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },

        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },

        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_SWIM_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },

        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },

        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_TURN_RATE_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },

        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_FLIGHT_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },

        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },

        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_FORCE_PITCH_RATE_CHANGE_ACKDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },

        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_WALK_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },

        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_RUN_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },

        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_RUN_BACK_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },

        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte6 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_SWIM_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },

        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_SWIM_BACK_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },

        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_TURN_RATE_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },

        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::GuidByte1 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_FLIGHT_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },

        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_FLIGHT_BACK_SPEED_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },

        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_PITCH_RATE_CHANGEDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },

        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::WriteUInt32_0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_WALK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte0 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_RUN_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte4 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_RUN_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_SWIM_SPEEDDescriptor
    {
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_SWIM_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte6 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_TURN_RATEDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::PosZ },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_FLIGHT_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte3 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_FLIGHT_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::PosZ },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopMSG_MOVE_SET_PITCH_RATEDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::SkipUInt32 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_WALK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_RUN_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_RUN_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte0 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_SWIM_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_SWIM_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::NewSpeed },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_TURN_RATEDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_FLIGHT_SPEEDDescriptor
    {
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_FLIGHT_BACK_SPEEDDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_SET_PITCH_RATEDescriptor
    {
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },

        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_UNSET_CAN_FLYDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_SET_CAN_FLYDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_MOVE_ROOTDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_FORCE_MOVE_UNROOTDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_GRAVITY_DISABLEDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_GRAVITY_ENABLEDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_SET_HOVERDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_UNSET_HOVERDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_NORMAL_FALLDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_FEATHER_FALLDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_LAND_WALKDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_MOVE_WATER_WALKDescriptor
    {
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_WATER_WALKDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_LAND_WALKDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_FEATHER_FALLDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_NORMAL_FALLDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_SET_HOVERDescriptor
    {
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_UNSET_HOVERDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_SET_FLYINGDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_UNSET_FLYINGDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_ROOTDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_UNROOTDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_START_SWIMDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_STOP_SWIMDescriptor
    {
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_GRAVITY_DISABLEDescriptor
    {
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_GRAVITY_ENABLEDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_SET_WALK_MODEDescriptor
    {
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_SPLINE_MOVE_SET_RUN_MODEDescriptor
    {
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_NOT_ACTIVE_MOVERDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_DISMISS_CONTROLLED_VEHICLEDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_SET_FLYDescriptor
    {
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::SkipForcesCountUInt32 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::SkipUInt32, Cond::HasCount },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopCMSG_MOVE_SET_CAN_FLYDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::SkipBit },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::FallTime, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_MOVE_UPDATE_KNOCK_BACKDescriptor
    {
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array CataSMSG_PLAYER_MOVEDescriptor
    {
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MopSMSG_PLAYER_MOVEDescriptor
    {
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::End }
    };

    // SMSG_MOVE_UPDATE_COLLISION_HEIGHT (Cata only - does not exist in WotLK; broadcast to nearby
    // observers when a unit's collision height changes, carries a single extra float (new height)
    // spliced into an otherwise-standard MovementInfo snapshot)
    static constexpr std::array CataSMSG_MOVE_UPDATE_COLLISION_HEIGHTDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::CollisionHeight },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::WriteBit0 }, // MSEHasHeightChangeFailed - not tracked by AscEmu, always "not failed"
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::End }
    };

    // SMSG_MOVE_UPDATE_COLLISION_HEIGHT (Mop) - broadcast to nearby observers when a unit's collision
    // height changes. Carries two extra floats spliced into an otherwise-standard MovementInfo snapshot:
    // first Scale (always 1.0f, AscEmu does not track a live scale value for this), then the new height.
    // Reference sequence has no explicit flush token; an explicit FlushBits is inserted here right after
    // the last consecutive bit-write, matching this codebase's convention (see MovementCodec.hpp notes).
    // MSEForces (a stubbed no-op in the reference that writes zero bytes) is intentionally omitted.
    static constexpr std::array MopSMSG_MOVE_UPDATE_COLLISION_HEIGHTDescriptor
    {
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasOrientation },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::HasTimestamp },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::HasCount },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::ForcesCount },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::FlushBits },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::WriteFloat1 }, // Scale (always 1.0f)
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::Count, Cond::HasCount },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::CollisionHeight }, // Height
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::End }
    };

    // SMSG_MOVE_TELEPORT: sent to the teleported player, answered with CMSG_MOVE_TELEPORT_ACK
    static constexpr std::array MopMSG_MOVE_TELEPORTDescriptor
    {
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::GuidBit5 },
        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::GuidBit1 },
        MovementStep{ MovementOp::WriteBit0 },

        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::GuidByte1 },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::End }
    };

    // SMSG_MOVE_UPDATE_TELEPORT: sent to the players around the teleported unit
    static constexpr std::array MopSMSG_MOVE_UPDATE_TELEPORTDescriptor
    {
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::HasOrientation },

        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit2 },
        MovementStep{ MovementOp::GuidBit4 },
        MovementStep{ MovementOp::GuidBit6 },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::GuidBit0 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::GuidBit5 },

        MovementStep{ MovementOp::TGuidBit1, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit4, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit0, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit6, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidBit2, Cond::HasTransport },

        MovementStep{ MovementOp::WriteBit0 },

        MovementStep{ MovementOp::GuidBit7 },
        MovementStep{ MovementOp::GuidBit3 },
        MovementStep{ MovementOp::HasPitch },
        MovementStep{ MovementOp::HasMovementFlags2 },
        MovementStep{ MovementOp::HasTimestamp },

        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::Flags2, Cond::HasMovementFlags2 },
        MovementStep{ MovementOp::HasSplineElevation },
        MovementStep{ MovementOp::Flags, Cond::HasMovementFlags },
        MovementStep{ MovementOp::GuidBit1 },

        MovementStep{ MovementOp::GuidByte7 },
        MovementStep{ MovementOp::TGuidByte3, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte4, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::TGuidByte1, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte7, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte0, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte6, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte5, Cond::HasTransport },
        MovementStep{ MovementOp::TGuidByte2, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },

        MovementStep{ MovementOp::GuidByte6 },
        MovementStep{ MovementOp::Pitch, Cond::HasPitch },
        MovementStep{ MovementOp::SplineElevation, Cond::HasSplineElevation },
        MovementStep{ MovementOp::Orientation, Cond::HasOrientation },
        MovementStep{ MovementOp::GuidByte2 },
        MovementStep{ MovementOp::GuidByte3 },
        MovementStep{ MovementOp::GuidByte1 },

        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },

        MovementStep{ MovementOp::GuidByte5 },
        MovementStep{ MovementOp::GuidByte4 },
        MovementStep{ MovementOp::Timestamp, Cond::HasTimestamp },
        MovementStep{ MovementOp::GuidByte0 },
        MovementStep{ MovementOp::End }
    };

    // 7.3.5: every movement opcode of the client and the movement update for other clients share one layout
    static constexpr std::array LegionMovementInfoDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::End }
    };

    // movement info and the speed: other clients are told the new speed of a player
    static constexpr std::array LegionUpdateSpeedDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    // movement info and the sequence the client acknowledges
    static constexpr std::array LegionAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array LegionSpeedAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    // mover, sequence, speed: the moving player is told its new speed
    static constexpr std::array LegionSetSpeedDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    // mover, speed: units moved by the server
    static constexpr std::array LegionSplineSetSpeedDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    // mover, sequence: the moving player is told a changed movement flag
    static constexpr std::array LegionSetFlagDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    // mover: units moved by the server
    static constexpr std::array LegionSplineSetFlagDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::End }
    };
}

std::span<MovementStep const> const UnknownDescriptor = kUnknownDescriptorStorage;

std::span<MovementStep const> getClassicMovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_Vanilla);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return ClassicForceSpeedChangeACK;
        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_RUN_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
        case SMSG_FORCE_TURN_RATE_CHANGE:
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return LegacyForceSpeedChange;
        case MSG_MOVE_SET_WALK_SPEED:
        case MSG_MOVE_SET_RUN_SPEED:
        case MSG_MOVE_SET_RUN_BACK_SPEED:
        case MSG_MOVE_SET_SWIM_SPEED:
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
        case MSG_MOVE_SET_TURN_RATE:
        case MSG_MOVE_SET_FLIGHT_SPEED:
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
        case MSG_MOVE_SET_PITCH_RATE:
            return ClassicMoveSetSpeed;
        case SMSG_SPLINE_SET_WALK_SPEED:
        case SMSG_SPLINE_SET_RUN_SPEED:
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
        case SMSG_SPLINE_SET_SWIM_SPEED:
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
        case SMSG_SPLINE_SET_TURN_RATE:
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
        case SMSG_SPLINE_SET_PITCH_RATE:
            return LegacySplineSetSpeed;
        case SMSG_MOVE_UNSET_CAN_FLY:
        case SMSG_MOVE_SET_CAN_FLY:
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT:
        case SMSG_MOVE_GRAVITY_DISABLE:
        case SMSG_MOVE_GRAVITY_ENABLE:
        case SMSG_MOVE_SET_HOVER:
        case SMSG_MOVE_UNSET_HOVER:
        case SMSG_MOVE_NORMAL_FALL:
        case SMSG_MOVE_FEATHER_FALL:
        case SMSG_MOVE_LAND_WALK:
        case SMSG_MOVE_WATER_WALK:
            return LegacySetUnsetMoveDescriptor;
        case SMSG_SPLINE_MOVE_WATER_WALK:
        case SMSG_SPLINE_MOVE_LAND_WALK:
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
        case SMSG_SPLINE_MOVE_SET_HOVER:
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
        case SMSG_SPLINE_MOVE_SET_FLYING:
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
        case SMSG_SPLINE_MOVE_ROOT:
        case SMSG_SPLINE_MOVE_UNROOT:
        case SMSG_SPLINE_MOVE_START_SWIM:
        case SMSG_SPLINE_MOVE_STOP_SWIM:
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
            return LegacySplineSetUnsetMoveDescriptor;
        default:
            return ClassicDefaultMovement;
    }
}

std::span<MovementStep const> getTbcMovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_TBC);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return TBCForceSpeedChangeACK;
        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
        case SMSG_FORCE_TURN_RATE_CHANGE:
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return LegacyForceSpeedChange;
        case SMSG_FORCE_RUN_SPEED_CHANGE:
            return TBCWotLKForceSpeedChange;
        case MSG_MOVE_SET_WALK_SPEED:
        case MSG_MOVE_SET_RUN_SPEED:
        case MSG_MOVE_SET_RUN_BACK_SPEED:
        case MSG_MOVE_SET_SWIM_SPEED:
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
        case MSG_MOVE_SET_TURN_RATE:
        case MSG_MOVE_SET_FLIGHT_SPEED:
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
        case MSG_MOVE_SET_PITCH_RATE:
            return TBCMoveSetSpeed;
        case SMSG_SPLINE_SET_WALK_SPEED:
        case SMSG_SPLINE_SET_RUN_SPEED:
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
        case SMSG_SPLINE_SET_SWIM_SPEED:
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
        case SMSG_SPLINE_SET_TURN_RATE:
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
        case SMSG_SPLINE_SET_PITCH_RATE:
            return LegacySplineSetSpeed;
        case SMSG_MOVE_UNSET_CAN_FLY:
        case SMSG_MOVE_SET_CAN_FLY:
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT:
        case SMSG_MOVE_GRAVITY_DISABLE:
        case SMSG_MOVE_GRAVITY_ENABLE:
        case SMSG_MOVE_SET_HOVER:
        case SMSG_MOVE_UNSET_HOVER:
        case SMSG_MOVE_NORMAL_FALL:
        case SMSG_MOVE_FEATHER_FALL:
        case SMSG_MOVE_LAND_WALK:
        case SMSG_MOVE_WATER_WALK:
            return LegacySetUnsetMoveDescriptor;
        case SMSG_SPLINE_MOVE_WATER_WALK:
        case SMSG_SPLINE_MOVE_LAND_WALK:
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
        case SMSG_SPLINE_MOVE_SET_HOVER:
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
        case SMSG_SPLINE_MOVE_SET_FLYING:
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
        case SMSG_SPLINE_MOVE_ROOT:
        case SMSG_SPLINE_MOVE_UNROOT:
        case SMSG_SPLINE_MOVE_START_SWIM:
        case SMSG_SPLINE_MOVE_STOP_SWIM:
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
            return LegacySplineSetUnsetMoveDescriptor;
        default:
            return TBCDefaultMovement;
    }
}

std::span<MovementStep const> getWotlkMovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_WotLK);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return WotLKForceSpeedChangeACK;
        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
        case SMSG_FORCE_TURN_RATE_CHANGE:
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return LegacyForceSpeedChange;
        case SMSG_FORCE_RUN_SPEED_CHANGE:
            return TBCWotLKForceSpeedChange;
        case MSG_MOVE_SET_WALK_SPEED:
        case MSG_MOVE_SET_RUN_SPEED:
        case MSG_MOVE_SET_RUN_BACK_SPEED:
        case MSG_MOVE_SET_SWIM_SPEED:
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
        case MSG_MOVE_SET_TURN_RATE:
        case MSG_MOVE_SET_FLIGHT_SPEED:
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
        case MSG_MOVE_SET_PITCH_RATE:
            return WotLKMoveSetSpeed;
        case SMSG_SPLINE_SET_WALK_SPEED:
        case SMSG_SPLINE_SET_RUN_SPEED:
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
        case SMSG_SPLINE_SET_SWIM_SPEED:
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
        case SMSG_SPLINE_SET_TURN_RATE:
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
        case SMSG_SPLINE_SET_PITCH_RATE:
            return LegacySplineSetSpeed;
        case SMSG_MOVE_UNSET_CAN_FLY:
        case SMSG_MOVE_SET_CAN_FLY:
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT:
        case SMSG_MOVE_GRAVITY_DISABLE:
        case SMSG_MOVE_GRAVITY_ENABLE:
        case SMSG_MOVE_SET_HOVER:
        case SMSG_MOVE_UNSET_HOVER:
        case SMSG_MOVE_NORMAL_FALL:
        case SMSG_MOVE_FEATHER_FALL:
        case SMSG_MOVE_LAND_WALK:
        case SMSG_MOVE_WATER_WALK:
            return LegacySetUnsetMoveDescriptor;
        case SMSG_SPLINE_MOVE_WATER_WALK:
        case SMSG_SPLINE_MOVE_LAND_WALK:
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
        case SMSG_SPLINE_MOVE_SET_HOVER:
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
        case SMSG_SPLINE_MOVE_SET_FLYING:
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
        case SMSG_SPLINE_MOVE_ROOT:
        case SMSG_SPLINE_MOVE_UNROOT:
        case SMSG_SPLINE_MOVE_START_SWIM:
        case SMSG_SPLINE_MOVE_STOP_SWIM:
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
            return LegacySplineSetUnsetMoveDescriptor;
        default:
            return WotLKDefaultMovement;
    }
}

std::span<MovementStep const> getCataMovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_Cata);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case CMSG_CAST_SPELL:
        case CMSG_PET_CAST_SPELL:
        case CMSG_USE_ITEM:
            return CataCMSG_CAST_SPELL_CMSG_PET_CAST_SPELL_CMSG_USE_ITEMDescriptor;
        case CMSG_MOVE_CHNG_TRANSPORT:
            return CataCMSG_MOVE_CHNG_TRANSPORTDescriptor;
        case MSG_MOVE_FALL_LAND:
            return CataMSG_MOVE_FALL_LANDDescriptor;
        case CMSG_MOVE_FALL_RESET:
            return CataCMSG_MOVE_FALL_RESETDescriptor;
        case MSG_MOVE_JUMP:
            return CataMSG_MOVE_JUMPDescriptor;
        case CMSG_MOVE_SET_CAN_FLY_ACK:
            return CataCMSG_MOVE_SET_CAN_FLY_ACKDescriptor;
        case CMSG_FORCE_MOVE_ROOT_ACK:
            return CataCMSG_FORCE_MOVE_ROOT_ACKDescriptor;
        case CMSG_FORCE_MOVE_UNROOT_ACK:
            return CataCMSG_FORCE_MOVE_UNROOT_ACKDescriptor;
        case CMSG_MOVE_FEATHER_FALL_ACK:
            return CataCMSG_MOVE_FEATHER_FALL_ACKDescriptor;
        case CMSG_MOVE_HOVER_ACK:
            return CataCMSG_MOVE_HOVER_ACKDescriptor;
        case CMSG_MOVE_WATER_WALK_ACK:
            return CataCMSG_MOVE_WATER_WALK_ACKDescriptor;
        case MSG_MOVE_SET_FACING:
            return CataMSG_MOVE_SET_FACINGDescriptor;
        case MSG_MOVE_SET_PITCH:
            return CataMSG_MOVE_SET_PITCHDescriptor;
        case MSG_MOVE_SET_RUN_MODE:
            return CataMSG_MOVE_SET_RUN_MODEDescriptor;
        case MSG_MOVE_SET_WALK_MODE:
            return CataMSG_MOVE_SET_WALK_MODEDescriptor;
        case CMSG_MOVE_SPLINE_DONE:
            return CataCMSG_MOVE_SPLINE_DONEDescriptor;
        case MSG_MOVE_START_BACKWARD:
            return CataMSG_MOVE_START_BACKWARDDescriptor;
        case MSG_MOVE_START_FORWARD:
            return CataMSG_MOVE_START_FORWARDDescriptor;
        case MSG_MOVE_START_STRAFE_LEFT:
            return CataMSG_MOVE_START_STRAFE_LEFTDescriptor;
        case MSG_MOVE_START_STRAFE_RIGHT:
            return CataMSG_MOVE_START_STRAFE_RIGHTDescriptor;
        case MSG_MOVE_START_TURN_LEFT:
            return CataMSG_MOVE_START_TURN_LEFTDescriptor;
        case MSG_MOVE_START_TURN_RIGHT:
            return CataMSG_MOVE_START_TURN_RIGHTDescriptor;
        case MSG_MOVE_STOP:
            return CataMSG_MOVE_STOPDescriptor;
        case MSG_MOVE_STOP_STRAFE:
            return CataMSG_MOVE_STOP_STRAFEDescriptor;
        case MSG_MOVE_STOP_TURN:
            return CataMSG_MOVE_STOP_TURNDescriptor;
        case MSG_MOVE_START_ASCEND:
            return CataMSG_MOVE_START_ASCENDDescriptor;
        case MSG_MOVE_START_DESCEND:
            return CataMSG_MOVE_START_DESCENDDescriptor;
        case MSG_MOVE_START_SWIM:
            return CataMSG_MOVE_START_SWIMDescriptor;
        case MSG_MOVE_STOP_SWIM:
            return CataMSG_MOVE_STOP_SWIMDescriptor;
        case MSG_MOVE_STOP_ASCEND:
            return CataMSG_MOVE_STOP_ASCENDDescriptor;
        case MSG_MOVE_START_PITCH_DOWN:
            return CataMSG_MOVE_START_PITCH_DOWNDescriptor;
        case MSG_MOVE_START_PITCH_UP:
            return CataMSG_MOVE_START_PITCH_UPDescriptor;
        case MSG_MOVE_STOP_PITCH:
            return CataMSG_MOVE_STOP_PITCHDescriptor;
        case MSG_MOVE_HEARTBEAT:
            return CataMSG_MOVE_HEARTBEATDescriptor;
        case CMSG_MOVE_KNOCK_BACK_ACK:
            return CataCMSG_MOVE_KNOCK_BACK_ACKDescriptor;
        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
            return CataCMSG_FORCE_WALK_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
            return CataCMSG_FORCE_RUN_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
            return CataCMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
            return CataCMSG_FORCE_SWIM_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
            return CataCMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACKDescriptor;
        /*case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
            return CataCMSG_FORCE_TURN_RATE_CHANGE_ACKDescriptor;*/
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
            return CataCMSG_FORCE_FLIGHT_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
            return CataCMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACKDescriptor;
        /*case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return CataCMSG_FORCE_PITCH_RATE_CHANGE_ACKDescriptor;*/
        case SMSG_FORCE_WALK_SPEED_CHANGE:
            return CataSMSG_FORCE_WALK_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_RUN_SPEED_CHANGE:
            return CataSMSG_FORCE_RUN_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
            return CataSMSG_FORCE_RUN_BACK_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
            return CataSMSG_FORCE_SWIM_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
            return CataSMSG_FORCE_SWIM_BACK_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_TURN_RATE_CHANGE:
            return CataSMSG_FORCE_TURN_RATE_CHANGEDescriptor;
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
            return CataSMSG_FORCE_FLIGHT_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
            return CataSMSG_FORCE_FLIGHT_BACK_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return CataSMSG_FORCE_PITCH_RATE_CHANGEDescriptor;
        case MSG_MOVE_SET_WALK_SPEED:
            return CataMSG_MOVE_SET_WALK_SPEEDDescriptor;
        case MSG_MOVE_SET_RUN_SPEED:
            return CataMSG_MOVE_SET_RUN_SPEEDDescriptor;
        case MSG_MOVE_SET_RUN_BACK_SPEED:
            return CataMSG_MOVE_SET_RUN_BACK_SPEEDDescriptor;
        case MSG_MOVE_SET_SWIM_SPEED:
            return CataMSG_MOVE_SET_SWIM_SPEEDDescriptor;
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
            return CataMSG_MOVE_SET_SWIM_BACK_SPEEDDescriptor;
        /*case MSG_MOVE_SET_TURN_RATE:
            return CataMSG_MOVE_SET_TURN_RATEDescriptor;*/
        case MSG_MOVE_SET_FLIGHT_SPEED:
            return CataMSG_MOVE_SET_FLIGHT_SPEEDDescriptor;
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
            return CataMSG_MOVE_SET_FLIGHT_BACK_SPEEDDescriptor;
        /*case MSG_MOVE_SET_PITCH_RATE:
            return CataMSG_MOVE_SET_PITCH_RATEDescriptor;*/
        case SMSG_SPLINE_SET_WALK_SPEED:
            return CataSMSG_SPLINE_SET_WALK_SPEEDDescriptor;
        case SMSG_SPLINE_SET_RUN_SPEED:
            return CataSMSG_SPLINE_SET_RUN_SPEEDDescriptor;
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
            return CataSMSG_SPLINE_SET_RUN_BACK_SPEEDDescriptor;
        case SMSG_SPLINE_SET_SWIM_SPEED:
            return CataSMSG_SPLINE_SET_SWIM_SPEEDDescriptor;
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
            return CataSMSG_SPLINE_SET_SWIM_BACK_SPEEDDescriptor;
        case SMSG_SPLINE_SET_TURN_RATE:
            return CataSMSG_SPLINE_SET_TURN_RATEDescriptor;
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
            return CataSMSG_SPLINE_SET_FLIGHT_SPEEDDescriptor;
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
            return CataSMSG_SPLINE_SET_FLIGHT_BACK_SPEEDDescriptor;
        case SMSG_SPLINE_SET_PITCH_RATE:
            return CataSMSG_SPLINE_SET_PITCH_RATEDescriptor;
        case SMSG_MOVE_UNSET_CAN_FLY:
            return CataSMSG_MOVE_UNSET_CAN_FLYDescriptor;
        case SMSG_MOVE_SET_CAN_FLY:
            return CataSMSG_MOVE_SET_CAN_FLYDescriptor;
        case SMSG_FORCE_MOVE_ROOT:
            return CataSMSG_FORCE_MOVE_ROOTDescriptor;
        case SMSG_FORCE_MOVE_UNROOT:
            return CataSMSG_FORCE_MOVE_UNROOTDescriptor;
        case SMSG_MOVE_GRAVITY_DISABLE:
            return CataSMSG_MOVE_GRAVITY_DISABLEDescriptor;
        case SMSG_MOVE_GRAVITY_ENABLE:
            return CataSMSG_MOVE_GRAVITY_ENABLEDescriptor;
        case SMSG_MOVE_SET_HOVER:
            return CataSMSG_MOVE_SET_HOVERDescriptor;
        case SMSG_MOVE_UNSET_HOVER:
            return CataSMSG_MOVE_UNSET_HOVERDescriptor;
        case SMSG_MOVE_NORMAL_FALL:
            return CataSMSG_MOVE_NORMAL_FALLDescriptor;
        case SMSG_MOVE_FEATHER_FALL:
            return CataSMSG_MOVE_FEATHER_FALLDescriptor;
        case SMSG_MOVE_LAND_WALK:
            return CataSMSG_MOVE_LAND_WALKDescriptor;
        case SMSG_MOVE_WATER_WALK:
            return CataSMSG_MOVE_WATER_WALKDescriptor;
        case SMSG_SPLINE_MOVE_WATER_WALK:
            return CataSMSG_SPLINE_MOVE_WATER_WALKDescriptor;
        case SMSG_SPLINE_MOVE_LAND_WALK:
            return CataSMSG_SPLINE_MOVE_LAND_WALKDescriptor;
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
            return CataSMSG_SPLINE_MOVE_FEATHER_FALLDescriptor;
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
            return CataSMSG_SPLINE_MOVE_NORMAL_FALLDescriptor;
        case SMSG_SPLINE_MOVE_SET_HOVER:
            return CataSMSG_SPLINE_MOVE_SET_HOVERDescriptor;
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
            return CataSMSG_SPLINE_MOVE_UNSET_HOVERDescriptor;
        case SMSG_SPLINE_MOVE_SET_FLYING:
            return CataSMSG_SPLINE_MOVE_SET_FLYINGDescriptor;
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
            return CataSMSG_SPLINE_MOVE_UNSET_FLYINGDescriptor;
        case SMSG_SPLINE_MOVE_ROOT:
            return CataSMSG_SPLINE_MOVE_ROOTDescriptor;
        case SMSG_SPLINE_MOVE_UNROOT:
            return CataSMSG_SPLINE_MOVE_UNROOTDescriptor;
        case SMSG_SPLINE_MOVE_START_SWIM:
            return CataSMSG_SPLINE_MOVE_START_SWIMDescriptor;
        case SMSG_SPLINE_MOVE_STOP_SWIM:
            return CataSMSG_SPLINE_MOVE_STOP_SWIMDescriptor;
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
            return CataSMSG_SPLINE_MOVE_GRAVITY_DISABLEDescriptor;
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
            return CataSMSG_SPLINE_MOVE_GRAVITY_ENABLEDescriptor;
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
            return CataSMSG_SPLINE_MOVE_SET_WALK_MODEDescriptor;
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
            return CataSMSG_SPLINE_MOVE_SET_RUN_MODEDescriptor;
        case CMSG_MOVE_NOT_ACTIVE_MOVER:
            return CataCMSG_MOVE_NOT_ACTIVE_MOVERDescriptor;
        case CMSG_DISMISS_CONTROLLED_VEHICLE:
            return CataCMSG_DISMISS_CONTROLLED_VEHICLEDescriptor;
        case CMSG_MOVE_SET_CAN_FLY:
            return CataCMSG_MOVE_SET_CAN_FLYDescriptor;
        case SMSG_MOVE_UPDATE_KNOCK_BACK:
            return CataSMSG_MOVE_UPDATE_KNOCK_BACKDescriptor;
        case SMSG_PLAYER_MOVE:
            return CataSMSG_PLAYER_MOVEDescriptor;
        case SMSG_MOVE_UPDATE_COLLISION_HEIGHT:
            return CataSMSG_MOVE_UPDATE_COLLISION_HEIGHTDescriptor;
        default:
            return UnknownDescriptor;
    }
}

std::span<MovementStep const> getMopMovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_Mop);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case CMSG_MOVE_CHNG_TRANSPORT:
            return MopCMSG_MOVE_CHNG_TRANSPORTDescriptor;
        case MSG_MOVE_FALL_LAND:
            return MopMSG_MOVE_FALL_LANDDescriptor;
        case CMSG_MOVE_FALL_RESET:
            return MopCMSG_MOVE_FALL_RESETDescriptor;
        case MSG_MOVE_JUMP:
            return MopMSG_MOVE_JUMPDescriptor;
        case CMSG_MOVE_SET_CAN_FLY_ACK:
            return MopCMSG_MOVE_SET_CAN_FLY_ACKDescriptor;
        case CMSG_FORCE_MOVE_ROOT_ACK:
            return MopCMSG_FORCE_MOVE_ROOT_ACKDescriptor;
        case CMSG_FORCE_MOVE_UNROOT_ACK:
            return MopCMSG_FORCE_MOVE_UNROOT_ACKDescriptor;
        case CMSG_MOVE_FEATHER_FALL_ACK:
            return MopCMSG_MOVE_FEATHER_FALL_ACKDescriptor;
        case CMSG_MOVE_HOVER_ACK:
            return MopCMSG_MOVE_HOVER_ACKDescriptor;
        case CMSG_MOVE_WATER_WALK_ACK:
            return MopCMSG_MOVE_WATER_WALK_ACKDescriptor;
        case MSG_MOVE_SET_FACING:
            return MopMSG_MOVE_SET_FACINGDescriptor;
        case MSG_MOVE_SET_PITCH:
            return MopMSG_MOVE_SET_PITCHDescriptor;
        case MSG_MOVE_SET_RUN_MODE:
            return MopMSG_MOVE_SET_RUN_MODEDescriptor;
        case MSG_MOVE_SET_WALK_MODE:
            return MopMSG_MOVE_SET_WALK_MODEDescriptor;
        case CMSG_MOVE_SPLINE_DONE:
            return MopCMSG_MOVE_SPLINE_DONEDescriptor;
        case MSG_MOVE_START_BACKWARD:
            return MopMSG_MOVE_START_BACKWARDDescriptor;
        case MSG_MOVE_START_FORWARD:
            return MopMSG_MOVE_START_FORWARDDescriptor;
        case MSG_MOVE_START_STRAFE_LEFT:
            return MopMSG_MOVE_START_STRAFE_LEFTDescriptor;
        case MSG_MOVE_START_STRAFE_RIGHT:
            return MopMSG_MOVE_START_STRAFE_RIGHTDescriptor;
        case MSG_MOVE_START_TURN_LEFT:
            return MopMSG_MOVE_START_TURN_LEFTDescriptor;
        case MSG_MOVE_START_TURN_RIGHT:
            return MopMSG_MOVE_START_TURN_RIGHTDescriptor;
        case MSG_MOVE_STOP:
            return MopMSG_MOVE_STOPDescriptor;
        case MSG_MOVE_STOP_STRAFE:
            return MopMSG_MOVE_STOP_STRAFEDescriptor;
        case MSG_MOVE_STOP_TURN:
            return MopMSG_MOVE_STOP_TURNDescriptor;
        case MSG_MOVE_START_ASCEND:
            return MopMSG_MOVE_START_ASCENDDescriptor;
        case MSG_MOVE_START_DESCEND:
            return MopMSG_MOVE_START_DESCENDDescriptor;
        case MSG_MOVE_START_SWIM:
            return MopMSG_MOVE_START_SWIMDescriptor;
        case MSG_MOVE_STOP_SWIM:
            return MopMSG_MOVE_STOP_SWIMDescriptor;
        case MSG_MOVE_STOP_ASCEND:
            return MopMSG_MOVE_STOP_ASCENDDescriptor;
        case MSG_MOVE_START_PITCH_DOWN:
            return MopMSG_MOVE_START_PITCH_DOWNDescriptor;
        case MSG_MOVE_START_PITCH_UP:
            return MopMSG_MOVE_START_PITCH_UPDescriptor;
        case MSG_MOVE_STOP_PITCH:
            return MopMSG_MOVE_STOP_PITCHDescriptor;
        case MSG_MOVE_HEARTBEAT:
            return MopMSG_MOVE_HEARTBEATDescriptor;
        case CMSG_MOVE_KNOCK_BACK_ACK:
            return MopCMSG_MOVE_KNOCK_BACK_ACKDescriptor;
        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
            return MopCMSG_FORCE_WALK_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
            return MopCMSG_FORCE_RUN_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
            return MopCMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
            return MopCMSG_FORCE_SWIM_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
            return MopCMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
            return MopCMSG_FORCE_TURN_RATE_CHANGE_ACKDescriptor;
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
            return MopCMSG_FORCE_FLIGHT_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
            return MopCMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACKDescriptor;
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return MopCMSG_FORCE_PITCH_RATE_CHANGE_ACKDescriptor;
        case SMSG_FORCE_WALK_SPEED_CHANGE:
            return MopSMSG_FORCE_WALK_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_RUN_SPEED_CHANGE:
            return MopSMSG_FORCE_RUN_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
            return MopSMSG_FORCE_RUN_BACK_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
            return MopSMSG_FORCE_SWIM_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
            return MopSMSG_FORCE_SWIM_BACK_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_TURN_RATE_CHANGE:
            return MopSMSG_FORCE_TURN_RATE_CHANGEDescriptor;
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
            return MopSMSG_FORCE_FLIGHT_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
            return MopSMSG_FORCE_FLIGHT_BACK_SPEED_CHANGEDescriptor;
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return MopSMSG_FORCE_PITCH_RATE_CHANGEDescriptor;
        case MSG_MOVE_SET_WALK_SPEED:
            return MopMSG_MOVE_SET_WALK_SPEEDDescriptor;
        case MSG_MOVE_SET_RUN_SPEED:
            return MopMSG_MOVE_SET_RUN_SPEEDDescriptor;
        case MSG_MOVE_SET_RUN_BACK_SPEED:
            return MopMSG_MOVE_SET_RUN_BACK_SPEEDDescriptor;
        case MSG_MOVE_SET_SWIM_SPEED:
            return MopMSG_MOVE_SET_SWIM_SPEEDDescriptor;
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
            return MopMSG_MOVE_SET_SWIM_BACK_SPEEDDescriptor;
        case MSG_MOVE_SET_TURN_RATE:
            return MopMSG_MOVE_SET_TURN_RATEDescriptor;
        case MSG_MOVE_SET_FLIGHT_SPEED:
            return MopMSG_MOVE_SET_FLIGHT_SPEEDDescriptor;
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
            return MopMSG_MOVE_SET_FLIGHT_BACK_SPEEDDescriptor;
        case MSG_MOVE_SET_PITCH_RATE:
            return MopMSG_MOVE_SET_PITCH_RATEDescriptor;
        case SMSG_SPLINE_SET_WALK_SPEED:
            return MopSMSG_SPLINE_SET_WALK_SPEEDDescriptor;
        case SMSG_SPLINE_SET_RUN_SPEED:
            return MopSMSG_SPLINE_SET_RUN_SPEEDDescriptor;
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
            return MopSMSG_SPLINE_SET_RUN_BACK_SPEEDDescriptor;
        case SMSG_SPLINE_SET_SWIM_SPEED:
            return MopSMSG_SPLINE_SET_SWIM_SPEEDDescriptor;
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
            return MopSMSG_SPLINE_SET_SWIM_BACK_SPEEDDescriptor;
        case SMSG_SPLINE_SET_TURN_RATE:
            return MopSMSG_SPLINE_SET_TURN_RATEDescriptor;
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
            return MopSMSG_SPLINE_SET_FLIGHT_SPEEDDescriptor;
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
            return MopSMSG_SPLINE_SET_FLIGHT_BACK_SPEEDDescriptor;
        case SMSG_SPLINE_SET_PITCH_RATE:
            return MopSMSG_SPLINE_SET_PITCH_RATEDescriptor;
        case SMSG_MOVE_UNSET_CAN_FLY:
            return MopSMSG_MOVE_UNSET_CAN_FLYDescriptor;
        case SMSG_MOVE_SET_CAN_FLY:
            return MopSMSG_MOVE_SET_CAN_FLYDescriptor;
        case SMSG_FORCE_MOVE_ROOT:
            return MopSMSG_FORCE_MOVE_ROOTDescriptor;
        case SMSG_FORCE_MOVE_UNROOT:
            return MopSMSG_FORCE_MOVE_UNROOTDescriptor;
        case SMSG_MOVE_GRAVITY_DISABLE:
            return MopSMSG_MOVE_GRAVITY_DISABLEDescriptor;
        case SMSG_MOVE_GRAVITY_ENABLE:
            return MopSMSG_MOVE_GRAVITY_ENABLEDescriptor;
        case SMSG_MOVE_SET_HOVER:
            return MopSMSG_MOVE_SET_HOVERDescriptor;
        case SMSG_MOVE_UNSET_HOVER:
            return MopSMSG_MOVE_UNSET_HOVERDescriptor;
        case SMSG_MOVE_NORMAL_FALL:
            return MopSMSG_MOVE_NORMAL_FALLDescriptor;
        case SMSG_MOVE_FEATHER_FALL:
            return MopSMSG_MOVE_FEATHER_FALLDescriptor;
        case SMSG_MOVE_LAND_WALK:
            return MopSMSG_MOVE_LAND_WALKDescriptor;
        case SMSG_MOVE_WATER_WALK:
            return MopSMSG_MOVE_WATER_WALKDescriptor;
        case SMSG_SPLINE_MOVE_WATER_WALK:
            return MopSMSG_SPLINE_MOVE_WATER_WALKDescriptor;
        case SMSG_SPLINE_MOVE_LAND_WALK:
            return MopSMSG_SPLINE_MOVE_LAND_WALKDescriptor;
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
            return MopSMSG_SPLINE_MOVE_FEATHER_FALLDescriptor;
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
            return MopSMSG_SPLINE_MOVE_NORMAL_FALLDescriptor;
        case SMSG_SPLINE_MOVE_SET_HOVER:
            return MopSMSG_SPLINE_MOVE_SET_HOVERDescriptor;
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
            return MopSMSG_SPLINE_MOVE_UNSET_HOVERDescriptor;
        case SMSG_SPLINE_MOVE_SET_FLYING:
            return MopSMSG_SPLINE_MOVE_SET_FLYINGDescriptor;
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
            return MopSMSG_SPLINE_MOVE_UNSET_FLYINGDescriptor;
        case SMSG_SPLINE_MOVE_ROOT:
            return MopSMSG_SPLINE_MOVE_ROOTDescriptor;
        case SMSG_SPLINE_MOVE_UNROOT:
            return MopSMSG_SPLINE_MOVE_UNROOTDescriptor;
        case SMSG_SPLINE_MOVE_START_SWIM:
            return MopSMSG_SPLINE_MOVE_START_SWIMDescriptor;
        case SMSG_SPLINE_MOVE_STOP_SWIM:
            return MopSMSG_SPLINE_MOVE_STOP_SWIMDescriptor;
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
            return MopSMSG_SPLINE_MOVE_GRAVITY_DISABLEDescriptor;
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
            return MopSMSG_SPLINE_MOVE_GRAVITY_ENABLEDescriptor;
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
            return MopSMSG_SPLINE_MOVE_SET_WALK_MODEDescriptor;
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
            return MopSMSG_SPLINE_MOVE_SET_RUN_MODEDescriptor;
        case CMSG_MOVE_NOT_ACTIVE_MOVER:
            return MopCMSG_MOVE_NOT_ACTIVE_MOVERDescriptor;
        case CMSG_DISMISS_CONTROLLED_VEHICLE:
            return MopCMSG_DISMISS_CONTROLLED_VEHICLEDescriptor;
        case CMSG_MOVE_SET_FLY:
            return MopCMSG_MOVE_SET_FLYDescriptor;
        case CMSG_MOVE_SET_CAN_FLY:
            return MopCMSG_MOVE_SET_CAN_FLYDescriptor;
        case SMSG_PLAYER_MOVE:
            return MopSMSG_PLAYER_MOVEDescriptor;
        case SMSG_MOVE_UPDATE_COLLISION_HEIGHT:
            return MopSMSG_MOVE_UPDATE_COLLISION_HEIGHTDescriptor;
        case MSG_MOVE_TELEPORT:
            return MopMSG_MOVE_TELEPORTDescriptor;
        case SMSG_MOVE_UPDATE_TELEPORT:
            return MopSMSG_MOVE_UPDATE_TELEPORTDescriptor;
        default:
            return UnknownDescriptor;
    }
}

// 6.x, 7.x and 8.x share the layouts, the width of the second flags comes from the version traits
static std::span<MovementStep const> getGuid128MovementDescriptor(uint32_t opcode, bool read, WoW::Expansion expansion)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, expansion);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case MSG_MOVE_HEARTBEAT:
        case MSG_MOVE_JUMP:
        case MSG_MOVE_START_ASCEND:
        case MSG_MOVE_STOP_ASCEND:
        case MSG_MOVE_START_DESCEND:
        case MSG_MOVE_START_FORWARD:
        case MSG_MOVE_START_BACKWARD:
        case MSG_MOVE_SET_FACING:
        case MSG_MOVE_START_STRAFE_LEFT:
        case MSG_MOVE_START_STRAFE_RIGHT:
        case MSG_MOVE_STOP_STRAFE:
        case MSG_MOVE_START_TURN_LEFT:
        case MSG_MOVE_START_TURN_RIGHT:
        case MSG_MOVE_STOP_TURN:
        case MSG_MOVE_START_PITCH_UP:
        case MSG_MOVE_START_PITCH_DOWN:
        case MSG_MOVE_STOP_PITCH:
        case MSG_MOVE_SET_RUN_MODE:
        case MSG_MOVE_SET_WALK_MODE:
        case MSG_MOVE_SET_PITCH:
        case MSG_MOVE_START_SWIM:
        case MSG_MOVE_STOP_SWIM:
        case MSG_MOVE_FALL_LAND:
        case MSG_MOVE_STOP:
        case CMSG_MOVE_SET_FLY:
        case CMSG_MOVE_CHNG_TRANSPORT:
        case CMSG_MOVE_FALL_RESET:
        case SMSG_PLAYER_MOVE:
        case SMSG_MOVE_UPDATE_TELEPORT:
            return LegionMovementInfoDescriptor;

        case MSG_MOVE_SET_WALK_SPEED:
        case MSG_MOVE_SET_RUN_SPEED:
        case MSG_MOVE_SET_RUN_BACK_SPEED:
        case MSG_MOVE_SET_SWIM_SPEED:
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
        case MSG_MOVE_SET_TURN_RATE:
        case MSG_MOVE_SET_FLIGHT_SPEED:
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
        case MSG_MOVE_SET_PITCH_RATE:
            return LegionUpdateSpeedDescriptor;

        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_RUN_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
        case SMSG_FORCE_TURN_RATE_CHANGE:
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return LegionSetSpeedDescriptor;

        case SMSG_SPLINE_SET_WALK_SPEED:
        case SMSG_SPLINE_SET_RUN_SPEED:
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
        case SMSG_SPLINE_SET_SWIM_SPEED:
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
        case SMSG_SPLINE_SET_TURN_RATE:
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
        case SMSG_SPLINE_SET_PITCH_RATE:
            return LegionSplineSetSpeedDescriptor;

        case SMSG_MOVE_SET_CAN_FLY:
        case SMSG_MOVE_UNSET_CAN_FLY:
        case SMSG_MOVE_WATER_WALK:
        case SMSG_MOVE_LAND_WALK:
        case SMSG_MOVE_FEATHER_FALL:
        case SMSG_MOVE_NORMAL_FALL:
        case SMSG_MOVE_SET_HOVER:
        case SMSG_MOVE_UNSET_HOVER:
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT:
        case SMSG_MOVE_GRAVITY_DISABLE:
        case SMSG_MOVE_GRAVITY_ENABLE:
            return LegionSetFlagDescriptor;

        case SMSG_SPLINE_MOVE_SET_FLYING:
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
        case SMSG_SPLINE_MOVE_WATER_WALK:
        case SMSG_SPLINE_MOVE_LAND_WALK:
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
        case SMSG_SPLINE_MOVE_SET_HOVER:
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
        case SMSG_SPLINE_MOVE_ROOT:
        case SMSG_SPLINE_MOVE_UNROOT:
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
        case SMSG_SPLINE_MOVE_START_SWIM:
        case SMSG_SPLINE_MOVE_STOP_SWIM:
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
            return LegionSplineSetFlagDescriptor;

        case CMSG_MOVE_SET_CAN_FLY_ACK:
        case CMSG_MOVE_FEATHER_FALL_ACK:
        case CMSG_MOVE_WATER_WALK_ACK:
        case CMSG_FORCE_MOVE_ROOT_ACK:
        case CMSG_FORCE_MOVE_UNROOT_ACK:
        case CMSG_MOVE_KNOCK_BACK_ACK:
        case CMSG_MOVE_HOVER_ACK:
        case CMSG_MOVE_GRAVITY_DISABLE_ACK:
        case CMSG_MOVE_GRAVITY_ENABLE_ACK:
        case CMSG_MOVE_SET_COLLISION_HEIGHT_ACK:
            return LegionAckDescriptor;

        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return LegionSpeedAckDescriptor;

        default:
            return UnknownDescriptor;
    }
}

std::span<MovementStep const> getWoDMovementDescriptor(uint32_t opcode, bool read)
{
    return getGuid128MovementDescriptor(opcode, read, WoW::Expansion::_WoD);
}

std::span<MovementStep const> getLegionMovementDescriptor(uint32_t opcode, bool read)
{
    return getGuid128MovementDescriptor(opcode, read, WoW::Expansion::_Legion);
}

std::span<MovementStep const> getBfAMovementDescriptor(uint32_t opcode, bool read)
{
    return getGuid128MovementDescriptor(opcode, read, WoW::Expansion::_BfA);
}

namespace
{
    // 9.x: the flags, the second and the third flags are plain fields behind the guid, the inertia bit closes the
    // bit field and its block follows the transport; everything else as 7.x and 8.x
    static constexpr std::array ShadowlandsMovementInfoDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipInertia, Cond::HasInertia },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array ShadowlandsUpdateSpeedDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipInertia, Cond::HasInertia },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array ShadowlandsAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipInertia, Cond::HasInertia },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array ShadowlandsSpeedAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipInertia, Cond::HasInertia },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };
}

static std::span<MovementStep const> getShadowlandsGuid128MovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_Shadowlands);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case MSG_MOVE_HEARTBEAT:
        case MSG_MOVE_JUMP:
        case MSG_MOVE_START_ASCEND:
        case MSG_MOVE_STOP_ASCEND:
        case MSG_MOVE_START_DESCEND:
        case MSG_MOVE_START_FORWARD:
        case MSG_MOVE_START_BACKWARD:
        case MSG_MOVE_SET_FACING:
        case CMSG_MOVE_SET_FACING_HEARTBEAT:
        case MSG_MOVE_START_STRAFE_LEFT:
        case MSG_MOVE_START_STRAFE_RIGHT:
        case MSG_MOVE_STOP_STRAFE:
        case MSG_MOVE_START_TURN_LEFT:
        case MSG_MOVE_START_TURN_RIGHT:
        case MSG_MOVE_STOP_TURN:
        case MSG_MOVE_START_PITCH_UP:
        case MSG_MOVE_START_PITCH_DOWN:
        case MSG_MOVE_STOP_PITCH:
        case MSG_MOVE_SET_RUN_MODE:
        case MSG_MOVE_SET_WALK_MODE:
        case MSG_MOVE_SET_PITCH:
        case MSG_MOVE_START_SWIM:
        case MSG_MOVE_STOP_SWIM:
        case MSG_MOVE_FALL_LAND:
        case MSG_MOVE_STOP:
        case CMSG_MOVE_SET_FLY:
        case CMSG_MOVE_CHNG_TRANSPORT:
        case CMSG_MOVE_FALL_RESET:
        case SMSG_PLAYER_MOVE:
        case SMSG_MOVE_UPDATE_TELEPORT:
            return ShadowlandsMovementInfoDescriptor;

        case MSG_MOVE_SET_WALK_SPEED:
        case MSG_MOVE_SET_RUN_SPEED:
        case MSG_MOVE_SET_RUN_BACK_SPEED:
        case MSG_MOVE_SET_SWIM_SPEED:
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
        case MSG_MOVE_SET_TURN_RATE:
        case MSG_MOVE_SET_FLIGHT_SPEED:
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
        case MSG_MOVE_SET_PITCH_RATE:
            return ShadowlandsUpdateSpeedDescriptor;

        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_RUN_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
        case SMSG_FORCE_TURN_RATE_CHANGE:
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return LegionSetSpeedDescriptor;

        case SMSG_SPLINE_SET_WALK_SPEED:
        case SMSG_SPLINE_SET_RUN_SPEED:
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
        case SMSG_SPLINE_SET_SWIM_SPEED:
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
        case SMSG_SPLINE_SET_TURN_RATE:
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
        case SMSG_SPLINE_SET_PITCH_RATE:
            return LegionSplineSetSpeedDescriptor;

        case SMSG_MOVE_SET_CAN_FLY:
        case SMSG_MOVE_UNSET_CAN_FLY:
        case SMSG_MOVE_WATER_WALK:
        case SMSG_MOVE_LAND_WALK:
        case SMSG_MOVE_FEATHER_FALL:
        case SMSG_MOVE_NORMAL_FALL:
        case SMSG_MOVE_SET_HOVER:
        case SMSG_MOVE_UNSET_HOVER:
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT:
        case SMSG_MOVE_GRAVITY_DISABLE:
        case SMSG_MOVE_GRAVITY_ENABLE:
            return LegionSetFlagDescriptor;

        case SMSG_SPLINE_MOVE_SET_FLYING:
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
        case SMSG_SPLINE_MOVE_WATER_WALK:
        case SMSG_SPLINE_MOVE_LAND_WALK:
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
        case SMSG_SPLINE_MOVE_SET_HOVER:
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
        case SMSG_SPLINE_MOVE_ROOT:
        case SMSG_SPLINE_MOVE_UNROOT:
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
        case SMSG_SPLINE_MOVE_START_SWIM:
        case SMSG_SPLINE_MOVE_STOP_SWIM:
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
            return LegionSplineSetFlagDescriptor;

        case CMSG_MOVE_SET_CAN_FLY_ACK:
        case CMSG_MOVE_FEATHER_FALL_ACK:
        case CMSG_MOVE_WATER_WALK_ACK:
        case CMSG_FORCE_MOVE_ROOT_ACK:
        case CMSG_FORCE_MOVE_UNROOT_ACK:
        case CMSG_MOVE_KNOCK_BACK_ACK:
        case CMSG_MOVE_HOVER_ACK:
        case CMSG_MOVE_GRAVITY_DISABLE_ACK:
        case CMSG_MOVE_GRAVITY_ENABLE_ACK:
        case CMSG_MOVE_SET_COLLISION_HEIGHT_ACK:
            return ShadowlandsAckDescriptor;

        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return ShadowlandsSpeedAckDescriptor;

        default:
            return UnknownDescriptor;
    }
}

std::span<MovementStep const> getShadowlandsMovementDescriptor(uint32_t opcode, bool read)
{
    return getShadowlandsGuid128MovementDescriptor(opcode, read);
}

namespace
{
    // 10.x: the 9.x layout with the bit and the guid of the game object the mover stands on, the advanced flying
    // bit with its two velocities, and an id instead of the guid in the inertia block
    static constexpr std::array DragonflightMovementInfoDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array DragonflightUpdateSpeedDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array DragonflightAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array DragonflightSpeedAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };
}

static std::span<MovementStep const> getDragonflightGuid128MovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_Dragonflight);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case MSG_MOVE_HEARTBEAT:
        case MSG_MOVE_JUMP:
        case MSG_MOVE_START_ASCEND:
        case MSG_MOVE_STOP_ASCEND:
        case MSG_MOVE_START_DESCEND:
        case MSG_MOVE_START_FORWARD:
        case MSG_MOVE_START_BACKWARD:
        case MSG_MOVE_SET_FACING:
        case CMSG_MOVE_SET_FACING_HEARTBEAT:
        case MSG_MOVE_START_STRAFE_LEFT:
        case MSG_MOVE_START_STRAFE_RIGHT:
        case MSG_MOVE_STOP_STRAFE:
        case MSG_MOVE_START_TURN_LEFT:
        case MSG_MOVE_START_TURN_RIGHT:
        case MSG_MOVE_STOP_TURN:
        case MSG_MOVE_START_PITCH_UP:
        case MSG_MOVE_START_PITCH_DOWN:
        case MSG_MOVE_STOP_PITCH:
        case MSG_MOVE_SET_RUN_MODE:
        case MSG_MOVE_SET_WALK_MODE:
        case MSG_MOVE_SET_PITCH:
        case MSG_MOVE_START_SWIM:
        case MSG_MOVE_STOP_SWIM:
        case MSG_MOVE_FALL_LAND:
        case MSG_MOVE_STOP:
        case CMSG_MOVE_SET_FLY:
        case CMSG_MOVE_CHNG_TRANSPORT:
        case CMSG_MOVE_FALL_RESET:
        case SMSG_PLAYER_MOVE:
        case SMSG_MOVE_UPDATE_TELEPORT:
            return DragonflightMovementInfoDescriptor;

        case MSG_MOVE_SET_WALK_SPEED:
        case MSG_MOVE_SET_RUN_SPEED:
        case MSG_MOVE_SET_RUN_BACK_SPEED:
        case MSG_MOVE_SET_SWIM_SPEED:
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
        case MSG_MOVE_SET_TURN_RATE:
        case MSG_MOVE_SET_FLIGHT_SPEED:
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
        case MSG_MOVE_SET_PITCH_RATE:
            return DragonflightUpdateSpeedDescriptor;

        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_RUN_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
        case SMSG_FORCE_TURN_RATE_CHANGE:
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return LegionSetSpeedDescriptor;

        case SMSG_SPLINE_SET_WALK_SPEED:
        case SMSG_SPLINE_SET_RUN_SPEED:
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
        case SMSG_SPLINE_SET_SWIM_SPEED:
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
        case SMSG_SPLINE_SET_TURN_RATE:
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
        case SMSG_SPLINE_SET_PITCH_RATE:
            return LegionSplineSetSpeedDescriptor;

        case SMSG_MOVE_SET_CAN_FLY:
        case SMSG_MOVE_UNSET_CAN_FLY:
        case SMSG_MOVE_WATER_WALK:
        case SMSG_MOVE_LAND_WALK:
        case SMSG_MOVE_FEATHER_FALL:
        case SMSG_MOVE_NORMAL_FALL:
        case SMSG_MOVE_SET_HOVER:
        case SMSG_MOVE_UNSET_HOVER:
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT:
        case SMSG_MOVE_GRAVITY_DISABLE:
        case SMSG_MOVE_GRAVITY_ENABLE:
            return LegionSetFlagDescriptor;

        case SMSG_SPLINE_MOVE_SET_FLYING:
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
        case SMSG_SPLINE_MOVE_WATER_WALK:
        case SMSG_SPLINE_MOVE_LAND_WALK:
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
        case SMSG_SPLINE_MOVE_SET_HOVER:
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
        case SMSG_SPLINE_MOVE_ROOT:
        case SMSG_SPLINE_MOVE_UNROOT:
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
        case SMSG_SPLINE_MOVE_START_SWIM:
        case SMSG_SPLINE_MOVE_STOP_SWIM:
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
            return LegionSplineSetFlagDescriptor;

        case CMSG_MOVE_SET_CAN_FLY_ACK:
        case CMSG_MOVE_FEATHER_FALL_ACK:
        case CMSG_MOVE_WATER_WALK_ACK:
        case CMSG_FORCE_MOVE_ROOT_ACK:
        case CMSG_FORCE_MOVE_UNROOT_ACK:
        case CMSG_MOVE_KNOCK_BACK_ACK:
        case CMSG_MOVE_HOVER_ACK:
        case CMSG_MOVE_GRAVITY_DISABLE_ACK:
        case CMSG_MOVE_GRAVITY_ENABLE_ACK:
        case CMSG_MOVE_SET_COLLISION_HEIGHT_ACK:
            return DragonflightAckDescriptor;

        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return DragonflightSpeedAckDescriptor;

        default:
            return UnknownDescriptor;
    }
}

std::span<MovementStep const> getDragonflightMovementDescriptor(uint32_t opcode, bool read)
{
    return getDragonflightGuid128MovementDescriptor(opcode, read);
}

namespace
{
    // 11.x: the 10.x layout with the drive status bit behind the advanced flying bit and its block (speed,
    // movement angle, accelerating and drifting bits) behind the fall data
    static constexpr std::array TheWarWithinMovementInfoDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::HasDriveStatus },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipDriveStatus, Cond::HasDriveStatus },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array TheWarWithinUpdateSpeedDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::HasDriveStatus },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipDriveStatus, Cond::HasDriveStatus },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array TheWarWithinAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::HasDriveStatus },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipDriveStatus, Cond::HasDriveStatus },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array TheWarWithinSpeedAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags },
        MovementStep{ MovementOp::Flags2 },
        MovementStep{ MovementOp::Flags3 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::HasDriveStatus },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipDriveStatus, Cond::HasDriveStatus },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };
}

static std::span<MovementStep const> getTheWarWithinGuid128MovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_TheWarWithin);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case MSG_MOVE_HEARTBEAT:
        case MSG_MOVE_JUMP:
        case MSG_MOVE_START_ASCEND:
        case MSG_MOVE_STOP_ASCEND:
        case MSG_MOVE_START_DESCEND:
        case MSG_MOVE_START_FORWARD:
        case MSG_MOVE_START_BACKWARD:
        case MSG_MOVE_SET_FACING:
        case CMSG_MOVE_SET_FACING_HEARTBEAT:
        case MSG_MOVE_START_STRAFE_LEFT:
        case MSG_MOVE_START_STRAFE_RIGHT:
        case MSG_MOVE_STOP_STRAFE:
        case MSG_MOVE_START_TURN_LEFT:
        case MSG_MOVE_START_TURN_RIGHT:
        case MSG_MOVE_STOP_TURN:
        case MSG_MOVE_START_PITCH_UP:
        case MSG_MOVE_START_PITCH_DOWN:
        case MSG_MOVE_STOP_PITCH:
        case MSG_MOVE_SET_RUN_MODE:
        case MSG_MOVE_SET_WALK_MODE:
        case MSG_MOVE_SET_PITCH:
        case MSG_MOVE_START_SWIM:
        case MSG_MOVE_STOP_SWIM:
        case MSG_MOVE_FALL_LAND:
        case MSG_MOVE_STOP:
        case CMSG_MOVE_SET_FLY:
        case CMSG_MOVE_CHNG_TRANSPORT:
        case CMSG_MOVE_FALL_RESET:
        case SMSG_PLAYER_MOVE:
        case SMSG_MOVE_UPDATE_TELEPORT:
            return TheWarWithinMovementInfoDescriptor;

        case MSG_MOVE_SET_WALK_SPEED:
        case MSG_MOVE_SET_RUN_SPEED:
        case MSG_MOVE_SET_RUN_BACK_SPEED:
        case MSG_MOVE_SET_SWIM_SPEED:
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
        case MSG_MOVE_SET_TURN_RATE:
        case MSG_MOVE_SET_FLIGHT_SPEED:
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
        case MSG_MOVE_SET_PITCH_RATE:
            return TheWarWithinUpdateSpeedDescriptor;

        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_RUN_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
        case SMSG_FORCE_TURN_RATE_CHANGE:
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return LegionSetSpeedDescriptor;

        case SMSG_SPLINE_SET_WALK_SPEED:
        case SMSG_SPLINE_SET_RUN_SPEED:
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
        case SMSG_SPLINE_SET_SWIM_SPEED:
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
        case SMSG_SPLINE_SET_TURN_RATE:
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
        case SMSG_SPLINE_SET_PITCH_RATE:
            return LegionSplineSetSpeedDescriptor;

        case SMSG_MOVE_SET_CAN_FLY:
        case SMSG_MOVE_UNSET_CAN_FLY:
        case SMSG_MOVE_WATER_WALK:
        case SMSG_MOVE_LAND_WALK:
        case SMSG_MOVE_FEATHER_FALL:
        case SMSG_MOVE_NORMAL_FALL:
        case SMSG_MOVE_SET_HOVER:
        case SMSG_MOVE_UNSET_HOVER:
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT:
        case SMSG_MOVE_GRAVITY_DISABLE:
        case SMSG_MOVE_GRAVITY_ENABLE:
            return LegionSetFlagDescriptor;

        case SMSG_SPLINE_MOVE_SET_FLYING:
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
        case SMSG_SPLINE_MOVE_WATER_WALK:
        case SMSG_SPLINE_MOVE_LAND_WALK:
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
        case SMSG_SPLINE_MOVE_SET_HOVER:
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
        case SMSG_SPLINE_MOVE_ROOT:
        case SMSG_SPLINE_MOVE_UNROOT:
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
        case SMSG_SPLINE_MOVE_START_SWIM:
        case SMSG_SPLINE_MOVE_STOP_SWIM:
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
            return LegionSplineSetFlagDescriptor;

        case CMSG_MOVE_SET_CAN_FLY_ACK:
        case CMSG_MOVE_FEATHER_FALL_ACK:
        case CMSG_MOVE_WATER_WALK_ACK:
        case CMSG_FORCE_MOVE_ROOT_ACK:
        case CMSG_FORCE_MOVE_UNROOT_ACK:
        case CMSG_MOVE_KNOCK_BACK_ACK:
        case CMSG_MOVE_HOVER_ACK:
        case CMSG_MOVE_GRAVITY_DISABLE_ACK:
        case CMSG_MOVE_GRAVITY_ENABLE_ACK:
        case CMSG_MOVE_SET_COLLISION_HEIGHT_ACK:
            return TheWarWithinAckDescriptor;

        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return TheWarWithinSpeedAckDescriptor;

        default:
            return UnknownDescriptor;
    }
}

std::span<MovementStep const> getTheWarWithinMovementDescriptor(uint32_t opcode, bool read)
{
    return getTheWarWithinGuid128MovementDescriptor(opcode, read);
}

namespace
{
    // 12.x: the 11.x layout with one 64 bit flag field, the gravity modifier behind the move index and the
    // optional blocks in the order standing-on game object, transport, fall, inertia, advanced flying, drive
    static constexpr std::array MidnightMovementInfoDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags64 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::GravityModifier },
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::HasDriveStatus },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::SkipDriveStatus, Cond::HasDriveStatus },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MidnightUpdateSpeedDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags64 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::GravityModifier },
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::HasDriveStatus },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::SkipDriveStatus, Cond::HasDriveStatus },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MidnightAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags64 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::GravityModifier },
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::HasDriveStatus },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::SkipDriveStatus, Cond::HasDriveStatus },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::End }
    };

    static constexpr std::array MidnightSpeedAckDescriptor
    {
        MovementStep{ MovementOp::Guid128 },
        MovementStep{ MovementOp::Flags64 },
        MovementStep{ MovementOp::Timestamp },
        MovementStep{ MovementOp::PosX },
        MovementStep{ MovementOp::PosY },
        MovementStep{ MovementOp::PosZ },
        MovementStep{ MovementOp::Orientation },
        MovementStep{ MovementOp::Pitch },
        MovementStep{ MovementOp::SplineElevation },
        MovementStep{ MovementOp::RemovedForcesCount },
        MovementStep{ MovementOp::Count },                      // move index
        MovementStep{ MovementOp::GravityModifier },
        MovementStep{ MovementOp::RemovedForces },
        MovementStep{ MovementOp::HasStandingOnGameObject },
        MovementStep{ MovementOp::HasTransport },
        MovementStep{ MovementOp::HasFallData },
        MovementStep{ MovementOp::HasSpline },
        MovementStep{ MovementOp::SkipBit },                    // height change failed
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::SkipBit },                    // remote time valid
        MovementStep{ MovementOp::WriteBit0 },
        MovementStep{ MovementOp::HasInertia },
        MovementStep{ MovementOp::HasAdvFlying },
        MovementStep{ MovementOp::HasDriveStatus },
        MovementStep{ MovementOp::AlignBits },
        MovementStep{ MovementOp::SkipStandingOnGameObject, Cond::HasStandingOnGameObject },
        MovementStep{ MovementOp::TGuid128, Cond::HasTransport },
        MovementStep{ MovementOp::TPosX, Cond::HasTransport },
        MovementStep{ MovementOp::TPosY, Cond::HasTransport },
        MovementStep{ MovementOp::TPosZ, Cond::HasTransport },
        MovementStep{ MovementOp::TOrientation, Cond::HasTransport },
        MovementStep{ MovementOp::TSeat, Cond::HasTransport },
        MovementStep{ MovementOp::TTime, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime2, Cond::HasTransport },
        MovementStep{ MovementOp::HasTransportTime3, Cond::HasTransport },
        MovementStep{ MovementOp::AlignBits, Cond::HasTransport },
        MovementStep{ MovementOp::TTime2, Cond::HasTransportTime2 },
        MovementStep{ MovementOp::TTime3, Cond::HasTransportTime3 },
        MovementStep{ MovementOp::FallTime, Cond::HasFallData },
        MovementStep{ MovementOp::JumpVelocity, Cond::HasFallData },
        MovementStep{ MovementOp::HasFallDirection, Cond::HasFallData },
        MovementStep{ MovementOp::AlignBits, Cond::HasFallData },
        MovementStep{ MovementOp::JumpSin, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpCos, Cond::HasFallDirection },
        MovementStep{ MovementOp::JumpXYSpeed, Cond::HasFallDirection },
        MovementStep{ MovementOp::SkipInertiaId, Cond::HasInertia },
        MovementStep{ MovementOp::SkipAdvFlying, Cond::HasAdvFlying },
        MovementStep{ MovementOp::SkipDriveStatus, Cond::HasDriveStatus },
        MovementStep{ MovementOp::Count },
        MovementStep{ MovementOp::NewSpeed },
        MovementStep{ MovementOp::End }
    };
}

static std::span<MovementStep const> getMidnightGuid128MovementDescriptor(uint32_t opcode, bool read)
{
    uint32_t internalId = 0;
    if (read)
        internalId = Version::opcodeIdForHex(opcode, WoW::Expansion::_Midnight);
    else
        internalId = static_cast<uint32_t>(opcode);

    switch (internalId)
    {
        case MSG_MOVE_HEARTBEAT:
        case MSG_MOVE_JUMP:
        case MSG_MOVE_START_ASCEND:
        case MSG_MOVE_STOP_ASCEND:
        case MSG_MOVE_START_DESCEND:
        case MSG_MOVE_START_FORWARD:
        case MSG_MOVE_START_BACKWARD:
        case MSG_MOVE_SET_FACING:
        case CMSG_MOVE_SET_FACING_HEARTBEAT:
        case MSG_MOVE_START_STRAFE_LEFT:
        case MSG_MOVE_START_STRAFE_RIGHT:
        case MSG_MOVE_STOP_STRAFE:
        case MSG_MOVE_START_TURN_LEFT:
        case MSG_MOVE_START_TURN_RIGHT:
        case MSG_MOVE_STOP_TURN:
        case MSG_MOVE_START_PITCH_UP:
        case MSG_MOVE_START_PITCH_DOWN:
        case MSG_MOVE_STOP_PITCH:
        case MSG_MOVE_SET_RUN_MODE:
        case MSG_MOVE_SET_WALK_MODE:
        case MSG_MOVE_SET_PITCH:
        case MSG_MOVE_START_SWIM:
        case MSG_MOVE_STOP_SWIM:
        case MSG_MOVE_FALL_LAND:
        case MSG_MOVE_STOP:
        case CMSG_MOVE_SET_FLY:
        case CMSG_MOVE_CHNG_TRANSPORT:
        case CMSG_MOVE_FALL_RESET:
        case SMSG_PLAYER_MOVE:
        case SMSG_MOVE_UPDATE_TELEPORT:
            return MidnightMovementInfoDescriptor;

        case MSG_MOVE_SET_WALK_SPEED:
        case MSG_MOVE_SET_RUN_SPEED:
        case MSG_MOVE_SET_RUN_BACK_SPEED:
        case MSG_MOVE_SET_SWIM_SPEED:
        case MSG_MOVE_SET_SWIM_BACK_SPEED:
        case MSG_MOVE_SET_TURN_RATE:
        case MSG_MOVE_SET_FLIGHT_SPEED:
        case MSG_MOVE_SET_FLIGHT_BACK_SPEED:
        case MSG_MOVE_SET_PITCH_RATE:
            return MidnightUpdateSpeedDescriptor;

        case SMSG_FORCE_WALK_SPEED_CHANGE:
        case SMSG_FORCE_RUN_SPEED_CHANGE:
        case SMSG_FORCE_RUN_BACK_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_SPEED_CHANGE:
        case SMSG_FORCE_SWIM_BACK_SPEED_CHANGE:
        case SMSG_FORCE_TURN_RATE_CHANGE:
        case SMSG_FORCE_FLIGHT_SPEED_CHANGE:
        case SMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE:
        case SMSG_FORCE_PITCH_RATE_CHANGE:
            return LegionSetSpeedDescriptor;

        case SMSG_SPLINE_SET_WALK_SPEED:
        case SMSG_SPLINE_SET_RUN_SPEED:
        case SMSG_SPLINE_SET_RUN_BACK_SPEED:
        case SMSG_SPLINE_SET_SWIM_SPEED:
        case SMSG_SPLINE_SET_SWIM_BACK_SPEED:
        case SMSG_SPLINE_SET_TURN_RATE:
        case SMSG_SPLINE_SET_FLIGHT_SPEED:
        case SMSG_SPLINE_SET_FLIGHT_BACK_SPEED:
        case SMSG_SPLINE_SET_PITCH_RATE:
            return LegionSplineSetSpeedDescriptor;

        case SMSG_MOVE_SET_CAN_FLY:
        case SMSG_MOVE_UNSET_CAN_FLY:
        case SMSG_MOVE_WATER_WALK:
        case SMSG_MOVE_LAND_WALK:
        case SMSG_MOVE_FEATHER_FALL:
        case SMSG_MOVE_NORMAL_FALL:
        case SMSG_MOVE_SET_HOVER:
        case SMSG_MOVE_UNSET_HOVER:
        case SMSG_FORCE_MOVE_ROOT:
        case SMSG_FORCE_MOVE_UNROOT:
        case SMSG_MOVE_GRAVITY_DISABLE:
        case SMSG_MOVE_GRAVITY_ENABLE:
            return LegionSetFlagDescriptor;

        case SMSG_SPLINE_MOVE_SET_FLYING:
        case SMSG_SPLINE_MOVE_UNSET_FLYING:
        case SMSG_SPLINE_MOVE_WATER_WALK:
        case SMSG_SPLINE_MOVE_LAND_WALK:
        case SMSG_SPLINE_MOVE_FEATHER_FALL:
        case SMSG_SPLINE_MOVE_NORMAL_FALL:
        case SMSG_SPLINE_MOVE_SET_HOVER:
        case SMSG_SPLINE_MOVE_UNSET_HOVER:
        case SMSG_SPLINE_MOVE_ROOT:
        case SMSG_SPLINE_MOVE_UNROOT:
        case SMSG_SPLINE_MOVE_GRAVITY_DISABLE:
        case SMSG_SPLINE_MOVE_GRAVITY_ENABLE:
        case SMSG_SPLINE_MOVE_START_SWIM:
        case SMSG_SPLINE_MOVE_STOP_SWIM:
        case SMSG_SPLINE_MOVE_SET_RUN_MODE:
        case SMSG_SPLINE_MOVE_SET_WALK_MODE:
            return LegionSplineSetFlagDescriptor;

        case CMSG_MOVE_SET_CAN_FLY_ACK:
        case CMSG_MOVE_FEATHER_FALL_ACK:
        case CMSG_MOVE_WATER_WALK_ACK:
        case CMSG_FORCE_MOVE_ROOT_ACK:
        case CMSG_FORCE_MOVE_UNROOT_ACK:
        case CMSG_MOVE_KNOCK_BACK_ACK:
        case CMSG_MOVE_HOVER_ACK:
        case CMSG_MOVE_GRAVITY_DISABLE_ACK:
        case CMSG_MOVE_GRAVITY_ENABLE_ACK:
        case CMSG_MOVE_SET_COLLISION_HEIGHT_ACK:
            return MidnightAckDescriptor;

        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:
            return MidnightSpeedAckDescriptor;

        default:
            return UnknownDescriptor;
    }
}

std::span<MovementStep const> getMidnightMovementDescriptor(uint32_t opcode, bool read)
{
    return getMidnightGuid128MovementDescriptor(opcode, read);
}
