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
#include "data/enums/weather_pool.h"
#include "data/enums/zone.h"
#include "data/enums/zone_misc.h"
#include "data/enums/zone_type.h"

#include "map_config.h"
#include "zone/run_id.h"
#include "zone/zone_line.h"

#include <map/navmesh/navmesh.h>
#include <map/navmesh/navmesh_config.h>
#include <map/weather/container.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

class CCharEntity;
class CInstance;
class CZone;
class RoamRegion;
class XiMesh;

struct InstanceRecord;

struct zoneMusic_t
{
    uint16 m_songDay;   // music (daytime)
    uint16 m_songNight; // music (nighttime)
    uint16 m_bSongS;    // battle music (solo)
    uint16 m_bSongM;    // battle music (party)
};

// One for each zone ID: what every copy of the zone shares, and the copies that are live.
// A normal zone has one live zone, from startup on. An instanced zone has one for each instance that is running.
class ZoneRoot
{
public:
    ZoneRoot(Scheduler& scheduler, MapConfig config, xi::ZoneId zoneId, const std::optional<xi::data::ZoneSettings>& settings);
    ~ZoneRoot();

    DISALLOW_COPY_AND_MOVE(ZoneRoot);

    auto GetID() const -> xi::ZoneId;
    auto GetTypeMask() const -> xi::ZoneType;
    auto GetRegionID() const -> xi::Region;
    auto GetContinentID() const -> xi::Continent;
    auto GetIP() const -> uint32;
    auto GetPort() const -> uint16;
    auto GetTax() const -> uint16;
    auto getName() const -> const std::string&;
    auto getLevelRestriction() const -> uint8;
    auto music() const -> const zoneMusic_t&;
    auto hasBattlefields() const -> bool;
    auto isInstanced() const -> bool;
    auto CanUseMisc(xi::ZoneMisc misc) const -> bool;
    auto GetZoneLine(uint32 zoneLineID) -> zoneLine_t*;

    auto navMesh() const -> NavMesh*;
    auto xiMesh() const -> XiMesh*;

    auto roamRegion(const std::string& name) const -> const RoamRegion*;
    auto addRoamRegion(std::string name, RoamRegion region) -> const RoamRegion*;

    auto LoadNavMesh() -> Task<void>;
    void RebuildNavMesh(const NavMeshConfig& config = {});

    void LoadXiMesh();

    auto weather() const -> const WeatherContainer&;
    auto weatherPool() const -> xi::WeatherPool;
    void SetWeather(xi::Weather weather);
    void StartWeather(const xi::weather::WeatherSchedule& schedule);

    auto createZone() -> CZone*;
    auto createInstance(const InstanceRecord& record) -> CInstance*;
    auto liveZone(RunId runId = RunId::None) const -> CZone*; // nullptr once a run is gone
    void ForEachLiveZone(FnRef<void(CZone*)> func) const;

    void enter(CCharEntity* PChar); // Adds a character to the live zone they belong in, or sends them to the exit

    void createZoneTimers();
    auto ZoneServer(timer::time_point tick) -> Task<void>;
    void CheckTriggerAreas() const;
    void RespawnMobs(timer::time_point now) const;

private:
    void LoadZoneLines(const xi::data::ZoneSettings& settings);
    void applyNavMeshOverrides(NavMeshConfig& config) const;
    void applyWeather(const xi::weather::WeatherChange& change);
    auto followWeather(const xi::weather::WeatherSchedule& schedule) -> Task<void>;

    Scheduler& scheduler_;
    MapConfig  config_;

    Maybe<Scheduler::Token> zoneTimerToken_;
    Maybe<Scheduler::Token> zoneTimerTriggerAreasToken_;
    Maybe<Scheduler::Token> spawnHandlerTimerToken_;

    xi::ZoneId    id_;
    xi::ZoneType  type_{ xi::ZoneType::Unknown };
    xi::Region    region_;
    xi::Continent continent_;
    uint8         levelRestriction_{};
    std::string   name_;
    uint16        port_{};
    uint32        ip_{};
    uint16        tax_{};
    xi::ZoneMisc  misc_{};
    zoneMusic_t   music_{};
    bool          hasBattlefields_{};

    zoneLineList_t zoneLines_;

    xi::WeatherPool  weatherPool_{};
    WeatherContainer weather_;

    xi::data::ZoneNavMeshData navMeshData_{};
    std::unique_ptr<NavMesh>  navMesh_;
    std::unique_ptr<XiMesh>   xiMesh_;

    FlatHashMap<std::string, std::unique_ptr<RoamRegion>> roamRegions_;

    std::vector<std::unique_ptr<CZone>> liveZones_;
};
