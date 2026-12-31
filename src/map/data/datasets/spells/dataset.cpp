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

#include "data/datasets/spells/dataset.h"

#include "data/datasets/spells/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <variant>

namespace xi::data::datasets::spells
{

namespace
{

constexpr uint8 kDefaultTraitPoints{ 4 };
constexpr uint8 kMaxKnockback{ 7 };

auto toMilliseconds(const std::optional<double>& seconds) -> std::chrono::milliseconds
{
    return std::chrono::milliseconds{ std::llround(seconds.value_or(0.0) * 1000.0) };
}

auto toSpellAoe(const wire::Spell& source, const std::string_view key) -> std::pair<xi::SpellAoe, float>
{
    const auto ability = yaml::resolveEnum(source.aoe_ability);
    if (!source.aoe)
    {
        switch (ability)
        {
            case xi::SpellAoeAbility::None:
                return { xi::SpellAoe::None, 0.0f };
            case xi::SpellAoeAbility::Accession:
                return { xi::SpellAoe::RadialAcce, 0.0f };
            case xi::SpellAoeAbility::Manifestation:
                return { xi::SpellAoe::RadialMani, 0.0f };
            case xi::SpellAoeAbility::Diffusion:
                return { xi::SpellAoe::Diffusion, 0.0f };
            default:
                throw std::runtime_error(fmt::format("{} has aoe_ability pianissimo but no aoe", key));
        }
    }

    const auto area = shared::toAoe(*source.aoe);
    if (const auto* cone = std::get_if<AoeConeData>(&area.Shape))
    {
        if (ability != xi::SpellAoeAbility::None)
        {
            throw std::runtime_error(fmt::format("{} has a cone and an aoe_ability", key));
        }

        return { xi::SpellAoe::Conal, cone->Distance };
    }

    const auto radius = std::get<AoeSphereData>(area.Shape).Radius;
    switch (ability)
    {
        case xi::SpellAoeAbility::None:
            return { xi::SpellAoe::Radial, radius };
        case xi::SpellAoeAbility::Pianissimo:
            return { xi::SpellAoe::Pianissimo, radius };
        default:
            throw std::runtime_error(fmt::format("{} has an aoe and aoe_ability {}; accession, manifestation and diffusion are for single-target spells",
                                                 key,
                                                 EnumTraits<xi::SpellAoeAbility>::toName(ability)));
    }
}

auto toBlueMagic(const wire::BlueMagic& source, const std::string_view key) -> BlueMagicData
{
    const auto knockback = source.knockback.value_or(0);
    if (knockback > kMaxKnockback)
    {
        throw std::runtime_error(fmt::format("{} knockback {} is above {}", key, knockback, kMaxKnockback));
    }

    BlueMagicData record{
        .SetPoints = source.set_points.value_or(0),
        .Trait     = yaml::resolveEnum(source.trait),
        .Knockback = static_cast<Knockback>(knockback),
    };

    if (record.Trait != xi::Trait::None)
    {
        record.TraitPoints = source.trait_points.value_or(kDefaultTraitPoints);
    }
    else if (source.trait_points)
    {
        throw std::runtime_error(fmt::format("{} has trait_points but no trait", key));
    }

    for (const auto& mobSkill : source.learned_from.value_or(std::vector<yaml::EnumToken<xi::MobSkill>>{}))
    {
        record.LearnedFrom.emplace_back(yaml::resolveEnum(mobSkill));
    }

    for (const auto& skillchain : source.skillchain.value_or(std::vector<yaml::EnumToken<xi::SkillchainType>>{}))
    {
        record.Skillchain.emplace_back(yaml::resolveEnum(skillchain));
    }

    if (record.Skillchain.size() > 3)
    {
        throw std::runtime_error(fmt::format("{} has more than three skillchain properties", key));
    }

    for (const auto& [mod, value] : yaml::resolveKeys(source.mods))
    {
        record.Mods.emplace_back(mod, value);
    }

    std::ranges::sort(record.Mods);
    return record;
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records                          records;
    std::unordered_set<uint16>       ids;
    std::unordered_set<xi::MobSkill> taughtBy;

    for (const auto& [key, source] : document.spells)
    {
        yaml::verifyNamedMapEntry<xi::Spell>(key, source.id);
        if (source.id == 0 || source.id >= 1024)
        {
            throw std::runtime_error(fmt::format("{} has spell id {} outside 1-1023", key, source.id));
        }

        if (!ids.insert(source.id).second)
        {
            throw std::runtime_error(fmt::format("duplicate spell id {}", source.id));
        }

        SpellData record{
            .Id                = static_cast<xi::Spell>(source.id),
            .Name              = key,
            .Group             = yaml::resolveEnum(source.group),
            .Family            = yaml::resolveEnum(source.family),
            .Element           = yaml::resolveEnum(source.element),
            .Skill             = yaml::resolveEnum(source.skill),
            .Requirements      = yaml::resolveFlags(source.requirements),
            .Content           = yaml::resolveEnum(source.content),
            .MpCost            = source.mp_cost.value_or(0),
            .CastTime          = toMilliseconds(source.cast_time),
            .MobCastTime       = toMilliseconds(source.mob_cast_time.value_or(source.cast_time.value_or(0))),
            .RecastTime        = toMilliseconds(source.recast_time),
            .Targets           = yaml::resolveFlags(source.targets),
            .Range             = source.range.value_or(0),
            .ZoneMisc          = yaml::resolveFlags(source.zone_misc),
            .Message           = yaml::resolveEnum(source.message),
            .MagicBurstMessage = yaml::resolveEnum(source.magic_burst_message),
            .Animation         = source.animation,
            .StatusEffectTier  = source.status_effect_tier.value_or(0),
        };

        if (record.Group == xi::SpellGroup::None)
        {
            throw std::runtime_error(fmt::format("{} needs a group", key));
        }

        for (const auto& [job, level] : yaml::resolveKeys(source.jobs))
        {
            if (job == xi::Job::NONE)
            {
                throw std::runtime_error(fmt::format("{} lists job none", key));
            }

            if (level == 0)
            {
                throw std::runtime_error(fmt::format("{} lists a job at level 0", key));
            }

            record.JobLevels.emplace(job, level);
        }

        const auto [aoe, radius] = toSpellAoe(source, key);
        record.Aoe               = aoe;
        record.Radius            = radius;

        if (source.enmity)
        {
            record.CumulativeEnmity = source.enmity->cumulative.value_or(0);
            record.VolatileEnmity   = source.enmity->volatile_.value_or(0);
        }

        if (source.status_effect)
        {
            record.StatusEffect = yaml::resolveEnum(*source.status_effect);
        }

        if (source.blue_magic)
        {
            if (record.Group != xi::SpellGroup::Blue)
            {
                throw std::runtime_error(fmt::format("{} has blue_magic but is not a blue spell", key));
            }

            record.BlueMagic = toBlueMagic(*source.blue_magic, key);
            for (const auto mobSkill : record.BlueMagic->LearnedFrom)
            {
                if (!taughtBy.insert(mobSkill).second)
                {
                    throw std::runtime_error(fmt::format("{} is learned from mob skill {}, which is already listed", key, EnumTraits<xi::MobSkill>::toName(mobSkill)));
                }
            }
        }

        records.emplace_back(std::move(record));
    }

    std::ranges::sort(records, {}, &SpellData::Id);
    return records;
}

} // namespace xi::data::datasets::spells
