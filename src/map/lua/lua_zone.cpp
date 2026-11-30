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

#include "lua_zone.h"

#include "common/logging.h"
#include "common/timer.h"

#include "conflict_instance.h"
#include "conflict_timeline.h"
#include "entities/mob_entity.h"
#include "entities/npc_entity.h"
#include "lua/lua_base_entity.h"
#include "lua_base_entity.h"
#include "luautils.h"
#include "trigger_area.h"
#include "utils/conflictutils.h"
#include "ximesh/ximesh.h"
#include "zone.h"

#include <magic_enum/magic_enum.hpp>

CLuaZone::CLuaZone(CZone* PZone)
: m_pLuaZone(PZone)
{
    if (PZone == nullptr)
    {
        ShowError("CLuaZone created with nullptr instead of valid CZone*!");
    }
}

/************************************************************************
 *  Function: getLocalVar()
 *  Purpose : Returns a variable assigned locally to a zone
 *  Example : if (zone:getLocalVar("[POP]King_Arthro") > 0) then
 *  Notes   :
 ************************************************************************/

auto CLuaZone::getLocalVar(const char* key)
{
    return m_pLuaZone->GetLocalVar(key);
}

/************************************************************************
 *  Function: getLocalVars()
 *  Purpose : Returns all local variables assigned to the zone as a table
 *  Example : local vars = zone:getLocalVars()
 *  Notes   :
 ************************************************************************/
auto CLuaZone::getLocalVars() -> sol::table
{
    auto  table     = lua.create_table();
    auto& localVars = m_pLuaZone->GetLocalVars();

    for (const auto& [varName, value] : localVars)
    {
        auto subtable       = lua.create_table();
        subtable["varname"] = varName;
        subtable["value"]   = value;
        table.add(subtable);
    }
    return table;
}

/************************************************************************
 *  Function: setLocalVar()
 *  Purpose : Assigns a local variable to a zone
 *  Example : zone:setLocalVar("pop", GetSystemTime() + math.randomInt(1200, 7200));
 *  Notes   :
 ************************************************************************/

void CLuaZone::setLocalVar(const char* key, uint32 val)
{
    m_pLuaZone->SetLocalVar(key, val);
}

void CLuaZone::resetLocalVars()
{
    m_pLuaZone->ResetLocalVars();
}

/************************************************************************
 *                                                                       *
 * Registering the active trigger area in the zone                       *
 * Input data format: RegionID, x1, y1, z1, x2, y2, z2                   *
 *                                                                       *
 ************************************************************************/

void CLuaZone::registerCuboidTriggerArea(uint32 triggerAreaID, float xMin, float yMin, float zMin, float xMax, float yMax, float zMax, sol::optional<float> rotation)
{
    auto tArea = std::make_unique<CCuboidTriggerArea>(triggerAreaID, xMin, yMin, zMin, xMax, yMax, zMax, rotation.value_or(0.0f));
    m_pLuaZone->InsertTriggerArea(std::move(tArea));
}

void CLuaZone::registerCylindricalTriggerArea(uint32 triggerAreaID, float xPos, float zPos, float radius)
{
    auto tArea = std::make_unique<CCylindricalTriggerArea>(triggerAreaID, xPos, zPos, radius);
    m_pLuaZone->InsertTriggerArea(std::move(tArea));
}

void CLuaZone::registerSphericalTriggerArea(uint32 triggerAreaID, float xPos, float yPos, float zPos, float radius)
{
    auto tArea = std::make_unique<CSphericalTriggerArea>(triggerAreaID, xPos, yPos, zPos, radius);
    m_pLuaZone->InsertTriggerArea(std::move(tArea));
}

/************************************************************************
 *  Function: isPointInTriggerArea()
 *  Purpose : Returns true if the position is inside the trigger area with this id
 *  Example : zone:isPointInTriggerArea(493, player:getPos())
 ************************************************************************/

auto CLuaZone::isPointInTriggerArea(const uint32 triggerAreaId, const sol::table& position) -> bool
{
    return m_pLuaZone->isPointInTriggerArea(
        triggerAreaId,
        position["x"].get_or<float>(0),
        position["y"].get_or<float>(0),
        position["z"].get_or<float>(0));
}

/************************************************************************
 *                                                                       *
 *  Setting the level limit for the zone                                 *
 *                                                                       *
 ************************************************************************/

auto CLuaZone::levelRestriction() -> sol::object
{
    return sol::lua_nil;
}

auto CLuaZone::getPlayers() -> sol::table
{
    auto table = lua.create_table();
    // clang-format off
    m_pLuaZone->ForEachChar([&table](CCharEntity* PChar)
    {
        table.add(PChar);
    });
    // clang-format on
    return table;
}

auto CLuaZone::getNPCs() -> sol::table
{
    auto table = lua.create_table();
    // clang-format off
    m_pLuaZone->ForEachNpc([&table](CNpcEntity* PNpc)
    {
        table.add(CLuaBaseEntity(PNpc));
    });
    // clang-format on
    return table;
}

auto CLuaZone::getMobs() -> sol::table
{
    auto table = lua.create_table();
    // clang-format off
    m_pLuaZone->ForEachMob([&table](CMobEntity* PMob)
    {
        table.add(CLuaBaseEntity(PMob));
    });
    // clang-format on
    return table;
}

auto CLuaZone::getID() -> xi::ZoneId
{
    return m_pLuaZone->GetID();
}

auto CLuaZone::getName() -> const std::string&
{
    return m_pLuaZone->getName();
}

auto CLuaZone::getRegionID() -> xi::Region
{
    return m_pLuaZone->GetRegionID();
}

auto CLuaZone::getTypeMask() -> xi::ZoneType
{
    return m_pLuaZone->GetTypeMask();
}

auto CLuaZone::getConflict() -> ConflictInstance*
{
    return m_pLuaZone->conflict();
}

auto CLuaZone::initializeConflict(const sol::table& data) -> bool
{
    // Nil is the default, a value that names no team or format is refused.
    const auto readTeam = [&](const char* key, const xi::Allegiance fallback) -> Maybe<xi::Allegiance>
    {
        const auto value = data.get<sol::optional<uint8>>(key);
        if (!value)
        {
            return fallback;
        }

        // The three nations, or the Diorama's Wyverns and Griffons.
        const auto allegiance = magic_enum::enum_cast<xi::Allegiance>(*value);
        if (!allegiance || *allegiance < xi::Allegiance::SanDoria || *allegiance > xi::Allegiance::Griffons)
        {
            ShowErrorFmt("{} = {} is not a Conflict team.", key, *value);
            return std::nullopt;
        }

        return allegiance;
    };

    const auto team1 = readTeam("team1", xi::Allegiance::SanDoria);
    if (!team1)
    {
        return false;
    }

    const auto defaultTeam2 = [&]
    {
        if (*team1 == xi::Allegiance::SanDoria)
        {
            return xi::Allegiance::Bastok;
        }

        return xi::Allegiance::SanDoria;
    }();

    const auto team2 = readTeam("team2", defaultTeam2);
    if (!team2)
    {
        return false;
    }

    if (*team1 == *team2)
    {
        ShowErrorFmt("Both Conflict teams are {}.", std::to_underlying(*team1));
        return false;
    }

    // Nations fight nations and Wyverns fight Griffons. Combat between the two kinds is never allowed.
    if ((*team1 >= xi::Allegiance::Wyverns) != (*team2 >= xi::Allegiance::Wyverns))
    {
        ShowErrorFmt("Conflict teams {} and {} cannot fight each other.", std::to_underlying(*team1), std::to_underlying(*team2));
        return false;
    }

    const auto type = magic_enum::enum_cast<xi::ConflictType>(data.get<sol::optional<uint8>>("type").value_or(std::to_underlying(xi::ConflictType::AllOrNothing)));
    if (!type)
    {
        ShowErrorFmt("type is not a Conflict type.");
        return false;
    }

    const auto restrictNormalItems = data.get<sol::optional<bool>>("restrictItems").value_or(true);

    // A script-started match is ad-hoc by default: it skips the Herald sign-up and starts at once.
    return conflictutils::CreateConflictInstance(ConflictSettings{
               .zoneId              = m_pLuaZone->GetID(),
               .team1               = *team1,
               .team2               = *team2,
               .type                = *type,
               .levelCap            = data.get<sol::optional<uint8>>("levelCap").value_or(0),
               .restrictNormalItems = restrictNormalItems,
               .tempItemSize        = std::min<uint8>(data.get<sol::optional<uint8>>("tempItemSize").value_or(conflictutils::GetTempItemSlots(conflictutils::RestrictNormalItems{ restrictNormalItems })), MAX_CONTAINER_SIZE),
               .initialTempItems    = data.get<sol::optional<bool>>("initialTempItems").value_or(false),
               .signupFee           = data.get<sol::optional<uint16>>("signupFee").value_or(0),
               .maxPetrasPerScore   = data.get<sol::optional<uint8>>("maxPetrasPerScore").value_or(kDefaultMaxPetrasPerScore),
               .paysRewards         = data.get<sol::optional<bool>>("paysRewards").value_or(true),
               .isScheduled         = data.get<sol::optional<bool>>("isScheduled").value_or(false),
               .matchStart          = data.get<sol::optional<uint32>>("startTime").value_or(conflict::GetCurrentVanaTimestamp()),
               .matchLength         = data.get<sol::optional<uint32>>("length").value_or(conflictutils::kMatchLengthVanaMinutes),
           }) != nullptr;
}

auto CLuaZone::getBattlefieldByInitiator(uint32 charID) -> CBattlefield*
{
    if (m_pLuaZone->battlefieldHandler())
    {
        return m_pLuaZone->battlefieldHandler()->GetBattlefieldByInitiator(charID);
    }
    return nullptr;
}

auto CLuaZone::getWeather() const -> xi::Weather
{
    return m_pLuaZone->weather().current();
}

auto CLuaZone::getUptime() -> uint32
{
    long long uptime = timer::count_seconds(timer::get_uptime());
    // returns the zone up time in seconds
    return static_cast<uint32>(uptime);
}

void CLuaZone::reloadNavmesh()
{
    m_pLuaZone->RebuildNavMesh();
}

void CLuaZone::rebuildNavmesh(const sol::table& table)
{
    NavMeshConfig config;

    config.cellSize                     = table.get_or("cellSize", config.cellSize);
    config.cellHeight                   = table.get_or("cellHeight", config.cellHeight);
    config.walkableSlopeAngle           = table.get_or("walkableSlopeAngle", config.walkableSlopeAngle);
    config.agentHeight                  = table.get_or("agentHeight", config.agentHeight);
    config.agentRadius                  = table.get_or("agentRadius", config.agentRadius);
    config.agentMaxClimb                = table.get_or("agentMaxClimb", config.agentMaxClimb);
    config.maxEdgeLen                   = table.get_or("maxEdgeLen", config.maxEdgeLen);
    config.maxSimplificationError       = table.get_or("maxSimplificationError", config.maxSimplificationError);
    config.minRegionArea                = table.get_or("minRegionArea", config.minRegionArea);
    config.mergeRegionArea              = table.get_or("mergeRegionArea", config.mergeRegionArea);
    config.maxVertsPerPoly              = table.get_or("maxVertsPerPoly", config.maxVertsPerPoly);
    config.detailSampleDist             = table.get_or("detailSampleDist", config.detailSampleDist);
    config.detailSampleMaxError         = table.get_or("detailSampleMaxError", config.detailSampleMaxError);
    config.tileSize                     = table.get_or("tileSize", config.tileSize);
    config.filterLowHangingObstacles    = table.get_or("filterLowHangingObstacles", config.filterLowHangingObstacles);
    config.filterLedgeSpans             = table.get_or("filterLedgeSpans", config.filterLedgeSpans);
    config.filterWalkableLowHeightSpans = table.get_or("filterWalkableLowHeightSpans", config.filterWalkableLowHeightSpans);
    config.generateOffMeshLinks         = table.get_or("generateOffMeshLinks", config.generateOffMeshLinks);
    config.offMeshMaxDrop               = table.get_or("offMeshMaxDrop", config.offMeshMaxDrop);
    config.offMeshHorizReach            = table.get_or("offMeshHorizReach", config.offMeshHorizReach);

    if (const auto ySkipPlanes = table.get<sol::optional<sol::table>>("ySkipPlanes"))
    {
        for (const auto& [_, value] : *ySkipPlanes)
        {
            config.ySkipPlanes.push_back(value.as<float>());
        }
    }

    if (const auto skipSpheres = table.get<sol::optional<sol::table>>("skipSpheres"))
    {
        for (const auto& [_, value] : *skipSpheres)
        {
            const auto sphere = value.as<sol::table>();

            config.skipSpheres.push_back(NavMeshSkipSphere{
                .center = {
                    sphere.get_or("x", 0.0f),
                    sphere.get_or("y", 0.0f),
                    sphere.get_or("z", 0.0f),
                },
                .radius = sphere.get_or("radius", 0.0f),
            });
        }
    }

    m_pLuaZone->RebuildNavMesh(config);
}

auto CLuaZone::isNavigablePoint(const sol::table& point) -> bool
{
    // clang-format off
    position_t position
    {
        point["x"].get_or<float>(0),
        point["y"].get_or<float>(0),
        point["z"].get_or<float>(0),
        point["moving"].get_or<uint16>(0),
        point["rot"].get_or<uint8>(0)
    };
    // clang-format on

    return m_pLuaZone->navMesh()->validPosition(position);
}

auto CLuaZone::insertDynamicEntity(sol::table table) -> CBaseEntity*
{
    return luautils::GenerateDynamicEntity(m_pLuaZone, nullptr, std::move(table));
}

/************************************************************************
 *  Function: SetSoloBattleMusic(253)
 *  Purpose : Set Solo Battle music for zone
 ************************************************************************/

void CLuaZone::setSoloBattleMusic(uint16 musicId)
{
    m_pLuaZone->SetSoloBattleMusic(musicId);
}

auto CLuaZone::getSoloBattleMusic()
{
    return m_pLuaZone->GetSoloBattleMusic();
}

/************************************************************************
 *  Function: SetPartyBattleMusic(253)
 *  Purpose : Set Party Battle music for zone
 ************************************************************************/

void CLuaZone::setPartyBattleMusic(uint16 musicId)
{
    m_pLuaZone->SetPartyBattleMusic(musicId);
}

auto CLuaZone::getPartyBattleMusic()
{
    return m_pLuaZone->GetPartyBattleMusic();
}

/************************************************************************
 *  Function: SetBackgroundMusicDay(253)
 *  Purpose : Set Background Day music for zone
 ************************************************************************/

void CLuaZone::setBackgroundMusicDay(uint16 musicId)
{
    m_pLuaZone->SetBackgroundMusicDay(musicId);
}

auto CLuaZone::getBackgroundMusicDay()
{
    return m_pLuaZone->GetBackgroundMusicDay();
}

/************************************************************************
 *  Function: SetBackgroundMusicNight(253)
 *  Purpose : Set Background Night music for zone
 ************************************************************************/

void CLuaZone::setBackgroundMusicNight(uint16 musicId)
{
    m_pLuaZone->SetBackgroundMusicNight(musicId);
}

auto CLuaZone::getBackgroundMusicNight()
{
    return m_pLuaZone->GetBackgroundMusicNight();
}

auto CLuaZone::queryEntitiesByName(const std::string& name) -> sol::table
{
    const QueryByNameResult_t& entities = m_pLuaZone->queryEntitiesByName(name);

    auto table = lua.create_table();
    for (CBaseEntity* entity : entities)
    {
        table.add(CLuaBaseEntity(entity));
    }

    if (table.empty())
    {
        ShowWarning("Query for entity name: %s in zone: %s returned no results", name, m_pLuaZone->getName());
    }

    return table;
}

/************************************************************************
 *  Function: getTerrainType()
 *  Purpose : Returns the terrain type at the given position
 *  Example : zone:getTerrainType(player:getPos())
 ************************************************************************/

auto CLuaZone::getTerrainType(const sol::table& position) -> xi::TerrainType
{
    return m_pLuaZone->xiMesh()->getTerrainAt(
        position["x"].get_or<float>(0),
        position["y"].get_or<float>(0),
        position["z"].get_or<float>(0));
}

/************************************************************************
 *  Function: getFloorId()
 *  Purpose : Returns the floor ID at the given position
 *  Example : zone:getFloorId(player:getPos())
 ************************************************************************/

auto CLuaZone::getFloorId(const sol::table& position) -> uint8
{
    return m_pLuaZone->xiMesh()->getFloorId(
        position["x"].get_or<float>(0),
        position["y"].get_or<float>(0),
        position["z"].get_or<float>(0));
}

//======================================================//

void CLuaZone::Register()
{
    SOL_USERTYPE("CZone", CLuaZone);

    SOL_REGISTER("getLocalVar", CLuaZone::getLocalVar);
    SOL_REGISTER("getLocalVars", CLuaZone::getLocalVars);
    SOL_REGISTER("setLocalVar", CLuaZone::setLocalVar);
    SOL_REGISTER("resetLocalVars", CLuaZone::resetLocalVars);

    SOL_REGISTER("registerCuboidTriggerArea", CLuaZone::registerCuboidTriggerArea);
    SOL_REGISTER("registerCylindricalTriggerArea", CLuaZone::registerCylindricalTriggerArea);
    SOL_REGISTER("registerSphericalTriggerArea", CLuaZone::registerSphericalTriggerArea);
    SOL_REGISTER("isPointInTriggerArea", CLuaZone::isPointInTriggerArea);

    SOL_REGISTER("levelRestriction", CLuaZone::levelRestriction);
    SOL_REGISTER("getPlayers", CLuaZone::getPlayers);
    SOL_REGISTER("getNPCs", CLuaZone::getNPCs);
    SOL_REGISTER("getMobs", CLuaZone::getMobs);
    SOL_REGISTER("getID", CLuaZone::getID);
    SOL_REGISTER("getName", CLuaZone::getName);
    SOL_REGISTER("getRegionID", CLuaZone::getRegionID);
    SOL_REGISTER("getTypeMask", CLuaZone::getTypeMask);
    SOL_REGISTER("getConflict", CLuaZone::getConflict);
    SOL_REGISTER("initializeConflict", CLuaZone::initializeConflict);
    SOL_REGISTER("getBattlefieldByInitiator", CLuaZone::getBattlefieldByInitiator);
    SOL_REGISTER("getWeather", CLuaZone::getWeather);
    SOL_REGISTER("getUptime", CLuaZone::getUptime);
    SOL_REGISTER("reloadNavmesh", CLuaZone::reloadNavmesh);
    SOL_REGISTER("rebuildNavmesh", CLuaZone::rebuildNavmesh);
    SOL_REGISTER("isNavigablePoint", CLuaZone::isNavigablePoint);
    SOL_REGISTER("getTerrainType", CLuaZone::getTerrainType);
    SOL_REGISTER("getFloorId", CLuaZone::getFloorId);
    SOL_REGISTER("insertDynamicEntity", CLuaZone::insertDynamicEntity);

    SOL_REGISTER("getSoloBattleMusic", CLuaZone::getSoloBattleMusic);
    SOL_REGISTER("getPartyBattleMusic", CLuaZone::getPartyBattleMusic);
    SOL_REGISTER("getBackgroundMusicDay", CLuaZone::getBackgroundMusicDay);
    SOL_REGISTER("getBackgroundMusicNight", CLuaZone::getBackgroundMusicNight);
    SOL_REGISTER("setSoloBattleMusic", CLuaZone::setSoloBattleMusic);
    SOL_REGISTER("setPartyBattleMusic", CLuaZone::setPartyBattleMusic);
    SOL_REGISTER("setBackgroundMusicDay", CLuaZone::setBackgroundMusicDay);
    SOL_REGISTER("setBackgroundMusicNight", CLuaZone::setBackgroundMusicNight);

    SOL_REGISTER("queryEntitiesByName", CLuaZone::queryEntitiesByName);
}

auto operator<<(std::ostream& os, const CLuaZone& zone) -> std::ostream&
{
    std::string id = zone.m_pLuaZone ? std::to_string(static_cast<uint16>(zone.m_pLuaZone->GetID())) : "nullptr";
    return os << "CLuaZone(" << id << ")";
}

//======================================================//
