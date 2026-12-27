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
#include <common/logging.h>
#include <common/mmo.h>
#include <common/scheduler/scheduler.h>
#include <common/timer.h>
#include <common/types/maybe.h>
#include <common/vana_time.h>

#include <common/types/flat_hash_map.h>
#include <common/types/fn.h>

#include "battlefield_handler.h"
#include "campaign_handler.h"
#include "map_config.h"
#include "packets/basic.h"
#include "spawn_slot.h"
#include "trigger_area.h"
#include "zone/root.h"

#include <map/weather/container.h>

#include <common/types/hash_map.h>
#include <list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

//
// Forward Declarations
//

#include "data/enums/continent.h"
#include "data/enums/nation.h"
#include "data/enums/region.h"
#include "data/enums/weather.h"
#include "data/enums/weather_pool.h"
#include "data/enums/zone.h"
#include "data/enums/zone_misc.h"
#include "data/enums/zone_type.h"
class SpawnHandler;

#define MAX_ZONEID 300

inline constexpr auto ZONE_NO_DESTINATION = static_cast<xi::ZoneId>(0xFFFF);

enum GLOBAL_MESSAGE_TYPE : uint8
{
    CHAR_INRANGE,
    CHAR_INRANGE_SELF,
    CHAR_INSHOUT,
    CHAR_INZONE
};

DECLARE_FORMAT_AS_UNDERLYING(GLOBAL_MESSAGE_TYPE);

enum class TELEPORT_TYPE : uint8
{
    OUTPOST_SANDY   = 0,
    OUTPOST_BASTOK  = 1,
    OUTPOST_WINDY   = 2,
    RUNIC_PORTAL    = 3,
    PAST_MAW        = 4,
    ABYSSEA_CONFLUX = 5,
    CAMPAIGN_SANDY  = 6,
    CAMPAIGN_BASTOK = 7,
    CAMPAIGN_WINDY  = 8,
    HOMEPOINT       = 9,
    SURVIVAL        = 10,
    WAYPOINT        = 11,
    ESCHAN_PORTAL   = 12,
};
DECLARE_FORMAT_AS_UNDERLYING(TELEPORT_TYPE);

class CBasicPacket;
class CBaseEntity;
class CCharEntity;
class CMobEntity;
class CNpcEntity;
class CPetEntity;
class CBattleEntity;
class CTrustEntity;
class CTreasurePool;
class CZoneEntities;
class NominateManager;

using triggerAreaList_t = std::list<std::unique_ptr<ITriggerArea>>;

using EntityList_t = FlatHashMap<uint16, CBaseEntity*>;

using QueryByNameResult_t = std::vector<CBaseEntity*>;

class CZone
{
public:
    CZone(Scheduler& scheduler, MapConfig config, xi::ZoneId ZoneID, const std::optional<xi::data::ZoneSettings>& settings);
    virtual ~CZone();

    DISALLOW_COPY_AND_MOVE(CZone);

    auto root() -> ZoneRoot&;

    auto GetID() const -> xi::ZoneId;
    auto GetTypeMask() const -> xi::ZoneType;
    auto GetRegionID() const -> xi::Region;
    auto GetContinentID() const -> xi::Continent;
    auto getLevelRestriction() const -> uint8;
    auto GetIP() const -> uint32;
    auto GetPort() const -> uint16;
    auto GetTax() const -> uint16;

    auto weather() -> WeatherContainer&;
    auto weather() const -> const WeatherContainer&;
    auto weatherPool() const -> xi::WeatherPool;

    auto getName() const -> const std::string&;
    auto GetZoneLine(uint32 zoneLineID) -> zoneLine_t*;

    auto GetSoloBattleMusic() const -> uint16;
    auto GetPartyBattleMusic() const -> uint16;
    auto GetBackgroundMusicDay() const -> uint16;
    auto GetBackgroundMusicNight() const -> uint16;

    void SetSoloBattleMusic(uint16 music);
    void SetPartyBattleMusic(uint16 music);
    void SetBackgroundMusicDay(uint16 music);
    void SetBackgroundMusicNight(uint16 music);

    auto queryEntitiesByName(const std::string& pattern) -> const QueryByNameResult_t&;

    auto GetLocalVar(const char* var) -> uint32;
    auto GetLocalVars() -> HashMap<std::string, uint32>&;
    void SetLocalVar(const char* var, uint32 val);
    void ResetLocalVars();

    virtual auto GetCharByName(const std::string& name) -> CCharEntity*;
    virtual auto GetCharByID(uint32 id) -> CCharEntity*;

    // Gets an entity - ignores instances (use CBaseEntity->GetEntity if possible)
    virtual auto GetEntity(uint16 targid, uint8 filter = -1) -> CBaseEntity*; // Get a pointer to any entity in the zone

    auto CanUseMisc(xi::ZoneMisc misc) const -> bool;
    void SetWeather(xi::Weather weather);
    void StartWeather(const xi::weather::WeatherSchedule& schedule);

    virtual void SpawnPCs(CCharEntity* PChar);
    virtual void SpawnMOBs(CCharEntity* PChar);
    virtual void SpawnPETs(CCharEntity* PChar);
    virtual void SpawnNPCs(CCharEntity* PChar);
    virtual void SpawnTRUSTs(CCharEntity* PChar);
    virtual void SpawnConditionalNPCs(CCharEntity* PChar); // Spawn Moogle in Moghouse in zone (if applicable)
    virtual void SpawnTransport(CCharEntity* PChar);       // Spawn ships/boats in the zone
    void         SavePlayTime();

    virtual void WideScan(CCharEntity* PChar, uint16 radius);

    virtual void DecreaseZoneCounter(CCharEntity* PChar); // Remove a character from the zone
    virtual void IncreaseZoneCounter(CCharEntity* PChar); // Add a character to the zone

    virtual void InsertNPC(CBaseEntity* PNpc);
    virtual void InsertMOB(CBaseEntity* PMob);
    virtual void InsertPET(CBaseEntity* PPet);
    virtual void InsertTRUST(CBaseEntity* PTrust);

    virtual void FindPartyForMob(CBaseEntity* PEntity);

    // Keep the underlying spatial grid current when an entity moves outside the per-tick resync
    // (teleport, setPos, a movement step, etc.).
    virtual void onEntityMoved(CBaseEntity* PEntity);

    virtual void TransportDepart(uint16 boundary, xi::ZoneId prevZoneId, std::string_view transport); // Collect passengers if ship/boat is departing
    virtual void DisembarkAll(std::string_view transport);                                            // Put whoever is still riding through this zone ashore

    virtual void updateCharLevelRestriction(CCharEntity* PChar); // Removes the character's level restriction. If the zone has a level restriction, it is applied after it is removed.

    void InsertTriggerArea(std::unique_ptr<ITriggerArea>&& triggerArea); // Add an active area to the zone
    auto isPointInTriggerArea(uint32 triggerAreaId, float x, float y, float z) const -> bool;

    virtual void TOTDChange(vanadiel_time::TOTD TOTD);
    virtual void PushPacket(CBaseEntity*, GLOBAL_MESSAGE_TYPE, const std::unique_ptr<CBasicPacket>&);

    virtual void UpdateEntityPacket(CBaseEntity* PEntity, ENTITYUPDATE type, uint8 updatemask, bool alwaysInclude = false);

    auto GetZoneEntities() -> CZoneEntities*;

    void createZoneTimers();

    virtual auto ZoneServer(timer::time_point tick) -> Task<void>;
    virtual auto CheckTriggerAreas() -> Task<void>;

    virtual void ForEachChar(FnRef<void(CCharEntity*)> func);
    virtual void ForEachCharInstance(CBaseEntity* PEntity, FnRef<void(CCharEntity*)> func);
    virtual void ForEachMob(FnRef<void(CMobEntity*)> func);
    virtual void ForEachMobInstance(CBaseEntity* PEntity, FnRef<void(CMobEntity*)> func);
    virtual void ForEachNpc(FnRef<void(CNpcEntity*)> func);
    virtual void ForEachNpcInstance(CBaseEntity* PEntity, FnRef<void(CNpcEntity*)> func);
    virtual void ForEachTrust(FnRef<void(CTrustEntity*)> func);
    virtual void ForEachTrustInstance(CBaseEntity* PEntity, FnRef<void(CTrustEntity*)> func);
    virtual void ForEachPet(FnRef<void(CPetEntity*)> func);
    virtual void ForEachPetInstance(CBaseEntity* PEntity, FnRef<void(CPetEntity*)> func);

    auto spawnHandler() const -> SpawnHandler&;
    auto nominateManager() const -> NominateManager&;
    auto campaignHandler() const -> CCampaignHandler*;
    auto battlefieldHandler() const -> CBattlefieldHandler*;

    auto navMesh() const -> NavMesh*;
    auto xiMesh() const -> XiMesh*;

    auto roamRegion(const std::string& name) const -> const RoamRegion*;

protected:
    void CharZoneIn(CCharEntity* PChar);
    void CharZoneOut(CCharEntity* PChar);

    Scheduler& scheduler_;
    MapConfig  config_;

    ZoneRoot root_;

    Maybe<Scheduler::Token> zoneTimerToken_;
    Maybe<Scheduler::Token> zoneTimerTriggerAreasToken_;
    Maybe<Scheduler::Token> spawnHandlerTimerToken_;

    triggerAreaList_t m_triggerAreaList;

    HashMap<std::string, uint32> localVars_;

private:
    void applyWeather(const xi::weather::WeatherChange& change);
    auto followWeather(const xi::weather::WeatherSchedule& schedule) -> Task<void>;

    WeatherContainer weather_;

    CZoneEntities* m_zoneEntities;

    zoneMusic_t m_zoneMusic;

    CTreasurePool* m_TreasurePool{};

    HashMap<std::string, QueryByNameResult_t> m_queryByNameResults;

    CBattlefieldHandler*             m_BattlefieldHandler{}; // BCNM Instances in this zone
    CCampaignHandler*                m_CampaignHandler;      // WOTG campaign information for this zone
    std::unique_ptr<SpawnHandler>    m_spawnHandler;         // Handles mob respawns
    std::unique_ptr<NominateManager> nominateManager_;       // Active /nominate proposals in this zone

    timer::time_point m_LoadedAt; // The time the zone was loaded
};
