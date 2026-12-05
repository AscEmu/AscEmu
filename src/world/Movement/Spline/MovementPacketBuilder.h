/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Server/ClientProtocol.hpp"
#include <cstdint>

class ByteBuffer;
class Unit;

namespace G3D
{
    class Vector3;
}

namespace MovementMgr {
    class MoveSpline;

    class PacketBuilder
    {
        static void WriteCommonMonsterMovePart(MoveSpline const& mov, ByteBuffer& data, WoW::ClientProtocol const& protocol);
        static void WriteCreateDataMop(MoveSpline const& moveSpline, ByteBuffer& data);
        static void WriteCreateBitsMop(MoveSpline const& moveSpline, ByteBuffer& data);

    public:
        // monster move of the 1.x to 4.x clients
        static void WriteMonsterMove(MoveSpline const& mov, ByteBuffer& data, WoW::ClientProtocol const& protocol);
        static void WriteStopMovement(G3D::Vector3 const& loc, uint32_t splineId, ByteBuffer& data, WoW::ClientProtocol const& protocol);
        // 5.4.8: bit packed, with the guid, the transport and the seat of the mover
        static void WriteMonsterMoveMop(MoveSpline const& mov, ByteBuffer& data, Unit* unit);
        static void WriteStopMovementMop(G3D::Vector3 const& loc, uint32_t splineId, ByteBuffer& data, Unit* unit);
        // 6.x+: the mover and its position, then the spline block
        static void WriteMonsterMoveLegion(MoveSpline const& mov, ByteBuffer& data, Unit* unit, WoW::ClientProtocol const& protocol);
        static void WriteStopMovementLegion(G3D::Vector3 const& loc, uint32_t splineId, ByteBuffer& data, Unit* unit, WoW::ClientProtocol const& protocol);

        // the spline of the object create block, written for the expansion the server runs: 2.x and 3.x
        static void WriteCreate(MoveSpline const& mov, ByteBuffer& data);
        // 4.x and 5.x
        static void WriteCreateData(MoveSpline const& moveSpline, ByteBuffer& data);
        static void WriteCreateBits(MoveSpline const& moveSpline, ByteBuffer& data);
        // 6.x+
        static void WriteCreateLegion(MoveSpline const& mov, ByteBuffer& data, Unit* unit, uint32_t realmId);

        static void WriteSplineSync(MoveSpline const& mov, ByteBuffer& data);
    };
} // namespace MovementMgr
