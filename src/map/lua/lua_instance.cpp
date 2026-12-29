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

#include "lua_instance.h"

#include "common/timer.h"

#include "lua_base_entity.h"
#include "luautils.h"
#include "utils/mobutils.h"
#include "zone/instance.h"

CLuaInstance::CLuaInstance(CInstance* PInstance)
: CLuaZone(PInstance)
, m_PLuaInstance(PInstance)
{
}

auto CLuaInstance::instanceName() -> const std::string&
{
    return m_PLuaInstance->instanceName();
}

auto CLuaInstance::getZone() -> CLuaZone
{
    return CLuaZone(m_PLuaInstance);
}

auto CLuaInstance::getEntranceZoneID() -> xi::ZoneId
{
    return m_PLuaInstance->entranceZone();
}

auto CLuaInstance::getTimeLimit() -> uint32
{
    return static_cast<uint32>(timer::count_seconds(m_PLuaInstance->GetTimeLimit()));
}

auto CLuaInstance::getEntryPos() -> sol::table
{
    position_t entry = m_PLuaInstance->GetEntryLoc();
    sol::table table = lua.create_table();

    table["x"]   = entry.x;
    table["y"]   = entry.y;
    table["z"]   = entry.z;
    table["rot"] = entry.rotation;

    return table;
}

// Where players arrive from now on.
void CLuaInstance::setEntryPos(const sol::table& at)
{
    m_PLuaInstance->SetEntryLoc(luautils::ReadPosition(at));
}

// Where players arrive when they leave from now on, such as after a win.
void CLuaInstance::setExitPos(const sol::table& at)
{
    m_PLuaInstance->SetExit(luautils::ReadPosition(at));
}

auto CLuaInstance::getLevelCap() -> uint8
{
    return m_PLuaInstance->getLevelRestriction();
}

auto CLuaInstance::getLastTimeUpdate() -> uint32
{
    return static_cast<uint32>(timer::count_seconds(m_PLuaInstance->GetLastTimeUpdate()));
}

auto CLuaInstance::getProgress() -> uint32
{
    return m_PLuaInstance->GetProgress();
}

auto CLuaInstance::getWipeTime() -> uint32
{
    return static_cast<uint32>(timer::count_seconds(m_PLuaInstance->GetWipeTime()));
}

auto CLuaInstance::getEntity(uint16 targid, const sol::object& filterObj) -> CBaseEntity*
{
    uint8 filter = -1;
    if (filterObj.is<uint8>())
    {
        filter = filterObj.as<uint8>();
    }

    return m_PLuaInstance->GetEntity(targid, filter);
}

auto CLuaInstance::getStage() -> uint32
{
    return m_PLuaInstance->GetStage();
}

void CLuaInstance::setLevelCap(uint8 cap)
{
    m_PLuaInstance->setLevelRestriction(cap);
}

void CLuaInstance::setLastTimeUpdate(uint32 seconds)
{
    m_PLuaInstance->SetLastTimeUpdate(std::chrono::seconds(seconds));
}

void CLuaInstance::setTimeLimit(uint32 seconds)
{
    m_PLuaInstance->SetTimeLimit(std::chrono::seconds(seconds));
}

void CLuaInstance::setProgress(uint32 progress)
{
    m_PLuaInstance->SetProgress(progress);
}

void CLuaInstance::setWipeTime(uint32 seconds)
{
    m_PLuaInstance->SetWipeTime(std::chrono::seconds(seconds));
}

void CLuaInstance::setStage(uint32 stage)
{
    m_PLuaInstance->SetStage(stage);
}

void CLuaInstance::fail()
{
    m_PLuaInstance->Fail();
}

auto CLuaInstance::failed() -> bool
{
    return m_PLuaInstance->Failed();
}

void CLuaInstance::complete()
{
    m_PLuaInstance->Complete();
}

auto CLuaInstance::completed() -> bool
{
    return m_PLuaInstance->Completed();
}

void CLuaInstance::close()
{
    m_PLuaInstance->Close();
}

/************************************************************************
 *  Function: getData()
 *  Purpose : Returns a table for this run, for anything a local variable can not hold
 *  Example : instance:getData().opened = {}
 *  Notes   : It is gone when the run ends
 ************************************************************************/

auto CLuaInstance::getData() -> sol::table
{
    auto xiTable = lua["xi"].get_or_create<sol::table>();
    auto root    = xiTable["instanceData"].get_or_create<sol::table>();

    return root[std::to_underlying(m_PLuaInstance->runId())].get_or_create<sol::table>();
}

void CLuaInstance::resetData(const CInstance* PInstance)
{
    if (sol::optional<sol::table> root = lua["xi"]["instanceData"]; root)
    {
        (*root)[std::to_underlying(PInstance->runId())] = sol::lua_nil;
    }
}

auto CLuaInstance::insertAlly(const std::string& name) -> CBaseEntity*
{
    return mobutils::InstantiateAlly(m_PLuaInstance, name);
}

//==========================================================//

void CLuaInstance::Register()
{
    SOL_USERTYPE_INHERIT("CInstance", CLuaInstance, CLuaZone);
    SOL_REGISTER("getName", CLuaInstance::instanceName); // not the name of the zone
    SOL_REGISTER("getZone", CLuaInstance::getZone);
    SOL_REGISTER("getEntranceZoneID", CLuaInstance::getEntranceZoneID);
    SOL_REGISTER("setLevelCap", CLuaInstance::setLevelCap);
    SOL_REGISTER("getChars", CLuaInstance::getPlayers);
    SOL_REGISTER("getTimeLimit", CLuaInstance::getTimeLimit);
    SOL_REGISTER("setTimeLimit", CLuaInstance::setTimeLimit);
    SOL_REGISTER("getEntryPos", CLuaInstance::getEntryPos);
    SOL_REGISTER("setEntryPos", CLuaInstance::setEntryPos);
    SOL_REGISTER("setExitPos", CLuaInstance::setExitPos);
    SOL_REGISTER("getLevelCap", CLuaInstance::getLevelCap);
    SOL_REGISTER("getLastTimeUpdate", CLuaInstance::getLastTimeUpdate);
    SOL_REGISTER("setLastTimeUpdate", CLuaInstance::setLastTimeUpdate);
    SOL_REGISTER("getProgress", CLuaInstance::getProgress);
    SOL_REGISTER("getEntity", CLuaInstance::getEntity);
    SOL_REGISTER("setProgress", CLuaInstance::setProgress);
    SOL_REGISTER("getWipeTime", CLuaInstance::getWipeTime);
    SOL_REGISTER("setWipeTime", CLuaInstance::setWipeTime);
    SOL_REGISTER("getStage", CLuaInstance::getStage);
    SOL_REGISTER("setStage", CLuaInstance::setStage);
    SOL_REGISTER("fail", CLuaInstance::fail);
    SOL_REGISTER("failed", CLuaInstance::failed);
    SOL_REGISTER("complete", CLuaInstance::complete);
    SOL_REGISTER("completed", CLuaInstance::completed);
    SOL_REGISTER("close", CLuaInstance::close);
    SOL_REGISTER("getData", CLuaInstance::getData);
    SOL_REGISTER("insertAlly", CLuaInstance::insertAlly);
}

auto operator<<(std::ostream& os, const CLuaInstance& instance) -> std::ostream&
{
    const auto name = [&]
    {
        if (instance.m_PLuaInstance)
        {
            return instance.m_PLuaInstance->instanceName();
        }

        return std::string("nullptr");
    }();

    return os << "CLuaInstance(" << name << ")";
}

//======================================================//
