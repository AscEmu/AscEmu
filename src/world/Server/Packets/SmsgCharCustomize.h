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
    class SmsgCharCustomize : public ManagedPacket
    {
    public:
        uint8_t result;
        uint64_t guid = 0;
        CharCreate charStruct = CharCreate();

        SmsgCharCustomize() : SmsgCharCustomize(0)
        {
        }

        SmsgCharCustomize(uint8_t result) :
            ManagedPacket(SMSG_CHAR_CUSTOMIZE, 1),
            result(result)
        {
        }

        SmsgCharCustomize(uint8_t result, uint64_t guid, CharCreate charStruct) :
            ManagedPacket(SMSG_CHAR_CUSTOMIZE, 9 + charStruct.name.size() + 1 + 7),
            result(result),
            guid(guid),
            charStruct(charStruct)
        {
        }

    protected:
        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion <= WoW::Expansion::_TBC)
                return false;

            if (result != 0)
            {
                packet << toClientCharacterErrorCode(result, m_protocol);
            }
            else
            {
                packet << result << guid << charStruct.name << charStruct.gender << charStruct.skin <<
                    charStruct.face << charStruct.hairStyle << charStruct.hairColor << charStruct.facialHair;
            }
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
