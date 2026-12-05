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

#include "packets/s2c/0x057_weather.h"

#include "data/datasets/zones/mobs/dataset.h"
#include "data/datasets/zones/npcs/dataset.h"
#include "data/datasets/zones/regions/dataset.h"
#include "data/datasets/zones/settings/dataset.h"
#include "data/enums/weather.h"
#include "data/loader.h"

#include <common/types/hash_map.h>

namespace
{

constexpr std::uint16_t WeatherCycle = 2160;

using ZoneSettingsDataset = xi::data::datasets::zones::settings::Dataset;
using MobsDataset         = xi::data::datasets::zones::mobs::Dataset;
using NpcsDataset         = xi::data::datasets::zones::npcs::Dataset;
using RegionsDataset      = xi::data::datasets::zones::regions::Dataset;

} // namespace

// TODO:
// It is necessary to divide the CZone class into basic and heirs. Already painted: Standard, Resident, Instance and Dynamis
// Each of these zones has special behavior

#include "zone.h"

#include "common/logging.h"
#include "common/settings.h"
#include "common/timer.h"
#include "common/utils.h"
#include "common/vana_time.h"

#include <algorithm>
#include <filesystem>

#include "battlefield.h"
#include "conflict_entry.h"
#include "conflict_instance.h"
#include "enums/loot_recast.h"
#include "ipc_client.h"
#include "latent_effect_container.h"
#include "map_engine.h"
#include "monstrosity.h"
#include "nominate_manager.h"
#include "party.h"
#include "recast_container.h"
#include "roam_region.h"
#include "spawn_handler.h"
#include "status_effect_container.h"
#include "treasure_pool.h"
#include "zone_entities.h"

#include "entities/npc_entity.h"
#include "entities/pet_entity.h"

#include "lua/luautils.h"

#include "utils/battleutils.h"
#include "utils/charutils.h"
#include "utils/moduleutils.h"

#include <map/navmesh/detour_navmesh.h>
#include <map/navmesh/navmesh.h>
#include <map/navmesh/navmesh_builder.h>
#include <map/navmesh/null_navmesh.h>
#include <map/ximesh/null_ximesh.h>
#include <map/ximesh/ximesh.h>
#include <map/ximesh/ximesh_impl.h>

CZone::CZone(Scheduler& scheduler, MapConfig config, const xi::ZoneId ZoneID, const xi::Region RegionID, const xi::Continent ContinentID, const uint8 levelRestriction, const std::optional<xi::data::ZoneSettings>& settings)
: scheduler_(scheduler)
, config_(config)
, navMesh_{ std::make_unique<NullNavMesh>() }
, xiMesh_{ std::make_unique<NullXiMesh>() }
, m_zoneID(ZoneID)
, m_zoneType(xi::ZoneType::Unknown)
, m_regionID(RegionID)
, m_continentID(ContinentID)
, m_levelRestriction(levelRestriction)
, m_zoneEntities(new CZoneEntities(scheduler_, config_, this))
, m_CampaignHandler(new CCampaignHandler(this))
{
    TracyZoneScoped;

    m_spawnHandler   = std::make_unique<SpawnHandler>(this);
    nominateManager_ = std::make_unique<NominateManager>(*this);

    LoadZoneSettings(settings);
    LoadZoneLines(settings);
    LoadZoneWeather();
}

CZone::~CZone()
{
    TracyZoneScoped;

    // A match's Lua cleanup looks up the zone's NPCs, so it goes before the entity lists.
    conflict_.reset();

    destroy(m_TreasurePool);
    destroy(m_zoneEntities);
    destroy(m_BattlefieldHandler);

    if (m_CampaignHandler)
    {
        destroy(m_CampaignHandler);
    }

    m_triggerAreaList.clear();

    for (auto zoneLine : m_zoneLineList)
    {
        destroy(zoneLine);
    }
    m_zoneLineList.clear();
}

auto CZone::GetID() const -> xi::ZoneId
{
    return m_zoneID;
}

auto CZone::GetTypeMask() const -> xi::ZoneType
{
    return m_zoneType;
}

auto CZone::GetRegionID() const -> xi::Region
{
    return m_regionID;
}

auto CZone::GetContinentID() const -> xi::Continent
{
    return m_continentID;
}

auto CZone::getLevelRestriction() const -> uint8
{
    return m_levelRestriction;
}

auto CZone::GetIP() const -> uint32
{
    return m_zoneIP;
}

auto CZone::GetPort() const -> uint16
{
    return m_zonePort;
}

auto CZone::GetTax() const -> uint16
{
    return m_tax;
}

auto CZone::weather() -> WeatherContainer&
{
    return weather_;
}

auto CZone::weather() const -> const WeatherContainer&
{
    return weather_;
}

auto CZone::spawnHandler() const -> SpawnHandler&
{
    return *m_spawnHandler;
}

auto CZone::nominateManager() const -> NominateManager&
{
    return *nominateManager_;
}

auto CZone::campaignHandler() const -> CCampaignHandler*
{
    return m_CampaignHandler;
}

auto CZone::battlefieldHandler() const -> CBattlefieldHandler*
{
    return m_BattlefieldHandler;
}

auto CZone::getName() -> const std::string&
{
    return m_zoneName;
}

auto CZone::GetSoloBattleMusic() const -> uint16
{
    return m_zoneMusic.m_bSongS;
}

auto CZone::GetPartyBattleMusic() const -> uint16
{
    return m_zoneMusic.m_bSongM;
}

auto CZone::GetBackgroundMusicDay() const -> uint16
{
    return m_zoneMusic.m_songDay;
}

auto CZone::GetBackgroundMusicNight() const -> uint16
{
    return m_zoneMusic.m_songNight;
}

void CZone::SetSoloBattleMusic(uint16 music)
{
    m_zoneMusic.m_bSongS = music;
}

void CZone::SetPartyBattleMusic(uint16 music)
{
    m_zoneMusic.m_bSongM = music;
}

void CZone::SetBackgroundMusicDay(uint16 music)
{
    m_zoneMusic.m_songDay = music;
}

void CZone::SetBackgroundMusicNight(uint16 music)
{
    m_zoneMusic.m_songNight = music;
}

/**
 * Queries for entities (mobs or npcs) which name match the given pattern.
 *
 * @param pattern The pattern used to match the entity name. We use % as wildcard for consistency
 * with other methods that perform pattern matching.
 * E.g: %anto% matches Shantotto and Canto-anto
 */
auto CZone::queryEntitiesByName(const std::string& pattern) -> const QueryByNameResult_t&
{
    TracyZoneScoped;

    // Always ignore cache for queries explicitly looking for dynamic entities
    // TODO: make this memoization work for dynamic entities somehow?
    if (!pattern.starts_with("DE_"))
    {
        // Use memoization since lookups are typically for the same mob names
        auto result = m_queryByNameResults.find(pattern);
        if (result != m_queryByNameResults.end())
        {
            return result->second;
        }
    }

    std::vector<CBaseEntity*> entities;

    // TODO: Make work for instances
    ForEachNpc(
        [&](CNpcEntity* PNpc)
        {
            if (matches(PNpc->getName(), pattern))
            {
                entities.emplace_back(PNpc);
            }
        });

    ForEachMob(
        [&](CMobEntity* PMob)
        {
            if (matches(PMob->getName(), pattern))
            {
                entities.emplace_back(PMob);
            }
        });

    m_queryByNameResults[pattern] = std::move(entities);
    return m_queryByNameResults[pattern];
}

auto CZone::GetLocalVar(const char* var) -> uint32
{
    return localVars_[var];
}

auto CZone::GetLocalVars() -> HashMap<std::string, uint32>&
{
    return localVars_;
}

void CZone::SetLocalVar(const char* var, uint32 val)
{
    localVars_[var] = val;
}

void CZone::ResetLocalVars()
{
    localVars_.clear();
}

auto CZone::CanUseMisc(xi::ZoneMisc misc) const -> bool
{
    return (m_miscMask & misc) == misc;
}

auto CZone::GetZoneLine(uint32 zoneLineID) -> zoneLine_t*
{
    const auto it = std::ranges::find(m_zoneLineList, zoneLineID, &zoneLine_t::zoneLineId);
    return it != m_zoneLineList.end() ? *it : nullptr;
}

// Spawns players across 8 fixed slots along the target zoneline area.
// Spacing is calculated from the documented invisible box representing the zoneline
auto zoneLine_t::nextSpawnPosition() -> position_t
{
    const float scale    = std::max(destinationScaleX, destinationScaleZ); // Spawn area length
    const float spacing  = (scale - 1.0f) / 8.0f;                          // Distance between slots
    const float offset   = (m_spawnSlot - 4) * spacing;                    // Offset from center (slot 4)
    const float rotation = rotationToRadian(destinationPos.rotation);      // Direction to apply offset

    m_spawnSlot = (m_spawnSlot + 1) % 8;

    return {
        destinationPos.x + offset * std::sin(rotation),
        destinationPos.y,
        destinationPos.z + offset * std::cos(rotation),
        0,
        destinationPos.rotation,
    };
}

void CZone::LoadZoneLines(const std::optional<xi::data::ZoneSettings>& settings)
{
    TracyZoneScoped;

    // TODO: Store the POD directly
    if (settings)
    {
        for (const auto& line : settings->ZoneLines)
        {
            auto* zl = new zoneLine_t;

            zl->zoneLineId        = line.Id;
            zl->originZoneId      = m_zoneID;
            zl->originPos         = line.Origin;
            zl->destinationZoneId = line.DestinationZone;
            zl->destinationPos    = line.Destination;
            zl->destinationScaleX = line.ScaleX;
            zl->destinationScaleZ = line.ScaleZ;

            m_zoneLineList.emplace_back(zl);
        }
    }
}

/*************************************************************************
 *                                                                        *
 *  Loads weather for the zone from zone_bweather SQL Table               *
 *                                                                        *
 *  xi::Weather is a rotating pattern of 2160 vanadiel days for each zone.    *
 *  It's stored as a blob of 2160 16-bit values, each representing 1 day  *
 *  starting from day 0 and storing 3 5-bit weather values each.          *
 *                                                                        *
 *              0        00000       00000        00000                   *
 *              ^        ^^^^^       ^^^^^        ^^^^^                   *
 *          padding      normal      common       rare                    *
 *                                                                        *
 *************************************************************************/

void CZone::LoadZoneWeather()
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT weather "
                                       "FROM zone_weather "
                                       "WHERE zone = ? LIMIT 1",
                                       m_zoneID);
    FOR_DB_SINGLE_RESULT(rset)
    {
        uint16_t weatherBlob[WeatherCycle]{};

        db::extractFromBlob(rset, "weather", weatherBlob);
        for (uint16 i = 0; i < WeatherCycle; i++)
        {
            if (weatherBlob[i])
            {
                const auto w_normal = static_cast<xi::Weather>(weatherBlob[i] >> 10);
                const auto w_common = static_cast<xi::Weather>((weatherBlob[i] >> 5) & 0x1F);
                const auto w_rare   = static_cast<xi::Weather>(weatherBlob[i] & 0x1F);
                weather_.addEntry(i, ZoneWeather(w_normal, w_common, w_rare));
            }
        }
    }
}

void CZone::LoadZoneSettings(const std::optional<xi::data::ZoneSettings>& settings)
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT zone.name, zone.zoneip, zone.zoneport, bcnm.name AS bcnmname "
                                       "FROM zone_settings AS zone "
                                       "LEFT JOIN bcnm_records AS bcnm "
                                       "USING (zoneid) "
                                       "WHERE zoneid = ? "
                                       "LIMIT 1",
                                       m_zoneID);
    FOR_DB_SINGLE_RESULT(rset)
    {
        m_zoneName.insert(0, rset->get<std::string>("name"));
        m_zoneIP   = str2ip(rset->get<std::string>("zoneip"));
        m_zonePort = rset->get<uint16>("zoneport");

        if (settings)
        {
            m_zoneMusic.m_songDay   = settings->Music.Day;
            m_zoneMusic.m_songNight = settings->Music.Night;
            m_zoneMusic.m_bSongS    = settings->Music.BattleSolo;
            m_zoneMusic.m_bSongM    = settings->Music.BattleParty;
            m_tax                   = static_cast<uint16>(settings->Tax * 100); // tax for bazaar
            m_miscMask              = settings->Misc;
            m_zoneType              = settings->Type;
            navMeshData_            = settings->NavMesh;
        }

        if (!rset->getOrDefault<std::string>("bcnmname", "").empty()) // bcnmid cannot be used now, because they start from scratch
        {
            m_BattlefieldHandler = new CBattlefieldHandler(this);
        }

        if ((m_miscMask & xi::ZoneMisc::Treasure) != xi::ZoneMisc::None)
        {
            m_TreasurePool = new CTreasurePool(TreasurePoolType::Zone);
        }

        if (m_CampaignHandler && m_CampaignHandler->m_PZone == nullptr)
        {
            destroy(m_CampaignHandler);
        }
    }
}

// The zone's lists join whatever the caller asked for, and the knobs it sets replace the caller's.
// Seeds come from the data files, since the bake runs before the zone's mobs, NPCs and regions exist.
// Zone lines are already loaded by then.
void CZone::applyNavMeshOverrides(NavMeshConfig& config) const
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

    for (const auto* zoneLine : m_zoneLineList)
    {
        seed(zoneLine->originPos);
    }

    if (const auto regions = xi::data::loadZoneFile<RegionsDataset>(GetID()))
    {
        for (const auto& region : *regions)
        {
            config.seeds.insert(config.seeds.end(), region.Outer.begin(), region.Outer.end());
        }
    }
}

auto CZone::LoadNavMesh() -> Task<void>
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

    DebugNavmesh("CZone::LoadNavMesh: Build failed for zone (%s)", getName().c_str());
}

void CZone::RebuildNavMesh(const NavMeshConfig& configIn)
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

auto CZone::navMesh() const -> NavMesh*
{
    return navMesh_.get();
}

auto CZone::xiMesh() const -> XiMesh*
{
    return xiMesh_.get();
}

auto CZone::roamRegion(const std::string& name) const -> const RoamRegion*
{
    const auto region = roamRegions_.find(name);
    if (region == roamRegions_.end())
    {
        return nullptr;
    }

    return region->second.get();
}

auto CZone::addRoamRegion(std::string name, RoamRegion region) -> const RoamRegion*
{
    // A duplicate name keeps the region already in place: replacing it would dangle every mob pointing at it.
    const auto [entry, added] = roamRegions_.try_emplace(std::move(name), std::make_unique<RoamRegion>(std::move(region)));
    if (!added)
    {
        ShowWarningFmt("Zone {}: duplicate roam region {}, ignoring it", m_zoneName, entry->first);
    }

    return entry->second.get();
}

auto CZone::conflict() const -> ConflictInstance*
{
    return conflict_.get();
}

void CZone::setConflict(Box<ConflictInstance> conflict)
{
    // The old match is torn down before the new one is installed.
    conflict_.reset();
    conflict_ = std::move(conflict);
}

void CZone::LoadXiMesh()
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
            ShowErrorFmt("CZone::LoadXiMesh: Failed to load '{}': {}", file, e.what());
        }
    }
}

void CZone::InsertMOB(CBaseEntity* PMob)
{
    m_zoneEntities->InsertMOB(PMob);
}

void CZone::InsertNPC(CBaseEntity* PNpc)
{
    m_zoneEntities->InsertNPC(PNpc);
}

void CZone::InsertPET(CBaseEntity* PPet)
{
    m_zoneEntities->InsertPET(PPet);
}

void CZone::InsertTRUST(CBaseEntity* PTrust)
{
    m_zoneEntities->InsertTRUST(PTrust);
}

void CZone::InsertTriggerArea(std::unique_ptr<ITriggerArea>&& triggerArea)
{
    if (triggerArea != nullptr)
    {
        m_triggerAreaList.emplace_back(std::move(triggerArea));
    }
}

/************************************************************************
 *                                                                       *
 *  We are looking for a monster for a party. For monsters grouped       *
 *  together, mutual aid (link) system is used                           *
 *                                                                       *
 ************************************************************************/

void CZone::FindPartyForMob(CBaseEntity* PEntity)
{
    TracyZoneScoped;

    m_zoneEntities->FindPartyForMob(PEntity);
}

void CZone::onEntityMoved(CBaseEntity* PEntity)
{
    m_zoneEntities->onEntityMoved(PEntity);
}

void CZone::TransportDepart(const uint16 boundary, const xi::ZoneId prevZoneId, const std::string_view transport)
{
    m_zoneEntities->TransportDepart(boundary, prevZoneId, transport);
}

void CZone::DisembarkAll()
{
    m_zoneEntities->DisembarkAll();
}

void CZone::updateCharLevelRestriction(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelRestriction))
    {
        // If the level restriction is already the same then no need to change it
        CStatusEffect* statusEffect = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelRestriction);
        if (statusEffect == nullptr || statusEffect->GetPower() == m_levelRestriction)
        {
            return;
        }

        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::LevelRestriction);
    }

    if (m_levelRestriction != 0)
    {
        // remove buffs in level cap zones as well (such as riverne sites)
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Dispelable, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Erasable, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Attack, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::OnZone, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Song, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Roll, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::SynthSupport, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Bloodpact, EffectNotice::Silent);
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Reraise);
        PChar->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::LevelRestriction, static_cast<uint16>(xi::StatusEffect::LevelRestriction), m_levelRestriction, 0s, 0s);
    }
}

void CZone::SetWeather(const xi::Weather weather)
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

    m_zoneEntities->WeatherChange(weather);

    const auto   cycleTime  = vanadiel_time::now().time_since_epoch() % xi::vanadiel_clock::days(WeatherCycle);
    const uint32 changeTime = static_cast<uint32>(std::chrono::floor<xi::vanadiel_clock::minutes>(cycleTime).count());
    weather_.set(weather, changeTime);

    m_zoneEntities->PushPacket(nullptr, CHAR_INZONE, std::make_unique<GP_SERV_COMMAND_WEATHER>(changeTime, weather, xirand::GetRandomNumber(4, 28)));
}

void CZone::UpdateWeather()
{
    TracyZoneScoped;

    vanadiel_time::time_point CurrentVanaDate   = vanadiel_time::now(); // Current Vanadiel time
    vanadiel_time::time_point nextVanaMidnight  = vanadiel_time::get_next_midnight(CurrentVanaDate);
    vanadiel_time::time_point StartFogVanaDate  = nextVanaMidnight - xi::vanadiel_clock::days(1) + xi::vanadiel_clock::hours(2); // Vanadiel timestamp of 2 AM in minutes
    vanadiel_time::time_point EndFogVanaDate    = StartFogVanaDate + xi::vanadiel_clock::hours(5);                               // Vanadiel timestamp of 7 AM in minutes
    vanadiel_time::duration   WeatherNextUpdate = 0s;
    uint32                    WeatherDay        = 0;
    uint8                     WeatherChance     = 0;

    // Random time between 3 minutes and 30 minutes for the next weather change
    WeatherNextUpdate = std::chrono::seconds(xirand::GetRandomNumber(180, 1801));

    // Calculate what day we are on since the start of vanadiel time
    WeatherDay = vanadiel_time::count_days(CurrentVanaDate.time_since_epoch());

    // The weather starts over again every 2160 days
    WeatherDay = WeatherDay % WeatherCycle;

    // Get a random number to determine which weather effect we will use
    WeatherChance = xirand::GetRandomNumber(100);

    const ZoneWeather weatherType = weather_.entryForDay(static_cast<uint16>(WeatherDay));

    auto selectedWeather = xi::Weather::None;

    // 15% chance for rare weather, 35% chance for common weather, 50% chance for normal weather
    // * Percentages were generated from a 6 hour sample and rounded down to closest multiple of 5*
    if (WeatherChance < 15) // 15% chance to have the weather_rare
    {
        selectedWeather = weatherType.rare;
    }
    else if (WeatherChance < 50) // 35% chance to have weather_common
    {
        selectedWeather = weatherType.common;
    }
    else
    {
        selectedWeather = weatherType.normal;
    }

    // This check is incorrect, fog is not simply a time of day, though it may consistently happen in SOME zones
    // (Al'Taieu likely has it every morning, while Atohwa Chasm can have it at random any time of day)
    if ((CurrentVanaDate >= StartFogVanaDate) &&
        (CurrentVanaDate < EndFogVanaDate) &&
        (selectedWeather < xi::Weather::HotSpell) &&
        !((GetTypeMask() & xi::ZoneType::City) != xi::ZoneType::Unknown))
    {
        selectedWeather = xi::Weather::Fog;
        // Force the weather to change by 7 am
        WeatherNextUpdate = EndFogVanaDate - CurrentVanaDate;
    }

    SetWeather(selectedWeather);
    luautils::OnZoneWeatherChange(GetID(), selectedWeather);

    scheduler_.postToMainThread(
        [this, duration = std::chrono::duration_cast<earth_time::duration>(WeatherNextUpdate)]() -> Task<void>
        {
            co_await scheduler_.yieldFor(duration);
            if (!this->weather().isStatic())
            {
                this->UpdateWeather();
            }
        });
}

/************************************************************************
 *                                                                       *
 *  Remove a character from the zone.                                     *
 *                                                                       *
 ************************************************************************/

void CZone::DecreaseZoneCounter(CCharEntity* PChar)
{
    TracyZoneScoped;

    m_zoneEntities->DecreaseZoneCounter(PChar);

    if (!m_zoneEntities->CharListEmpty())
    {
        m_zoneEntities->DespawnPC(PChar);
    }

    CharZoneOut(PChar);
}

/************************************************************************
 *                                                                       *
 *  Add a character to the zone.                                         *
 *  Be sure to check the number of characters in the zone.               *
 *  The maximum number of characters in one zone is 768                  *
 *                                                                       *
 ************************************************************************/

void CZone::IncreaseZoneCounter(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar == nullptr || PChar->loc.zone != nullptr || PChar->PTreasurePool != nullptr)
    {
        ShowWarning("CZone::IncreaseZoneCounter() - PChar is null, or Player zone or Treasure Pools is not null.");
        return;
    }

    PChar->targid = m_zoneEntities->GetNewCharTargID();

    if (PChar->targid >= 0x700)
    {
        ShowError("CZone::InsertChar : targid is high (03hX), update packets will be ignored", PChar->targid);
        return;
    }

    m_zoneEntities->InsertPC(PChar);

    PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::OnZonePathos, EffectNotice::Silent);

    CharZoneIn(PChar);
}

void CZone::SpawnMOBs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnMOBs(PChar);
}

void CZone::SpawnPETs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnPETs(PChar);
}

void CZone::SpawnTRUSTs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnTRUSTs(PChar);
}

void CZone::SpawnNPCs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnNPCs(PChar);
}

void CZone::SpawnPCs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnPCs(PChar);
}

void CZone::SpawnConditionalNPCs(CCharEntity* PChar)
{
    m_zoneEntities->SpawnConditionalNPCs(PChar);
}

void CZone::SpawnTransport(CCharEntity* PChar)
{
    m_zoneEntities->SpawnTransport(PChar);
}

auto CZone::GetEntity(uint16 targid, uint8 filter) -> CBaseEntity*
{
    return m_zoneEntities->GetEntity(targid, filter);
}

/************************************************************************
 *                                                                       *
 *  Process the world's adjustments to time of day changing              *
 *                                                                       *
 ************************************************************************/

void CZone::TOTDChange(vanadiel_time::TOTD TOTD)
{
    TracyZoneScoped;

    luautils::OnTOTDChange(m_zoneID, TOTD);
}

void CZone::SavePlayTime()
{
    TracyZoneScoped;

    m_zoneEntities->SavePlayTime();
}

auto CZone::GetCharByName(const std::string& name) -> CCharEntity*
{
    return m_zoneEntities->GetCharByName(name);
}

auto CZone::GetCharByID(uint32 id) -> CCharEntity*
{
    return m_zoneEntities->GetCharByID(id);
}

void CZone::PushPacket(CBaseEntity* PEntity, GLOBAL_MESSAGE_TYPE message_type, const std::unique_ptr<CBasicPacket>& packet)
{
    TracyZoneScopedN("CZone::PushPacket");

    m_zoneEntities->PushPacket(PEntity, message_type, packet);
}

void CZone::UpdateEntityPacket(CBaseEntity* PEntity, ENTITYUPDATE type, uint8 updatemask, bool alwaysInclude)
{
    TracyZoneScopedN("CZone::UpdateEntityPacket");

    m_zoneEntities->UpdateEntityPacket(PEntity, type, updatemask, alwaysInclude);
}

void CZone::WideScan(CCharEntity* PChar, uint16 radius)
{
    TracyZoneScoped;

    m_zoneEntities->WideScan(PChar, radius);
}

/************************************************************************
 *                                                                       *
 *  Characters should be processed last when processing activity and     *
 *  status effects of entities in the zone.                              *
 *                                                                       *
 ************************************************************************/

auto CZone::ZoneServer(timer::time_point tick) -> Task<void>
{
    TracyZoneScopedN("CZone::ZoneServer");

    co_await m_zoneEntities->ZoneServer(tick);

    if (m_BattlefieldHandler != nullptr)
    {
        m_BattlefieldHandler->HandleBattlefields(tick);
    }

    if (conflict_)
    {
        conflict_->Tick(tick);
    }

    co_return;
}

void CZone::ForEachChar(FnRef<void(CCharEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachChar(func);
}

void CZone::ForEachCharInstance(CBaseEntity* PEntity, FnRef<void(CCharEntity*)> func)
{
    TracyZoneScoped;

    ForEachChar(func);
}

void CZone::ForEachMob(FnRef<void(CMobEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachMob(func);
}

void CZone::ForEachMobInstance(CBaseEntity* PEntity, FnRef<void(CMobEntity*)> func)
{
    TracyZoneScoped;

    ForEachMob(func);
}

void CZone::ForEachNpc(FnRef<void(CNpcEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachNpc(func);
}

void CZone::ForEachNpcInstance(CBaseEntity* PEntity, FnRef<void(CNpcEntity*)> func)
{
    TracyZoneScoped;

    ForEachNpc(func);
}

void CZone::ForEachTrust(FnRef<void(CTrustEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachTrust(func);
}

void CZone::ForEachTrustInstance(CBaseEntity* PEntity, FnRef<void(CTrustEntity*)> func)
{
    TracyZoneScoped;

    ForEachTrust(func);
}

void CZone::ForEachPet(FnRef<void(CPetEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachPet(func);
}

void CZone::ForEachPetInstance(CBaseEntity* PEntity, FnRef<void(CPetEntity*)> func)
{
    TracyZoneScoped;

    ForEachPet(func);
}

void CZone::ForEachAlly(FnRef<void(CMobEntity*)> func)
{
    TracyZoneScoped;

    m_zoneEntities->ForEachAlly(func);
}

void CZone::ForEachAllyInstance(CBaseEntity* PEntity, FnRef<void(CMobEntity*)> func)
{
    TracyZoneScoped;

    ForEachAlly(func);
}

void CZone::createZoneTimers()
{
    TracyZoneScoped;

    // The first interval run is jittered, so spawn condition-based mobs now instead of up to an interval late.
    spawnHandler().Tick(timer::now());

    // We'll manually tick while testing, don't install the timers.
    if (config_.isTestServer)
    {
        return;
    }

    spawnHandlerTimerToken_ = scheduler_.intervalOnMainThread(
        kSpawnHandlerInterval,
        [this]() -> Task<void>
        {
            this->spawnHandler().Tick(timer::now());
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
            co_await this->CheckTriggerAreas();
        });
}

void CZone::CharZoneIn(CCharEntity* PChar)
{
    TracyZoneScoped;

    PChar->loc.zone        = this;
    PChar->loc.destination = xi::ZoneId::Unknown;
    PChar->clearTriggerAreas();

    if (PChar->isMounted() && !CanUseMisc(xi::ZoneMisc::Mount))
    {
        PChar->animation = xi::Animation::None;
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Mounted);
    }

    if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Costume))
    {
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Costume);
    }

    if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Illusion))
    {
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Illusion);
    }

    PChar->ReloadPartyInc();

    // Zone-wide treasure pool takes precendence over all others
    if (m_TreasurePool && m_TreasurePool->getPoolType() == TreasurePoolType::Zone)
    {
        PChar->PTreasurePool = m_TreasurePool;
        PChar->PTreasurePool->addMember(PChar);
    }
    else
    {
        if (PChar->PParty)
        {
            PChar->PParty->ReloadTreasurePool(PChar);
        }
        else
        {
            PChar->PTreasurePool = new CTreasurePool(TreasurePoolType::Solo);
            PChar->PTreasurePool->addMember(PChar);
        }
    }

    if (!((m_zoneType & xi::ZoneType::Instanced) != xi::ZoneType::Unknown))
    {
        charutils::ClearTempItems(PChar, SendUpdate::No);
        PChar->PInstance = nullptr;
    }

    if (m_BattlefieldHandler)
    {
        // Zoning out drops the clearance effect, a player still registered in an open battlefield here gets it back
        m_BattlefieldHandler->RestoreClearance(PChar);

        auto* PBattlefield = m_BattlefieldHandler->GetBattlefield(PChar, true);
        if (PBattlefield != nullptr && PChar->StatusEffectContainer->HasStatusEffectByFlag(xi::StatusEffectFlag::Confrontation))
        {
            const bool entered = CBattlefield::hasPlayerEntered(PChar);

            // Retail closes the fight once its last player has logged out
            if (entered && !PBattlefield->IsOccupied() && PBattlefield->GetStatus() < BATTLEFIELD_STATUS_WON)
            {
                PBattlefield->RemoveRegistration(PChar);
                PBattlefield->CanCleanup(true);
                m_BattlefieldHandler->addOrphanedPlayer(PChar);
            }
            else
            {
                PBattlefield->InsertEntity(PChar, entered);
            }
        }
        else if (PChar->StatusEffectContainer->HasStatusEffectByFlag(xi::StatusEffectFlag::Confrontation))
        {
            // Player is in a zone with a battlefield but they are not part of one.
            if (CBattlefield::hasPlayerEntered(PChar))
            {
                // If inside of the battlefield arena then kick them out
                // Battlefield and level restriction effects will be removed once fully kicked.
                m_BattlefieldHandler->addOrphanedPlayer(PChar);
            }
            else
            {
                // Is not inside of a battlefield arena so remove the battlefield effect
                PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
                updateCharLevelRestriction(PChar);
                if (PChar->PPet)
                {
                    PChar->PPet->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
                }
            }
        }
    }
    else if (PChar->StatusEffectContainer->HasStatusEffectByFlag(xi::StatusEffectFlag::Confrontation))
    {
        // Player is zoning into a zone that does not have a battlefield but the player has a confrontation effect - remove it
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
        if (PChar->PPet)
        {
            PChar->PPet->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Confrontation, EffectNotice::Silent);
        }
    }
    else if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelSync))
    {
        // Logging in with no party and a level sync status = bad.
        if (!PChar->PParty)
        {
            PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelSync);
            PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelRestriction);
        }
    }

    // Mark current zone as visited
    const auto visitedZone = static_cast<uint16>(PChar->getZone());
    PChar->m_ZonesVisitedList[visitedZone >> 3] |= (1 << (visitedZone % 8));

    monstrosity::HandleZoneIn(PChar);

    PChar->PLatentEffectContainer->CheckLatentsZone();

    charutils::ReadHistory(PChar);

    // Restore seal recast timer if enabled
    if (settings::get<bool>("main.PERSIST_SEAL_TIMERS"))
    {
        auto expirationTimestamp = static_cast<uint32>(PChar->getCharVar("SealTimerExpiry"));
        if (expirationTimestamp > 0)
        {
            auto currentTimestamp = earth_time::timestamp();
            if (expirationTimestamp > currentTimestamp)
            {
                auto remainingSeconds = expirationTimestamp - currentTimestamp;
                // Sanity check: seal timer should never exceed 5 minutes (300 seconds)
                if (remainingSeconds <= 300)
                {
                    PChar->PRecastContainer->AddLootRecast(LootRecastID::Seal, std::chrono::seconds(remainingSeconds));
                }
            }

            // Ensure var is wiped after zone in
            PChar->setCharVar("SealTimerExpiry", 0);
        }
    }

    // The mirror of the ZoneOut in CharZoneOut, so a player who zoned or relogged picks the match back up.
    if (conflict_)
    {
        std::ignore = conflict_->TryRejoinPlayer(PChar);
    }

    moduleutils::OnCharZoneIn(PChar);
}

void CZone::CharZoneOut(CCharEntity* PChar)
{
    TracyZoneScoped;

    // A Conflict match only speaks for players standing in its zone.
    if (PChar->conflictEntry != nullptr)
    {
        PChar->conflictEntry->ZoneOut();
    }

    for (const auto& triggerArea : m_triggerAreaList)
    {
        if (PChar->isInTriggerArea(triggerArea->getTriggerAreaID()))
        {
            luautils::OnTriggerAreaLeave(PChar, triggerArea);
            break;
        }
    }

    // Save seal recast timer if enabled
    if (settings::get<bool>("main.PERSIST_SEAL_TIMERS"))
    {
        auto* recast = PChar->PRecastContainer->GetLootRecast(LootRecastID::Seal);
        if (recast && recast->RecastTime > 0s)
        {
            auto remaining = (recast->TimeStamp + recast->RecastTime) - timer::now();
            // Don't save if it will expire during zoning process
            if (remaining > 10s)
            {
                auto remainingSeconds    = std::chrono::duration_cast<std::chrono::seconds>(remaining).count();
                auto expirationTimestamp = earth_time::timestamp() + static_cast<uint32>(remainingSeconds);
                PChar->setCharVar("SealTimerExpiry", static_cast<int32>(expirationTimestamp));
            }
        }
    }

    moduleutils::OnCharZoneOut(PChar);
    luautils::OnZoneOut(PChar);

    if (PChar->m_LevelRestriction != 0)
    {
        if (PChar->PParty)
        {
            if (PChar->PParty->GetSyncTarget() == PChar || PChar->PParty->GetLeader() == PChar)
            {
                PChar->PParty->SetSyncTarget("", MsgStd::LevelSyncDeactivateLeftArea);
            }
            if (PChar->PParty->GetSyncTarget() != nullptr)
            {
                const auto count = static_cast<uint8>(std::ranges::count_if(PChar->PParty->members,
                                                                            [&](const auto* member)
                                                                            {
                                                                                return member != PChar && member->getZone() == PChar->PParty->GetSyncTarget()->getZone();
                                                                            }));
                if (count < 2) // 3, because one is zoning out - thus at least 2 will be left
                {
                    PChar->PParty->SetSyncTarget("", MsgStd::LevelSyncRemoveTooFewMembers);
                }
            }
        }
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelSync);
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelRestriction);
    }

    if (PChar->PTreasurePool != nullptr) // TODO: Condition for eliminating problems with MobHouse, we need to solve it once and for all!
    {
        PChar->PTreasurePool->delMember(PChar);
    }

    // If zone-wide treasure pool but no players in zone then destroy current pool and create new pool
    // this prevents loot from staying in zone pool after the last player leaves the zone
    if (m_TreasurePool && m_TreasurePool->getPoolType() == TreasurePoolType::Zone && m_zoneEntities->CharListEmpty())
    {
        destroy(m_TreasurePool);
        m_TreasurePool = new CTreasurePool(TreasurePoolType::Zone);
    }

    PChar->loc.zone = nullptr;

    if (PChar->status == xi::Status::Shutdown)
    {
        PChar->loc.destination = m_zoneID;
    }
    else
    {
        PChar->loc.prevzone = m_zoneID;
    }

    charutils::WriteHistory(PChar);
}

auto CZone::GetZoneEntities() -> CZoneEntities*
{
    return m_zoneEntities;
}

auto CZone::CheckTriggerAreas() -> Task<void>
{
    TracyZoneScoped;

    ForEachChar(
        [&](CCharEntity* PChar)
        {
            // TODO: When we start to use octrees or spatial hashing to split up zones,
            //     : use them here to make the search domain smaller.

            // Do not enter trigger areas while loading in. Set in xi.player.onGameIn
            if (PChar->GetLocalVar("ZoningIn") > 0)
            {
                return;
            }

            for (const auto& triggerArea : m_triggerAreaList)
            {
                const auto triggerAreaID = triggerArea->getTriggerAreaID();
                if (triggerArea->isPointInside(PChar->loc.p))
                {
                    if (!PChar->isInTriggerArea(triggerAreaID))
                    {
                        // Add the TriggerArea to the players cache of current TriggerAreas
                        PChar->onTriggerAreaEnter(triggerAreaID);
                        luautils::OnTriggerAreaEnter(PChar, triggerArea);
                    }
                }
                else if (PChar->isInTriggerArea(triggerAreaID))
                {
                    // Remove the TriggerArea from the players cache of current TriggerAreas
                    PChar->onTriggerAreaLeave(triggerAreaID);
                    luautils::OnTriggerAreaLeave(PChar, triggerArea);
                }
            }
        });

    co_return;
}
