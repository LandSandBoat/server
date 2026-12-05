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
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace xi::data::datasets::mob_skill_lists::wire
{

struct MobSkillList
{
    uint16                                                    id{};
    std::optional<std::vector<yaml::EnumToken<xi::MobSkill>>> skills;
    // Temporary: shim for jug pet Ready abilities. Move to pet data when pets are migrated to YAML.
    std::optional<std::vector<uint16>> abilities;
};

struct Document
{
    std::map<std::string, MobSkillList> mob_skill_lists;

    using YamlRoot = yaml::DatasetRoot<&Document::mob_skill_lists>;
};

} // namespace xi::data::datasets::mob_skill_lists::wire

template <>
struct glz::json_schema<xi::data::datasets::mob_skill_lists::wire::MobSkillList>
{
    glz::schema id{ .description = "Skill list ID. Mob templates, mob_pools and the SKILL_LIST mob mod use this ID.", .minimum = 1L, .maximum = 65535L };
    glz::schema skills{ .description = "Mob skills in the list.", .uniqueItems = true };
    glz::schema abilities{ .description = "Job ability IDs of a jug pet's Ready moves. A list has skills or abilities, not both.", .uniqueItems = true };
};

template <>
struct glz::json_schema<xi::data::datasets::mob_skill_lists::wire::Document>
{
    glz::schema mob_skill_lists{ .description = "Mob skill lists keyed by name." };
};
