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
#include "enums/action/knockback.h"

#include <sol/forward.hpp>

enum class ActionModifier : uint32_t;
class CSpell;

namespace xi
{

enum class Element : uint8_t;
enum class Job : uint8_t;
enum class MsgBasic : uint16_t;
enum class SkillType : uint8_t;
enum class Spell : uint16_t;
enum class SpellAoe : uint8_t;
enum class SpellFamily : uint8_t;
enum class SpellGroup : uint8_t;

} // namespace xi

class CLuaSpell
{
    CSpell* m_PLuaSpell;

public:
    CLuaSpell(CSpell*);

    auto GetSpell() const -> CSpell*
    {
        return m_PLuaSpell;
    }

    friend auto operator<<(std::ostream& out, const CLuaSpell& spell) -> std::ostream&;

    void setMsg(xi::MsgBasic messageID);
    void setModifier(ActionModifier modifier) const;
    void setCritical(bool isCritical) const;
    void setAoE(xi::SpellAoe aoe);
    void setFlag(uint8 flags);
    void setRadius(float radius);
    void setAnimation(uint16 animationID);
    void setCastTime(uint32 casttime);
    void setMPCost(uint16 mpcost);
    auto canTargetEnemy() -> bool;
    auto getAoE() const -> xi::SpellAoe;
    auto isAoE() const -> bool;
    auto isConal() const -> bool;
    auto getRadius() -> float;
    auto tookEffect() -> bool;
    auto getTotalTargets() -> uint16;
    auto getMagicBurstMessage() const -> xi::MsgBasic;
    auto getElement() -> xi::Element;
    auto getID() -> xi::Spell;
    auto getMPCost() -> uint16;
    auto getSkillType() -> xi::SkillType;
    auto getSpellGroup() -> xi::SpellGroup;
    auto getSpellFamily() -> xi::SpellFamily;
    auto getFlag() -> uint8;
    auto getLevel(xi::Job jobId) -> uint8;
    auto getCastTime() -> uint32;
    auto getPrimaryTargetID() -> uint32;
    auto getKnockback() const -> Knockback;
    auto isCritical() const -> bool;

    auto operator==(const CLuaSpell& other) const -> bool
    {
        return this->m_PLuaSpell == other.m_PLuaSpell;
    }

    static void Register();
};
