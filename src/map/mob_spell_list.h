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

#include "common/cbasetypes.h"
#include "common/types/maybe.h"
#include "data/enums/mob_spell_list.h"
#include "data/shared_types/mob_spells/dataset.h"

#include "spell.h"

struct MobSpell_t
{
    xi::Spell spellId;
    uint16    min_level;
    uint16    max_level;
};

class CMobSpellList
{
public:
    CMobSpellList(Maybe<xi::MobSpellList> listId);

    auto getId() const -> Maybe<xi::MobSpellList>;

    void AddSpell(xi::Spell spellId, uint16 minLvl, uint16 maxLvl);
    auto GetSpellMinLevel(xi::Spell spellId) const -> uint16;

    // main spell list
    std::vector<MobSpell_t> m_spellList;

private:
    Maybe<xi::MobSpellList> m_listId{};
};

namespace mobSpellList
{

void LoadMobSpellList();

auto GetMobSpellList(xi::MobSpellList mobSpellListId) -> CMobSpellList*;

auto AddMobSpellList(const std::vector<xi::data::MobSpellData>& spells) -> CMobSpellList*;

}; // namespace mobSpellList
