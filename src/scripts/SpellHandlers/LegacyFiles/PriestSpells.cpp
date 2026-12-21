/*
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (c) 2007-2015 Moon++ Team <http://www.moonplusplus.info>
 * Copyright (C) 2008-2011 ArcEmu Team <http://www.ArcEmu.org/>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Setup.h"
#include "Objects/Units/Players/Player.hpp"
#include "Server/Script/ScriptMgr.hpp"
#include "Spell/Spell.hpp"
#include "Spell/SpellAura.hpp"
#include "Spell/SpellInfo.hpp"

bool Penance(uint8_t /*effectIndex*/, Spell* pSpell)
{
    Player* player = pSpell->getPlayerCaster();
    Unit* target = pSpell->getUnitTarget();

    if (!player || !player->isAlive() || !target || !target->isAlive())
        return true;

    // index 0 contains the spell for the first tick, index 1 is the peroidic cast spell.
    uint32_t hostileSpell[2] = {0, 0};
    uint32_t friendlySpell[2] = {0, 0};

    switch (pSpell->getSpellInfo()->getId())
    {
        // WotLK+
        case 47540: //Rank 1
            hostileSpell[0] = 47666;
            hostileSpell[1] = 47758;

            friendlySpell[0] = 47750;
            friendlySpell[1] = 47757;
            break;
        case 53005:
            hostileSpell[0] = 52998;
            hostileSpell[1] = 53001;

            friendlySpell[0] = 52983;
            friendlySpell[1] = 52986;
            break;
        case 53006:
            hostileSpell[0] = 52999;
            hostileSpell[1] = 53002;

            friendlySpell[0] = 52984;
            friendlySpell[1] = 52987;
            break;
        case 53007:
            hostileSpell[0] = 53000;
            hostileSpell[1] = 53003;

            friendlySpell[0] = 52985;
            friendlySpell[1] = 52988;
            break;
        // WoW Forever (1.60.1.70959)
        case 402174: // Rank 1
            hostileSpell[0] = 402284;
            hostileSpell[1] = 402261;
            friendlySpell[0] = 402289;
            friendlySpell[1] = 402277;
            break;
        case 1240720: // Rank 2
            hostileSpell[0] = 1240727;
            hostileSpell[1] = 1240734;
            friendlySpell[0] = 1240723;
            friendlySpell[1] = 1240732;
            break;
        case 1240721: // Rank 3
            hostileSpell[0] = 1240730;
            hostileSpell[1] = 1240736;
            friendlySpell[0] = 1240724;
            friendlySpell[1] = 1240733;
            break;
        case 1316995: // Rank 4
            hostileSpell[0] = 1316993;
            hostileSpell[1] = 1316994;
            friendlySpell[0] = 1316991;
            friendlySpell[1] = 1316992;
            break;

        default:
            return true;
    }

    if (player->isValidAttackableTarget(target)) // Do holy damage
    {
        // First tick is instant.
        player->castSpell(target, hostileSpell[0], true);
        player->castSpell(target, hostileSpell[1], false);
    }
    else // Heal
    {
        player->castSpell(target, friendlySpell[0], true);
        player->castSpell(target, friendlySpell[1], false);
    }
    return true;
}

bool PainAndSufferingProc(uint8_t /*effectIndex*/, Spell* pSpell)
{
    Player* caster = pSpell->getPlayerCaster();
    if (caster == NULL)
        return true;

    Unit* target = pSpell->getUnitTarget();
    if (target == NULL)
        return true;

    uint32_t shadowWordPain[] =
    {
        //SPELL_HASH_SHADOW_WORD__PAIN
        589,
        594,
        970,
        992,
        2767,
        10892,
        10893,
        10894,
        11639,
        14032,
        15654,
        17146,
        19776,
        23268,
        23952,
        24212,
        25367,
        25368,
        27605,
        30854,
        30898,
        34441,
        34941,
        34942,
        37275,
        41355,
        46560,
        48124,
        48125,
        57778,
        59864,
        60005,
        60446,
        65541,
        68088,
        68089,
        68090,
        72318,
        72319,
        0
    };
    Aura* aura = target->getAuraWithId(shadowWordPain, caster->getGuid());
    if (aura == nullptr)
        return true;

    // Set new aura's duration, reset event timer and set client visual aura
    aura->refreshOrModifyStack(true);

    return true;
}

void SetupLegacyPriestSpells(ScriptMgr* mgr)
{
    if (WoW::getServerExpansion() == WoW::Expansion::_WoWForever)
    {
        uint32_t penanceIds[] = {402174, 1240720, 1240721, 1316995, 0}; // Ranks 1-4
        mgr->register_dummy_spell(penanceIds, &Penance);
        return;
    }

    if (!WoW::isServerContentAtLeast(WoW::Expansion::_WotLK))
        return;

    if (WoW::isServerContent(WoW::Expansion::_WotLK))
    {
        uint32_t penanceIds[] = {47540, 53005, 53006, 53007, 0}; // Ranks 1-4
        mgr->register_dummy_spell(penanceIds, &Penance);
    }
    else
    {
        uint32_t penanceIds[] = {47540, 0}; // Rank 1
        mgr->register_dummy_spell(penanceIds, &Penance);
    }

    if (WoW::isServerContentBefore(WoW::Expansion::_Mop))
        mgr->register_script_effect(47948, &PainAndSufferingProc);
}
