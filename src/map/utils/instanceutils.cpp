/*
===========================================================================

  Copyright (c) 2010-2015 Darkstar Dev Teams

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

#include "instanceutils.h"

#include "ai/ai_container.h"
#include "common/database.h"
#include "common/logging.h"
#include "common/types/hash_map.h"
#include "data/loader.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/npc_entity.h"
#include "lua/luautils.h"
#include "mobutils.h"
#include "zone/instance.h"
#include "zone/zone.h"
#include "zoneutils.h"

#include <algorithm>
#include <deque>
#include <exception>
#include <filesystem>
#include <stdexcept>

namespace instanceutils
{

namespace
{

HashMap<xi::ZoneId, std::map<std::string, InstanceRecord>> records;
HashMap<xi::ZoneId, HashMap<std::string, std::string>>     scriptPaths;
std::deque<InstanceRequest>                                requests;

auto zoneName(const xi::ZoneId zoneId) -> std::string
{
    if (const auto* PRoot = zoneutils::GetZoneRoot(zoneId))
    {
        return PRoot->getName();
    }

    const auto rset = db::preparedStmt("SELECT name FROM zone_settings WHERE zoneid = ? LIMIT 1", zoneId);
    if (rset && rset->rowsCount() && rset->next())
    {
        return rset->get<std::string>("name");
    }

    return {};
}

auto findRecord(const xi::ZoneId zoneId, const std::string& name) -> const InstanceRecord*
{
    const auto zoneRecords = records.find(zoneId);
    if (zoneRecords == records.end())
    {
        return nullptr;
    }

    const auto record = zoneRecords->second.find(name);
    if (record == zoneRecords->second.end())
    {
        return nullptr;
    }

    return &record->second;
}

auto makeRecord(const xi::ZoneId zoneId, const xi::data::InstanceData& instance, const xi::data::Mobs& mobs, const xi::data::Npcs& npcs) -> InstanceRecord
{
    try
    {
        InstanceRecord record{
            .Data       = instance,
            .ScriptPath = GetScriptPath(zoneId, instance.Name),
            .Mobs       = xi::data::pickMobs(instance, mobs),
            .Npcs       = xi::data::pickNpcs(instance, npcs),
            .Groups     = xi::data::pickGroups(instance, mobs),
        };

        if (IsClassScript(record.ScriptPath) && !instance.Exit)
        {
            throw std::runtime_error(fmt::format("instance '{}' has no exit", instance.Name));
        }

        if (!std::filesystem::exists(record.ScriptPath))
        {
            throw std::runtime_error(fmt::format("instance '{}' has no script at {}", instance.Name, record.ScriptPath));
        }

        const auto* PRoot = zoneutils::GetZoneRoot(zoneId);
        for (const auto& spawn : record.Mobs)
        {
            for (const auto& region : spawn.Regions)
            {
                if (!PRoot->roamRegion(region))
                {
                    throw std::runtime_error(fmt::format("instance '{}' takes mob {}, but the zone has no region '{}'", instance.Name, spawn.Id, region));
                }
            }
        }

        for (const auto& npc : record.Npcs)
        {
            if (npc.Elevator)
            {
                throw std::runtime_error(fmt::format("instance '{}' takes NPC {}, which is part of an elevator", instance.Name, npc.Id));
            }
        }

        return record;
    }
    catch (const std::exception& error)
    {
        ShowCriticalFmt("{} is not valid: {}", xi::data::zoneFilePath(zoneId, "instances"), error.what());
        std::exit(-1);
    }
}

void createInstance(ZoneRoot* PRoot, const InstanceRecord& record, CCharEntity* PRequester)
{
    TracyZoneScoped;

    auto* PInstance = PRoot->createInstance(record);
    if (!PInstance)
    {
        luautils::OnInstanceCreateFailed(PRequester);
        return;
    }

    zoneutils::InsertInstanceEntities(PInstance, record);

    // Cache every entity script before running any handler.
    // Entities may rely on one another.
    PInstance->ForEachMob(
        [](CMobEntity* PMob)
        {
            luautils::OnEntityLoad(PMob);
        });

    PInstance->ForEachNpc(
        [](CNpcEntity* PNpc)
        {
            luautils::OnEntityLoad(PNpc);
        });

    PInstance->ForEachMob(
        [](CMobEntity* PMob)
        {
            mobutils::RunInitScripts(PMob);
        });

    PInstance->ForEachNpc(
        [](CNpcEntity* PNpc)
        {
            luautils::OnNpcSpawn(PNpc);
        });

    luautils::OnZoneInitialize(PInstance);
    luautils::OnInstanceCreated(PRequester, PInstance);

    if (!IsClassScript(record.ScriptPath) || PInstance->Failed())
    {
        return;
    }

    // The mobs of groups wait for the script.
    const auto isInGroup = [&](const uint32 mobId)
    {
        return std::ranges::any_of(
            record.Groups,
            [&](const auto& group)
            {
                return std::ranges::contains(group.second, mobId);
            });
    };

    PInstance->ForEachMob(
        [&](CMobEntity* PMob)
        {
            if (PMob->m_SpawnType == xi::SpawnType::Normal && !PMob->PAI->IsSpawned() && !isInGroup(PMob->id))
            {
                PMob->m_AllowRespawn = PMob->m_RespawnTime > 0s;
                PMob->Spawn();
            }
        });
}

} // namespace

auto GetExit(const xi::ZoneId zoneId, const xi::ZoneId cameFrom) -> Maybe<xi::data::InstanceExitData>
{
    Maybe<xi::data::InstanceExitData> first;
    for (const auto& [name, record] : records[zoneId])
    {
        if (record.Data.Entrance == cameFrom)
        {
            return record.Data.Exit;
        }

        if (!first)
        {
            first = record.Data.Exit;
        }
    }

    return first;
}

void LoadZone(const xi::ZoneId zoneId, const xi::data::Mobs& mobs, const xi::data::Npcs& npcs)
{
    TracyZoneScoped;

    const auto instances = xi::data::loadZoneFile<xi::data::datasets::zones::instances::Dataset>(zoneId);
    if (!instances)
    {
        return;
    }

    for (const auto& instance : *instances)
    {
        if (instance.Overlay == xi::ZoneOverlay::None)
        {
            records[zoneId].emplace(instance.Name, makeRecord(zoneId, instance, mobs, npcs));
            continue;
        }

        auto       overlayMobs = xi::data::loadZoneFile<xi::data::datasets::zones::mobs::Dataset>(zoneId, instance.Overlay).value_or(xi::data::Mobs{});
        const auto overlayNpcs = xi::data::loadZoneFile<xi::data::datasets::zones::npcs::Dataset>(zoneId, instance.Overlay).value_or(xi::data::Npcs{});

        mobutils::LoadTemplates(xi::data::entityZone(zoneId, instance.Overlay), std::move(overlayMobs.Templates));
        records[zoneId].emplace(instance.Name, makeRecord(zoneId, instance, overlayMobs, overlayNpcs));
    }

    for (const auto& [name, record] : records[zoneId])
    {
        luautils::OnInstanceLoad(zoneId, record);
    }
}

auto GetScriptPath(const xi::ZoneId zoneId, const std::string& name) -> std::string
{
    auto& zonePaths = scriptPaths[zoneId];
    if (const auto found = zonePaths.find(name); found != zonePaths.end())
    {
        return found->second;
    }

    auto       path      = fmt::format("./scripts/instances/{}/{}.lua", zoneName(zoneId), name);
    const bool isClass   = std::filesystem::exists(path);
    bool       isAssault = false;
    if (!isClass)
    {
        path      = fmt::format("./scripts/assaults/{}/{}.lua", zoneName(zoneId), name);
        isAssault = std::filesystem::exists(path);
    }

    if (!isClass && !isAssault)
    {
        path = fmt::format("./scripts/zones/{}/instances/{}.lua", zoneName(zoneId), name);
    }

    luautils::LoadLuaObjectFromFile(path, isClass || isAssault);

    return zonePaths.emplace(name, path).first->second;
}

auto IsClassScript(const std::string& path) -> bool
{
    return path.starts_with("./scripts/instances/");
}

auto FindWaiting(const CCharEntity* PChar) -> CInstance*
{
    CInstance* PFound = nullptr;
    zoneutils::ForEachZone(
        [&](CZone* PZone)
        {
            if (auto* PInstance = PZone->instance(); PInstance && PInstance->isWaitingFor(PChar))
            {
                PFound = PInstance;
            }
        });

    return PFound;
}

void RequestInstance(const xi::ZoneId zoneId, const std::string& name, CCharEntity* PRequester)
{
    // A second request before the first one is handled would create a second instance.
    auto request = InstanceRequest{ .CharId = PRequester->id, .Serial = PRequester->serial(), .ZoneId = zoneId, .Name = name };
    if (std::ranges::contains(requests, request))
    {
        return;
    }

    requests.push_back(std::move(request));
}

// NOTE: This used to be multithreaded, but was starting to cause problems with repeated loading
//       and loading in quick succession, so we've swapped it out for a queue which services a
//       single request at the end of every tick.
// TODO: Make this multithreaded and not blocking the main tick loop
auto CheckInstance(Scheduler& scheduler, MapConfig config) -> Task<void>
{
    if (requests.empty())
    {
        co_return;
    }

    const auto request = requests.front();

    // An instance needs its zone loaded.
    const bool zoneReady = co_await zoneutils::IsZoneReady(scheduler, config, request.ZoneId);
    if (!zoneReady)
    {
        co_return;
    }

    requests.pop_front();

    // The player can leave while the zone loads. The entrance then no longer knows who goes in.
    auto* PRequester = zoneutils::GetChar(request.CharId);
    if (!PRequester || PRequester->serial() != request.Serial)
    {
        ShowInfoFmt("CheckInstance: character {} left before instance '{}' was ready", request.CharId, request.Name);
        co_return;
    }

    auto*       PRoot  = zoneutils::GetZoneRoot(request.ZoneId);
    const auto* record = findRecord(request.ZoneId, request.Name);
    if (!PRoot || !record)
    {
        ShowErrorFmt("CheckInstance: zone {} is not loaded or has no instance '{}'", static_cast<uint16>(request.ZoneId), request.Name);
        luautils::OnInstanceCreateFailed(PRequester);
        co_return;
    }

    createInstance(PRoot, *record, PRequester);
}

}; // namespace instanceutils
