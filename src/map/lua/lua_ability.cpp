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

#include "lua_ability.h"
#include "ability.h"
#include "luautils.h"

CLuaAbility::CLuaAbility(CAbility* PAbility)
: m_PLuaAbility(PAbility)
{
    if (PAbility == nullptr)
    {
        ShowError("CLuaAbility created with nullptr instead of valid CAbility*!");
    }
}

auto CLuaAbility::getID() -> xi::JobAbility
{
    return m_PLuaAbility->getID();
}

auto CLuaAbility::getMsg() -> xi::MsgBasic
{
    return m_PLuaAbility->getMessage();
}

auto CLuaAbility::getRecast() -> uint16
{
    return static_cast<uint16>(timer::count_seconds(m_PLuaAbility->getRecastTime()));
}

auto CLuaAbility::getRecastID() const -> xi::Recast
{
    return m_PLuaAbility->getRecastId();
}

auto CLuaAbility::getRange() -> uint16
{
    return static_cast<uint16>(m_PLuaAbility->getRange());
}

auto CLuaAbility::getRadius() const -> uint8
{
    return m_PLuaAbility->getRadius();
}

auto CLuaAbility::getAOE() const -> uint8
{
    return m_PLuaAbility->getAOE();
}

auto CLuaAbility::getName() -> const std::string&
{
    return m_PLuaAbility->getName();
}

auto CLuaAbility::getAnimation() -> ActionAnimation
{
    return m_PLuaAbility->getAnimationID();
}

auto CLuaAbility::getAddType() -> xi::AbilityAddType
{
    return m_PLuaAbility->getAddType();
}

void CLuaAbility::setMsg(xi::MsgBasic messageID)
{
    m_PLuaAbility->setMessage(messageID);
}

void CLuaAbility::setAnimation(uint16 animationID)
{
    m_PLuaAbility->setAnimationID(animationID);
}

void CLuaAbility::setRecast(uint16 recastTime)
{
    m_PLuaAbility->setRecastTime(std::chrono::seconds(recastTime));
}

auto CLuaAbility::getCE() -> int32
{
    return m_PLuaAbility->getCE();
}

void CLuaAbility::setCE(int32 ce)
{
    m_PLuaAbility->setCE(ce);
}

auto CLuaAbility::getVE() -> int32
{
    return m_PLuaAbility->getVE();
}

void CLuaAbility::setVE(int32 ve)
{
    m_PLuaAbility->setVE(ve);
}

void CLuaAbility::setRange(float range)
{
    m_PLuaAbility->setRange(range);
}

void CLuaAbility::setPostActionCleanupEffect(xi::StatusEffect effectToCleanup)
{
    m_PLuaAbility->setPostActionEffectCleanup(effectToCleanup);
}

//==========================================================//

void CLuaAbility::Register()
{
    SOL_USERTYPE("CAbility", CLuaAbility);
    SOL_REGISTER("getID", CLuaAbility::getID);
    SOL_REGISTER("getMsg", CLuaAbility::getMsg);
    SOL_REGISTER("getRecast", CLuaAbility::getRecast);
    SOL_REGISTER("getRecastID", CLuaAbility::getRecastID);
    SOL_REGISTER("getRange", CLuaAbility::getRange);
    SOL_REGISTER("getRadius", CLuaAbility::getRadius);
    SOL_REGISTER("getAOE", CLuaAbility::getAOE);
    SOL_REGISTER("getName", CLuaAbility::getName);
    SOL_REGISTER("getAnimation", CLuaAbility::getAnimation);
    SOL_REGISTER("getAddType", CLuaAbility::getAddType);
    SOL_REGISTER("setMsg", CLuaAbility::setMsg);
    SOL_REGISTER("setAnimation", CLuaAbility::setAnimation);
    SOL_REGISTER("setRecast", CLuaAbility::setRecast);
    SOL_REGISTER("getCE", CLuaAbility::getCE);
    SOL_REGISTER("setCE", CLuaAbility::setCE);
    SOL_REGISTER("getVE", CLuaAbility::getVE);
    SOL_REGISTER("setVE", CLuaAbility::setVE);
    SOL_REGISTER("setRange", CLuaAbility::setRange);
    SOL_REGISTER("setPostActionCleanupEffect", CLuaAbility::setPostActionCleanupEffect);
}

auto operator<<(std::ostream& os, const CLuaAbility& ability) -> std::ostream&
{
    std::string id = ability.m_PLuaAbility ? std::to_string(std::to_underlying(ability.m_PLuaAbility->getID())) : "nullptr";
    return os << "CLuaAbility(" << id << ")";
}

//==========================================================//
