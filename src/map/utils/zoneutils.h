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

#include <common/cbasetypes.h>
#include <common/ipp.h>
#include <common/vana_time.h>

#include <queue>

#include "zone/zone.h"

class CBaseEntity;
class CCharEntity;
class CInstance;
class CNpcEntity;
struct InstanceRecord;

namespace zoneutils
{
namespace detail
{

struct LazyLoadState
{
    bool                   enabled{ false };
    bool                   asyncMode{ false };
    std::set<xi::ZoneId>   managedZones{};
    std::queue<xi::ZoneId> loadQueue{};
};

} // namespace detail

auto LoadZones(Scheduler& scheduler, MapConfig config, const std::vector<xi::ZoneId>& zoneIds) -> Task<void>;
auto LoadZoneList(Scheduler& scheduler, MapConfig config) -> Task<void>;
auto Initialize(Scheduler& scheduler, MapConfig config) -> Task<void>;
auto ProcessLoadQueue(Scheduler& scheduler, MapConfig config) -> Task<void>;

auto IsLazyLoadingEnabled() -> bool;

void EnsureZoneLoaded(Scheduler& scheduler, MapConfig config, xi::ZoneId zoneId);

// TODO:
// This shouldn't have side effects, it should be const and the caller should be responsible
// for requesting the zone is loaded if it isn't ready.
auto IsZoneReady(Scheduler& scheduler, MapConfig config, xi::ZoneId zoneId) -> Task<bool>;

void InsertInstanceEntities(CInstance* PInstance, const InstanceRecord& record);

auto GetManagedZones() -> std::vector<std::pair<xi::ZoneId, std::string>>;
void FreeZoneList();
void InitializeWeather();
void TOTDChange(vanadiel_time::TOTD TOTD);
void SavePlayTime();

auto GetCurrentRegion(xi::ZoneId zoneId) -> xi::Region;
auto GetCurrentContinent(xi::ZoneId zoneId) -> xi::Continent;

auto GetWeatherElement(xi::Weather weather) -> int;

auto GetZoneRoot(xi::ZoneId zoneId) -> ZoneRoot*;                        // owns the live zones and what they share
auto GetZone(xi::ZoneId zoneId) -> CZone*;                               // the live zone. nullptr for an instanced zone: ask an entity in it for its zone
auto ActIndexOf(uint32 id) -> uint16;                                    // the targid in the id of an entity. The id of a player has none
auto GetEntity(uint32 id, uint8 filter = -1) -> CBaseEntity*;            // finds no players and nothing in an instance, see CZone::GetEntityByID
auto GetNpcByName(CZone* PZone, const std::string& name) -> CNpcEntity*; // the zone's first NPC with that script name, or nullptr
auto GetCharByName(const std::string& name) -> CCharEntity*;
auto GetCharFromWorld(uint32 charId, uint16 targId) -> CCharEntity*; // returns pointer to character by id and target id
auto GetChar(uint32 charId) -> CCharEntity*;                         // returns pointer to character by id
auto GetZonesAssignedToThisProcess(IPP mapIPP) -> std::vector<xi::ZoneId>;
auto IsZoneAssignedToThisProcess(IPP mapIPP, xi::ZoneId zoneId) -> bool;
void ForEachZoneRoot(FnRef<void(ZoneRoot*)> func);
void ForEachZone(FnRef<void(CZone*)> func); // every live zone, instances too
void ForEachZone(const std::vector<xi::ZoneId>& zoneIds, FnRef<void(CZone*)> func);
auto GetZoneIPP(xi::ZoneId zoneId) -> uint64;                      // returns IPP for zone ID
auto CanZoneUseMisc(xi::ZoneId zoneId, xi::ZoneMisc misc) -> bool; // DB-backed misc check; works for zones on other processes
auto IsZoneAtPlayerCap(xi::ZoneId zoneId, bool isGM) -> bool;      // returns true if the zone is at capacity and the entry should be denied
auto IsResidentialArea(const CCharEntity* PChar) -> bool;          // returns whether or not the area is a residential zone
auto IsAlwaysOutOfNationControl(xi::Region region) -> bool;        // returns true if a region should never trigger "in areas outside own nation's control" latent effect; false otherwise.

void AfterZoneIn(CBaseEntity* PEntity); // triggers after a player has finished zoning in

}; // namespace zoneutils
