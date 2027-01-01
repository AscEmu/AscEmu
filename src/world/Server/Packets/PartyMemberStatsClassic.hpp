/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Management/Group.h"
#include "Objects/Units/Creatures/Pet.h"
#include "Objects/Units/Players/Player.hpp"
#include "Spell/SpellAura.hpp"
#include "Network/WorldPacket.hpp"

namespace AscEmu::Packets
{
    // 1.x: short values and a mask of its own, helpful auras (32) and harmful ones (16) are separate blocks
    namespace PartyMemberStatsClassic
    {
        enum UpdateMask : uint32_t
        {
            Status          = 0x00000001,
            CurHealth       = 0x00000002,
            MaxHealth       = 0x00000004,
            PowerType       = 0x00000008,
            CurPower        = 0x00000010,
            MaxPower        = 0x00000020,
            Level           = 0x00000040,
            Zone            = 0x00000080,
            Position        = 0x00000100,
            Auras           = 0x00000200,
            HarmfulAuras    = 0x00000400,
            PetGuid         = 0x00000800,
            PetName         = 0x00001000,
            PetModel        = 0x00002000,
            PetCurHealth    = 0x00004000,
            PetMaxHealth    = 0x00008000,
            PetPowerType    = 0x00010000,
            PetCurPower     = 0x00020000,
            PetMaxPower     = 0x00040000,
            PetAuras        = 0x00080000,
            PetHarmfulAuras = 0x00100000,

            AllOfMember     = 0x000007FF,
            AllOfPet        = 0x001FF800
        };

        inline uint32_t toClassicMask(uint32_t mask)
        {
            // up to the auras the bits are the same, the block of harmful auras moves the pet by one
            uint32_t classicMask = mask & 0x000003FF;
            if (mask & GROUP_UPDATE_FLAG_AURAS)
                classicMask |= HarmfulAuras;

            classicMask |= (mask & 0x0003FC00) << 1;
            if (mask & GROUP_UPDATE_FLAG_PET_AURAS)
                classicMask |= PetAuras | PetHarmfulAuras;

            return classicMask;
        }

        inline void writeAuras(WorldPacket& packet, Unit* unit, uint8_t firstSlot, uint8_t slotCount)
        {
            uint32_t auraMask = 0;
            for (uint8_t i = 0; unit != nullptr && i < slotCount; ++i)
            {
                if (unit->getAuraWithVisualSlot(firstSlot + i) != nullptr)
                    auraMask |= 1U << i;
            }

            if (slotCount > 16)
                packet << uint32_t(auraMask);
            else
                packet << uint16_t(auraMask);

            for (uint8_t i = 0; i < slotCount; ++i)
            {
                if (auraMask & (1U << i))
                    packet << uint16_t(unit->getAuraWithVisualSlot(firstSlot + i)->getSpellId());
            }
        }

        inline void write(WorldPacket& packet, Player* player, uint32_t mask)
        {
            Pet* pet = player->getPet();
            const auto powerType = player->getPowerType();

            packet << uint32_t(mask);
            if (mask & Status)
                packet << uint8_t(player->m_isGmInvisible ? MEMBER_STATUS_OFFLINE : player->getGroupStatus());
            if (mask & CurHealth)
                packet << uint16_t(player->getHealth());
            if (mask & MaxHealth)
                packet << uint16_t(player->getMaxHealth());
            if (mask & PowerType)
                packet << uint8_t(powerType);
            if (mask & CurPower)
                packet << uint16_t(player->getPower(powerType));
            if (mask & MaxPower)
                packet << uint16_t(player->getMaxPower(powerType));
            if (mask & Level)
                packet << uint16_t(player->getLevel());
            if (mask & Zone)
                packet << uint16_t(player->getZoneId());
            if (mask & Position)
                packet << int16_t(player->GetPositionX()) << int16_t(player->GetPositionY());
            if (mask & Auras)
                writeAuras(packet, player, 0, 32);
            if (mask & HarmfulAuras)
                writeAuras(packet, player, 32, 16);

            if (mask & PetGuid)
                packet << uint64_t(pet ? pet->getGuid() : 0);
            if (mask & PetName)
                packet << (pet ? pet->getName() : std::string());
            if (mask & PetModel)
                packet << uint16_t(pet ? pet->getDisplayId() : 0);
            if (mask & PetCurHealth)
                packet << uint16_t(pet ? pet->getHealth() : 0);
            if (mask & PetMaxHealth)
                packet << uint16_t(pet ? pet->getMaxHealth() : 0);
            if (mask & PetPowerType)
                packet << uint8_t(pet ? pet->getPowerType() : 0);
            if (mask & PetCurPower)
                packet << uint16_t(pet ? pet->getPower(pet->getPowerType()) : 0);
            if (mask & PetMaxPower)
                packet << uint16_t(pet ? pet->getMaxPower(pet->getPowerType()) : 0);
            if (mask & PetAuras)
                writeAuras(packet, pet, 0, 32);
            if (mask & PetHarmfulAuras)
                writeAuras(packet, pet, 32, 16);
        }
    }
}
