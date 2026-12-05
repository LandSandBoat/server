/*
===========================================================================

  Copyright (c) 2026 LandSandBoat Dev Teams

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

#include "data/enums/mob_spell_list.h"
#include "data/enums/spell.h"
#include "map/data/datasets/mob_spell_lists/dataset.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{

using MobSpellListsDataset = xi::data::datasets::mob_spell_lists::Dataset;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto findList(const xi::data::MobSpellLists& lists, const xi::MobSpellList id) -> const xi::data::MobSpellListData&
{
    const auto it = std::ranges::find(lists, id, &xi::data::MobSpellListData::Id);
    REQUIRE(it != lists.end());
    return *it;
}

auto findSpell(const xi::data::MobSpellListData& list, const xi::Spell spell) -> const xi::data::MobSpellData&
{
    const auto it = std::ranges::find(list.Spells, spell, &xi::data::MobSpellData::Spell);
    REQUIRE(it != list.Spells.end());
    return *it;
}

} // namespace

TEST_CASE("mob_spell_lists: reads levels from data/mob_spell_lists.yaml", "[data][mobspelllist]")
{
    const auto lists = MobSpellListsDataset::decode(slurp("data/mob_spell_lists.yaml"));

    CHECK(std::ranges::is_sorted(lists, {}, &xi::data::MobSpellListData::Id));

    const auto& beastmenRdm = findList(lists, xi::MobSpellList::BeastmenRdm);
    CHECK(beastmenRdm.Name == "beastmen_rdm");

    const auto& cure = findSpell(beastmenRdm, xi::Spell::Cure);
    CHECK(cure.MinLevel == 3);
    CHECK(cure.MaxLevel == 13);

    const auto& dia = findSpell(beastmenRdm, xi::Spell::Dia);
    CHECK(dia.MinLevel == 0);
    CHECK(dia.MaxLevel == 30);

    CHECK(std::ranges::is_sorted(beastmenRdm.Spells, {}, &xi::data::MobSpellData::MinLevel));
}

TEST_CASE("mob_spell_lists: a plain list casts every spell at any level", "[data][mobspelllist]")
{
    const auto lists = MobSpellListsDataset::decode(slurp("data/mob_spell_lists.yaml"));

    const auto& defaultBuff = findList(lists, xi::MobSpellList::DefaultBuff);
    REQUIRE(defaultBuff.Spells.size() == 1);
    CHECK(defaultBuff.Spells.front().Spell == xi::Spell::KnightsMinne);
    CHECK(defaultBuff.Spells.front().MinLevel == 0);
    CHECK(defaultBuff.Spells.front().MaxLevel == 255);
}

TEST_CASE("mob_spell_lists: rejects reused ids, id 0, repeated spells and min_level above max_level", "[data][mobspelllist]")
{
    CHECK_THROWS(MobSpellListsDataset::decode("mob_spell_lists:\n  a:\n    id: 7\n    spells: [stone]\n  b:\n    id: 7\n    spells: [stone]\n"));
    CHECK_THROWS(MobSpellListsDataset::decode("mob_spell_lists:\n  a:\n    id: 0\n    spells: [stone]\n"));
    CHECK_THROWS(MobSpellListsDataset::decode("mob_spell_lists:\n  a:\n    id: 7\n    spells: [stone, stone]\n"));
    CHECK_THROWS(MobSpellListsDataset::decode("mob_spell_lists:\n  a:\n    id: 7\n    spells:\n      stone: {min_level: 20, max_level: 10}\n"));
}
