/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "ManagedPacket.h"
#include "Logging/Logger.hpp"
#include "Management/ObjectMgr.hpp"
#include "Objects/Units/Creatures/Creature.h"
#include "Objects/Units/Players/Player.hpp"
#include "Server/WorldSession.h"
#include "Spell/SpellInfo.hpp"
#include "Spell/SpellMgr.hpp"
#include "WoWGuid.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace AscEmu::Packets
{
    class SmsgTrainerList : public ManagedPacket
    {
    public:
        Creature* creature;
        Player* player;
        std::string uiMessage;

        SmsgTrainerList() : SmsgTrainerList(nullptr, nullptr, "")
        {
        }

        SmsgTrainerList(Creature* creature, Player* player, std::string uiMessage) :
            ManagedPacket(SMSG_TRAINER_LIST, 0),
            creature(creature),
            player(player),
            uiMessage(std::move(uiMessage))
        {
        }

    protected:
        // the client encodes the state as green 0, red 1, gray 2 up to wotlk and as gray 0, green 1, red 2 since cata
        uint8_t clientSpellState(TrainerSpell const* trainerSpell) const
        {
            const auto state = player->getSession()->trainerGetSpellStatus(trainerSpell);
            const bool legacy = m_protocol.expansion < WoW::Expansion::_Cata;
            switch (state)
            {
                case TRAINER_SPELL_GREEN:
                    return legacy ? 0 : 1;
                case TRAINER_SPELL_RED:
                    return legacy ? 1 : 2;
                case TRAINER_SPELL_GRAY:
                    return legacy ? 2 : 0;
                default:
                    return legacy ? 10 : 2;
            }
        }

        size_t expectedSize() const override
        {
            if (creature == nullptr)
                return 0;

            const auto trainer = creature->GetTrainer();
            if (trainer == nullptr)
                return 0;

            if (m_protocol.isMop())
                return 8 + 4 + 1 + uiMessage.size()
                    + (sObjectMgr.getTrainerSpellSetById(trainer->spellset_id)->size() * (1 + 4 + 4 + 4 + 4 + 4 + 4 + 4 + 1));

            return 8 + 4 + 4 + 4 + uiMessage.size()
                + (sObjectMgr.getTrainerSpellSetById(trainer->spellset_id)->size() * (4 + 1 + 4 + 4 + 4 + 1 + 4 + 4 + 4 + 4 + 4));
        }

        bool internalSerialise(WorldPacket& packet) override
        {
            if (creature == nullptr || player == nullptr)
                return false;

            const auto trainer = creature->GetTrainer();
            if (trainer == nullptr)
                return false;

            if (m_protocol.isTheWarWithinOrLater())
            {
                // 11.x: as 10.x with the trainer type as one byte
                constexpr uint8_t maxRequiredCount = 3;

                packet << WoWGuid(creature->getGuid()).toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << static_cast<int8_t>(trainer->TrainerType);
                packet << static_cast<uint32_t>(1);

                const size_t countPos = packet.wpos();
                packet << static_cast<uint32_t>(0);

                uint32_t count = 0;
                for (auto& spellItr : *sObjectMgr.getTrainerSpellSetById(trainer->spellset_id))
                {
                    auto trainerSpell = spellItr;

                    const auto spellInfo = trainerSpell.castRealSpell != nullptr ? trainerSpell.castSpell : trainerSpell.learnSpell;
                    if (spellInfo == nullptr)
                        continue;

                    if (!player->isSpellFitByClassAndRace(trainerSpell.getTaughtSpell()->getId()))
                        continue;

                    if (spellItr.isStatic == 0)
                    {
                        // the limits of the trainer: level and skill value
                        if (trainer->can_train_max_level && spellItr.requiredLevel > trainer->can_train_max_level)
                            continue;

                        if (trainer->can_train_min_skill_value && spellItr.requiredSkillLineValue < trainer->can_train_min_skill_value)
                            continue;

                        if (trainer->can_train_max_skill_value && spellItr.requiredSkillLineValue > trainer->can_train_max_skill_value)
                            continue;
                    }

                    std::array<uint32_t, maxRequiredCount> requiredSpells{};
                    uint8_t requiredSpellCount = 0;
                    for (const auto requiredSpell : trainerSpell.requiredSpell)
                    {
                        if (requiredSpell != 0 && requiredSpellCount < maxRequiredCount)
                            requiredSpells[requiredSpellCount++] = requiredSpell;
                    }

                    packet << static_cast<uint32_t>(spellInfo->getId());
                    if (m_protocol.isMidnight())
                    {
                        // 12.x: the state in four bytes after the spell, the level ahead of the skill
                        packet << static_cast<uint32_t>(clientSpellState(&trainerSpell));
                        packet << static_cast<uint32_t>(trainerSpell.cost);
                        packet << static_cast<uint8_t>(trainerSpell.requiredLevel);
                        packet << static_cast<uint32_t>(trainerSpell.requiredSkillLine);
                        packet << static_cast<uint32_t>(trainerSpell.requiredSkillLineValue);
                        for (const auto requiredSpell : requiredSpells)
                            packet << requiredSpell;
                    }
                    else
                    {
                        packet << static_cast<uint32_t>(trainerSpell.cost);
                        packet << static_cast<uint32_t>(trainerSpell.requiredSkillLine);
                        packet << static_cast<uint32_t>(trainerSpell.requiredSkillLineValue);
                        for (const auto requiredSpell : requiredSpells)
                            packet << requiredSpell;

                        packet << clientSpellState(&trainerSpell);
                        packet << static_cast<uint8_t>(trainerSpell.requiredLevel);
                    }

                    ++count;
                }

                packet.put<uint32_t>(countPos, count);

                packet.writeBits(static_cast<uint32_t>(uiMessage.size()), 11);
                packet.flushBits();
                packet.writeString(uiMessage);

                return true;
            }

            if (m_protocol.isWoD() || m_protocol.isLegion() || m_protocol.isBfA() || m_protocol.isShadowlands() || m_protocol.isDragonflight())
            {
                // trainer, type, trainer id, then the spells and the greeting
                constexpr uint8_t maxRequiredCount = 3;

                packet << WoWGuid(creature->getGuid()).toGuid128(m_protocol.realmId, m_receiverMapId);
                packet << static_cast<uint32_t>(trainer->TrainerType);
                packet << static_cast<uint32_t>(1);

                const size_t countPos = packet.wpos();
                packet << static_cast<uint32_t>(0);

                uint32_t count = 0;
                for (auto& spellItr : *sObjectMgr.getTrainerSpellSetById(trainer->spellset_id))
                {
                    auto trainerSpell = spellItr;

                    const auto spellInfo = trainerSpell.castRealSpell != nullptr ? trainerSpell.castSpell : trainerSpell.learnSpell;
                    if (spellInfo == nullptr)
                        continue;

                    if (!player->isSpellFitByClassAndRace(trainerSpell.getTaughtSpell()->getId()))
                        continue;

                    if (spellItr.isStatic == 0)
                    {
                        // the limits of the trainer: level and skill value
                        if (trainer->can_train_max_level && spellItr.requiredLevel > trainer->can_train_max_level)
                            continue;

                        if (trainer->can_train_min_skill_value && spellItr.requiredSkillLineValue < trainer->can_train_min_skill_value)
                            continue;

                        if (trainer->can_train_max_skill_value && spellItr.requiredSkillLineValue > trainer->can_train_max_skill_value)
                            continue;
                    }

                    packet << static_cast<uint32_t>(spellInfo->getId());
                    packet << static_cast<uint32_t>(trainerSpell.cost);
                    packet << static_cast<uint32_t>(trainerSpell.requiredSkillLine);
                    packet << static_cast<uint32_t>(trainerSpell.requiredSkillLineValue);

                    uint8_t requiredSpellCount = 0;
                    for (const auto requiredSpell : trainerSpell.requiredSpell)
                    {
                        if (requiredSpell == 0 || requiredSpellCount >= maxRequiredCount)
                            continue;

                        packet << static_cast<uint32_t>(requiredSpell);
                        ++requiredSpellCount;
                    }

                    for (; requiredSpellCount < maxRequiredCount; ++requiredSpellCount)
                        packet << static_cast<uint32_t>(0);

                    packet << clientSpellState(&trainerSpell);
                    packet << static_cast<uint8_t>(trainerSpell.requiredLevel);

                    ++count;
                }

                packet.put<uint32_t>(countPos, count);

                packet.writeBits(static_cast<uint32_t>(uiMessage.size()), 11);
                packet.flushBits();
                packet.writeString(uiMessage);

                return true;
            }

            if (m_protocol.isMop())
            {
                const WoWGuid guid = creature->getGuid();

                packet.writeBit(guid[4]);
                packet.writeBit(guid[5]);

                const size_t countBitPos = packet.bitwpos();
                packet.writeBits(0, 19); // placeholder, patched below

                packet.writeBits(uiMessage.size(), 11);

                packet.writeBit(guid[6]);
                packet.writeBit(guid[2]);
                packet.writeBit(guid[7]);
                packet.writeBit(guid[1]);
                packet.writeBit(guid[3]);
                packet.writeBit(guid[0]);
                packet.flushBits();

                packet.writeByteSeq(guid[4]);

                uint32_t count = 0;

                for (auto& spellItr : *sObjectMgr.getTrainerSpellSetById(trainer->spellset_id))
                {
                    auto trainerSpell = spellItr;

                    const auto spellInfo = trainerSpell.castRealSpell != nullptr ? trainerSpell.castSpell : trainerSpell.learnSpell;
                    if (spellInfo == nullptr)
                        continue;

                    if (!player->isSpellFitByClassAndRace(trainerSpell.getTaughtSpell()->getId()))
                        continue;

                    if (spellItr.isStatic == 0)
                    {
                        // trainer has max level to train, skip all spells higher.
                        if (trainer->can_train_max_level)
                            if (spellItr.requiredLevel > trainer->can_train_max_level)
                                continue;

                        // trainer has min_skill_value, skip all spells lower
                        if (trainer->can_train_min_skill_value)
                            if (spellItr.requiredSkillLineValue < trainer->can_train_min_skill_value)
                                continue;

                        // trainer has max_skill_value, skip all spells higher
                        if (trainer->can_train_max_skill_value)
                            if (spellItr.requiredSkillLineValue > trainer->can_train_max_skill_value)
                                continue;
                    }

                    packet << static_cast<uint8_t>(trainerSpell.requiredLevel);
                    packet << static_cast<uint32_t>(trainerSpell.cost); // reputation multiplier
                    packet << static_cast<uint32_t>(spellInfo->getId());

                    uint8_t requiredSpellCount = 0;
                    constexpr uint8_t maxRequiredCount = 3;
                    for (const auto requiredSpell : trainerSpell.requiredSpell)
                    {
                        if (requiredSpell == 0)
                            continue;

                        packet << static_cast<uint32_t>(requiredSpell);
                        ++requiredSpellCount;

                        if (requiredSpellCount >= maxRequiredCount)
                            break;

                        const auto requiredSpells = sSpellMgr.getSpellsRequiredRangeForSpell(requiredSpell);
                        for (const auto& itr : requiredSpells)
                        {
                            packet << static_cast<uint32_t>(itr.second);
                            ++requiredSpellCount;

                            if (requiredSpellCount >= maxRequiredCount)
                                break;
                        }

                        if (requiredSpellCount >= maxRequiredCount)
                            break;
                    }

                    while (requiredSpellCount < maxRequiredCount)
                    {
                        packet << static_cast<uint32_t>(0);
                        ++requiredSpellCount;
                    }

                    packet << static_cast<uint32_t>(trainerSpell.requiredSkillLine);
                    packet << static_cast<uint32_t>(trainerSpell.requiredSkillLineValue);
                    packet << clientSpellState(&trainerSpell);

                    ++count;
                }

                packet.writeString(uiMessage);

                packet.writeByteSeq(guid[6]);
                packet.writeByteSeq(guid[7]);
                packet.writeByteSeq(guid[1]);
                packet.writeByteSeq(guid[3]);

                packet << static_cast<uint32_t>(1); // Unk

                packet.writeByteSeq(guid[5]);
                packet.writeByteSeq(guid[0]);
                packet.writeByteSeq(guid[2]);

                packet << static_cast<uint32_t>(trainer->TrainerType);

                packet.putBits(countBitPos, count, 19);

                sLogger.info("SendTrainerList : {} TrainerSpells in list", count);

                return true;
            }
            else
            {
                packet << creature->getGuid();
                packet << static_cast<uint32_t>(trainer->TrainerType);

                if (m_protocol.expansion >= WoW::Expansion::_Cata)
                    packet << static_cast<uint32_t>(1); // Unk

                size_t count_p = packet.wpos();
                packet << static_cast<uint32_t>(sObjectMgr.getTrainerSpellSetById(trainer->spellset_id)->size());

                uint32_t count = 0;

                for (auto& spellItr : *sObjectMgr.getTrainerSpellSetById(trainer->spellset_id))
                {
                    auto trainerSpell = spellItr;

                    const auto spellInfo = trainerSpell.castRealSpell != nullptr ? trainerSpell.castSpell : trainerSpell.learnSpell;
                    if (spellInfo == nullptr)
                        continue;

                    if (!player->isSpellFitByClassAndRace(trainerSpell.getTaughtSpell()->getId()))
                        continue;

                    if (spellItr.isStatic == 0)
                    {
                        // trainer has max level to train, skip all spells higher.
                        if (trainer->can_train_max_level)
                            if (spellItr.requiredLevel > trainer->can_train_max_level)
                                continue;

                        // trainer has min_skill_value, skip all spells lower
                        if (trainer->can_train_min_skill_value)
                            if (spellItr.requiredSkillLineValue < trainer->can_train_min_skill_value)
                                continue;

                        // trainer has max_skill_value, skip all spells higher
                        if (trainer->can_train_max_skill_value)
                            if (spellItr.requiredSkillLineValue > trainer->can_train_max_skill_value)
                                continue;
                    }

                    packet << static_cast<uint32_t>(spellInfo->getId());
                    packet << clientSpellState(&trainerSpell);
                    packet << static_cast<uint32_t>(trainerSpell.cost);
                    if (m_protocol.expansion < WoW::Expansion::_Cata)
                    {
                        packet << uint32_t(0); // Unk
                        packet << uint32_t(trainerSpell.isPrimaryProfession);
                    }
                    packet << static_cast<uint8_t>(trainerSpell.requiredLevel);
                    packet << static_cast<uint32_t>(trainerSpell.requiredSkillLine);
                    packet << static_cast<uint32_t>(trainerSpell.requiredSkillLineValue);

                    // Get the required spells to learn this spell
                    uint8_t requiredSpellCount = 0;
                    const auto maxRequiredCount = TrainerSpell::getMaxRequiredSpellCount();
                    for (const auto requiredSpell : trainerSpell.requiredSpell)
                    {
                        if (requiredSpell == 0)
                            continue;

                        packet << static_cast<uint32_t>(requiredSpell);
                        ++requiredSpellCount;

                        if (requiredSpellCount >= maxRequiredCount)
                            break;

                        const auto requiredSpells = sSpellMgr.getSpellsRequiredRangeForSpell(requiredSpell);
                        for (const auto& itr : requiredSpells)
                        {
                            packet << static_cast<uint32_t>(itr.second);
                            ++requiredSpellCount;

                            if (requiredSpellCount > maxRequiredCount)
                                break;
                        }

                        if (requiredSpellCount >= maxRequiredCount)
                            break;
                    }

                    while (requiredSpellCount < maxRequiredCount)
                    {
                        packet << static_cast<uint32_t>(0);
                        ++requiredSpellCount;
                    }

                    if (m_protocol.expansion >= WoW::Expansion::_Cata)
                    {
                        packet << static_cast<uint32_t>(trainerSpell.isPrimaryProfession && player->getFreePrimaryProfessionPoints() != 0);
                        packet << static_cast<uint32_t>(trainerSpell.isPrimaryProfession);
                    }
                    ++count;
                }

                packet.put<uint32_t>(count_p, count);
                packet << uiMessage;

                sLogger.info("SendTrainerList : {} TrainerSpells in list", count);

                return true;
            }
        }

        bool internalDeserialise(WorldPacket& /*packet*/) override { return false; }
    };
}
