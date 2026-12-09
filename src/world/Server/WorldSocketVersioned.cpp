/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "WorldSocket.hpp"

namespace
{
    enum class WorldTransport : uint8_t
    {
        Classic,
        Rc4,
        Aes
    };

    // the world transport the clients of the server's expansion speak
    WorldTransport serverTransport()
    {
        switch (WoW::getServerExpansion())
        {
            case WoW::Expansion::_WoD:
            case WoW::Expansion::_Legion:
                return WorldTransport::Rc4;
            case WoW::Expansion::_BfA:
            case WoW::Expansion::_Shadowlands:
            case WoW::Expansion::_Dragonflight:
            case WoW::Expansion::_TheWarWithin:
            case WoW::Expansion::_Midnight:
            case WoW::Expansion::_WoWForever:
                return WorldTransport::Aes;
            default:
                return WorldTransport::Classic;
        }
    }
}

bool WorldSocket::usesVersionedTransport()
{
    return serverTransport() != WorldTransport::Classic;
}

bool WorldSocket::initializeVersionedConnection()
{
    switch (serverTransport())
    {
        case WorldTransport::Rc4:
            return initializeRc4Connection();
        case WorldTransport::Aes:
            return initializeAesConnection();
        default:
            return false;
    }
}

bool WorldSocket::processVersionedRead()
{
    switch (serverTransport())
    {
        case WorldTransport::Rc4:
            return processRc4Read();
        case WorldTransport::Aes:
            return processAesRead();
        default:
            return false;
    }
}

bool WorldSocket::sendVersionedPacket(WorldPacket* packet)
{
    switch (serverTransport())
    {
        case WorldTransport::Rc4:
            return sendRc4Packet(packet);
        case WorldTransport::Aes:
            return sendAesPacket(packet);
        default:
            return false;
    }
}

bool WorldSocket::sendConnectTo(uint64_t key, uint32_t serial)
{
    switch (serverTransport())
    {
        case WorldTransport::Rc4:
            return sendRc4ConnectTo(key, serial);
        case WorldTransport::Aes:
            return sendAesConnectTo(key, serial);
        default:
            return false;
    }
}
