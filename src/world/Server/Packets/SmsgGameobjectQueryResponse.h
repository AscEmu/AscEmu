/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Objects/GameObject.h"
#include "Objects/GameObjectProperties.hpp"

#include <cstdint>
#include <string>

namespace AscEmu::Packets
{
    class SmsgGameobjectQueryResponse : public ManagedPacket
    {
    public:
        GameObjectProperties info{};
        const char* name;

        SmsgGameobjectQueryResponse() : SmsgGameobjectQueryResponse({}, "")
        {
        }

        SmsgGameobjectQueryResponse(GameObjectProperties info, const char* name) :
            ManagedPacket(SMSG_GAMEOBJECT_QUERY_RESPONSE, 900),
            info(info),
            name(name)
        {
        }

    protected:
        size_t expectedSize() const override { return m_minimum_size; }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (m_protocol.isTheWarWithinOrLater())
            {
                // 11.x: as 10.x with the required level after the content tuning
                packet << info.entry;
                packet << WoWGuid128();                     // the queried object
                packet.writeBit(info.entry != 0);
                packet.flushBits();

                ByteBuffer stats;
                if (info.entry != 0)
                {
                    std::string _name = name;

                    stats << info.type << info.display_id << _name << uint8_t(0) << uint8_t(0) << uint8_t(0);
                    stats << info.category_name << info.cast_bar_text << info.Unkstr;
                    stats << info.raw.parameter_0 << info.raw.parameter_1 << info.raw.parameter_2 << info.raw.parameter_3 << info.raw.parameter_4
                        << info.raw.parameter_5 << info.raw.parameter_6 << info.raw.parameter_7 << info.raw.parameter_8 << info.raw.parameter_9
                        << info.raw.parameter_10 << info.raw.parameter_11 << info.raw.parameter_12 << info.raw.parameter_13 << info.raw.parameter_14
                        << info.raw.parameter_15 << info.raw.parameter_16 << info.raw.parameter_17 << info.raw.parameter_18 << info.raw.parameter_19
                        << info.raw.parameter_20 << info.raw.parameter_21 << info.raw.parameter_22 << info.raw.parameter_23 << info.raw.parameter_24
                        << info.raw.parameter_25 << info.raw.parameter_26 << info.raw.parameter_27 << info.raw.parameter_28 << info.raw.parameter_29
                        << info.raw.parameter_30 << info.raw.parameter_31 << info.raw.parameter_32;
                    stats << uint32_t(0);                       // data 33
                    stats << uint32_t(0);                       // data 34
                    stats << float(info.size);

                    uint8_t questItemCount = 0;
                    for (uint8_t i = 0; i < 6; ++i)
                    {
                        if (info.QuestItems[i] != 0)
                            ++questItemCount;
                    }

                    stats << questItemCount;
                    for (uint8_t i = 0; i < 6; ++i)
                    {
                        if (info.QuestItems[i] != 0)
                            stats << uint32_t(info.QuestItems[i]);
                    }

                    stats << int32_t(0);                        // content tuning
                    stats << int32_t(0);                        // required level
                }

                packet << uint32_t(stats.size());
                if (stats.size() != 0)
                    packet.append(stats);

                return true;
            }

            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight())
            {
                // entry, allow, then the size of the data block: type, display, four names, three strings,
                // 33 data values, size, quest items, required level
                packet << info.entry;
                if (m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight())
                    packet << WoWGuid128();                 // the queried object
                packet.writeBit(info.entry != 0);
                packet.flushBits();

                // 6.x: an unknown entry ends here
                if (m_protocol.isWoD() && info.entry == 0)
                    return true;

                ByteBuffer stats;
                if (info.entry != 0)
                {
                    std::string _name = name;

                    stats << info.type << info.display_id << _name << uint8_t(0) << uint8_t(0) << uint8_t(0);
                    stats << info.category_name << info.cast_bar_text << info.Unkstr;
                    stats << info.raw.parameter_0 << info.raw.parameter_1 << info.raw.parameter_2 << info.raw.parameter_3 << info.raw.parameter_4
                        << info.raw.parameter_5 << info.raw.parameter_6 << info.raw.parameter_7 << info.raw.parameter_8 << info.raw.parameter_9
                        << info.raw.parameter_10 << info.raw.parameter_11 << info.raw.parameter_12 << info.raw.parameter_13 << info.raw.parameter_14
                        << info.raw.parameter_15 << info.raw.parameter_16 << info.raw.parameter_17 << info.raw.parameter_18 << info.raw.parameter_19
                        << info.raw.parameter_20 << info.raw.parameter_21 << info.raw.parameter_22 << info.raw.parameter_23 << info.raw.parameter_24
                        << info.raw.parameter_25 << info.raw.parameter_26 << info.raw.parameter_27 << info.raw.parameter_28 << info.raw.parameter_29
                        << info.raw.parameter_30 << info.raw.parameter_31 << info.raw.parameter_32;
                    if (m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight())
                        stats << uint32_t(0);                   // data 33
                    if (m_protocol.isShadowlands() || m_protocol.isDragonflight())
                        stats << uint32_t(0);                   // data 34
                    stats << float(info.size);

                    uint8_t questItemCount = 0;
                    for (uint8_t i = 0; i < 6; ++i)
                    {
                        if (info.QuestItems[i] != 0)
                            ++questItemCount;
                    }

                    stats << questItemCount;
                    for (uint8_t i = 0; i < 6; ++i)
                    {
                        if (info.QuestItems[i] != 0)
                            stats << uint32_t(info.QuestItems[i]);
                    }

                    stats << uint32_t(0);                       // required level
                }

                packet << uint32_t(stats.size());
                if (stats.size() != 0)
                    packet.append(stats);

                return true;
            }

            if (m_protocol.isClassic())
            {
                // 1.x: four names, one more string and the 24 data values, no size
                packet << info.entry;
                packet << info.type << info.display_id << name << uint8_t(0) << uint8_t(0) << uint8_t(0);
                packet << uint8_t(0);
                packet << info.raw.parameter_0 << info.raw.parameter_1 << info.raw.parameter_2 << info.raw.parameter_3 << info.raw.parameter_4
                    << info.raw.parameter_5 << info.raw.parameter_6 << info.raw.parameter_7 << info.raw.parameter_8 << info.raw.parameter_9
                    << info.raw.parameter_10 << info.raw.parameter_11 << info.raw.parameter_12 << info.raw.parameter_13 << info.raw.parameter_14
                    << info.raw.parameter_15 << info.raw.parameter_16 << info.raw.parameter_17 << info.raw.parameter_18 << info.raw.parameter_19
                    << info.raw.parameter_20 << info.raw.parameter_21 << info.raw.parameter_22 << info.raw.parameter_23;
                return true;
            }

            if (m_protocol.expansion <= WoW::Expansion::_Cata)
            {
                packet << info.entry;
                packet << info.type << info.display_id << name << uint8_t(0) << uint8_t(0) << uint8_t(0);
                packet << info.category_name << info.cast_bar_text << info.Unkstr;
                packet << info.raw.parameter_0 << info.raw.parameter_1 << info.raw.parameter_2 << info.raw.parameter_3 << info.raw.parameter_4
                    << info.raw.parameter_5 << info.raw.parameter_6 << info.raw.parameter_7 << info.raw.parameter_8 << info.raw.parameter_9
                    << info.raw.parameter_10 << info.raw.parameter_11 << info.raw.parameter_12 << info.raw.parameter_13 << info.raw.parameter_14
                    << info.raw.parameter_15 << info.raw.parameter_16 << info.raw.parameter_17 << info.raw.parameter_18 << info.raw.parameter_19
                    << info.raw.parameter_20 << info.raw.parameter_21 << info.raw.parameter_22 << info.raw.parameter_23;
                packet << float(info.size);

                if (m_protocol.expansion >= WoW::Expansion::_WotLK)
                {
                    for (uint8_t i = 0; i < 6; ++i)
                        packet << uint32_t(info.QuestItems[i]);
                }
            }
            else
            {
                packet.writeBit(info.entry != 0);
                packet << info.entry;

                size_t pos = packet.wpos();
                packet << uint32_t(0);

                if (info.entry)
                {
                    std::string _name = name;
                    packet << info.type << info.display_id << _name << uint8_t(0) << uint8_t(0) << uint8_t(0);
                    packet << info.category_name << info.cast_bar_text << info.Unkstr;

                    packet << info.raw.parameter_0 << info.raw.parameter_1 << info.raw.parameter_2 << info.raw.parameter_3 << info.raw.parameter_4
                        << info.raw.parameter_5 << info.raw.parameter_6 << info.raw.parameter_7 << info.raw.parameter_8 << info.raw.parameter_9
                        << info.raw.parameter_10 << info.raw.parameter_11 << info.raw.parameter_12 << info.raw.parameter_13 << info.raw.parameter_14
                        << info.raw.parameter_15 << info.raw.parameter_16 << info.raw.parameter_17 << info.raw.parameter_18 << info.raw.parameter_19
                        << info.raw.parameter_20 << info.raw.parameter_21 << info.raw.parameter_22 << info.raw.parameter_23 << info.raw.parameter_24
                        << info.raw.parameter_25 << info.raw.parameter_26 << info.raw.parameter_27 << info.raw.parameter_28 << info.raw.parameter_29
                        << info.raw.parameter_30 << info.raw.parameter_31;

                    packet << float(info.size);
                    packet << uint8_t(6); // quest item count
                    for (uint8_t i = 0; i < 6; ++i)
                        packet << uint32_t(info.QuestItems[i]);

                    packet << info.raw.parameter_32;
                    packet.put(pos, uint32_t(packet.wpos() - (pos + 4)));
                }
            }
            return true;
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
