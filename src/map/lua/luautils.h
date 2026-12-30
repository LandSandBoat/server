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

//
// GOTCHA: Never index a Lua table (sol) with a std::string_view key, e.g. lua["xi"][view] or
// table[view].
// sol's lazy table_proxy stores the key by value (sol::detail::proxy_key_t). A std::string
// is stored as an owning copy, but a std::string_view is stored as a non-owning view, so the
// deferred lookup reads a key that is no longer valid. (sol DOES encode a string_view as a proper
// Lua string when it is actually pushed, the problem is the proxy key storage, not the encoding.)
//
// Always pass function/key names as const std::string& (or const char*), never std::string_view.
//

#include <common/cbasetypes.h>
#include <common/types/flag.h>
#include <common/types/maybe.h>

#include "data/enums/content.h"
#include "data/enums/emote.h"
#include "data/enums/item_flag.h"
#include "data/enums/mob_skill.h"
#include "data/enums/nation.h"
#include "data/enums/region.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <vector>

#include "common/lua.h"

// Sol compilation definitions are in the base CMakeLists file
// SOL_ALL_SAFETIES_ON = 1
// SOL_NO_CHECK_NUMBER_PRECISION = 1
#include "sol/sol.hpp"
#include "sol_bindings.h"

#include "common/xi.h"

#include "spell.h"

#include "data/datasets/zones/mobs/dataset.h"
#include "data/datasets/zones/npcs/dataset.h"

class IPP;

namespace xi
{

enum class Spell : uint16_t;
enum class Weather : uint16_t;

} // namespace xi

enum class SendToDBoxReturnCode : uint8
{
    SUCCESS                       = 0,
    SUCCESS_LIMITED_TO_STACK_SIZE = 1,
    PLAYER_NOT_FOUND              = 2,
    ITEM_NOT_FOUND                = 3,
    QUERY_ERROR                   = 4
};

class CAbility;
class CSpell;
class CBaseEntity;
class CBattleEntity;
class CAutomatonEntity;
class CPetEntity;
class CCharEntity;
class CBattlefield;
class CItem;
class CInstance;
class CMobSkill;
class CPetSkill;
class ITriggerArea;
class CStatusEffect;
class CTradeContainer;
class CItemPuppet;
class CItemWeapon;
class CItemEquipment;
class CItemFurnishing;
class CInstance;
class CWeaponSkill;
class CZone;
class CZoneInstance;

class CLuaAbility;
class CLuaAction;
class CLuaBaseEntity;
class CLuaBattlefield;
class CLuaInstance;
class CLuaItem;
class CLuaMobSkill;
class CLuaPetSkill;
class CLuaTriggerArea;
class CLuaSpell;
class CLuaStatusEffect;
class CLuaTradeContainer;
class CLuaZone;

class ConflictInstance;
class ConflictEntry;

namespace conflict
{

class Timeline;

}

struct action_t;
struct action_target_t;
struct action_result_t;

namespace monstrosity
{

struct MonstrosityData_t;

} // namespace monstrosity

enum ConquestUpdate : uint8;

namespace luautils
{

struct WorldPassReply
{
    uint8       type{ 0 };
    int32       leftNum{ 0 };
    int32       leftHours{ 0 };
    int32       price{ 0 };
    std::string code;
};

namespace detail
{

// TODO:
// Instead of always taking a string of the form "xi.server.onTimeServerTick"
// and splitting it into parts, then using those parts to walk up the Lua
// global table, we can build a map of that string to the underlying sol::reference.
//
// This however comes with the cost of maintaining this map, and those sol::references
// keep the underlying objects alive, so we need to be careful about what we cache.

// auto findCachedObject(const std::string& objName) -> sol::reference;
// void cacheObject(const std::string& objName, sol::reference obj);
auto findGlobalLuaFunction(const std::string& funcName) -> sol::function;

// Whether a data lookup should create the entity's table, or report its absence.
using CreateEntityData = xi::Flag<struct CreateEntityDataTag>;

// The entity's data table itself. Kept in detail deliberately: handing a sol::table to general
// callers leaks Lua impl details.
auto getEntityDataTable(CBaseEntity* PEntity, CreateEntityData create) -> sol::table;

// Walk `table` along the given keys and convert the value at the end to T. Also in detail: the
// intermediate levels are sol::tables and must not escape.
template <typename T, typename Key, typename... Rest>
auto readEntityDataPath(const sol::table& table, const Key& key, const Rest&... rest) -> Maybe<T>;

} // namespace detail

//
// Lua lifetime
//

void init(IPP mapIPP, bool isRunningInCI);
void garbageCollectStep();
void garbageCollectFull();
void cleanup();

// Find and call a global function in Lua from C++.
//
// If the function is not found or an error occurs, an error message is printed to the console.
//
// Examples:
//
// ```cpp
// luautils::callGlobal<void>("xi.server.onTimeServerTick");
// luautils::callGlobal<void>("xi.player.onPlayerDeath", PChar);
// auto value = callGlobal<uint32>("xi.server.functionThatReturnsANumber");
// ```
//
// NOTE: This is slower (but safet) than looking up something manually like this:
//     : lua["xi"]["server"]["onTimeServerTick"]();
template <typename T, typename... Targs>
auto callGlobal(const std::string& funcName, Targs&&... args);

void TryReloadFilewatchList();

auto GetContainerFilenamesList() -> std::vector<std::string>;

//
// Lua script loading: read a file from disk into the Lua state, and look up the object it
// returned. Loading happens once per (re)load; the lookup walks the live Lua state.
//

auto GetZoneScriptPath(std::string_view zoneName) -> std::string;

void LoadLuaObjectFromFile(const std::string& filename, bool overwriteCurrentEntry = false);
auto GetLuaObjectFromFilename(const std::string& filename) -> sol::table;

//
// Cache: memoize resolved Lua functions (keyed by entity/spell/effect/file + function name) so we
// don't walk the Lua state on every call. The intermediate tables are never cached -- only the
// resolved functions. See LuaCache.
//

auto getEntityCachedFunction(CBaseEntity* PEntity, const std::string& funcName) -> sol::function;
auto getCachedFileFunction(const std::string& filename, const std::string& funcName) -> sol::function;

//
// Freeform per-entity Lua data
//

template <typename T, typename... Keys>
auto getEntityData(CBaseEntity* PEntity, const Keys&... keys) -> Maybe<T>;
void resetEntityData(CBaseEntity* PEntity);

void OnEntityLoad(CBaseEntity* PEntity);

void LoadExpDifficultyCurves(const sol::table& expToDifficultyTable, uint8 incrediblyEasyPreyLevel, uint16 incrediblyEasyPreyMinExp);

// Base experience values, indexed by [levelDifference + 44][(charLevel - 1) / 5] for level differences -44 to +15.
using ExperiencePointsTable = std::array<std::array<uint16, 20>, 60>;

struct CalcExpInput
{
    uint32 baseExp            = 0;
    uint8  mobDifficulty      = 0;
    uint8  memberLevel        = 0;
    uint8  highestMemberLevel = 0;
    uint8  partySize          = 0;
    uint32 memberTNL          = 0;
    uint32 highestMemberTNL   = 0;
    uint8  regionId           = 0;
    uint16 chainNumber        = 0;
    bool   chainActive        = false;
};

struct CalcExpResult
{
    uint32 exp         = 0;
    bool   wasChained  = false;
    uint16 chainWindow = 0;
};

auto SetupExperiencePoints() -> Maybe<ExperiencePointsTable>; // Validate functions and set up the base experience points table.
auto CalculateExperiencePoints(CCharEntity* PMember, CMobEntity* PMob, const CalcExpInput& input) -> Maybe<CalcExpResult>;

void PopulateIDLookupsByFilename(Maybe<std::string> maybeFilename = std::nullopt);

// Records the zone loader already parsed, so the id lookups do not read the files a second time.
// An optional record set is either there or it is not; the lookups only want the pointer.
template <class T>
auto pointerTo(const std::optional<T>& value) -> const T*
{
    if (!value)
    {
        return nullptr;
    }

    return &*value;
}

struct ZoneEntityRecords
{
    ZoneEntityRecords() = default;

    ZoneEntityRecords(const std::optional<xi::data::Npcs>& npcs, const std::optional<xi::data::Mobs>& mobs)
    : Npcs(pointerTo(npcs))
    , Mobs(pointerTo(mobs))
    {
    }

    const xi::data::Npcs* Npcs{};
    const xi::data::Mobs* Mobs{};
};

void PopulateIDLookupsByZone(Maybe<xi::ZoneId> maybeZoneId = std::nullopt, const ZoneEntityRecords& preloaded = {});

void SendEntityVisualPacket(uint32 npcId, const char* command);
void InitInteractionGlobal();
auto GetZone(xi::ZoneId zoneId) -> CZone*;
auto GetItemByID(uint32 itemId) -> const CItem*;
auto GetItemFlagsByID(uint32 itemId) -> xi::ItemFlag;
auto GetItemLevelRequirementsByID(uint32 itemId) -> uint8;
auto GetNPCByID(uint32 npcid, const sol::object& instanceObj) -> CBaseEntity*;
auto GetMobByID(uint32 mobid, const sol::object& instanceObj) -> CBaseEntity*;
auto GetEntityByID(uint32 mobid, const sol::object& instanceObj, const sol::object& arg3) -> CBaseEntity*;

void WeekUpdateConquest(uint8 updateType);
auto GetRegionOwner(xi::Region region) -> xi::Nation;
auto GetRegionInfluence(xi::Region region) -> uint8; // Return influence graphics
auto GetNationRank(xi::Nation nation) -> uint8;
auto GetConquestBalance() -> uint8;
auto IsConquestAlliance() -> bool;
void SetRegionalConquestOverseers(uint8 regionID); // Update NPC Conquest Guard
void SendLuaFuncStringToZone(xi::ZoneId requestingZoneId, xi::ZoneId executorZoneId, const std::string& str);

void UpdateSanrakusMobs(); // Update sanraku's (ZNM) subject of interest and recommended fauna
void ZNMPopPriceDecay();   // Price of ZNM pop items decay over time

auto GetReadOnlyItem(uint32 id) -> const CItem*; // Returns a read only lookup item object of the specified ID
auto GetAbility(uint16 id) -> CAbility*;
auto GetSpell(xi::Spell id) -> CSpell*;

auto SpawnMob(uint32 mobid, const sol::object& arg2, const sol::object& arg3) -> CBaseEntity*; // Spawn Mob By Mob Id - NMs, BCNM...
void DespawnMob(uint32 mobid, const sol::object& arg2);                                        // Despawn (Fade Out) Mob By Id
auto GetPlayerByName(const std::string& name) -> CBaseEntity*;
auto GetPlayerByID(uint32 pid) -> CBaseEntity*;
auto PlayerHasValidSession(uint32 playerId) -> bool;
void SendToJailOffline(uint32 playerId, int8 cellId, float posX, float posY, float posZ, uint8 rot);
void DrawIn(CLuaBaseEntity* PLuaBaseEntity, const sol::table& table, float offset, float degrees);

auto GetSystemTime() -> uint32;
auto JstMidnight() -> uint32;

auto LoadLinkshellConciergeSlots(uint16 zoneId) -> sol::table;
void SetLinkshellConciergeSlot(uint16 zoneId, uint8 slotIndex, const sol::table& data);
void DeleteLinkshellConciergeSlot(uint16 zoneId, uint8 slotIndex);
void DecrementLinkshellConciergeMembersGoal(uint16 zoneId, uint32 linkshellid);
auto LoadChocoboRaceResult(uint32 raceNo) -> sol::object;
void SaveChocoboRaceResult(const sol::table& data);
auto GetChocoboRaceQuills(uint32 raceNo) -> sol::table;
void AddChocoboRaceQuills(uint32 raceNo, uint8 pair, uint32 quills);

auto JstDayOfTheYear() -> uint32;
auto JstDayOfTheMonth() -> uint32;
auto JstDayOfTheWeek() -> uint32;
auto JstYear() -> int32;
auto JstMonth() -> uint32;
auto JstHour() -> uint32;

auto NextGameTime(uint32 intervalSeconds) -> uint32;
auto NextJstWeek() -> uint32;

auto VanadielTime() -> uint32;
auto VanadielTOTD() -> uint8;
auto VanadielHour() -> uint32;
auto VanadielMinute() -> uint32;
auto VanadielDayOfTheYear() -> uint32;  // Gets Integer Value for Day of the Year (Jan 01 = Day 1)
auto VanadielDayOfTheMonth() -> uint32; // Gets day of the month (Feb 6 = Day 6)
auto VanadielDayOfTheWeek() -> uint32;  // Gets day of the week (Fire Earth Water Wind Ice Lightning Light Dark)
auto VanadielYear() -> uint32;
auto VanadielMonth() -> uint32;
auto VanadielUniqueDay() -> uint32; // Gets the unique day number. (Vanadiel year * 360 + VanadielDayOfTheYear)
auto VanadielDayElement() -> uint8; // Gets element of the day (1: Fire  2: Ice  3: Wind  4: Earth  5: Lightning  6: Water  7: Light  8: Dark)
auto VanadielMoonPhase() -> uint32;
auto VanadielMoonDirection() -> uint8;
auto VanadielRSERace() -> uint8;
auto VanadielRSELocation() -> uint8;
void SetTimeOffset(int32 offset); // Manipulate earth time forward or backward by offset seconds. Affects Vana'Diel time.
void StartElevator(xi::Elevator elevatorID);
auto GetElevatorState(xi::Elevator elevatorID) -> int16; // Reaches Lua as xi.elevatorState, or -1 when there is no such elevator.

auto GetVoyageDeparture(xi::ZoneId zoneId) -> Maybe<uint32>; // When the leg under way left port. 0 between legs, nil if no leg crosses the zone.

auto GetServerVariable(const std::string& name) -> int32;
void SetServerVariable(const std::string& name, int32 value, const sol::object& expiry);
auto GetVolatileServerVariable(const std::string& varName) -> int32;
void SetVolatileServerVariable(const std::string& varName, int32 value, const sol::object& expiry);
auto GetActiveWorldPass(uint32 inviterId) -> sol::object;                                           // Unexpired Gold World Pass bought by the character
auto IssueWorldPass(uint32 inviterId, uint32 expiry) -> uint32;                                     // Issues a Gold World Pass and returns its code, 0 on failure
auto GetWorldPassInvite(uint32 inviterId, uint32 inviteeId) -> sol::object;                         // The invite linking two characters, if any
void SetWorldPassClaims(uint32 inviteeId, uint8 inviteeClaims, uint8 inviterClaims);                // Anniversary items received by both sides of an invite
auto CountWorldPassInvites(uint32 inviterId) -> uint32;                                             // Invitees the character already received items with
auto GetCharVar(uint32 charId, const std::string& varName) -> int32;                                // Get player var directly from SQL DB
void SetCharVar(uint32 charId, const std::string& varName, int32 value, const sol::object& expiry); // Set player var in SQL DB using charId
void ClearCharVarFromAll(const std::string& varName);                                               // Deletes a specific player variable from all players
void Terminate();                                                                                   // Logs off all characters and terminates the server

auto GetTextIDVariable(xi::ZoneId ZoneID, const char* variable) -> int32; // Load the value of the TextID variable of the specified zone
auto IsContentEnabled(const std::string& content) -> bool;
auto IsContentEnabled(xi::Content content) -> bool;

void OnGameDay(CZone* PZone);
void OnGameHour(CZone* PZone);
void OnZoneWeatherChange(xi::ZoneId zoneId, xi::Weather weather);
void OnTOTDChange(xi::ZoneId ZoneID, uint8 TOTD);

void OnGameIn(CCharEntity* PChar, bool zoning);
void OnZoneIn(CCharEntity* PChar);
void OnZoneOut(CCharEntity* PChar);
void AfterZoneIn(CBaseEntity* PChar);
void OnZoneInitialize(xi::ZoneId ZoneID);
void OnZoneTick(CZone* PZone);

// Conflict (Ballista) calls into the xi.conflict script table.
using ShortGateBreach = xi::Flag<struct ShortGateBreachTag>;
using HadGateBreach   = xi::Flag<struct HadGateBreachTag>;

void ConflictSetup(ConflictInstance* instance);
void ConflictCleanup(ConflictInstance* instance);
void ConflictUpdateRookState(ConflictInstance* instance);
auto ConflictGetRookIds(ConflictInstance* instance) -> std::vector<uint32>;
auto ConflictDistributeInitialItems(CCharEntity* PChar) -> bool;
void ConflictGameHint(CCharEntity* PChar);
void ConflictReturnToCamp(CCharEntity* PChar);
void OnConflictGateBreach(ConflictEntry* entry, conflict::Timeline* timeline, ShortGateBreach shortGateBreach, HadGateBreach alreadyHad);
void OnConflictQuarry(CCharEntity* PChar);

void OnTriggerAreaEnter(CCharEntity* PChar, const std::unique_ptr<ITriggerArea>& PTriggerArea); // when player enters a trigger area in a zone
void OnTriggerAreaLeave(CCharEntity* PChar, const std::unique_ptr<ITriggerArea>& PTriggerArea); // when player leaves a trigger area in a zone

void OnTransportEvent(CCharEntity* PChar, xi::ZoneId prevZoneId, std::string_view transport);
void OnTransportVoyageEnd(CZone* PZone);
void OnTimeTrigger(CNpcEntity* PNpc, uint8 triggerID);
void OnConquestUpdate(CZone* PZone, ConquestUpdate type, uint8 influence, uint8 owner, uint8 ranking, bool isConquestAlliance); // conquest update (hourly or tally)

void OnServerStart();
void OnJSTMidnight();
void OnTimeServerTick();

auto OnTrigger(CCharEntity* PChar, CBaseEntity* PNpc) -> int32;
auto OnEventUpdate(CCharEntity* PChar, uint16 eventID, uint32 result) -> int32;   // triggered when game triggers event update during cutscene
auto OnEventUpdate(CCharEntity* PChar, const std::string& updateString) -> int32; // triggered when game triggers event update during cutscene
auto OnEventFinish(CCharEntity* PChar, uint16 eventID, uint32 result) -> int32;
void OnTrade(CCharEntity* PChar, CBaseEntity* PNpc);

void OnNpcSpawn(CBaseEntity* PNpc); // triggers when a patrol npc spawns

void OnEffectGain(CBattleEntity* PEntity, CStatusEffect* StatusEffect);
void OnEffectTick(CBattleEntity* PEntity, CStatusEffect* StatusEffect);
void OnEffectLose(CBattleEntity* PEntity, CStatusEffect* StatusEffect);

void OnAttachmentEquip(CBattleEntity* PEntity, const CItemPuppet* attachment);
void OnAttachmentUnequip(CBattleEntity* PEntity, const CItemPuppet* attachment);
void OnManeuverGain(CBattleEntity* PEntity, const CItemPuppet* attachment, uint8 maneuvers);
void OnManeuverLose(CBattleEntity* PEntity, const CItemPuppet* attachment, uint8 maneuvers);
void OnUpdateAttachment(CBattleEntity* PEntity, const CItemPuppet* attachment, uint8 maneuvers);

auto OnItemUse(CBaseEntity* PUser, CBaseEntity* PTarget, CItem* PItem, action_t& action) -> int32;
auto OnItemCheck(CBaseEntity* PTarget, CItem* PItem, CBaseEntity* PCaster = nullptr) -> std::tuple<int32, int32, int32>;
void OnItemDrop(CBaseEntity* PUser, CItem* PItem, IsRecycleBin recycleBin = IsRecycleBin::No);
void OnItemEquip(CBaseEntity* PUser, CItem* PItem);
void OnItemUnequip(CBaseEntity* PUser, CItem* PItem);
void CheckForGearSet(CBaseEntity* PTarget);

auto OnMagicCastingCheck(CBaseEntity* PChar, CBaseEntity* PTarget, CSpell* PSpell) -> int32;
auto OnSpellCast(CBattleEntity* PCaster, CBattleEntity* PTarget, CSpell* PSpell, action_t* action) -> int32;
void OnSpellPrecast(CBattleEntity* PCaster, CSpell* PSpell);
void OnSpellCastStart(CBattleEntity* PCaster, CBattleEntity* PTarget, CSpell* PSpell);
void OnSpellInterrupted(CBattleEntity* PCaster, CSpell* PSpell);
auto OnMobSpellChoose(CBattleEntity* PCaster, CBattleEntity* PTarget, Maybe<xi::Spell> startingSpellId) -> std::tuple<Maybe<xi::Spell>, Maybe<CBattleEntity*>>;
void OnMagicHit(CBattleEntity* PCaster, CBattleEntity* PTarget, CSpell* PSpell);
void OnWeaponskillHit(CBattleEntity* PMob, CBaseEntity* PAttacker, uint16 PWeaponskill);
auto OnTrustSpellCastCheckBattlefieldTrusts(CBattleEntity* PCaster) -> bool; // Triggered if spell is a trust spell during onCast to determine to interrupt spell or not

void OnMobInitialize(CBaseEntity* PMob);
void ApplyMixins(CBaseEntity* PMob);
void ApplyZoneMixins(CBaseEntity* PMob);
auto OnMobSpawnCheck(CBaseEntity* PMob) -> int32;
void OnMobSpawn(CBaseEntity* PMob);
void OnMobRoamAction(CBaseEntity* PMob); // triggers when event mob is ready for a custom roam action
void OnMobRoam(CBaseEntity* PMob);
void OnMobEngage(CBaseEntity* PMob, CBaseEntity* PTarget);
void OnMobDisengage(CBaseEntity* PMob);
void OnMobFollow(CBaseEntity* PMob, CBaseEntity* PTarget);
void OnMobUnfollow(CBaseEntity* PMob, CBaseEntity* PTarget);
void OnMobFight(CBaseEntity* PMob, CBaseEntity* PTarget);
void OnCriticalHit(CBattleEntity* PMob, CBattleEntity* PAttacker);
void OnMobDeath(CBaseEntity* PMob, CBaseEntity* PKiller);
void OnMobDespawn(CBaseEntity* PMob);

void OnPlayerAbilityUse(CBaseEntity* PMob, CBaseEntity* PPlayer, CAbility* PAbility); // when a player uses an ability and mob is in notoriety container

void OnPetLevelRestriction(CBaseEntity* PMob);

void OnPath(CBaseEntity* PEntity);
void OnPathPoint(CBaseEntity* PEntity);
void OnPathComplete(CBaseEntity* PEntity);
void OnShopBuy(CCharEntity* PChar, CBaseEntity* PNpc, uint16 itemId, uint32 quantity, uint32 gil);

auto OnBattlefieldHandlerInitialize(CZone* PZone) -> int32;
void OnBattlefieldInitialize(CBattlefield* PBattlefield); // what to do when initialising battlefield, battlefield:setLocalVar("lootId") here for any which have loot
void OnBattlefieldTick(CBattlefield* PBattlefield);
void OnBattlefieldStatusChange(CBattlefield* PBattlefield);

void OnBattlefieldEnter(CCharEntity* PChar, CBattlefield* PBattlefield);
void OnBattlefieldLeave(CCharEntity* PChar, CBattlefield* PBattlefield, uint8 LeaveCode); // see battlefield.h BATTLEFIELD_LEAVE_CODE
void OnBattlefieldKick(CCharEntity* PChar);

void OnBattlefieldRegister(CCharEntity* PChar, CBattlefield* PBattlefield);
void OnBattlefieldDestroy(CBattlefield* PBattlefield);

auto OnMobMobskillChoose(CBattleEntity* PMob, CBattleEntity* PTarget, xi::MobSkill chosenSkill) -> xi::MobSkill;
auto OnMobWeaponSkill(CBaseEntity* PMob, CBaseEntity* PTarget, CMobSkill* PMobSkill, action_t* action) -> int32;
auto OnMobSkillCheck(CBaseEntity* PChar, CBaseEntity* PMob, CMobSkill* PMobSkill) -> int32; // triggers before mob weapon skill is used, returns 0 if the move is valid
auto OnMobSkillTarget(CBattleEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill) -> CBattleEntity*;
auto OnMobSkillReadyTime(CBattleEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill) -> Maybe<timer::duration>;
void OnMobSkillFinalize(CBaseEntity* PMob, CMobSkill* PMobSkill); // triggers when mob skill state cleanup runs
auto OnAutomatonAbilityCheck(CBaseEntity* PChar, CAutomatonEntity* PAutomaton, CMobSkill* PMobSkill) -> int32;
auto OnAutomatonAbility(CBaseEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill, CBaseEntity* PMobMaster, action_t* action) -> int32;

auto GetMonstrosityLuaTable(const monstrosity::MonstrosityData_t& data) -> sol::table;
void SetMonstrosityLuaTable(monstrosity::MonstrosityData_t& data, sol::table table);
void OnMonstrosityReturnToEntrance(CCharEntity* PChar);

auto OnWorldPassRequest(CCharEntity* PChar, uint16 para) -> WorldPassReply;

auto OnAbilityCheck(CBaseEntity* PChar, CBaseEntity* PTarget, CAbility* PAbility, CBaseEntity** PMsgTarget) -> int32;
auto OnPetAbility(CBaseEntity* PTarget, CBaseEntity* PMob, CMobSkill* PMobSkill, CBaseEntity* PPetMaster, action_t* action) -> int32;
auto OnPetAbility(CBaseEntity* PTarget, CPetEntity* PPet, CPetSkill* PMobSkill, CBaseEntity* PPetMaster, action_t* action) -> int32;                                                       // triggers when pet uses an ability, specialized for pets
auto OnUseWeaponSkill(CBattleEntity* PUser, CBaseEntity* PMob, CWeaponSkill* wskill, uint16 tp, bool primary, action_t& action, CBattleEntity* taChar) -> std::tuple<int32, uint8, uint8>; // returns: damage, tphits landed, extra hits landed
auto OnUseAbility(CBattleEntity* PUser, CBattleEntity* PTarget, CAbility* PAbility, action_t* action) -> int32;
auto OnSteal(CBattleEntity* PChar, CBattleEntity* PTarget, CAbility* PAbility, action_t* action) -> int32;
auto OnFishingCheck(CCharEntity* PChar, uint8 areaId) -> std::vector<uint32>;

auto OnCanUseSpell(CBattleEntity* PChar, CSpell* Spell) -> bool; // triggers when CanUseSpell is invoked on spell.cpp for PCs only

auto GetCachedInstanceScript(xi::ZoneId zoneId, const std::string& name) -> sol::table;

void OnInstanceZoneIn(CCharEntity* PChar, CInstance* PInstance);
void AfterInstanceRegister(CBaseEntity* PChar);                                // triggers after a character is registered and zoned into an instance (the first time)
auto OnInstanceLoadFailed(CZone* PZone) -> xi::ZoneId;                         // triggers when an instance load is failed (ie. instance no longer exists)
void OnInstanceTimeUpdate(CZone* PZone, CInstance* PInstance, uint32 seconds); // triggers every second for an instance, with the elapsed seconds
void OnInstanceFailure(CInstance* PInstance);                                  // triggers when an instance is failed
void OnInstanceCreatedCallback(CCharEntity* PChar, CInstance* PInstance);      // triggers when an instance is created (per character - waiting outside for entry)
void OnInstanceCreated(CInstance* PInstance);                                  // triggers when an instance is created (instance setup)
void OnInstanceProgressUpdate(CInstance* PInstance);
void OnInstanceStageChange(CInstance* PInstance);
void OnInstanceComplete(CInstance* PInstance);

auto GetMobRespawnTime(uint32 mobid) -> uint32;
void DisallowRespawn(uint32 mobid, bool allowRespawn);

auto GetServerMessage(uint8 language) -> std::string; // Get the message to be delivered to player on first zone in of a session
auto GetRecentFishers(uint16 minutes) -> sol::table;  // returns a list of recently active fishers (that fished in the last specified minutes)

void OnAdditionalEffect(CBattleEntity* PAttacker, CBattleEntity* PDefender, action_result_t* Action, int32 damage);                                            // for mobs with additional effects
void OnSpikesDamage(CBattleEntity* PDefender, CBattleEntity* PAttacker, action_result_t* Action, int32 damage);                                                // for mobs with spikes
auto OnItemAdditionalEffect(CBattleEntity* PAttacker, CBattleEntity* PDefender, CItemWeapon* PItem, action_result_t* Action, int32 baseAttackDamage) -> int32; // for items with additional effects defined in a script
auto additionalEffectAttack(CBattleEntity* PAttacker, CBattleEntity* PDefender, CItemWeapon* PItem, action_result_t* Action, int32 baseAttackDamage) -> int32; // for items with additional effects
void additionalEffectSpikes(CBattleEntity* PDefender, CBattleEntity* PAttacker, CItemEquipment* PItem, action_result_t* Action, int32 baseAttackDamage);       // for armor with spikes

auto NearLocation(const sol::table& table, float radius, float theta) -> sol::table;
auto GetFurthestValidPosition(CLuaBaseEntity* fromTarget, float distance, float theta) -> sol::table;

void OnPlayerDeath(CCharEntity* PChar);
void OnPlayerLevelUp(CCharEntity* PChar);
void OnPlayerLevelDown(CCharEntity* PChar);
void OnPlayerMount(CCharEntity* PChar);
void OnPlayerEmote(CCharEntity* PChar, xi::Emote emote);
void OnPlayerVolunteer(CCharEntity* PChar, const std::string& text);

// Lua returns whether the dig went ahead, then whether the greens were kept.
struct ChocoboDigResult
{
    bool dug{};
    bool keepGreens{};
};

[[nodiscard]] auto OnChocoboDig(CCharEntity* PChar) -> ChocoboDigResult;

// Utility method: checks for and loads a lua function for events
auto LoadEventScript(CCharEntity* PChar, const char* functionName) -> sol::function;

auto GetDespoilDebuff(uint16 itemId) -> uint16; // Ask the database for an effectId based on Item despoiled (returns 0 if not in db)

void OnFurniturePlaced(CCharEntity* PChar, CItemFurnishing* itemId);
void OnFurnitureRemoved(CCharEntity* PChar, CItemFurnishing* itemId);

auto SelectDailyItem(CLuaBaseEntity* PLuaBaseEntity, uint8 dial) -> uint16;

auto SetCustomMenuContext(CCharEntity* PChar, sol::table table) -> std::string;
auto HasCustomMenuContext(CCharEntity* PChar) -> bool;
void HandleCustomMenu(CCharEntity* PChar, const std::string& selection);

// Retrive the first itemId that matches a name
auto GetItemIDByName(const std::string& name) -> uint16;
auto SendItemToDeliveryBox(const std::string& playerName, uint16 itemId, uint32 quantity, const std::string& senderText) -> SendToDBoxReturnCode;

auto GenerateDynamicEntity(CZone* PZone, CInstance* PInstance, sol::table table) -> CBaseEntity*;

auto GetNextBallistaInfo() -> sol::table;

// Fishing Contest
auto GetFishingContest() -> sol::table;
void InitNewFishingContest();
void SetContestParameters(uint16 fishId, uint8 measure, uint8 criteria);
void ProgressFishingContest();
void InitializeFishingContestSystem();

template <typename... Targs>
auto invokeBattlefieldEvent(uint16 battlefieldId, const std::string& eventName, Targs... args) -> int32;

auto GetSynergyRecipeByID(uint32 id) -> sol::table;
auto GetSynergyRecipeByTrade(CLuaTradeContainer luaTradeContainer) -> sol::table;

}; // namespace luautils

//
// template impls
//

template <typename T, typename Key, typename... Rest>
auto luautils::detail::readEntityDataPath(const sol::table& table, const Key& key, const Rest&... rest) -> Maybe<T>
{
    if constexpr (sizeof...(Rest) == 0)
    {
        // sol::optional yields an empty optional on a type mismatch rather than throwing.
        if (const auto value = table[key].template get<sol::optional<T>>())
        {
            return *value;
        }

        return std::nullopt;
    }
    else
    {
        const auto next = table[key];
        if (!next.valid() || next.get_type() != sol::type::table)
        {
            return std::nullopt;
        }

        return readEntityDataPath<T>(next.template get<sol::table>(), rest...);
    }
}

template <typename T, typename... Keys>
auto luautils::getEntityData(CBaseEntity* PEntity, const Keys&... keys) -> Maybe<T>
{
    static_assert(std::is_integral_v<T> || std::is_floating_point_v<T> || std::is_same_v<T, std::string>,
                  "getEntityData<T> only returns scalars and strings. Lua types must not escape luautils.");
    static_assert(sizeof...(Keys) > 0, "getEntityData needs at least one key");
    static_assert((!std::is_same_v<std::decay_t<Keys>, std::string_view> && ...),
                  "A key reaches sol's deferred lookup, which stores a string_view without owning it. See the GOTCHA at the top of this header.");

    const auto table = detail::getEntityDataTable(PEntity, detail::CreateEntityData::No);
    if (!table.valid())
    {
        return std::nullopt;
    }

    return detail::readEntityDataPath<T>(table, keys...);
}

template <typename T, typename... Targs>
auto luautils::callGlobal(const std::string& funcName, Targs&&... args)
{
    auto func = detail::findGlobalLuaFunction(funcName);
    if (!func.valid())
    {
        ShowError("luautils::callGlobalFunction: %s: Function not found", funcName);
        if constexpr (std::is_void_v<T>)
        {
            return;
        }
        else
        {
            return T{};
        }
    }

    const auto result = func(std::forward<Targs>(args)...);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::callGlobalFunction: %s: %s", funcName, err.what());
        if constexpr (std::is_void_v<T>)
        {
            return;
        }
        else
        {
            return T{};
        }
    }

    if constexpr (std::is_void_v<T>)
    {
        return;
    }
    else
    {
        auto returnObject = result.template get<sol::object>();
        if (returnObject.template is<T>())
        {
            return returnObject.template as<T>();
        }
        else
        {
            ShowError("luautils::callGlobalFunction: %s: Invalid return type", funcName);
            return T{};
        }
    }
}

template <typename... Targs>
auto luautils::invokeBattlefieldEvent(uint16 battlefieldId, const std::string& eventName, Targs... args) -> int32
{
    // Calls the Battlefield event through the interaction object if it can find it
    sol::table contents = lua["xi"]["battlefield"]["contents"];
    if (!contents.valid())
    {
        return -1;
    }

    auto battlefield = contents[battlefieldId];
    if (!battlefield.valid())
    {
        return -1;
    }

    auto content = battlefield.get<sol::table>();
    auto handler = content[eventName];
    if (!handler.valid())
    {
        return -1;
    }

    auto result = handler.get<sol::protected_function>()(content, args...);
    if (!result.valid())
    {
        sol::error err = result;
        ShowError("luautils::%s: %s", eventName, err.what());
        return -1;
    }

    return 0;
}
