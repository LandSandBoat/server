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
#include <common/logging.h>
#include <common/macros.h>
#include <common/scheduler/scheduler.h>
#include <common/timer.h>
#include <common/types/flat_hash_map.h>
#include <common/types/fn.h>
#include <common/types/hash_map.h>

#include "data/enums/continent.h"
#include "data/enums/region.h"
#include "data/enums/zone.h"
#include "data/enums/zone_misc.h"
#include "data/enums/zone_type.h"

#include "battlefield_handler.h"
#include "campaign_handler.h"
#include "map_config.h"
#include "packets/basic.h"
#include "spawn_slot.h"
#include "trigger_area.h"
#include "zone/root.h"
#include "zone/run_id.h"

#include <list>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

inline constexpr uint16 MAX_ZONEID = 300;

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
class CInstance;
class NominateManager;
class SpawnHandler;

using triggerAreaList_t = std::list<std::unique_ptr<ITriggerArea>>;

using EntityList_t = FlatHashMap<uint16, CBaseEntity*>;

using QueryByNameResult_t = std::vector<CBaseEntity*>;

// A live zone: the entities in one place, and everything that happens to them.
class CZone
{
public:
    CZone(Scheduler& scheduler, MapConfig config, ZoneRoot& root, RunId runId = RunId::None);
    virtual ~CZone();

    DISALLOW_COPY_AND_MOVE(CZone);

    // What the zone is
    auto root() const -> ZoneRoot&;
    auto GetID() const -> xi::ZoneId;
    auto getName() const -> const std::string&;
    auto GetTypeMask() const -> xi::ZoneType;
    auto GetRegionID() const -> xi::Region;
    auto GetContinentID() const -> xi::Continent;
    auto GetIP() const -> uint32;
    auto GetTax() const -> uint16;
    auto CanUseMisc(xi::ZoneMisc misc) const -> bool;
    auto GetZoneLine(uint32 zoneLineID) -> ZoneLine*;
    auto navMesh() const -> NavMesh*;
    auto xiMesh() const -> XiMesh*;
    auto roamRegion(const std::string& name) const -> const RoamRegion*;
    auto weather() const -> const WeatherContainer&;

    // Instance
    auto         runId() const -> RunId;
    virtual auto instance() -> CInstance*;                       // this zone as an instance, or nullptr when it is not one
    virtual auto admits(const CCharEntity* PChar) const -> bool; // whether this character may enter
    virtual auto isOver() const -> bool;                         // whether it can be removed

    // Entering and leaving
    virtual void IncreaseZoneCounter(CCharEntity* PChar);                                             // Add a character to the zone
    void         DecreaseZoneCounter(CCharEntity* PChar);                                             // Remove a character from the zone
    void         TransportDepart(uint16 boundary, xi::ZoneId prevZoneId, std::string_view transport); // Collect passengers if ship/boat is departing
    void         DisembarkAll(std::string_view transport);                                            // Put whoever is still riding through this zone ashore

    // Settings a script can change
    auto music() -> xi::data::ZoneMusicData&;
    auto getLevelRestriction() const -> uint8;
    void setLevelRestriction(uint8 level);
    void updateCharLevelRestriction(CCharEntity* PChar); // Removes the character's level restriction. If the zone has a level restriction, it is applied after it is removed.

    auto GetLocalVar(const char* var) -> uint32;
    auto GetLocalVars() -> HashMap<std::string, uint32>&;
    void SetLocalVar(const char* var, uint32 val);
    void ResetLocalVars();

    // Trigger areas
    void InsertTriggerArea(std::unique_ptr<ITriggerArea>&& triggerArea); // Add an active area to the zone
    auto isPointInTriggerArea(uint32 triggerAreaId, float x, float y, float z) const -> bool;

    // Finding entities
    auto GetZoneEntities() const -> CZoneEntities*;
    auto GetEntity(uint16 targid, uint8 filter = -1) -> CBaseEntity*; // Get a pointer to any entity in the zone
    auto GetEntityByID(uint32 id) -> CBaseEntity*;                    // also finds players
    auto GetCharByName(const std::string& name) -> CCharEntity*;
    auto GetCharByID(uint32 id) -> CCharEntity*;
    auto queryEntitiesByName(const std::string& pattern) -> const QueryByNameResult_t&;

    void ForEachChar(FnRef<void(CCharEntity*)> func);
    void ForEachMob(FnRef<void(CMobEntity*)> func);
    void ForEachNpc(FnRef<void(CNpcEntity*)> func);
    void ForEachTrust(FnRef<void(CTrustEntity*)> func);
    void ForEachPet(FnRef<void(CPetEntity*)> func);

    // Adding and moving entities
    void InsertNPC(CBaseEntity* PNpc);
    void InsertMOB(CBaseEntity* PMob);
    void InsertPET(CBaseEntity* PPet);
    void InsertTRUST(CBaseEntity* PTrust);
    void FindPartyForMob(CBaseEntity* PEntity);
    void onEntityMoved(CBaseEntity* PEntity); // Call it after a teleport, setPos or a step, so that the spatial grid is right before the next tick

    // What players see
    void SpawnPCs(CCharEntity* PChar);
    void SpawnMOBs(CCharEntity* PChar);
    void SpawnPETs(CCharEntity* PChar);
    void SpawnNPCs(CCharEntity* PChar);
    void SpawnTRUSTs(CCharEntity* PChar);
    void SpawnConditionalNPCs(CCharEntity* PChar); // Spawn Moogle in Moghouse in zone (if applicable)
    void SpawnTransport(CCharEntity* PChar);       // Spawn ships/boats in the zone
    void WideScan(CCharEntity* PChar, uint16 radius);
    void PushPacket(CBaseEntity*, GLOBAL_MESSAGE_TYPE, const std::unique_ptr<CBasicPacket>&);
    void UpdateEntityPacket(CBaseEntity* PEntity, ENTITYUPDATE type, uint8 updatemask, bool alwaysInclude = false);

    // Handlers
    auto spawnHandler() const -> SpawnHandler&;
    auto nominateManager() const -> NominateManager&;
    auto campaignHandler() const -> CCampaignHandler*;
    auto battlefieldHandler() const -> CBattlefieldHandler*;

    // Ticks
    virtual auto ZoneServer(timer::time_point tick) -> Task<void>;
    void         CheckTriggerAreas();
    void         SavePlayTime();

private:
    virtual void onEnter(CCharEntity* PChar); // Takes pathos and temporary items, which only last inside instances

    void CharZoneIn(CCharEntity* PChar);
    void CharZoneOut(CCharEntity* PChar);

    Scheduler& scheduler_;
    MapConfig  config_;

    ZoneRoot& root_; // owns this zone
    RunId     runId_;

    triggerAreaList_t m_triggerAreaList;

    HashMap<std::string, uint32> localVars_;

    xi::data::ZoneMusicData music_;
    uint8                   m_levelRestriction;

    HashMap<std::string, QueryByNameResult_t> m_queryByNameResults;

    std::unique_ptr<SpawnHandler>        m_spawnHandler;       // Handles mob respawns
    std::unique_ptr<NominateManager>     nominateManager_;     // Active /nominate proposals in this zone
    std::unique_ptr<CCampaignHandler>    m_CampaignHandler;    // WOTG campaign information for this zone
    std::unique_ptr<CBattlefieldHandler> m_BattlefieldHandler; // BCNM Instances in this zone
    std::unique_ptr<CZoneEntities>       m_zoneEntities;
    std::unique_ptr<CTreasurePool>       m_TreasurePool;
};
