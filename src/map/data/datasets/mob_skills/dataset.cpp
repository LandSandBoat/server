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

#include "data/datasets/mob_skills/dataset.h"

#include "data/datasets/mob_skills/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <variant>

namespace xi::data::datasets::mob_skills
{

namespace
{

constexpr float  kDefaultRange{ 7.0f };
constexpr uint16 kDefaultReadyTime{ 1500 };
constexpr uint8  kMaxKnockback{ 7 };

auto toSkill(const std::string& key, const wire::MobSkill& source) -> MobSkillData
{
    MobSkillData record{
        .Id        = static_cast<xi::MobSkill>(source.id),
        .Name      = source.name.value_or(key),
        .Animation = source.animation,
        .ReadyTime = std::chrono::milliseconds(source.ready_time.value_or(kDefaultReadyTime)),
        .Target    = xi::TargetType::Enemy,
        .Range     = source.range.value_or(kDefaultRange),
        .Flags     = yaml::resolveFlags(source.flags),
        .Param     = source.param.value_or(0),
    };

    if (source.target)
    {
        record.Target = yaml::resolveFlags(source.target);
        if (record.Target == xi::TargetType::None)
        {
            throw std::runtime_error(fmt::format("{} needs at least one target", key));
        }
    }

    for (const auto& skillchain : source.skillchain.value_or(std::vector<yaml::EnumToken<xi::SkillchainType>>{}))
    {
        record.Skillchain.emplace_back(yaml::resolveEnum(skillchain));
    }

    if (record.Skillchain.size() > 3)
    {
        throw std::runtime_error(fmt::format("{} has more than three skillchain properties", key));
    }

    const auto knockback = source.knockback.value_or(0);
    if (knockback > kMaxKnockback)
    {
        throw std::runtime_error(fmt::format("{} knockback {} is above {}", key, knockback, kMaxKnockback));
    }

    record.Knockback = static_cast<Knockback>(knockback);

    if (source.aoe)
    {
        record.Aoe = shared::toAoe(*source.aoe);
        if (const auto* cone = std::get_if<AoeConeData>(&record.Aoe->Shape))
        {
            if (source.range)
            {
                throw std::runtime_error(fmt::format("{} is a cone; its range is the cone distance", key));
            }

            record.Range = cone->Distance;
        }
    }

    return record;
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records                    records;
    std::unordered_set<uint16> skillIds;

    for (const auto& [key, source] : document.mob_skills)
    {
        yaml::verifyNamedMapEntry<xi::MobSkill>(key, source.id);
        if (!skillIds.insert(source.id).second)
        {
            throw std::runtime_error(fmt::format("duplicate mob skill id {}", source.id));
        }

        records.Skills.emplace_back(toSkill(key, source));
    }

    std::ranges::sort(records.Skills, {}, &MobSkillData::Id);
    return records;
}

} // namespace xi::data::datasets::mob_skills
