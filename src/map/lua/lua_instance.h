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
#include "data/enums/zone.h"
#include "lua/lua_zone.h"

#include <sol/forward.hpp>

#include <string>

class CBaseEntity;
class CInstance;

class CLuaInstance : public CLuaZone
{
    CInstance* m_PLuaInstance;

public:
    CLuaInstance(CInstance*);

    auto GetInstance() const -> CInstance*
    {
        return m_PLuaInstance;
    }

    friend auto operator<<(std::ostream& out, const CLuaInstance& instance) -> std::ostream&;

    auto instanceName() -> const std::string&; // getName() in Lua
    auto getZone() -> CLuaZone;
    auto getEntranceZoneID() -> xi::ZoneId;
    auto getTimeLimit() -> uint32;
    auto getEntryPos() -> sol::table;
    void setEntryPos(const sol::table& at);
    void setExitPos(const sol::table& at);
    auto getLevelCap() -> uint8;
    auto getLastTimeUpdate() -> uint32;
    auto getProgress() -> uint32;
    auto getWipeTime() -> uint32;
    auto getEntity(uint16 targid, const sol::object& filterObj) -> CBaseEntity*;
    auto getStage() -> uint32;

    void setLevelCap(uint8 cap);
    void setLastTimeUpdate(uint32 seconds);
    void setTimeLimit(uint32 seconds);
    void setProgress(uint32 progress);
    void setWipeTime(uint32 seconds);
    void setStage(uint32 stage);

    void fail();
    auto failed() -> bool;
    void complete();
    void close();
    auto completed() -> bool;

    auto        getData() -> sol::table;
    static void resetData(const CInstance* PInstance);
    auto        insertAlly(const std::string& name) -> CBaseEntity*;

    static void Register();
};
