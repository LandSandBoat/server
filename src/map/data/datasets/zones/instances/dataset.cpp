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

#include "data/datasets/zones/instances/dataset.h"

#include "data/datasets/zones/instances/yaml.h"
#include "data/loader.h"
#include "data/shared_types/position.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace xi::data
{

namespace
{

template <class Entity, class Usable>
auto pick(const InstanceData& instance, const std::vector<InstanceEntityData>& listed, const std::vector<Entity>& entities, Usable&& usable) -> std::vector<Entity>
{
    std::vector<Entity> picked;
    for (const auto& entry : listed)
    {
        size_t matches = 0;
        for (const auto& entity : entities)
        {
            if (entity.Script != entry.Name || !usable(entity) || (!entry.Ids.empty() && !std::ranges::contains(entry.Ids, entity.Id)))
            {
                continue;
            }

            picked.emplace_back(entity);
            ++matches;
        }

        if (matches == 0 || (!entry.Ids.empty() && matches != entry.Ids.size()))
        {
            throw std::runtime_error(fmt::format("instance '{}' lists '{}', matches found: {}", instance.Name, entry.Name, matches));
        }
    }

    return picked;
}

auto pickPlaced(const InstanceData& instance, const std::vector<InstanceEntityData>& listed, const Mobs& mobs) -> std::vector<MobSpawnData>
{
    return pick(
        instance,
        listed,
        mobs.Spawns,
        [](const MobSpawnData& spawn)
        {
            return spawn.Placed && !spawn.TemplateName.empty();
        });
}

} // namespace

auto pickMobs(const InstanceData& instance, const Mobs& mobs) -> std::vector<MobSpawnData>
{
    auto       picked = pickPlaced(instance, instance.Mobs, mobs);
    const auto alone  = picked;

    for (const auto& [group, listed] : instance.Groups)
    {
        for (auto& spawn : pickPlaced(instance, listed, mobs))
        {
            if (std::ranges::contains(alone, spawn.Id, &MobSpawnData::Id))
            {
                throw std::runtime_error(fmt::format("instance '{}' lists mob {} twice, once in group '{}'", instance.Name, spawn.Id, group));
            }

            // Groups can share mobs.
            if (!std::ranges::contains(picked, spawn.Id, &MobSpawnData::Id))
            {
                picked.emplace_back(std::move(spawn));
            }
        }
    }

    return picked;
}

auto pickGroups(const InstanceData& instance, const Mobs& mobs) -> std::map<std::string, std::vector<uint32>>
{
    std::map<std::string, std::vector<uint32>> groups;
    for (const auto& [group, listed] : instance.Groups)
    {
        for (const auto& spawn : pickPlaced(instance, listed, mobs))
        {
            groups[group].emplace_back(spawn.Id);
        }
    }

    return groups;
}

auto pickNpcs(const InstanceData& instance, const Npcs& npcs) -> Npcs
{
    auto picked = pick(
        instance,
        instance.Npcs,
        npcs,
        [](const NpcData&)
        {
            return true;
        });

    for (const auto& [name, isOpen] : instance.Doors)
    {
        const auto doors = pick(
            instance,
            std::vector{ InstanceEntityData{ .Name = name, .Ids = {} } },
            npcs,
            [](const NpcData& npc)
            {
                return npc.DoorId.has_value();
            });

        for (auto door : doors)
        {
            door.Animation = [&]
            {
                if (isOpen)
                {
                    return xi::Animation::OpenDoor;
                }

                return xi::Animation::CloseDoor;
            }();

            picked.emplace_back(std::move(door));
        }
    }

    return picked;
}

} // namespace xi::data

namespace xi::data::datasets::zones::instances
{

namespace
{

auto convertEntities(const wire::Entities& source, const std::string_view instance) -> std::vector<InstanceEntityData>
{
    std::vector<InstanceEntityData> entities;

    const auto add = [&](const std::string& name, const std::vector<uint32>& ids)
    {
        if (std::ranges::contains(entities, name, &InstanceEntityData::Name))
        {
            throw std::runtime_error(fmt::format("instance '{}' lists '{}' twice", instance, name));
        }

        entities.emplace_back(name, ids);
    };

    for (const auto& entry : source.value_or(std::vector<wire::Entity>{}))
    {
        if (const auto* name = std::get_if<std::string>(&entry))
        {
            add(*name, {});
            continue;
        }

        for (const auto& [name, ids] : std::get<std::map<std::string, std::vector<uint32>>>(entry))
        {
            if (ids.empty())
            {
                throw std::runtime_error(fmt::format("instance '{}' lists no ids for '{}'", instance, name));
            }

            add(name, ids);
        }
    }

    return entities;
}

auto convertDoors(const wire::Doors& source, const std::vector<InstanceEntityData>& npcs, const std::string_view context) -> std::map<std::string, bool>
{
    std::map<std::string, bool> doors;

    const auto add = [&](const std::optional<std::vector<std::string>>& names, const bool isOpen)
    {
        for (const auto& name : names.value_or(std::vector<std::string>{}))
        {
            if (std::ranges::contains(npcs, name, &InstanceEntityData::Name))
            {
                throw std::runtime_error(fmt::format("{} lists door '{}' in npcs too", context, name));
            }

            if (!doors.emplace(name, isOpen).second)
            {
                throw std::runtime_error(fmt::format("{} lists door '{}' twice", context, name));
            }
        }
    };

    add(source.open, true);
    add(source.shut, false);

    return doors;
}

auto convertExit(const wire::Instance& source, const std::string_view context) -> Maybe<InstanceExitData>
{
    if (!source.exit)
    {
        if (source.exit_zone)
        {
            throw std::runtime_error(fmt::format("{} has exit_zone but no exit", context));
        }

        return std::nullopt;
    }

    return InstanceExitData{
        .Zone = yaml::resolveEnum(source.exit_zone.value_or(source.entrance)),
        .At   = shared::toPosition(source.exit, context),
    };
}

auto convertInstance(const std::string& name, const wire::Instance& source) -> InstanceData
{
    const auto context = fmt::format("instance '{}'", name);

    if (source.time_limit == 0)
    {
        throw std::runtime_error(fmt::format("{} has no time limit", context));
    }

    InstanceGroups groups;
    for (const auto& [group, entities] : source.groups.value_or(std::map<std::string, std::vector<wire::Entity>>{}))
    {
        groups.emplace(group, convertEntities(entities, name));
    }

    const auto npcs = convertEntities(source.npcs, name);

    return {
        .Name       = name,
        .Entrance   = yaml::resolveEnum(source.entrance),
        .Exit       = convertExit(source, context),
        .Overlay    = yaml::resolveEnum(source.overlay),
        .TimeLimit  = source.time_limit,
        .Start      = shared::toPosition(source.start, context),
        .KeepsBuffs = source.keeps_buffs.value_or(false),
        .Music      = source.music,
        .Mobs       = convertEntities(source.mobs, name),
        .Npcs       = npcs,
        .Groups     = std::move(groups),
        .Doors      = convertDoors(source.doors.value_or(wire::Doors{}), npcs, context),
    };
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records records;
    records.reserve(document.instances.size());

    for (const auto& [name, source] : document.instances)
    {
        records.emplace_back(convertInstance(name, source));
    }

    return records;
}

void Dataset::verifyZone(const Records& records, const xi::ZoneId zoneId)
{
    for (const auto& instance : records)
    {
        const auto expected = static_cast<uint32>(entityZone(zoneId, instance.Overlay));

        std::vector lists{ &instance.Mobs, &instance.Npcs };
        for (const auto& [group, entities] : instance.Groups)
        {
            lists.emplace_back(&entities);
        }

        for (const auto* entities : lists)
        {
            for (const auto& entity : *entities)
            {
                for (const auto id : entity.Ids)
                {
                    const auto owner = (id >> 12) & 0xFFF;
                    if (owner != expected)
                    {
                        throw std::runtime_error(fmt::format("instance '{}' lists {}, which belongs to zone {}, not {}", instance.Name, id, owner, expected));
                    }
                }
            }
        }
    }
}

} // namespace xi::data::datasets::zones::instances
