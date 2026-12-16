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

#include <common/synchronized.h>
#include <common/types/hash_map.h>

#include <algorithm>
#include <deque>
#include <utility>

#include "data/datasets/mob_spell_lists/dataset.h"
#include "utils/dataset_loader.h"

#include "mob_spell_list.h"
#include "spell.h"

CMobSpellList::CMobSpellList(Maybe<xi::MobSpellList> listId)
: m_listId(listId)
{
}

auto CMobSpellList::getId() const -> Maybe<xi::MobSpellList>
{
    return m_listId;
}

void CMobSpellList::AddSpell(const xi::Spell spellId, const uint16 minLvl, const uint16 maxLvl)
{
    MobSpell_t Mob_Spell = { spellId, minLvl, maxLvl };

    m_spellList.emplace_back(Mob_Spell);
}

auto CMobSpellList::GetSpellMinLevel(const xi::Spell spellId) const -> uint16
{
    if (const auto it = std::ranges::find(m_spellList, spellId, &MobSpell_t::spellId); it != m_spellList.end())
    {
        return it->min_level;
    }

    return 255;
}

// Implement namespace to work with spells
namespace mobSpellList
{

namespace
{

HashMap<xi::MobSpellList, std::unique_ptr<CMobSpellList>> PMobSpellList;

Synchronized<std::deque<CMobSpellList>> ownedSpellLists;

} // namespace

// Load list of spells
void LoadMobSpellList()
{
    PMobSpellList[xi::MobSpellList::None] = std::make_unique<CMobSpellList>(xi::MobSpellList::None);

    for (const auto& list : xi::data::loadDataset<xi::data::datasets::mob_spell_lists::Dataset>())
    {
        auto PSpellList = std::make_unique<CMobSpellList>(list.Id);
        for (const auto& entry : list.Spells)
        {
            PSpellList->AddSpell(entry.Spell, entry.MinLevel, entry.MaxLevel);
        }

        PMobSpellList[list.Id] = std::move(PSpellList);
    }
}

// Get Spell By ID
auto GetMobSpellList(const xi::MobSpellList mobSpellListId) -> CMobSpellList*
{
    if (PMobSpellList.contains(mobSpellListId))
    {
        return PMobSpellList[mobSpellListId].get();
    }

    ShowErrorFmt("Mob spell list ID {} does not exist.", std::to_underlying(mobSpellListId));
    return nullptr;
}

auto AddMobSpellList(const std::vector<xi::data::MobSpellData>& spells) -> CMobSpellList*
{
    CMobSpellList spellList(std::nullopt);

    for (const auto& entry : spells)
    {
        spellList.AddSpell(entry.Spell, entry.MinLevel, entry.MaxLevel);
    }

    return ownedSpellLists.write([&](auto& lists) -> CMobSpellList*
                                 {
                                     return &lists.emplace_back(std::move(spellList));
                                 });
}

}; // namespace mobSpellList
