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

#pragma once

#include <common/cbasetypes.h>
#include <common/macros.h>
#include <common/scheduler/scheduler.h>
#include <common/timer.h>
#include <common/types/flat_hash_map.h>
#include <common/types/fn.h>
#include <common/types/maybe.h>

#include "data/datasets/zones/settings/dataset.h"
#include "data/enums/continent.h"
#include "data/enums/region.h"
#include "data/enums/weather.h"
#include "data/enums/zone.h"

#include "map_config.h"
#include "zone/run_id.h"
#include "zone/zone_line.h"

#include <map/navmesh/navmesh.h>
#include <map/navmesh/navmesh_config.h>
#include <map/weather/container.h>

#include <memory>
#include <string>
#include <vector>

class CCharEntity;
class CInstance;
class CZone;
class RoamRegion;
class XiMesh;

struct InstanceRecord;

// One for each zone ID. Owns the live zones, and what they share: settings, meshes, roam regions and weather.
// A normal zone has one live zone, from startup on. An instanced zone has one for each instance that is running.
class ZoneRoot
{
public:
    ZoneRoot(Scheduler& scheduler, MapConfig config, xi::ZoneId zoneId, xi::data::ZoneSettings settings);
    ~ZoneRoot();

    DISALLOW_COPY_AND_MOVE(ZoneRoot);

    // What the zone is
    auto GetID() const -> xi::ZoneId;
    auto getName() const -> const std::string&;
    auto GetRegionID() const -> xi::Region;
    auto GetContinentID() const -> xi::Continent;
    auto GetIP() const -> uint32;
    auto GetPort() const -> uint16;
    auto settings() const -> const xi::data::ZoneSettings&; // zone.yaml
    auto hasBattlefields() const -> bool;
    auto isInstanced() const -> bool;
    auto GetZoneLine(uint32 zoneLineID) -> ZoneLine*;

    // Live zones
    auto createInstance(const InstanceRecord& record) -> CInstance*; // nullptr for a normal zone
    auto liveZone(RunId runId = RunId::None) const -> CZone*;        // nullptr when that instance is gone
    void ForEachLiveZone(FnRef<void(CZone*)> func) const;
    void enter(CCharEntity* PChar); // Adds a character to the live zone they belong in, or sends them to the exit

    // Meshes and regions
    auto navMesh() const -> NavMesh*;
    auto LoadNavMesh() -> Task<void>;
    void RebuildNavMesh(const NavMeshConfig& config = {});
    auto xiMesh() const -> XiMesh*;
    void LoadXiMesh();
    auto roamRegion(const std::string& name) const -> const RoamRegion*;
    auto addRoamRegion(std::string name, RoamRegion region) -> const RoamRegion*;

    // Weather
    auto weather() const -> const WeatherContainer&;
    void SetWeather(xi::Weather weather);
    void StartWeather(const xi::weather::WeatherSchedule& schedule);

    // Ticks
    void createZoneTimers();
    auto ZoneServer(timer::time_point tick) -> Task<void>;
    void CheckTriggerAreas() const;
    void RespawnMobs(timer::time_point now) const;

private:
    void applyNavMeshOverrides(NavMeshConfig& config) const;
    void applyWeather(const xi::weather::WeatherChange& change);
    auto followWeather(const xi::weather::WeatherSchedule& schedule) -> Task<void>;

    Scheduler& scheduler_;
    MapConfig  config_;

    Maybe<Scheduler::Token> zoneTimerToken_;
    Maybe<Scheduler::Token> zoneTimerTriggerAreasToken_;
    Maybe<Scheduler::Token> spawnHandlerTimerToken_;

    xi::ZoneId    id_;
    xi::Region    region_;
    xi::Continent continent_;
    std::string   name_;
    uint16        port_{};
    uint32        ip_{};
    bool          hasBattlefields_{};

    xi::data::ZoneSettings settings_;
    std::vector<ZoneLine>  zoneLines_;
    WeatherContainer       weather_;

    std::unique_ptr<NavMesh> navMesh_;
    std::unique_ptr<XiMesh>  xiMesh_;

    FlatHashMap<std::string, std::unique_ptr<RoamRegion>> roamRegions_;

    std::vector<std::unique_ptr<CZone>> liveZones_;
};
