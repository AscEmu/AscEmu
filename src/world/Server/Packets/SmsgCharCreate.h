/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Server/CharacterErrors.h"
#include <cstdint>

namespace AscEmu::Packets
{
    class SmsgCharCreate : public ManagedPacket
    {
    public:
        CharacterErrorCodes errorCode;

        explicit SmsgCharCreate(CharacterErrorCodes code) :
            ManagedPacket(SMSG_CHAR_CREATE, 1),
            errorCode(code)
        {
        }

    protected:
        bool internalSerialise(WorldPacket& packet) override
        {
            auto clientErrorCode = toClientCharacterErrorCode(static_cast<uint8_t>(errorCode), m_protocol);

            if (m_protocol.isTheWarWithinOrLater())
            {
                // 11.x and later: result as a 32 bit value, the created character
                packet << uint32_t(clientErrorCode);
                packet << WoWGuid128();
                return true;
            }

            if (m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight())
            {
                // result, the created character
                packet << clientErrorCode;
                packet << WoWGuid128();
                return true;
            }

            // 1.x reads this packet one lower from the success code on
            if (m_protocol.getExpansion() == WoW::Expansion::_Vanilla && errorCode >= E_CHAR_CREATE_SUCCESS)
                --clientErrorCode;

            packet << clientErrorCode;
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
