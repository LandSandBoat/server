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

#include "common/cbasetypes.h"
#include "data/enums/terrain_type.h"
#include "zone.h"

#include <sol/forward.hpp>

#include <string>

class CZone;
class ConflictInstance;

class CLuaZone
{
    CZone* m_pLuaZone;

public:
    CLuaZone(CZone*);

    auto GetZone() const -> CZone*
    {
        return m_pLuaZone;
    }

    friend auto operator<<(std::ostream& out, const CLuaZone& zone) -> std::ostream&;

    auto getLocalVar(const char* key);
    auto getLocalVars() -> sol::table;
    void setLocalVar(const char* key, uint32 value);
    void resetLocalVars();

    void registerCuboidTriggerArea(uint32 triggerAreaID, float xMin, float yMin, float zMin, float xMax, float yMax, float zMax, sol::optional<float> rotation);
    void registerCylindricalTriggerArea(uint32 triggerAreaID, float xPos, float zPos, float radius);
    void registerSphericalTriggerArea(uint32 triggerAreaID, float xPos, float yPos, float zPos, float radius);
    auto isPointInTriggerArea(uint32 triggerAreaId, const sol::table& position) -> bool;

    auto levelRestriction() -> sol::object;
    auto getPlayers() -> sol::table;
    auto getNPCs() -> sol::table;
    auto getMobs() -> sol::table;
    auto getID() -> xi::ZoneId;
    auto getName() -> const std::string&;
    auto getRegionID() -> xi::Region;
    auto getTypeMask() -> xi::ZoneType;
    auto getBattlefieldByInitiator(uint32 charID) -> CBattlefield*;
    auto getConflict() -> ConflictInstance*;
    auto initializeConflict(const sol::table& data) -> bool;
    auto getWeather() const -> xi::Weather;
    auto getUptime() -> uint32;
    void reloadNavmesh();
    void rebuildNavmesh(const sol::table& table);
    auto isNavigablePoint(const sol::table& position) -> bool;
    auto getTerrainType(const sol::table& position) -> xi::TerrainType;
    auto getFloorId(const sol::table& position) -> uint8;
    auto insertDynamicEntity(sol::table table) -> CBaseEntity*;

    auto getSoloBattleMusic();
    auto getPartyBattleMusic();
    auto getBackgroundMusicDay();
    auto getBackgroundMusicNight();

    void setSoloBattleMusic(uint16 musicId);
    void setPartyBattleMusic(uint16 musicId);
    void setBackgroundMusicDay(uint16 musicId);
    void setBackgroundMusicNight(uint16 musicId);

    auto queryEntitiesByName(const std::string& name) -> sol::table;

    auto operator==(const CLuaZone& other) const -> bool
    {
        return this->m_pLuaZone == other.m_pLuaZone;
    }

    static void Register();
};
