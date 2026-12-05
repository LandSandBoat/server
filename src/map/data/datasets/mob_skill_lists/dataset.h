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

#pragma once

#include "common/cbasetypes.h"
#include "data/enums/mob_skill.h"
#include "data/enums/mob_skill_list.h"

#include <string_view>
#include <vector>

namespace xi::data
{

struct MobSkillListData
{
    xi::MobSkillList          Id{};
    std::vector<xi::MobSkill> Skills{};
    // Temporary: shim for jug pet Ready abilities. Move to pet data when pets are migrated to YAML.
    std::vector<uint16> Abilities{}; // job ability IDs of a jug pet's Ready moves
};

struct MobSkillLists
{
    std::vector<MobSkillListData> Lists; // sorted by ID

    auto size() const -> std::size_t
    {
        return Lists.size();
    }
};

} // namespace xi::data

namespace xi::data::datasets::mob_skill_lists::wire
{

struct Document;

}

namespace xi::data::datasets::mob_skill_lists
{

struct Dataset
{
    using Records      = MobSkillLists;
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "mob_skill_lists" };
    static constexpr std::string_view kTitle{ "Mob Skill Lists" };
    static constexpr std::string_view kDescription{ "Lists of mob skills that mobs use as TP moves." };

    static auto decode(std::string_view text) -> Records;
};

} // namespace xi::data::datasets::mob_skill_lists
