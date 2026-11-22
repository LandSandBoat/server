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

#include "data/datasets/pets/dataset.h"

#include "data/datasets/pets/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace xi::data::datasets::pets
{

namespace
{

constexpr uint8  kDefaultRange{ 3 };
constexpr double kDefaultAnimationTime{ 2.0 };
constexpr double kDefaultPrepareTime{ 1.0 };
constexpr uint8  kMaxKnockback{ 7 };

auto toMilliseconds(const double seconds) -> std::chrono::milliseconds
{
    return std::chrono::milliseconds{ std::llround(seconds * 1000.0) };
}

auto toSkill(const std::string& key, const wire::PetSkill& source) -> PetSkillData
{
    PetSkillData record{
        .Id            = static_cast<xi::PetSkill>(source.id),
        .Name          = key,
        .MobSkill      = yaml::resolveEnum(source.mob_skill),
        .Animation     = source.animation,
        .Range         = source.range.value_or(kDefaultRange),
        .Target        = xi::TargetType::Enemy,
        .MasterRange   = source.master_range.value_or(0),
        .AnimationTime = toMilliseconds(source.animation_time.value_or(kDefaultAnimationTime)),
        .PrepareTime   = toMilliseconds(source.prepare_time.value_or(kDefaultPrepareTime)),
        .Message       = yaml::resolveEnum(source.message),
        .Flags         = yaml::resolveFlags(source.flags),
        .Param         = source.param.value_or(0),
    };

    auto category = xi::ActionCategory::PetSkillFinish;
    if (source.mob_skill)
    {
        category = xi::ActionCategory::MobSkillFinish;
    }

    record.Category = yaml::resolveEnum(source.category, category);

    if (source.target)
    {
        record.Target = yaml::resolveFlags(source.target);
        if (record.Target == xi::TargetType::None)
        {
            throw std::runtime_error(fmt::format("{} needs at least one target", key));
        }
    }

    const auto knockback = source.knockback.value_or(0);
    if (knockback > kMaxKnockback)
    {
        throw std::runtime_error(fmt::format("{} knockback {} is above {}", key, knockback, kMaxKnockback));
    }

    record.Knockback = static_cast<Knockback>(knockback);

    if (source.aoe)
    {
        if (source.master_range)
        {
            throw std::runtime_error(fmt::format("{} has an aoe, so master_range does not apply", key));
        }

        record.Aoe       = shared::toAoe(*source.aoe);
        const auto* cone = std::get_if<AoeConeData>(&record.Aoe->Shape);
        if (cone && cone->Origin != xi::ConeOrigin::Front)
        {
            throw std::runtime_error(fmt::format("{} has a cone that does not open to the front", key));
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

    return record;
}

auto toAttributes(const std::optional<shared::MobAttributes>& source, const std::string& key) -> MobAttributesOverrides
{
    if (source && (source->behaviors || source->spawn || source->element || source->detects || source->animation_speed || source->charmable || source->mods || source->mob_mods))
    {
        throw std::runtime_error(fmt::format("{} sets attributes that pets do not use", key));
    }

    return convertAttributes(source, key);
}

auto toPet(const std::string& key, const wire::Pet& source, const wire::PetGroup& group) -> PetData
{
    if (source.name.empty())
    {
        throw std::runtime_error(fmt::format("{} has no name", key));
    }

    PetData record{
        .Id         = static_cast<xi::PetId>(source.id),
        .Name       = source.name,
        .Species    = yaml::resolveEnum(source.species, yaml::resolveEnum(group.species)),
        .MinLevel   = source.min_level.value_or(1),
        .MaxLevel   = source.max_level.value_or(99),
        .Duration   = std::chrono::seconds(source.duration.value_or(0)),
        .Element    = yaml::resolveEnum(source.element),
        .DamageType = yaml::resolveEnum(source.damage_type),
        .SpellList  = yaml::resolveEnum(source.spell_list),
        .SkillList  = std::to_underlying(yaml::resolveEnum(source.skill_list)),
        .Attributes = toAttributes(source.attributes, key),
        .Names      = group.names.value_or(std::map<uint16, std::string>{}),
    };

    if (record.Species == xi::Species::None)
    {
        throw std::runtime_error(fmt::format("{} has no species", key));
    }

    if (record.MinLevel > record.MaxLevel)
    {
        throw std::runtime_error(fmt::format("{} min_level is above max_level", key));
    }

    return record;
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records                    records;
    std::unordered_set<uint8>  petIds;
    std::unordered_set<uint16> skillIds;

    for (const auto& [groupName, group] : document.pets)
    {
        const auto groupAttributes = toAttributes(group.attributes, groupName);

        for (const auto& [id, name] : group.names.value_or(std::map<uint16, std::string>{}))
        {
            if (id == 0 || name.empty())
            {
                throw std::runtime_error(fmt::format("{} name {} is empty or has id 0", groupName, id));
            }
        }

        std::vector<xi::PetSkill> skills;
        for (const auto& [key, source] : group.skills.value_or(std::map<std::string, wire::PetSkill>{}))
        {
            yaml::verifyNamedMapEntry<xi::PetSkill>(key, source.id);
            if (!skillIds.insert(source.id).second)
            {
                throw std::runtime_error(fmt::format("duplicate pet skill id {}", source.id));
            }

            records.Skills.emplace_back(toSkill(key, source));
            skills.emplace_back(static_cast<xi::PetSkill>(source.id));
        }

        for (const auto& token : group.shared_skills.value_or(std::vector<yaml::EnumToken<xi::PetSkill>>{}))
        {
            const auto skill = yaml::resolveEnum(token);
            if (std::ranges::contains(skills, skill))
            {
                throw std::runtime_error(fmt::format("{} lists the skill {} twice", groupName, token.Value));
            }

            skills.emplace_back(skill);
        }

        for (const auto& [key, source] : group.pets)
        {
            yaml::verifyNamedMapEntry<xi::PetId>(key, source.id);
            if (!petIds.insert(source.id).second)
            {
                throw std::runtime_error(fmt::format("duplicate pet id {}", source.id));
            }

            auto pet            = toPet(key, source, group);
            pet.GroupAttributes = groupAttributes;
            pet.Skills          = skills;
            records.List.emplace_back(std::move(pet));
        }
    }

    for (const auto& pet : records.List)
    {
        for (const auto skill : pet.Skills)
        {
            if (!skillIds.contains(std::to_underlying(skill)))
            {
                throw std::runtime_error(fmt::format("{} shares pet skill {}, which no group defines", pet.Name, std::to_underlying(skill)));
            }
        }
    }

    std::ranges::sort(records.List, {}, &PetData::Id);
    std::ranges::sort(records.Skills, {}, &PetSkillData::Id);
    return records;
}

} // namespace xi::data::datasets::pets
