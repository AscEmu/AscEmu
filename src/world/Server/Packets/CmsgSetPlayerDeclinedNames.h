/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "WoWGuid.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace AscEmu::Packets
{
    class CmsgSetPlayerDeclinedNames : public ManagedPacket
    {
    public:
        uint64_t guid;
        std::vector<std::string> declinedNames;
        std::vector<std::string> declinedSurnames;

        CmsgSetPlayerDeclinedNames() : CmsgSetPlayerDeclinedNames(0)
        {
        }

        CmsgSetPlayerDeclinedNames(uint64_t guid) :
            ManagedPacket(CMSG_SET_PLAYER_DECLINED_NAMES, 8),
            guid(guid)
        {
        }

    protected:
        bool internalDeserialise(WorldPacket& packet) override
        {
            declinedNames.clear();
            declinedSurnames.clear();
            if (m_protocol.isMainlineAtLeast(WoW::Expansion::_WoD))
            {
                WoWGuid128 clientGuid;
                packet >> clientGuid;
                guid = WoWGuid::fromGuid128(clientGuid).getRawGuid();

                // Mainline sends the name and surname lengths interleaved,
                // followed by the corresponding strings in the same order.
                std::array<uint32_t, 5> nameLength{};
                std::array<uint32_t, 5> surnameLength{};
                for (size_t i = 0; i < nameLength.size(); ++i)
                {
                    nameLength[i] = packet.readBits(7);
                    surnameLength[i] = packet.readBits(7);
                }

                for (size_t i = 0; i < nameLength.size(); ++i)
                {
                    declinedNames.push_back(nameLength[i] ? packet.readString(nameLength[i]) : std::string());
                    declinedSurnames.push_back(surnameLength[i] ? packet.readString(surnameLength[i]) : std::string());
                }

                return !packet.hadReadFailure();
            }

            if (m_protocol.expansion == WoW::Expansion::_Mop)
            {
                WoWGuid unpackedGuid;
                unpackedGuid[0] = packet.readBit();
                unpackedGuid[2] = packet.readBit();
                unpackedGuid[1] = packet.readBit();
                unpackedGuid[7] = packet.readBit();
                unpackedGuid[5] = packet.readBit();
                unpackedGuid[6] = packet.readBit();
                unpackedGuid[4] = packet.readBit();
                unpackedGuid[3] = packet.readBit();

                uint32_t nameLength[5];
                for (int i = 0; i < 5; ++i)
                    nameLength[i] = packet.readBits(7);

                for (int i = 0; i < 5; ++i)
                    declinedNames.push_back(nameLength[i] ? packet.readString(nameLength[i]) : std::string());

                packet.readByteSeq(unpackedGuid[0]);
                packet.readByteSeq(unpackedGuid[7]);
                packet.readByteSeq(unpackedGuid[3]);
                packet.readByteSeq(unpackedGuid[6]);
                packet.readByteSeq(unpackedGuid[4]);
                packet.readByteSeq(unpackedGuid[2]);
                packet.readByteSeq(unpackedGuid[1]);
                packet.readByteSeq(unpackedGuid[5]);

                guid = unpackedGuid.getRawGuid();
                return true;
            }
            else if (m_protocol.expansion >= WoW::Expansion::_WotLK)
            {
                // WotLK sends the character GUID, the current character name,
                // and then the five declined-name forms as null-terminated strings.
                packet >> guid;

                std::string characterName;
                packet >> characterName;

                for (size_t i = 0; i < MAX_DECLINED_NAME_CASES; ++i)
                {
                    std::string declinedName;
                    packet >> declinedName;
                    declinedNames.push_back(declinedName);
                }

                return !packet.hadReadFailure() && !characterName.empty();
            }
            else
            {
                packet >> guid;
                for (int i = 0; i < 5; ++i)
                {
                    std::string name;
                    packet >> name;
                    declinedNames.push_back(name);
                }
                return true;
            }
        }
    };
}
