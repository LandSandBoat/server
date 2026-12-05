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

#include "data/datasets/mob_skill_lists/dataset.h"

#include "data/datasets/mob_skill_lists/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace xi::data::datasets::mob_skill_lists
{

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records                    records;
    std::unordered_set<uint16> listIds;

    for (const auto& [key, source] : document.mob_skill_lists)
    {
        yaml::verifyNamedMapEntry<xi::MobSkillList>(key, source.id);
        if (!listIds.insert(source.id).second)
        {
            throw std::runtime_error(fmt::format("mob skill list ID {} is used twice", source.id));
        }

        // Temporary: shim for jug pet Ready abilities. Move to pet data when pets are migrated to YAML.
        if (source.skills && source.abilities)
        {
            throw std::runtime_error(fmt::format("{} has both skills and abilities", key));
        }

        MobSkillListData record{
            .Id        = static_cast<xi::MobSkillList>(source.id),
            .Abilities = source.abilities.value_or(std::vector<uint16>{}),
        };

        std::unordered_set<xi::MobSkill> skills;
        for (const auto& token : source.skills.value_or(std::vector<yaml::EnumToken<xi::MobSkill>>{}))
        {
            const auto skill = yaml::resolveEnum(token);
            if (!skills.insert(skill).second)
            {
                throw std::runtime_error(fmt::format("{} lists mob skill {} twice", key, token.Value));
            }

            record.Skills.emplace_back(skill);
        }

        // Temporary: shim for jug pet Ready abilities. Move to pet data when pets are migrated to YAML.
        if (std::unordered_set<uint16>{ record.Abilities.begin(), record.Abilities.end() }.size() != record.Abilities.size())
        {
            throw std::runtime_error(fmt::format("{} lists an ability twice", key));
        }

        records.Lists.emplace_back(std::move(record));
    }

    std::ranges::sort(records.Lists, {}, &MobSkillListData::Id);
    return records;
}

} // namespace xi::data::datasets::mob_skill_lists
