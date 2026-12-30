/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Network/WorldPacket.hpp"
#include "Server/ClientProtocol.hpp"
#include "MovementDefines.hpp"
#include "Utilities/LocationVector.hpp"
#include "Map/Visibility/VisibilityTypes.hpp"

// 12.x movement flags: one 64 bit field with the flags in the low half and the extra flags from bit 32 on
// (no strafing, no jumping, full speed turning, full speed pitching, allow pitching in the order of the 16 bit
// extra flags); the later extra bits of 12.x have no counterpart in the 16 bit field
inline constexpr uint64_t movementFlags64(uint32_t flags, uint16_t flags2) noexcept
{
    return static_cast<uint64_t>(flags) | (static_cast<uint64_t>(flags2 & 0x1F) << 32);
}

inline constexpr uint16_t movementFlags2From64(uint64_t flags64) noexcept
{
    return static_cast<uint16_t>((flags64 >> 32) & 0x1F);
}

struct MovementInfo
{
    WoWGuid guid = 0;

    //note: not present in versions before MoP
    WoWGuid guid2 = 0;

    // map of the mover: the 128 bit guids of 6.x and 7.x clients carry the map of map bound movers
    uint32_t mapId = 0;

    uint32_t flags = 0;
    //note: uint8_t for tbc
    uint16_t flags2 = 0;

    uint32_t update_time = 0;

    LocationVector position{0.f, 0.f, 0.f, 0.f};

    // -1.55 looking down | 0 looking forward | +1.55 looking up
    float pitch_rate = 0.f;

    //todo: move this to jump
    uint32_t fall_time = 0;

    float spline_elevation = 0.f;

    struct JumpInfo
    {
        float velocity = 0.f;
        float sinAngle = 0.f;
        float cosAngle = 0.f;
        float xyspeed = 0.f;
    };

    JumpInfo jump_info;
    JumpInfo const& getJumpInfo() const { return jump_info; }

    //todo: build new struct for transport
    WoWGuid transport_guid = 0;
    LocationVector transport_position {0.f, 0.f, 0.f, 0.f};
    uint32_t transport_time = 0;
    uint8_t transport_seat = static_cast<uint8_t>(-1);
    uint32_t transport_time2 = 0;
    uint32_t transport_time3 = 0; //vehicle_id

    //misc stuff
    uint32_t counter = 0;
    uint32_t forcesCount = 0;

    //note: only used by SMSG_MOVE_UPDATE_COLLISION_HEIGHT (Cata/Mop)
    float collisionHeight = 0.f;

    struct StatusInfo
    {
        bool hasFallData = false;
        bool hasFallDirection = false;
        bool hasOrientation = false;
        bool hasPitch = false;
        bool hasSpline = false;
        bool hasSplineElevation = false;
        bool hasTimeStamp = false;
        bool hasTransportTime2 = false;
        bool hasTransportTime3 = false; //hasVehicleId
    };

    //todo: move this to status
    bool hasTransportData = false;
    bool hasInertia = false;            // 9.x
    bool hasStandingOnGameObject = false;   // 10.x
    bool hasAdvFlying = false;              // 10.x
    bool hasDriveStatus = false;            // 11.x
    bool hasMovementFlags = false;
    bool hasMovementFlags2 = false;
    bool hasCount = false;

    //todo: investigate further on forced_speed
    struct ForcedSpeed
    {
        float walk = 0.f;
        float run = 0.f;
        float runBack = 0.f;
        float swim = 0.f;
        float swimBack = 0.f;
        float turn = 0.f;
        float fly = 0.f;
        float flyBack = 0.f;
        float pitch = 0.f;
    };

    float newSpeed = 0.f;
    ForcedSpeed forcedSpeed;

    StatusInfo status_info;
    StatusInfo const& getMovementStatusInfo() const { return status_info; }
    StatusInfo& getMovementStatusInfo() { return status_info; }


    WoWGuid const& getGuid() const { return guid; }
    WoWGuid const& getGuid2() const { return guid2; }

    MovementFlags getMovementFlags() const { return MovementFlags(flags); }
    void addMovementFlag(MovementFlags _flags) { flags |= serverMovementFlags(_flags); }
    void setMovementFlags(MovementFlags _flags) { flags = _flags; }
    bool hasMovementFlag(MovementFlags _flags) const { return (flags & serverMovementFlags(_flags)) != 0; }
    void removeMovementFlag(MovementFlags _flags) { flags &= ~serverMovementFlags(_flags); }

    MovementFlags2 getMovementFlags2() const { return MovementFlags2(flags2); }
    void addMovementFlags2(MovementFlags2 _flags2) { flags2 |= _flags2; }
    void setMovementFlags2(MovementFlags2 _flags2) { flags2 = _flags2; }
    bool hasMovementFlag2(MovementFlags2 _flags2) const { return (flags2 & _flags2) != 0; }

    void setUpdateTime(uint32_t time) { update_time = time; }
    uint32_t getUpdateTime() { return update_time; }

    LocationVector const* getPosition() const { return &position; }
    void changeOrientation(float o) { position.o = o; }
    void changePosition(float x, float y, float z, float o) { position.x = x; position.y = y; position.z = z; position.o = o; }

    float getPitch() const { return pitch_rate; }
    uint32_t getFallTime() const { return fall_time; }
    float getSplineElevation() const { return spline_elevation; }

    void setFallTime(uint32_t val) { fall_time = val; }

    void setTransportData(WoWGuid _guid, float x, float y, float z, float o, uint32_t time, [[maybe_unused]]int8_t seat)
    {
        transport_guid = _guid;
        transport_position.x = x;
        transport_position.y = y;
        transport_position.z = z;
        transport_position.o = o;
        transport_time = time;
        transport_seat = static_cast<uint8_t>(seat);
    }

    void clearTransportData()
    {
        transport_guid = 0;
        transport_position.x = 0.0f;
        transport_position.y = 0.0f;
        transport_position.z = 0.0f;
        transport_position.o = 0.0f;
        transport_time = 0;
        transport_seat = static_cast<uint8_t>(-1);
    }

    // the movement layout depends on the client version of the session that sends or receives the packet
    void readMovementInfo(ByteBuffer& data, uint32_t opcode, WoW::Expansion expansion);
    void read(WorldPacket& packet, WoW::ClientProtocol const& protocol);

    // false when the client version has no layout for the opcode: nothing is written then
    bool writeMovementInfo(ByteBuffer& data, uint32_t opcode, WoW::Expansion expansion, bool withGuid = true) const;
    bool write(WorldPacket& packet, WoW::ClientProtocol const& protocol, bool withGuid = true) const;
};

inline void normalizeMapCoord(float &c)
{
    if (c > visibility::Terrain::MapHalf - 0.5f)
        c = visibility::Terrain::MapHalf - 0.5f;
    else if (c < -(visibility::Terrain::MapHalf - 0.5f))
        c = -(visibility::Terrain::MapHalf - 0.5f);
}

inline bool isValidMapCoord(float c)
{
    return std::isfinite(c) && (std::fabs(c) <= visibility::Terrain::MapHalf - 0.5f);
}

inline bool isValidMapCoord(float x, float y)
{
    return isValidMapCoord(x) && isValidMapCoord(y);
}

inline bool isValidMapCoord(float x, float y, float z)
{
    return isValidMapCoord(x, y) && isValidMapCoord(z);
}

inline bool isValidMapCoord(float x, float y, float z, float o)
{
    return isValidMapCoord(x, y, z) && std::isfinite(o);
}
