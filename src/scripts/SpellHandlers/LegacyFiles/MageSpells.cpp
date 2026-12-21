/*
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (c) 2007-2015 Moon++ Team <http://www.moonplusplus.info>
 * Copyright (C) 2008-2012 ArcEmu Team <http://www.ArcEmu.org/>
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

bool Cold_Snap(uint8_t /*effectIndex*/, Spell* pSpell)
{
    if (!pSpell->getPlayerCaster())
        return true;

    pSpell->getPlayerCaster()->clearCooldownsOnLine(6, pSpell->getSpellInfo()->getId());
    return true;
}

bool Living_Bomb(uint8_t effectIndex, Aura* pAura, bool apply)
{
    Unit* caster = pAura->getUnitCaster();
    if (caster && !apply)
        caster->castSpell(pAura->getOwner(), pAura->getSpellInfo()->getEffectBasePoints(effectIndex) + 1, true);
    return true;
}

bool SummonWaterElemental(uint8_t /*effectIndex*/, Spell* pSpell)
{
    Unit* caster = pSpell->getUnitCaster();
    if (caster == NULL)
        return true;

    if (caster->hasAurasWithId(70937)) // Glyph of Eternal Water
        caster->castSpell(caster, 70908, true);
    else
        caster->castSpell(caster, 70907, true);

    return true;
}

bool TormentOfTheWeak(uint8_t effectIndex, Aura* a, bool apply)
{
    Unit* m_target = a->getOwner();

    if (m_target->isPlayer())
    {
        static_cast<Player*>(m_target)->m_increaseDmgSnaredSlowed += ((apply) ? 1 : -1) * (uint32_t)(((float)a->getEffectDamage(effectIndex)) / 100);
    }

    return true;
}

bool FingersOfFrost(uint8_t effectIndex, Aura* a, bool apply) // Should be visible to client by using ID 74396
{
    Player* caster = a->getPlayerCaster();

    if (caster == NULL)
        return true;

    if (apply)
        caster->setTriggerChill(44544, a->getEffectDamage(effectIndex), false);
    else
        caster->setTriggerChill(0, 0, false);

    return true;
}

bool BrainFreeze(uint8_t effectIndex, Aura* a, bool apply)
{
    Player* caster = a->getPlayerCaster();

    if (caster == NULL)
        return true;

    if (apply)
        caster->setTriggerChill(57761, a->getEffectDamage(effectIndex), false);
    else
        caster->setTriggerChill(0, 0, false);

    return true;
}

bool MagicAbsorbtion(uint8_t effectIndex, Aura* a, bool apply)
{
    Unit* m_target = a->getOwner();

    if (m_target->isPlayer())
    {
        Player* p_target = static_cast<Player*>(m_target);

        if (apply)
            p_target->m_RegenManaOnSpellResist += (a->getEffectDamage(effectIndex) / 100);
        else
            p_target->m_RegenManaOnSpellResist -= (a->getEffectDamage(effectIndex) / 100);
    }

    return true;
}

bool MirrorImage(uint8_t effectIndex, Aura* pAura, bool apply)
{
    Unit* caster = pAura->getUnitCaster();
    if (caster != NULL && apply && effectIndex == 2)
        if (caster->getGuid() == pAura->getOwner()->getCreatedByGuid())
            caster->castSpell(pAura->getOwner(), pAura->getSpellInfo()->getEffectTriggerSpell(effectIndex), true);

    return true;
}

void SetupLegacyMageSpells(ScriptMgr* mgr)
{
    const auto contentExp = WoW::getContentExpansion(WoW::getServerExpansion());
    const bool isAtLeastTbc = WoW::isServerContentAtLeast(WoW::Expansion::_TBC);
    const bool isAtLeastWotlk = WoW::isServerContentAtLeast(WoW::Expansion::_WotLK);
    const bool isWotlk = (contentExp == WoW::Expansion::_WotLK);
    const bool isWowForever = WoW::isServerExpansion(WoW::Expansion::_WoWForever);

    mgr->register_dummy_spell(11958, &Cold_Snap);

    if (isAtLeastTbc)
        mgr->register_dummy_spell(31687, &SummonWaterElemental);

    if (isAtLeastWotlk)
    {
        mgr->register_dummy_aura(44457, &Living_Bomb);
        if (isWotlk)
        {
            mgr->register_dummy_aura(55359, &Living_Bomb);
            mgr->register_dummy_aura(55360, &Living_Bomb);

            uint32_t tormentoftheweakids[] = {29447, 55339, 55340, 0};
            mgr->register_dummy_aura(tormentoftheweakids, &TormentOfTheWeak);
        }

        uint32_t fingersoffrostids[] = {44543, 44545, 0};
        mgr->register_dummy_aura(fingersoffrostids, &FingersOfFrost);

        uint32_t brainfreezeids[] = {44546, 44548, 44549, 0};
        mgr->register_dummy_aura(brainfreezeids, &BrainFreeze);

        mgr->register_dummy_aura(55342, &MirrorImage);
    }

    if (isWowForever)
    {
        uint32_t magicabsorbtionids[] = {29441, 0};
        mgr->register_dummy_aura(magicabsorbtionids, &MagicAbsorbtion);
    }
    else
    {
        uint32_t magicabsorbtionids[] = {29441, 29444, 0};
        mgr->register_dummy_aura(magicabsorbtionids, &MagicAbsorbtion);
    }
}
