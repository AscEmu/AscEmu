/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Logging/Logger.hpp"
#include "MovementInfo.hpp"
#include "MovementCodecDispatch.hpp"
#include "Version/VersionRegistry.hpp"
#include "Utilities/Util.hpp"

namespace
{
    struct LegacyMovementFlag
    {
        uint32_t forExpansion(WoW::Expansion expansion) const
        {
            switch (expansion)
            {
                case WoW::Expansion::_Vanilla: return classic;
                case WoW::Expansion::_WotLK:   return wotlk;
                default:                       return tbc;
            }
        }

        uint32_t flag;
        uint32_t classic; // 1.x
        uint32_t tbc; // 2.x
        uint32_t wotlk; // 3.x
    };

    // client values before 4.x, 0 where the client has no such flag
    constexpr LegacyMovementFlag legacyMovementFlags[] =
    {
        { MOVEFLAG_MOVE_FORWARD,            0x00000001, 0x00000001, 0x00000001 },
        { MOVEFLAG_MOVE_BACKWARD,           0x00000002, 0x00000002, 0x00000002 },
        { MOVEFLAG_STRAFE_LEFT,             0x00000004, 0x00000004, 0x00000004 },
        { MOVEFLAG_STRAFE_RIGHT,            0x00000008, 0x00000008, 0x00000008 },
        { MOVEFLAG_TURN_LEFT,               0x00000010, 0x00000010, 0x00000010 },
        { MOVEFLAG_TURN_RIGHT,              0x00000020, 0x00000020, 0x00000020 },
        { MOVEFLAG_PITCH_UP,                0x00000040, 0x00000040, 0x00000040 },
        { MOVEFLAG_PITCH_DOWN,              0x00000080, 0x00000080, 0x00000080 },
        { MOVEFLAG_WALK,                    0x00000100, 0x00000100, 0x00000100 },
        { MOVEFLAG_DISABLEGRAVITY,          0x00000400, 0x00000400, 0x00000400 },
        { MOVEFLAG_ROOTED,                  0x00000800, 0x00000800, 0x00000800 },
        { MOVEFLAG_FALLING,                 0x00002000, 0x00001000, 0x00001000 },
        { MOVEFLAG_FALLING_FAR,             0x00004000, 0x00002000, 0x00002000 },
        { MOVEFLAG_PENDING_STOP,            0x00008000, 0x00004000, 0x00004000 },
        { MOVEFLAG_PENDING_STRAFE_STOP,     0x00010000, 0x00008000, 0x00008000 },
        { MOVEFLAG_PENDING_FORWARD,         0x00020000, 0x00010000, 0x00010000 },
        { MOVEFLAG_PENDING_BACKWARD,        0x00040000, 0x00020000, 0x00020000 },
        { MOVEFLAG_PENDING_STRAFE_LEFT,     0x00080000, 0x00040000, 0x00040000 },
        { MOVEFLAG_PENDING_STRAFE_RIGHT,    0x00100000, 0x00080000, 0x00080000 },
        { MOVEFLAG_PENDING_ROOT,            0x00000000, 0x00100000, 0x00100000 },
        { MOVEFLAG_SWIMMING,                0x00200000, 0x00200000, 0x00200000 },
        { MOVEFLAG_ASCENDING,               0x00000000, 0x00400000, 0x00400000 },
        { MOVEFLAG_DESCENDING,              0x00000000, 0x00000000, 0x00800000 },
        { MOVEFLAG_CAN_FLY,                 0x00800000, 0x00800000, 0x01000000 },
        { MOVEFLAG_FLYING,                  0x01000000, 0x02000000, 0x02000000 },
        { MOVEFLAG_SPLINE_ELEVATION,        0x04000000, 0x04000000, 0x04000000 },
        { MOVEFLAG_WATER_WALK,              0x10000000, 0x10000000, 0x10000000 },
        { MOVEFLAG_FEATHER_FALL,            0x20000000, 0x20000000, 0x20000000 },
        { MOVEFLAG_HOVER,                   0x40000000, 0x40000000, 0x40000000 },
        { MOVEFLAG_NO_COLLISION,            0x00000000, 0x01000000, 0x00000000 }, // 2.x: second flying flag, only kept for the way back
        { MOVEFLAG_TRANSPORT,               0x02000000, 0x00000200, 0x00000200 },
        { MOVEFLAG_SPLINE_ENABLED,          0x00400000, 0x08000000, 0x08000000 },
    };

    struct OldMovementFlag2
    {
        uint16_t flag;
        uint16_t wotlk; // 2.x, 3.x
        uint16_t cata; // 4.x
    };

    // client values before 5.x, the flags without a name are only kept for the way back
    constexpr OldMovementFlag2 oldMovementFlags2[] =
    {
        {MOVEFLAG2_NO_STRAFING,            0x0001, 0x0001},
        {MOVEFLAG2_NO_JUMPING,             0x0002, 0x0002},
        {MOVEFLAG2_FULLSPEED_TURNING,      0x0008, 0x0004},
        {MOVEFLAG2_FULLSPEED_PITCHING,     0x0010, 0x0008},
        {MOVEFLAG2_ALLOW_PITCHING,         0x0020, 0x0010},
        {MOVEFLAG2_UNK4,                   0x0040, 0x0020},
        {MOVEFLAG2_UNK5,                   0x0080, 0x0040},
        {MOVEFLAG2_UNK6,                   0x0100, 0x0080},
        {MOVEFLAG2_UNK7,                   0x0200, 0x0100},
        {MOVEFLAG2_UNK8,                   0x0004, 0x0000},
        {MOVEFLAG2_UNK9,                   0x2000, 0x0000},
        {MOVEFLAG2_UNK10,                  0x4000, 0x0000},
        {MOVEFLAG2_UNK11,                  0x8000, 0x0000},
        {MOVEFLAG2_INTERPOLATED_MOVE,      0x0400, 0x0200},
        {MOVEFLAG2_INTERPOLATED_TURN,      0x0800, 0x0400},
        {MOVEFLAG2_INTERPOLATED_PITCH,     0x1000, 0x0800},
    };

    constexpr bool hasOldMovementFlags2(WoW::Expansion expansion)
    {
        return hasLegacyMovementFlags(expansion) || expansion == WoW::Expansion::_Cata;
    }
}

uint32_t toClientMovementFlags(uint32_t flags, WoW::Expansion expansion)
{
    if (!hasLegacyMovementFlags(expansion))
        return flags;

    uint32_t clientFlags = 0;
    for (auto const& entry : legacyMovementFlags)
    {
        if (flags & entry.flag)
            clientFlags |= entry.forExpansion(expansion);
    }

    return clientFlags;
}

uint32_t fromClientMovementFlags(uint32_t clientFlags, WoW::Expansion expansion)
{
    if (!hasLegacyMovementFlags(expansion))
        return clientFlags;

    uint32_t flags = 0;
    for (auto const& entry : legacyMovementFlags)
    {
        if (clientFlags & entry.forExpansion(expansion))
            flags |= entry.flag;
    }

    return flags;
}

uint16_t toClientMovementFlags2(uint16_t flags2, WoW::Expansion expansion)
{
    if (!hasOldMovementFlags2(expansion))
        return flags2;

    uint16_t clientFlags2 = 0;
    for (auto const& entry : oldMovementFlags2)
    {
        if (flags2 & entry.flag)
            clientFlags2 |= expansion == WoW::Expansion::_Cata ? entry.cata : entry.wotlk;
    }

    return clientFlags2;
}

uint16_t fromClientMovementFlags2(uint16_t clientFlags2, WoW::Expansion expansion)
{
    if (!hasOldMovementFlags2(expansion))
        return clientFlags2;

    uint16_t flags2 = 0;
    for (auto const& entry : oldMovementFlags2)
    {
        if (clientFlags2 & (expansion == WoW::Expansion::_Cata ? entry.cata : entry.wotlk))
            flags2 |= entry.flag;
    }

    return flags2;
}

void MovementInfo::readMovementInfo(ByteBuffer& data, uint32_t opcode, WoW::Expansion expansion)
{
    if (MovementCodecDispatch::hasDescriptor(expansion, opcode, true))
    {
        MovementCodecDispatch::read(expansion, data, *this, opcode);
        return;
    }

    WoW::Expansion const effectiveExpansion = WoW::isValidExpansion(expansion) ? expansion : WoW::getServerExpansion();

    sLogger.failure("Unsupported MovementInfo::Read for 0x{:X} ({}) on {}!",
                    opcode, Version::opcodeIdForHex(opcode, effectiveExpansion), WoW::getExpansionName(effectiveExpansion));
}

void MovementInfo::read(WorldPacket& packet, WoW::ClientProtocol const& protocol)
{
    readMovementInfo(packet, packet.getOpcode(), protocol.expansion);
}

bool MovementInfo::writeMovementInfo(ByteBuffer& data, uint32_t opcode, WoW::Expansion expansion, bool withGuid/* = true*/) const
{
    if (MovementCodecDispatch::hasDescriptor(expansion, opcode, false))
    {
        MovementCodecDispatch::write(expansion, data, *this, opcode, withGuid);
        return true;
    }

    WoW::Expansion const effectiveExpansion = WoW::isValidExpansion(expansion) ? expansion : WoW::getServerExpansion();

    sLogger.failure("Unsupported MovementInfo::Write for 0x{:X} ({}) on {}!",
                    Version::opcodeHexFor(static_cast<uint32_t>(opcode), effectiveExpansion), opcode, WoW::getExpansionName(effectiveExpansion));
    return false;
}

bool MovementInfo::write(WorldPacket& packet, WoW::ClientProtocol const& protocol, bool withGuid /* = true*/) const
{
    return writeMovementInfo(packet, packet.getOpcode(), protocol.expansion, withGuid);
}
