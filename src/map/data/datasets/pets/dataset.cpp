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
constexpr double kDefaultPrepareTime{ 1.0 };
constexpr uint8  kMaxKnockback{ 7 };

auto toSkill(const std::string& key, const wire::PetSkill& source) -> PetSkillData
{
    PetSkillData record{
        .Id          = static_cast<xi::PetSkill>(source.id),
        .Name        = key,
        .MobSkill    = yaml::resolveEnum(source.mob_skill),
        .Animation   = source.animation,
        .Range       = source.range.value_or(kDefaultRange),
        .Target      = xi::TargetType::Enemy,
        .MasterRange = source.master_range.value_or(0),
        .PrepareTime = std::chrono::milliseconds{ std::llround(source.prepare_time.value_or(kDefaultPrepareTime) * 1000.0) },
        .Message     = yaml::resolveEnum(source.message),
        .Flags       = yaml::resolveFlags(source.flags),
        .Param       = source.param.value_or(0),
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
    const auto type = yaml::resolveEnum(group.type);
    if (source.name.value_or("").empty() && type != xi::PetType::Automaton)
    {
        throw std::runtime_error(fmt::format("{} has no name", key));
    }

    PetData record{
        .Id         = static_cast<xi::PetId>(source.id),
        .Type       = type,
        .Name       = source.name.value_or(""),
        .Species    = yaml::resolveEnum(source.species, yaml::resolveEnum(group.species)),
        .MinLevel   = source.min_level.value_or(1),
        .MaxLevel   = source.max_level.value_or(99),
        .Duration   = std::chrono::seconds(source.duration.value_or(0)),
        .Element    = yaml::resolveEnum(source.element),
        .DamageType = yaml::resolveEnum(source.damage_type),
        .SpellList  = yaml::resolveEnum(source.spell_list),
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

auto toAutomatonWeaponSkill(const std::string& key, const wire::AutomatonWeaponSkill& source) -> AutomatonWeaponSkillData
{
    AutomatonWeaponSkillData record{
        .Id         = yaml::resolveEnum(yaml::EnumToken<xi::MobSkill>{ key }),
        .SkillLevel = source.skill_level.value_or(0),
    };

    for (const auto& frame : source.frames)
    {
        record.Frames.emplace_back(yaml::resolveEnum(frame));
    }

    if (record.Frames.empty())
    {
        throw std::runtime_error(fmt::format("{} has no frames", key));
    }

    return record;
}

auto toAutomatonSpell(const std::string& key, const wire::AutomatonSpell& source) -> AutomatonSpellData
{
    AutomatonSpellData record{
        .Id         = yaml::resolveEnum(yaml::EnumToken<xi::Spell>{ key }),
        .SkillLevel = source.skill_level.value_or(0),
        .Enfeeble   = yaml::resolveEnum(source.enfeeble),
        .Immunity   = yaml::resolveEnum(source.immunity),
    };

    for (const auto& head : source.heads)
    {
        record.Heads.emplace_back(yaml::resolveEnum(head));
    }

    if (record.Heads.empty())
    {
        throw std::runtime_error(fmt::format("{} has no heads", key));
    }

    for (const auto& effect : source.removes.value_or(std::vector<yaml::EnumToken<xi::StatusEffect>>{}))
    {
        record.Removes.emplace_back(yaml::resolveEnum(effect));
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

        if (yaml::resolveEnum(group.type) != xi::PetType::Automaton && (group.weapon_skills || group.spells))
        {
            throw std::runtime_error(fmt::format("{} is not an automaton, so it cannot have weapon_skills or spells", groupName));
        }

        for (const auto& [key, source] : group.weapon_skills.value_or(std::map<std::string, wire::AutomatonWeaponSkill>{}))
        {
            records.AutomatonWeaponSkills.emplace_back(toAutomatonWeaponSkill(key, source));
        }

        for (const auto& [key, source] : group.spells.value_or(std::map<std::string, wire::AutomatonSpell>{}))
        {
            records.AutomatonSpells.emplace_back(toAutomatonSpell(key, source));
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
    std::ranges::sort(records.AutomatonWeaponSkills, {}, &AutomatonWeaponSkillData::Id);
    std::ranges::sort(records.AutomatonSpells, {}, &AutomatonSpellData::Id);
    return records;
}

} // namespace xi::data::datasets::pets
