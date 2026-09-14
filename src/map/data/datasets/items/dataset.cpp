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

#include "data/datasets/items/dataset.h"

#include "data/datasets/items/yaml.h"
#include "data/enums/ecosystem.h"
#include "data/enums/item.h"
#include "data/enums/moon_phase.h"
#include "data/enums/nation.h"
#include "data/enums/nation_control.h"
#include "data/enums/region.h"
#include "data/enums/status_effect.h"
#include "data/enums/time_of_day.h"
#include "data/enums/zone.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <bit>
#include <stdexcept>
#include <utility>
#include <variant>

namespace xi::data::datasets::items
{

namespace
{

constexpr uint8  kJobCount{ std::to_underlying(xi::Job::RUN) };
constexpr uint32 kAllJobs{ (1U << kJobCount) - 1 };
constexpr uint16 kAnyAvatar{ 21 };
constexpr uint8  kCipherDialogueShift{ 12 };

template <class Enum>
auto valueOf(const std::string_view name) -> uint16
{
    return static_cast<uint16>(std::to_underlying(EnumTraits<Enum>::fromName(name)));
}

auto convertNamedParam(const xi::Latent condition, const std::string_view name) -> uint16
{
    switch (condition)
    {
        case xi::Latent::Subjob:
        case xi::Latent::Mainjob:
        case xi::Latent::JobInParty:
            return valueOf<xi::Job>(name);
        case xi::Latent::AvatarInParty:
            if (name == "any")
            {
                return kAnyAvatar;
            }
            return valueOf<xi::PetId>(name);
        case xi::Latent::PetId:
            return valueOf<xi::PetId>(name);
        case xi::Latent::StatusEffectActive:
            return valueOf<xi::StatusEffect>(name);
        case xi::Latent::Zone:
            return valueOf<xi::ZoneId>(name);
        case xi::Latent::SynthTrainee:
            return valueOf<xi::SkillType>(name);
        case xi::Latent::TimeOfDay:
            return valueOf<xi::TimeOfDay>(name);
        case xi::Latent::MoonPhase:
            return valueOf<xi::MoonPhase>(name);
        case xi::Latent::EquippedInSlot:
            return static_cast<uint16>(std::countr_zero(valueOf<xi::EquipSlotFlag>(name)));
        case xi::Latent::NationCitizen:
            return valueOf<xi::Nation>(name);
        case xi::Latent::ZoneHomeNation:
            return valueOf<xi::Region>(name);
        case xi::Latent::NationControl:
            return valueOf<xi::NationControl>(name);
        case xi::Latent::FoodActive:
            return valueOf<xi::Item>(name);
        case xi::Latent::WeatherElement:
            return valueOf<xi::Element>(name);
        case xi::Latent::VsEcosystem:
            return valueOf<xi::Ecosystem>(name);
        default:
            throw std::runtime_error(fmt::format("latent {} takes a number, got '{}'", EnumTraits<xi::Latent>::toName(condition), name));
    }
}

auto convertLatentParam(const xi::Latent condition, const wire::Latent& source) -> uint16
{
    if (!source.param)
    {
        return 0;
    }

    if (const auto* name = std::get_if<std::string>(&*source.param))
    {
        return convertNamedParam(condition, *name);
    }

    return std::get<uint16>(*source.param);
}

auto convertSubId(const wire::Item& source) -> uint16
{
    if (source.spell.has_value() + source.job_ability.has_value() + source.attachment.has_value() > 1)
    {
        throw std::runtime_error("only one of spell, job_ability and attachment can be set");
    }

    if (source.cipher_dialogue && !source.spell)
    {
        throw std::runtime_error("cipher_dialogue needs a spell");
    }

    if (source.spell)
    {
        return std::to_underlying(yaml::resolveEnum(*source.spell)) | (source.cipher_dialogue.value_or(0) << kCipherDialogueShift);
    }

    if (source.job_ability)
    {
        return std::to_underlying(yaml::resolveEnum(*source.job_ability));
    }

    if (source.attachment)
    {
        return std::to_underlying(yaml::resolveEnum(*source.attachment));
    }

    return 0;
}

auto convertUsable(const wire::Usable& source) -> ItemUsableData
{
    return {
        .ValidTargets  = yaml::resolveFlags(source.targets),
        .CastTime      = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::duration<float>(source.cast_time.value_or(0.0f))),
        .Animation     = source.animation.value_or(0),
        .AnimationTime = std::chrono::seconds(source.animation_time.value_or(0)),
        .Charges       = source.charges.value_or(0),
        .EquipDelay    = std::chrono::seconds(source.equip_delay.value_or(0)),
        .RecastTime    = std::chrono::seconds(source.recast_time.value_or(0)),
        .Aoe           = source.aoe.value_or(false),
    };
}

auto convertEquipment(const wire::Equipment& source) -> ItemEquipmentData
{
    uint32 jobs = 0;
    if (source.jobs)
    {
        if (const auto* shortcut = std::get_if<std::string>(&*source.jobs))
        {
            if (*shortcut != "all")
            {
                throw std::runtime_error(fmt::format("jobs must be a list or 'all', got '{}'", *shortcut));
            }

            jobs = kAllJobs;
        }
        else
        {
            for (const auto& token : std::get<std::vector<yaml::EnumToken<xi::Job>>>(*source.jobs))
            {
                const auto job = std::to_underlying(yaml::resolveEnum(token));
                if (job == 0 || job > kJobCount)
                {
                    throw std::runtime_error(fmt::format("jobs cannot list '{}'", token.Value));
                }

                jobs |= 1U << (job - 1);
            }
        }
    }

    ItemEquipmentData data{
        .Level           = source.level,
        .ItemLevel       = source.item_level.value_or(0),
        .SuperiorLevel   = source.superior_level.value_or(0),
        .Jobs            = jobs,
        .Slots           = yaml::resolveFlags(source.slots),
        .RemoveSlots     = yaml::resolveFlags(source.remove_slots),
        .RemoveSlotsLook = yaml::resolveFlags(source.remove_slots_look),
        .Model           = source.model.value_or(0),
        .ShieldSize      = source.shield_size.value_or(0),
        .Script          = yaml::resolveFlags(source.script),
        .Mods            = yaml::resolveKeys(source.mods),
    };

    for (const auto& [pet, mods] : yaml::resolveKeys(source.pet_mods))
    {
        data.PetMods.emplace(pet, yaml::resolveKeys(std::optional{ mods }));
    }

    for (const auto& latent : source.latents.value_or(std::vector<wire::Latent>{}))
    {
        const auto condition = yaml::resolveEnum(latent.condition);
        const auto param     = convertLatentParam(condition, latent);
        for (const auto& [mod, value] : yaml::resolveKeys(std::optional{ latent.mods }))
        {
            data.Latents.push_back({
                .Condition = condition,
                .Param     = param,
                .Mod       = mod,
                .Value     = value,
            });
        }
    }

    return data;
}

auto convertWeapon(const wire::Weapon& source) -> ItemWeaponData
{
    if (source.sub_skill && source.jug_pet)
    {
        throw std::runtime_error("only one of sub_skill and jug_pet can be set");
    }

    const auto skills = source.item_level_skills.value_or(wire::ItemLevelSkills{});

    ItemWeaponData data{
        .Skill                  = yaml::resolveEnum(source.skill),
        .SubSkill               = std::to_underlying(yaml::resolveEnum(source.sub_skill)),
        .ItemLevelSkill         = skills.weapon.value_or(0),
        .ItemLevelParry         = skills.parrying.value_or(0),
        .ItemLevelMagicAccuracy = skills.magic_accuracy.value_or(0),
        .DamageType             = yaml::resolveEnum(source.damage_type),
        .Hits                   = source.hits.value_or(1),
        .Delay                  = source.delay.value_or(0),
        .Damage                 = source.damage.value_or(0),
        .UnlockPoints           = source.unlock_points.value_or(0),
    };

    if (source.jug_pet)
    {
        data.SubSkill = std::to_underlying(yaml::resolveEnum(*source.jug_pet));
    }

    return data;
}

auto convertFurnishing(const wire::Furnishing& source) -> ItemFurnishingData
{
    return {
        .Storage      = source.storage.value_or(0),
        .Moghancement = yaml::resolveEnum(source.moghancement),
        .Element      = yaml::resolveEnum(source.element),
        .Aura         = source.aura.value_or(0),
        .Placement    = yaml::resolveEnum(source.placement),
        .SizeX        = source.size[0],
        .SizeY        = source.size[1],
        .Height       = source.height.value_or(0),
    };
}

auto convertPuppet(const wire::Puppet& source) -> ItemPuppetData
{
    uint32 elementSlots = 0;
    for (const auto& [element, power] : yaml::resolveKeys(source.elements))
    {
        const auto index = std::to_underlying(element);
        if (index == 0 || power > 0xF)
        {
            throw std::runtime_error(fmt::format("puppet element power out of range for element {}", index));
        }

        elementSlots |= static_cast<uint32>(power) << ((index - 1) * 4);
    }

    return {
        .Slot         = yaml::resolveEnum(source.slot),
        .ElementSlots = elementSlots,
    };
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);
    Records    records;
    records.reserve(document.items.size());

    for (const auto& [key, source] : document.items)
    {
        try
        {
            yaml::verifyNamedMapEntry<xi::Item>(key, source.id);
            const auto name = source.names.en.value_or(key);

            ItemData record{
                .Id       = source.id,
                .Name     = name,
                .SortName = source.names.sort.value_or(name),
                .NameJp   = source.names.jp,
                .Type     = yaml::resolveEnum(source.type),
                .SubId    = convertSubId(source),
                .Stack    = source.stack.value_or(1),
                .Flags    = yaml::resolveFlags(source.flags),
                .Auction  = yaml::resolveEnum(source.auction),
                .BaseSell = source.base_sell.value_or(0),
            };

            if (source.usable)
            {
                record.Usable = convertUsable(*source.usable);
            }

            if (source.equipment)
            {
                record.Equipment = convertEquipment(*source.equipment);
            }

            if (source.weapon)
            {
                record.Weapon = convertWeapon(*source.weapon);
            }

            if (source.furnishing)
            {
                record.Furnishing = convertFurnishing(*source.furnishing);
            }

            if (source.puppet)
            {
                record.Puppet = convertPuppet(*source.puppet);
            }

            if (!records.try_emplace(record.Id, std::move(record)).second)
            {
                throw std::runtime_error(fmt::format("duplicate item id {}", source.id));
            }
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error(fmt::format("{}: {}", key, error.what()));
        }
    }

    return records;
}

} // namespace xi::data::datasets::items
