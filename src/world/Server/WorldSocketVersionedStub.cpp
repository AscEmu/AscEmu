/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "WorldSocket.hpp"

#ifndef AE_WORLD_PROFILE_FOREVER
#define AE_WORLD_PROFILE_FOREVER 0
#endif

#ifndef AE_WORLD_PROFILE_WOD
#define AE_WORLD_PROFILE_WOD 0
#endif

#ifndef AE_WORLD_PROFILE_LEGION
#define AE_WORLD_PROFILE_LEGION 0
#endif

#ifndef AE_WORLD_PROFILE_BFA
#define AE_WORLD_PROFILE_BFA 0
#endif

#ifndef AE_WORLD_PROFILE_SHADOWLANDS
#define AE_WORLD_PROFILE_SHADOWLANDS 0
#endif

#ifndef AE_WORLD_PROFILE_DRAGONFLIGHT
#define AE_WORLD_PROFILE_DRAGONFLIGHT 0
#endif

#ifndef AE_WORLD_PROFILE_THEWARWITHIN
#define AE_WORLD_PROFILE_THEWARWITHIN 0
#endif

#ifndef AE_WORLD_PROFILE_MIDNIGHT
#define AE_WORLD_PROFILE_MIDNIGHT 0
#endif

#if !AE_WORLD_PROFILE_FOREVER && !AE_WORLD_PROFILE_WOD && !AE_WORLD_PROFILE_LEGION && !AE_WORLD_PROFILE_BFA && !AE_WORLD_PROFILE_SHADOWLANDS && !AE_WORLD_PROFILE_DRAGONFLIGHT && !AE_WORLD_PROFILE_THEWARWITHIN && !AE_WORLD_PROFILE_MIDNIGHT
bool WorldSocket::initializeVersionedConnection()
{
    return false;
}

bool WorldSocket::processVersionedRead()
{
    return false;
}

bool WorldSocket::sendVersionedPacket(WorldPacket*)
{
    return false;
}

bool WorldSocket::sendConnectTo(uint64_t, uint32_t)
{
    return false;
}

#endif
