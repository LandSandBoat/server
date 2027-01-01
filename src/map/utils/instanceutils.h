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

#pragma once

#include "common/scheduler/scheduler.h"
#include "data/datasets/zones/instances/dataset.h"
#include "data/enums/zone.h"
#include "map_config.h"

#include <map>
#include <string>
#include <vector>

class CCharEntity;
class CInstance;

// An instance from a zone's instances.yaml, with the mobs and NPCs it lists.
struct InstanceRecord
{
    xi::data::InstanceData                     Data;
    std::string                                ScriptPath;
    std::vector<xi::data::MobSpawnData>        Mobs; // including those in groups
    xi::data::Npcs                             Npcs;
    std::map<std::string, std::vector<uint32>> Groups;
};

namespace instanceutils
{

struct InstanceRequest
{
    uint32      CharId{};
    uint64      Serial{}; // changes when they zone or log back in
    xi::ZoneId  ZoneId{};
    std::string Name;

    auto operator==(const InstanceRequest&) const -> bool = default;
};

// Where a player without an instance is sent: the exit of an instance that is entered from the zone they came from, or else the first one by name.
auto GetExit(xi::ZoneId zoneId, xi::ZoneId cameFrom) -> Maybe<xi::data::InstanceExitData>;

void LoadZone(xi::ZoneId zoneId, const xi::data::Mobs& mobs, const xi::data::Npcs& npcs);

// Loads the script on first use and returns the path it is cached under. Works before the zone itself is loaded.
auto GetScriptPath(xi::ZoneId zoneId, const std::string& name) -> std::string;

// Whether the script returns an Instance. Those in scripts/zones/ return a table of functions.
// TODO: Remove this once all of them are converted.
auto IsClassScript(const std::string& path) -> bool;

auto FindWaiting(const CCharEntity* PChar) -> CInstance*; // the instance a player is about to enter

void RequestInstance(xi::ZoneId zoneId, const std::string& name, CCharEntity* PRequester);
auto CheckInstance(Scheduler& scheduler, MapConfig config) -> Task<void>; // Called at the end of every tick by time_server

}; // namespace instanceutils
