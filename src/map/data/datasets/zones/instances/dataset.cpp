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
#include <stdexcept>
#include <string>
#include <string_view>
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

} // namespace

auto pickMobs(const InstanceData& instance, const Mobs& mobs) -> std::vector<MobSpawnData>
{
    return pick(
        instance,
        instance.Mobs,
        mobs.Spawns,
        [](const MobSpawnData& spawn)
        {
            return spawn.Placed && !spawn.TemplateName.empty();
        });
}

auto pickNpcs(const InstanceData& instance, const Npcs& npcs) -> Npcs
{
    return pick(
        instance,
        instance.Npcs,
        npcs,
        [](const NpcData&)
        {
            return true;
        });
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

auto convertInstance(const std::string& name, const wire::Instance& source) -> InstanceData
{
    if (source.time_limit == 0)
    {
        throw std::runtime_error(fmt::format("instance '{}' has no time limit", name));
    }

    const auto music = source.music.value_or(wire::Music{});

    return {
        .Name       = name,
        .Entrance   = yaml::resolveEnum(source.entrance),
        .Overlay    = yaml::resolveEnum(source.overlay),
        .TimeLimit  = source.time_limit,
        .Start      = shared::toPosition(source.start, fmt::format("instance '{}'", name)),
        .KeepsBuffs = source.keeps_buffs.value_or(false),
        .Music      = {
            .Day         = music.day,
            .Night       = music.night,
            .BattleSolo  = music.battle_solo,
            .BattleParty = music.battle_party,
        },
        .Mobs = convertEntities(source.mobs, name),
        .Npcs = convertEntities(source.npcs, name),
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

        for (const auto* entities : { &instance.Mobs, &instance.Npcs })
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
