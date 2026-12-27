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

#include "zone/root.h"

#include "data/datasets/zones/mobs/dataset.h"
#include "data/datasets/zones/npcs/dataset.h"
#include "data/datasets/zones/regions/dataset.h"
#include "data/loader.h"

#include "common/logging.h"
#include "common/timer.h"
#include "common/utils.h"

#include "lua/luautils.h"
#include "map_constants.h"
#include "packets/s2c/0x057_weather.h"
#include "roam_region.h"
#include "spawn_handler.h"
#include "utils/charutils.h"
#include "utils/zoneutils.h"
#include "zone/entities.h"
#include "zone/instance.h"
#include "zone/zone.h"

#include <map/navmesh/detour_navmesh.h>
#include <map/navmesh/navmesh_builder.h>
#include <map/navmesh/null_navmesh.h>
#include <map/ximesh/null_ximesh.h>
#include <map/ximesh/ximesh.h>
#include <map/ximesh/ximesh_impl.h>

#include <algorithm>
#include <filesystem>

namespace
{

using MobsDataset    = xi::data::datasets::zones::mobs::Dataset;
using NpcsDataset    = xi::data::datasets::zones::npcs::Dataset;
using RegionsDataset = xi::data::datasets::zones::regions::Dataset;

// Weather set by a GM has no roll, so it uses the shortest fade of most retail zones.
constexpr uint16 kManualWeatherFade = 6;

} // namespace

ZoneRoot::ZoneRoot(Scheduler& scheduler, MapConfig config, const xi::ZoneId zoneId, const std::optional<xi::data::ZoneSettings>& settings)
: scheduler_(scheduler)
, config_(config)
, id_(zoneId)
, region_(zoneutils::GetCurrentRegion(zoneId))
, continent_(zoneutils::GetCurrentContinent(zoneId))
, navMesh_{ std::make_unique<NullNavMesh>() }
, xiMesh_{ std::make_unique<NullXiMesh>() }
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT zone.name, zone.zoneip, zone.zoneport, bcnm.name AS bcnmname "
                                       "FROM zone_settings AS zone "
                                       "LEFT JOIN bcnm_records AS bcnm "
                                       "USING (zoneid) "
                                       "WHERE zoneid = ? "
                                       "LIMIT 1",
                                       id_);
    FOR_DB_SINGLE_RESULT(rset)
    {
        name_            = rset->get<std::string>("name");
        ip_              = str2ip(rset->get<std::string>("zoneip"));
        port_            = rset->get<uint16>("zoneport");
        hasBattlefields_ = !rset->getOrDefault<std::string>("bcnmname", "").empty();
    }

    if (!settings)
    {
        return;
    }

    type_             = settings->Type;
    levelRestriction_ = settings->LevelRestriction;
    misc_             = settings->Misc;
    tax_              = static_cast<uint16>(settings->Tax * 100); // tax for bazaar
    weatherPool_      = settings->Weather;
    navMeshData_      = settings->NavMesh;
    music_            = {
        .m_songDay   = settings->Music.Day,
        .m_songNight = settings->Music.Night,
        .m_bSongS    = settings->Music.BattleSolo,
        .m_bSongM    = settings->Music.BattleParty,
    };

    LoadZoneLines(*settings);
}

ZoneRoot::~ZoneRoot() = default;

auto ZoneRoot::GetID() const -> xi::ZoneId
{
    return id_;
}

auto ZoneRoot::GetTypeMask() const -> xi::ZoneType
{
    return type_;
}

auto ZoneRoot::GetRegionID() const -> xi::Region
{
    return region_;
}

auto ZoneRoot::GetContinentID() const -> xi::Continent
{
    return continent_;
}

auto ZoneRoot::GetIP() const -> uint32
{
    return ip_;
}

auto ZoneRoot::GetPort() const -> uint16
{
    return port_;
}

auto ZoneRoot::GetTax() const -> uint16
{
    return tax_;
}

auto ZoneRoot::getName() const -> const std::string&
{
    return name_;
}

auto ZoneRoot::getLevelRestriction() const -> uint8
{
    return levelRestriction_;
}

auto ZoneRoot::music() const -> const zoneMusic_t&
{
    return music_;
}

auto ZoneRoot::hasBattlefields() const -> bool
{
    return hasBattlefields_;
}

auto ZoneRoot::isInstanced() const -> bool
{
    return (type_ & xi::ZoneType::Instanced) != xi::ZoneType::Unknown;
}

auto ZoneRoot::CanUseMisc(xi::ZoneMisc misc) const -> bool
{
    return (misc_ & misc) == misc;
}

auto ZoneRoot::GetZoneLine(uint32 zoneLineID) -> zoneLine_t*
{
    const auto it = std::ranges::find(zoneLines_, zoneLineID, &zoneLine_t::zoneLineId);
    if (it == zoneLines_.end())
    {
        return nullptr;
    }

    return &*it;
}

void ZoneRoot::LoadZoneLines(const xi::data::ZoneSettings& settings)
{
    // TODO: Store the POD directly
    for (const auto& line : settings.ZoneLines)
    {
        auto& zoneLine = zoneLines_.emplace_back();

        zoneLine.zoneLineId        = line.Id;
        zoneLine.originZoneId      = id_;
        zoneLine.originPos         = line.Origin;
        zoneLine.destinationZoneId = line.DestinationZone;
        zoneLine.destinationPos    = line.Destination;
        zoneLine.destinationScaleX = line.ScaleX;
        zoneLine.destinationScaleZ = line.ScaleZ;
    }
}

// The zone's lists join whatever the caller asked for, and the knobs it sets replace the caller's.
// Seeds come from the data files, since the bake runs before the zone's mobs, NPCs and regions exist.
// Zone lines are already loaded by then.
void ZoneRoot::applyNavMeshOverrides(NavMeshConfig& config) const
{
    const auto& data = navMeshData_;

    config.ySkipPlanes.insert(config.ySkipPlanes.end(), data.SkipPlanes.begin(), data.SkipPlanes.end());
    for (const auto& sphere : data.SkipSpheres)
    {
        config.skipSpheres.push_back({ .center = sphere.Center, .radius = sphere.Radius });
    }

    config.generateOffMeshLinks = data.OffMeshLinks.value_or(config.generateOffMeshLinks);
    config.offMeshMaxDrop       = data.OffMeshMaxDrop.value_or(config.offMeshMaxDrop);
    config.offMeshHorizReach    = data.OffMeshReach.value_or(config.offMeshHorizReach);
    config.walkableSlopeAngle   = data.WalkableSlopeAngle.value_or(config.walkableSlopeAngle);
    config.agentMaxClimb        = data.AgentMaxClimb.value_or(config.agentMaxClimb);

    const auto seed = [&](const position_t& position)
    {
        config.seeds.push_back({ position.x, position.y, position.z });
    };

    if (const auto mobs = xi::data::loadZoneFile<MobsDataset>(GetID()))
    {
        for (const auto& spawn : mobs->Spawns)
        {
            if (!spawn.Placed || !spawn.Regions.empty())
            {
                continue;
            }

            // a patrol lives on its route and its position is a placeholder
            if (spawn.Route.empty())
            {
                seed(spawn.Position);
            }

            for (const auto& waypoint : spawn.Route)
            {
                seed(waypoint);
            }
        }
    }

    if (const auto npcs = xi::data::loadZoneFile<NpcsDataset>(GetID()))
    {
        for (const auto& npc : *npcs)
        {
            seed(npc.Position);
        }
    }

    for (const auto& zoneLine : zoneLines_)
    {
        seed(zoneLine.originPos);
    }

    if (const auto regions = xi::data::loadZoneFile<RegionsDataset>(GetID()))
    {
        for (const auto& region : *regions)
        {
            config.seeds.insert(config.seeds.end(), region.Outer.begin(), region.Outer.end());
        }
    }
}

auto ZoneRoot::LoadNavMesh() -> Task<void>
{
    auto       navMesh = std::make_unique<DetourNavMesh>(static_cast<uint16>(GetID()));
    const auto file    = fmt::format("navmeshes/{}.nav", getName());

    if (!config_.rebuildNavmeshes && navMesh->load(file))
    {
        navMesh_ = std::move(navMesh);
        co_return;
    }

    NavMeshBuilder builder(*xiMesh_);

    auto config = NavMeshConfig{};

    applyNavMeshOverrides(config);

    auto* dtNavMesh = co_await builder.buildAsync(scheduler_, getName(), static_cast<uint16>(GetID()), config);
    if (dtNavMesh && navMesh->installNavMesh(dtNavMesh))
    {
        navMesh->save(file);
        navMesh_ = std::move(navMesh);
        co_return;
    }

    DebugNavmesh("ZoneRoot::LoadNavMesh: Build failed for zone (%s)", getName().c_str());
}

void ZoneRoot::RebuildNavMesh(const NavMeshConfig& configIn)
{
    const auto  zoneName  = getName();
    const auto  zoneID    = static_cast<uint16>(GetID());
    const auto* xiMeshPtr = xiMesh_.get();

    auto config = configIn;
    applyNavMeshOverrides(config);

    scheduler_.postToMainThread(
        [this, zoneName, zoneID, config, xiMeshPtr]() -> Task<void>
        {
            NavMeshBuilder builder(*xiMeshPtr);

            auto* dtNavMesh = co_await builder.buildAsync(scheduler_, zoneName, zoneID, config);
            auto  navMesh   = std::make_unique<DetourNavMesh>(zoneID);
            if (dtNavMesh && navMesh->installNavMesh(dtNavMesh))
            {
                navMesh->save(fmt::format("navmeshes/{}.nav", zoneName));
                navMesh_ = std::move(navMesh);
            }
        });
}

auto ZoneRoot::navMesh() const -> NavMesh*
{
    return navMesh_.get();
}

auto ZoneRoot::xiMesh() const -> XiMesh*
{
    return xiMesh_.get();
}

auto ZoneRoot::roamRegion(const std::string& name) const -> const RoamRegion*
{
    const auto region = roamRegions_.find(name);
    if (region == roamRegions_.end())
    {
        return nullptr;
    }

    return region->second.get();
}

auto ZoneRoot::addRoamRegion(std::string name, RoamRegion region) -> const RoamRegion*
{
    // A duplicate name keeps the region already in place: replacing it would dangle every mob pointing at it.
    const auto [entry, added] = roamRegions_.try_emplace(std::move(name), std::make_unique<RoamRegion>(std::move(region)));
    if (!added)
    {
        ShowWarningFmt("Zone {}: duplicate roam region {}, ignoring it", name_, entry->first);
    }

    return entry->second.get();
}

void ZoneRoot::LoadXiMesh()
{
    TracyZoneScoped;

    // TODO: Align ximesh filenames with zone_settings names so this isn't needed.
    auto meshName = std::string(getName());

    // Rala_Waterways_U -> Rala_Waterways_[U]
    // Yorcia_Weald_U -> Yorcia_Weald_[U]
    // Cirdas_Caverns_U -> Cirdas_Caverns_[U]
    if (meshName.size() >= 2 && meshName.substr(meshName.size() - 2) == "_U")
    {
        meshName.replace(meshName.size() - 2, 2, "_[U]");
    }

    // Escha_ZiTah -> Escha-ZiTah
    // Escha_RuAun -> Escha-RuAun
    if (meshName.starts_with("Escha_"))
    {
        meshName.replace(5, 1, "-");
    }

    // Desuetia_Empyreal_Paradox -> Desuetia-Empyreal_Paradox
    if (meshName.starts_with("Desuetia_"))
    {
        meshName.replace(8, 1, "-");
    }

    // Ship_bound_for_Selbina_Pirates -> Ship_bound_for_Selbina_ID-227, Ship_bound_for_Mhaura_Pirates -> Ship_bound_for_Mhaura_ID-228
    if (meshName == "Ship_bound_for_Selbina_Pirates")
    {
        meshName = "Ship_bound_for_Selbina_ID-227";
    }
    else if (meshName == "Ship_bound_for_Mhaura_Pirates")
    {
        meshName = "Ship_bound_for_Mhaura_ID-228";
    }

    // Maquette_Abdhaljs-Legion_A -> Maquette_Abdhaljs-LegionA
    // Maquette_Abdhaljs-Legion_B -> Maquette_Abdhaljs-LegionB
    if (meshName.starts_with("Maquette_Abdhaljs-Legion_"))
    {
        meshName.erase(meshName.size() - 2, 1);
    }

    const auto file = fmt::format("ximeshes/{}.ximesh", meshName);
    if (std::filesystem::exists(file))
    {
        try
        {
            xiMesh_ = std::make_unique<XiMeshImpl>(file);
        }
        catch (const std::exception& e)
        {
            ShowErrorFmt("ZoneRoot::LoadXiMesh: Failed to load '{}': {}", file, e.what());
        }
    }
}

auto ZoneRoot::weather() const -> const WeatherContainer&
{
    return weather_;
}

auto ZoneRoot::weatherPool() const -> xi::WeatherPool
{
    return weatherPool_;
}

void ZoneRoot::SetWeather(const xi::Weather weather)
{
    TracyZoneScoped;

    if (!magic_enum::enum_contains<xi::Weather>(weather))
    {
        ShowWarningFmt("Weather value ({}) invalid.", static_cast<uint16_t>(weather));
        return;
    }

    if (weather_.current() == weather)
    {
        return;
    }

    applyWeather({
        .startMinute = xi::weather::cycleMinute(earth_time::now()),
        .weather     = weather,
        .fade        = kManualWeatherFade,
    });
}

void ZoneRoot::applyWeather(const xi::weather::WeatherChange& change)
{
    ForEachLiveZone(
        [&](CZone* PZone)
        {
            PZone->GetZoneEntities()->WeatherChange(change.weather);
        });

    weather_.set(change);

    ForEachLiveZone(
        [&](CZone* PZone)
        {
            PZone->PushPacket(nullptr, CHAR_INZONE, std::make_unique<GP_SERV_COMMAND_WEATHER>(change.startMinute, change.weather, change.fade));
        });
}

void ZoneRoot::StartWeather(const xi::weather::WeatherSchedule& schedule)
{
    TracyZoneScoped;

    const auto minute = xi::weather::cycleMinute(earth_time::now());
    weather_.set(schedule.before(minute));
    applyWeather(schedule.at(minute));
    luautils::OnZoneWeatherChange(GetID(), weather_.current());

    scheduler_.postToMainThread(followWeather(schedule));
}

auto ZoneRoot::followWeather(const xi::weather::WeatherSchedule& schedule) -> Task<void>
{
    while (!scheduler_.closeRequested())
    {
        co_await scheduler_.yieldFor(schedule.untilNext(earth_time::now()));

        const auto& change = schedule.at(xi::weather::cycleMinute(earth_time::now()));
        if (change != weather_.latest())
        {
            applyWeather(change);
            luautils::OnZoneWeatherChange(GetID(), change.weather);
        }
    }
}

auto ZoneRoot::createZone() -> CZone*
{
    TracyZoneScoped;

    return liveZones_.emplace_back(std::make_unique<CZone>(scheduler_, config_, *this)).get();
}

auto ZoneRoot::createInstance(const InstanceRecord& record) -> CInstance*
{
    TracyZoneScoped;

    auto  instance  = std::make_unique<CInstance>(scheduler_, config_, *this, record);
    auto* PInstance = instance.get();
    liveZones_.emplace_back(std::move(instance));

    return PInstance;
}

auto ZoneRoot::liveZone(const RunId runId) const -> CZone*
{
    const auto found = std::ranges::find(liveZones_, runId, &CZone::runId);
    if (found == liveZones_.end())
    {
        return nullptr;
    }

    return found->get();
}

void ZoneRoot::ForEachLiveZone(FnRef<void(CZone*)> func) const
{
    for (const auto& PZone : liveZones_)
    {
        func(PZone.get());
    }
}

void ZoneRoot::enter(CCharEntity* PChar)
{
    const auto found = std::ranges::find_if(
        liveZones_,
        [&](const std::unique_ptr<CZone>& PZone)
        {
            return PZone->admits(PChar);
        });

    if (found != liveZones_.end())
    {
        (*found)->IncreaseZoneCounter(PChar);
        return;
    }

    ShowWarningFmt("Failed to place {} in {} ({}). Placing them in that zone's instance exit area.", PChar->name, getName(), GetID());

    // At this stage, can only send the player to a zone on this map server
    auto* PExit = luautils::OnInstanceLoadFailed(getName()).transform(zoneutils::GetZoneRoot).value_or(nullptr);
    if (!PExit)
    {
        // if we can't get the instance failed destination zone, get their previous zone
        PExit = zoneutils::GetZoneRoot(PChar->loc.prevzone);
    }

    if (!PExit || PExit == this)
    {
        ShowErrorFmt("Found no zone to send {} to", PChar->name);
        return;
    }

    // reset position in the case of a zone crash while in an instance
    PChar->loc.p.x = 0;
    PChar->loc.p.y = 0;
    PChar->loc.p.z = 0;
    PExit->enter(PChar);

    // The exit can be full.
    if (!PChar->loc.zone)
    {
        return;
    }

    PChar->loc.prevzone = GetID();
    charutils::SaveCharPosition(PChar);
}

void ZoneRoot::createZoneTimers()
{
    TracyZoneScoped;

    // The first interval run is jittered, so spawn condition-based mobs now instead of up to an interval late.
    RespawnMobs(timer::now());

    // We'll manually tick while testing, don't install the timers.
    if (config_.isTestServer)
    {
        return;
    }

    spawnHandlerTimerToken_ = scheduler_.intervalOnMainThread(
        kSpawnHandlerInterval,
        [this]() -> Task<void>
        {
            this->RespawnMobs(timer::now());
            co_return;
        });

    zoneTimerToken_ = scheduler_.intervalOnMainThread(
        kLogicUpdateInterval,
        [this]() -> Task<void>
        {
            co_await this->ZoneServer(timer::now());
        });

    zoneTimerTriggerAreasToken_ = scheduler_.intervalOnMainThread(
        kTriggerAreaInterval,
        [this]() -> Task<void>
        {
            this->CheckTriggerAreas();
            co_return;
        });
}

// The live zones have no timers of their own, so that a run is never removed during its own tick.
auto ZoneRoot::ZoneServer(const timer::time_point tick) -> Task<void>
{
    // By index, because an instance can be added while this waits.
    for (size_t index = 0; index < liveZones_.size(); ++index)
    {
        co_await liveZones_[index]->ZoneServer(tick);
    }

    std::erase_if(
        liveZones_,
        [](const std::unique_ptr<CZone>& PZone)
        {
            return PZone->isOver();
        });
}

void ZoneRoot::CheckTriggerAreas() const
{
    ForEachLiveZone(
        [](CZone* PZone)
        {
            PZone->CheckTriggerAreas();
        });
}

void ZoneRoot::RespawnMobs(const timer::time_point now) const
{
    ForEachLiveZone(
        [&](const CZone* PZone)
        {
            PZone->spawnHandler().Tick(now);
        });
}
