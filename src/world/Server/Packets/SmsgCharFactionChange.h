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
    class SmsgCharFactionChange : public ManagedPacket
    {
    public:
        uint8_t result;
        uint64_t guid;
        CharCreate charCreate;

        SmsgCharFactionChange() : SmsgCharFactionChange(0, 0, CharCreate())
        {
        }

        SmsgCharFactionChange(uint8_t result) :
            ManagedPacket(SMSG_CHAR_FACTION_CHANGE, 1),
            result(result),
            guid(0),
            charCreate(CharCreate())
        {
        }

        SmsgCharFactionChange(uint8_t result, uint64_t guid, CharCreate charCreate) :
            ManagedPacket(SMSG_CHAR_FACTION_CHANGE, 9 + charCreate.name.size() + 10),
            result(result),
            guid(guid),
            charCreate(charCreate)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size; }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.expansion <= WoW::Expansion::_TBC)
                return false;

            const uint8_t clientResult = toClientCharacterErrorCode(result, m_protocol);
            if (result)
            {
                packet << clientResult << guid << charCreate.name << charCreate.gender << charCreate.skin
                    << charCreate.face << charCreate.hairStyle << charCreate.hairColor << charCreate.facialHair
                    << charCreate._race;
            }
            else
            {
                packet << clientResult;
            }
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
