/*
===========================================================================

  Copyright (c) 2010-2015 Darkstar Dev Teams

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see http://www.gnu.org/licenses/

===========================================================================
*/

#pragma once

#include <vector>

#include "common/mmo.h"

#include "entities/mob_entity.h"
#include "spell.h"

class CMobSpellContainer
{
public:
    CMobSpellContainer(CMobEntity* PMob);

    // These methods return a random spell
    auto GetAggroSpell() -> Maybe<xi::Spell>;                                // -ga spell, dia, bio, paralyze, silence, blind
    auto GetGaSpell() -> Maybe<xi::Spell>;                                   // AoE damage spells, stonega, diaga
    auto GetDamageSpell() -> Maybe<xi::Spell>;                               // Single target damage spells, stone
    auto GetBuffSpell() -> Maybe<xi::Spell>;                                 // stoneskin, utsusemi, blink
    auto GetBuffSpellsFor(CBattleEntity* PTarget) -> std::vector<xi::Spell>; // castable buffs the target still lacks
    auto GetDebuffSpell() -> Maybe<xi::Spell>;
    auto GetHealSpell() -> Maybe<xi::Spell>;   // cures, regen, armys paeon
    auto GetNaSpell() -> Maybe<xi::Spell>;     // silena, blindna etc
    auto GetSevereSpell() -> Maybe<xi::Spell>; // select spells like death, impact, meteor
    auto GetSpell() -> Maybe<xi::Spell>;       // return a random spell

    auto IsAnySpellAvailable() -> bool;

    auto HasSpells() const -> bool;
    auto HasMPSpells() const -> bool;
    auto HasNaSpell(xi::Spell spellId) const -> bool;
    auto HasGaSpells() const -> bool;
    auto HasDamageSpells() const -> bool;
    auto HasBuffSpells() const -> bool;
    auto HasHealSpells() const -> bool;
    auto HasNaSpells() const -> bool;
    auto HasRaiseSpells() const -> bool;
    auto HasDebuffSpells() const -> bool;
    auto HasSevereSpells() const -> bool;

    void ClearSpells();
    void AddSpell(xi::Spell spellId);
    void RemoveSpell(xi::Spell spellId);

    auto GetAvailable(xi::Spell spellId) -> Maybe<xi::Spell>;
    auto GetBestAvailable(xi::SpellFamily family) -> Maybe<xi::Spell>;
    auto GetBestIndiSpell(CBattleEntity* PMaster) -> Maybe<xi::Spell>;
    auto GetBestEntrustedSpell(CBattleEntity* PMaster) -> Maybe<xi::Spell>;
    auto GetBestAgainstTargetWeakness(CBattleEntity* PTarget, xi::Spell spellId) -> Maybe<xi::Spell>;
    auto EnSpellAgainstTargetWeakness(CBattleEntity* PTarget) -> Maybe<xi::Spell>;
    auto StormDayAgainstTargetWeakness(CBattleEntity* PTarget) -> Maybe<xi::Spell>;
    auto HelixAgainstTargetWeakness(CBattleEntity* PTarget) -> Maybe<xi::Spell>;
    auto GetStormDay() -> Maybe<xi::Spell>;
    auto GetHelixDay() -> Maybe<xi::Spell>;

    std::vector<xi::Spell> m_gaList;
    std::vector<xi::Spell> m_damageList;
    std::vector<xi::Spell> m_buffList;
    std::vector<xi::Spell> m_debuffList;
    std::vector<xi::Spell> m_healList;
    std::vector<xi::Spell> m_naList;
    std::vector<xi::Spell> m_raiseList;
    std::vector<xi::Spell> m_severeList;

private:
    CMobEntity* m_PMob;
    bool        m_hasSpells{};
};
