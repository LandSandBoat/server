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

#include "data/enums/mob_skill.h"
#include "data/enums/mob_skill_list.h"
#include "map/data/datasets/mob_skill_lists/dataset.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace
{

using MobSkillListsDataset = xi::data::datasets::mob_skill_lists::Dataset;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto findList(const xi::data::MobSkillLists& lists, const xi::MobSkillList id) -> const xi::data::MobSkillListData&
{
    const auto it = std::ranges::find(lists.Lists, id, &xi::data::MobSkillListData::Id);
    REQUIRE(it != lists.Lists.end());
    return *it;
}

} // namespace

TEST_CASE("mob_skill_lists: reads the lists in data/mob_skill_lists.yaml", "[data][mobskill]")
{
    const auto lists = MobSkillListsDataset::decode(slurp("data/mob_skill_lists.yaml"));

    CHECK(std::ranges::is_sorted(lists.Lists, {}, &xi::data::MobSkillListData::Id));

    const auto& adamantoise = findList(lists, xi::MobSkillList::Adamantoise);
    CHECK(std::to_underlying(adamantoise.Id) == 2);
    CHECK(adamantoise.Skills == std::vector{
                                    xi::MobSkill::TortoiseSong1,
                                    xi::MobSkill::HeadButtTurtle1,
                                    xi::MobSkill::TortoiseStomp1,
                                    xi::MobSkill::HardenShell1,
                                    xi::MobSkill::EarthBreath1,
                                    xi::MobSkill::AquaBreath1,
                                });
    CHECK(adamantoise.Abilities.empty());

    const auto& jugHare = findList(lists, xi::MobSkillList::JugHare);
    CHECK(jugHare.Skills.empty());
    CHECK(jugHare.Abilities == std::vector<uint16>{ 672, 673, 674, 735 });

    CHECK(findList(lists, xi::MobSkillList::NmCorpselights).Skills.empty());
}
