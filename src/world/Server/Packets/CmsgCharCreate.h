/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Storage/CharacterCustomizations.hpp"
#include <cstdint>
#include <vector>

namespace AscEmu::Packets
{
    class CmsgCharCreate : public ManagedPacket
    {
    public:
        CharCreate createStruct;
        // 9.x and later: the look as the customization choices of the client
        std::vector<CharacterCustomizations::ChrCustomizationChoice> customizations;

        CmsgCharCreate() : CmsgCharCreate(CharCreate())
        {
        }

        CmsgCharCreate(CharCreate createStruct) :
            ManagedPacket(CMSG_CHAR_CREATE, 10),
            createStruct(createStruct)
        {
        }

    protected:
        void readCustomizations(WorldPacket& packet, uint32_t count)
        {
            if (count > 256)
                return;

            customizations.reserve(count);
            for (uint32_t i = 0; i < count; ++i)
            {
                CharacterCustomizations::ChrCustomizationChoice choice{};
                packet >> choice.optionId >> choice.choiceId;
                customizations.push_back(choice);
            }
        }

        bool internalDeserialise(WorldPacket& packet) override
        {
            if (m_protocol.isMidnight() && !m_protocol.isForever())
            {
                // 12.x: name length, trial boost, new player experience, hardcore self found, surname length;
                // race, class, sex; the customization count; the template set; the timerunning season; name; surname
                const uint32_t nameLength = packet.readBits(6);
                packet.readBit();                       // trial boost
                packet.readBit();                       // new player experience
                packet.readBit();                       // hardcore self found
                const uint32_t surnameLength = packet.readBits(9);
                packet.resetBitPos();

                packet >> createStruct._race >> createStruct._class >> createStruct.gender;
                const uint32_t customizationCount = packet.read<uint32_t>();
                packet.read<uint32_t>();                // template set
                packet.read<int32_t>();                 // timerunning season
                createStruct.skin = createStruct.face = createStruct.hairStyle = createStruct.hairColor = createStruct.facialHair = 0;
                createStruct.outfitId = 0;
                createStruct.name = packet.readString(nameLength);
                if (surnameLength != 0)
                    createStruct.surname = packet.readString(surnameLength);

                readCustomizations(packet, customizationCount);

                return !packet.hadReadFailure();
            }

            if (m_protocol.isDragonflight() || m_protocol.isTheWarWithinOrLater())
            {
                // 10.x and 11.x: name length, template set, trial boost, new player experience, hardcore self found; race,
                // class, sex; the customization choices; the timerunning season; the name; the template set; the choices
                // 1.60: two more flag bits and the surname length, a value before the season, the surname behind the name
                const bool forever = m_protocol.isForever();
                const uint32_t nameLength = packet.readBits(6);
                const bool hasTemplateSet = packet.readBit();
                packet.readBit();                       // trial boost
                packet.readBit();                       // new player experience
                packet.readBit();                       // hardcore self found
                uint32_t surnameLength = 0;
                if (forever)
                {
                    packet.readBits(2);
                    surnameLength = packet.readBits(6);
                }
                packet.resetBitPos();

                packet >> createStruct._race >> createStruct._class >> createStruct.gender;
                const uint32_t customizationCount = packet.read<uint32_t>();
                if (forever)
                    packet.read<int32_t>();
                packet.read<int32_t>();                 // timerunning season
                createStruct.skin = createStruct.face = createStruct.hairStyle = createStruct.hairColor = createStruct.facialHair = 0;
                createStruct.outfitId = 0;
                createStruct.name = packet.readString(nameLength);
                if (surnameLength != 0)
                    createStruct.surname = packet.readString(surnameLength);

                if (hasTemplateSet)
                    packet.read<int32_t>();

                readCustomizations(packet, customizationCount);

                return !packet.hadReadFailure();
            }

            if (m_protocol.isShadowlands())
            {
                // name length, template set, trial boost, new player experience; race, class, sex; the customization
                // choices; the name; the template set
                const uint32_t nameLength = packet.readBits(6);
                const bool hasTemplateSet = packet.readBit();
                packet.readBit();                       // trial boost
                packet.readBit();                       // new player experience
                packet.resetBitPos();

                packet >> createStruct._race >> createStruct._class >> createStruct.gender;
                const uint32_t customizationCount = packet.read<uint32_t>();
                createStruct.skin = createStruct.face = createStruct.hairStyle = createStruct.hairColor = createStruct.facialHair = 0;
                createStruct.outfitId = 0;
                createStruct.name = packet.readString(nameLength);

                if (hasTemplateSet)
                    packet.read<int32_t>();

                readCustomizations(packet, customizationCount);

                return !packet.hadReadFailure();
            }

            if (m_protocol.isWoD() || m_protocol.isLegion())
            {
                // name length, template set; the look; the name; the template set
                const uint32_t nameLength = packet.readBits(6);
                const bool hasTemplateSet = packet.readBit();
                packet.resetBitPos();

                packet >> createStruct._race >> createStruct._class >> createStruct.gender >> createStruct.skin >>
                    createStruct.face >> createStruct.hairStyle >> createStruct.hairColor >> createStruct.facialHair >>
                    createStruct.outfitId;
                createStruct.name = packet.readString(nameLength);

                if (hasTemplateSet)
                    packet.read<int32_t>();

                return !packet.hadReadFailure();
            }

            if (m_protocol.isBfA())
            {
                // name length, template set, trial boost; the look; custom display; the name; the template set
                const uint32_t nameLength = packet.readBits(6);
                const bool hasTemplateSet = packet.readBit();
                packet.readBit();                       // trial boost
                packet.resetBitPos();

                packet >> createStruct._race >> createStruct._class >> createStruct.gender >> createStruct.skin >>
                    createStruct.face >> createStruct.hairStyle >> createStruct.hairColor >> createStruct.facialHair >>
                    createStruct.outfitId;
                packet.read<uint8_t>();
                packet.read<uint8_t>();
                packet.read<uint8_t>();
                createStruct.name = packet.readString(nameLength);

                if (hasTemplateSet)
                    packet.read<int32_t>();

                return true;
            }

            if (!m_protocol.isMop())
            {
                packet >> createStruct.name >> createStruct._race >> createStruct._class >>
                    createStruct.gender >> createStruct.skin >> createStruct.face >> createStruct.hairStyle >>
                    createStruct.hairColor >> createStruct.facialHair >> createStruct.outfitId;
            }
            else // Mop
            {
                packet >> createStruct.outfitId >> createStruct.hairStyle >> createStruct._class >>
                    createStruct.skin >> createStruct.face >> createStruct._race >> createStruct.facialHair >>
                    createStruct.gender >> createStruct.hairColor;

                const auto nameLength = packet.readBits(6);
                uint8_t unknown = packet.readBit();
                createStruct.name = packet.readString(nameLength);

                if (unknown)
                    packet.read<uint32_t>();

                packet.rpos(0);
            }

            return true;
        }
    };
}
