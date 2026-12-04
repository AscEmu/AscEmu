/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Logging/Logger.hpp"
#include "Server/World.h"
#include "Server/WorldSession.h"
#include "Server/Packets/ManagedPacket.h"
#include "Server/Packets/CmsgUnlearnSkill.h"
#include "Server/Packets/CmsgLearnTalent.h"
#include "Server/Packets/CmsgLearnTalentMultiple.h"
#include "Server/Packets/CmsgSetPrimaryTalentTree.h"
#include "Server/Packets/CmsgTraitsCommitConfig.h"
#include "Server/Packets/SmsgTraitConfigCommitFailed.h"
#include "Objects/Units/Players/Player.hpp"
#include "Objects/Units/Players/PlayerTraits.hpp"

using namespace AscEmu::Packets;

void WorldSession::handleUnlearnSkillOpcode(WorldPacket& recvPacket)
{
    CmsgUnlearnSkill srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    _player->removeSkillLine(static_cast<uint16_t>(srlPacket.skillLineId));
}

void WorldSession::handleTraitsCommitConfigOpcode(WorldPacket& recvPacket)
{
    CmsgTraitsCommitConfig srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    // 1.60 has no sub trees
    auto result = AscEmu::Traits::CommitResult::Unknown;
    if (srlPacket.subTreeCount == 0)
        result = _player->getTraits().commit(srlPacket.configId, srlPacket.entries);

    if (result != AscEmu::Traits::CommitResult::Ok)
    {
        SmsgTraitConfigCommitFailed failed(srlPacket.configId, static_cast<uint8_t>(result));
        sendManagedPacket(failed);
    }
}

void WorldSession::handleLearnTalentOpcode(WorldPacket& recvPacket)
{
    CmsgLearnTalent srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    if (!srlPacket.talentIds.empty())
    {
        for (const auto talentId : srlPacket.talentIds)
            _player->learnTalent(talentId, 0);
    }
    else
    {
        _player->learnTalent(srlPacket.talentId, srlPacket.requestedRank);
    }

    _player->sendTalentsInfo();
}

void WorldSession::handleUnlearnTalents(WorldPacket& /*recvPacket*/)
{
    const uint32_t resetPrice = _player->calcTalentResetCost(_player->getTalentResetsCount());
    if (!_player->hasEnoughCoinage(resetPrice))
        return;

    _player->setTalentResetsCount(_player->getTalentResetsCount() + 1);
    _player->modCoinage(-static_cast<int32_t>(resetPrice));
    _player->resetTalents();
}


void WorldSession::handleLearnMultipleTalentsOpcode([[maybe_unused]] WorldPacket& recvPacket)
{
#if VERSION_STRING < Cata
#if VERSION_STRING > TBC
    CmsgLearnTalentMultiple srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    sLogger.debug("Recieved CMSG_LEARN_TALENTS_MULTIPLE");

    for (auto learnTalent : srlPacket.multipleTalents)
        _player->learnTalent(learnTalent.talentId, learnTalent.talentRank);

    _player->sendTalentsInfo();
#endif
#endif
}

void WorldSession::handleLearnPreviewTalentsOpcode([[maybe_unused]] WorldPacket& recvPacket)
{
#if VERSION_STRING >= Cata
    int32_t current_tab;
    uint32_t talent_count;
    uint32_t talent_id;
    uint32_t talent_rank;
    //if currentTab -1 player has already the spec.
    recvPacket >> current_tab;
    recvPacket >> talent_count;

    for (uint32_t i = 0; i < talent_count; ++i)
    {
        recvPacket >> talent_id;
        recvPacket >> talent_rank;

        _player->learnTalent(talent_id, talent_rank);
    }

    _player->sendTalentsInfo();
#endif
}

void WorldSession::handleSetPrimaryTalentTreeOpcode([[maybe_unused]] WorldPacket& recvPacket)
{
#if VERSION_STRING >= Mop
    CmsgSetPrimaryTalentTree srlPacket;
    if (!parsePacket(recvPacket, srlPacket))
        return;

    _player->setPrimaryTalentSpecialization(srlPacket.specializationTabId);
#endif
}
