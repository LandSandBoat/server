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

#include "mobskill.h"

#include "data/enums/msg_basic.h"
#include "enums/action/knockback.h"

CMobSkill::CMobSkill(const xi::MobSkill id)
: m_ID(id)
, m_TotalTargets(1)
, m_primaryTargetID(0)
, m_Param(0)
, m_AnimID(0)
, m_Aoe(0)
, m_AoeRadius(0)
, m_Distance(0)
, m_Flag(xi::MobSkillFlag::None)
, m_ValidTarget(xi::TargetType::None)
, m_ActivationTime(0s)
, m_Message(xi::MsgBasic::None)
, m_TP(0)
, m_HP(0)
, m_HPP(0)
, m_knockback(Knockback::None)
, m_primarySkillchain(0)
, m_secondarySkillchain(0)
, m_tertiarySkillchain(0)
{
}

auto CMobSkill::hasMissMsg() const -> bool
{
    return m_Message == xi::MsgBasic::JaMiss ||
           m_Message == xi::MsgBasic::SkillMiss ||
           m_Message == xi::MsgBasic::SkillNoEffect ||
           m_Message == xi::MsgBasic::ShadowAbsorb ||
           m_Message == xi::MsgBasic::TargetAnticipates ||
           m_Message == xi::MsgBasic::RangedAttackMiss;
}

auto CMobSkill::isAoE() const -> bool
{
    // 0 -> single target
    // 1 -> AOE around mob
    // 2 -> AOE around target
    return m_Aoe > 0 && m_Aoe < 4;
}

auto CMobSkill::isConal() const -> bool
{
    // 4 -> Conal
    // 8 -> Conal from mob centered on target
    return m_Aoe == 4 || m_Aoe == 8;
}

auto CMobSkill::isSingle() const -> bool
{
    return m_Aoe == 0;
}

auto CMobSkill::isTpFreeSkill() const -> bool
{
    // Do not remove users TP when using the skill
    return hasFlag(xi::MobSkillFlag::NoTpCost);
}

auto CMobSkill::isAstralFlow() const -> bool
{
    return hasFlag(xi::MobSkillFlag::AstralFlow);
}

auto CMobSkill::isBloodPactRage() const -> bool
{
    // means it is a BP Rage
    return hasFlag(xi::MobSkillFlag::BloodpactRage);
}

auto CMobSkill::isBloodPactWard() const -> bool
{
    // means it is a BP Ward
    return hasFlag(xi::MobSkillFlag::BloodpactWard);
}

void CMobSkill::setID(const xi::MobSkill id)
{
    m_ID = id;
}

void CMobSkill::setMsg(xi::MsgBasic msg)
{
    m_Message = msg;
}

void CMobSkill::setTargets(const std::vector<CBattleEntity*>& targets)
{
    m_Targets = targets;
}

void CMobSkill::setTotalTargets(uint16 targets)
{
    m_TotalTargets = targets;
}

void CMobSkill::setPrimaryTargetID(uint32 targid)
{
    m_primaryTargetID = targid;
}

void CMobSkill::setAnimationID(uint16 animID)
{
    m_AnimID = animID;
}

auto CMobSkill::getName() -> const std::string&
{
    return m_name;
}

void CMobSkill::setName(const std::string& name)
{
    m_name = name;
}

void CMobSkill::setAoe(uint8 aoe)
{
    m_Aoe = aoe;
}

void CMobSkill::setAoeRadius(float aoeRadius)
{
    m_AoeRadius = aoeRadius;
}

void CMobSkill::setDistance(float distance)
{
    m_Distance = distance;
}

void CMobSkill::setFlag(const xi::MobSkillFlag flag)
{
    m_Flag = flag;
}

void CMobSkill::setTP(int16 tp)
{
    m_TP = tp;
}

// Stores the Monsters HP as it was at the start of mobskill
auto CMobSkill::setHP(int32 hp) -> void
{
    m_HP = hp;
}

// Stores the Monsters HP% as it was at the start of mobskill
void CMobSkill::setHPP(uint8 hpp)
{
    m_HPP = hpp;
}

void CMobSkill::setAnimationTime(timer::duration AnimationTime)
{
    m_AnimationTime = AnimationTime;
}

void CMobSkill::setActivationTime(timer::duration ActivationTime)
{
    m_ActivationTime = ActivationTime;
}

void CMobSkill::setValidTargets(xi::TargetType targ)
{
    m_ValidTarget = targ;
}

auto CMobSkill::getID() const -> xi::MobSkill
{
    return m_ID;
}

auto CMobSkill::getAnimationID() const -> ActionAnimation
{
    return static_cast<ActionAnimation>(m_AnimID);
}

auto CMobSkill::getTP() const -> int16
{
    return m_TP;
}

// Retrieves the Monsters HP as it was at the start of mobskill
auto CMobSkill::getHP() const -> int32
{
    return m_HP;
}

// Retrieves the Monsters HP% as it was at the start of mobskill
auto CMobSkill::getHPP() const -> uint8
{
    return m_HPP;
}

auto CMobSkill::getTargets() const -> const std::vector<CBattleEntity*>&
{
    return m_Targets;
}

auto CMobSkill::getTotalTargets() const -> uint16
{
    return m_TotalTargets;
}

auto CMobSkill::getPrimaryTargetID() const -> uint32
{
    return m_primaryTargetID;
}

void CMobSkill::setFinalAnimationSub(uint8 newAnimationSub)
{
    m_FinalAnimationSub = newAnimationSub;
}

auto CMobSkill::getFinalAnimationSub() -> Maybe<uint8>
{
    return m_FinalAnimationSub;
}

auto CMobSkill::getMsg() const -> xi::MsgBasic
{
    return m_Message;
}

auto CMobSkill::getMsgForAction() const -> uint16
{
    return std::to_underlying(getID());
}

auto CMobSkill::hasFlag(const xi::MobSkillFlag flag) const -> bool
{
    return (m_Flag & flag) != xi::MobSkillFlag::None;
}

auto CMobSkill::getAoe() const -> uint8
{
    return m_Aoe;
}

auto CMobSkill::getDistance() const -> float
{
    return m_Distance;
}

auto CMobSkill::getRadius() const -> float
{
    // Lets check if the radius is 0 to default the values if the skill is AOE and the radius is still set to 0
    if (m_AoeRadius <= 0)
    {
        if (m_Aoe == 2) // If its a targeted AOE skill
        {
            return 8; // Keep the original 8 radius as defaulted
        }
        else
        {
            return m_Distance; // Return the base distance check as default
        }
    }

    return m_AoeRadius;
}

auto CMobSkill::getParam() const -> int16
{
    return m_Param;
}

auto CMobSkill::getKnockback() const -> Knockback
{
    return m_knockback;
}

auto CMobSkill::isDamageMsg() const -> bool
{
    return m_Message == xi::MsgBasic::JaDamage ||
           m_Message == xi::MsgBasic::Damage ||
           m_Message == xi::MsgBasic::UsesSkillHpDrained ||
           m_Message == xi::MsgBasic::UsesAbilityResistsDamage ||
           m_Message == xi::MsgBasic::SkillDrainMp ||
           m_Message == xi::MsgBasic::UsesSkillTpDrained ||
           m_Message == xi::MsgBasic::TargetTakesDamage;
}

void CMobSkill::setParam(int16 value)
{
    m_Param = value;
}

void CMobSkill::setKnockback(const Knockback knockback)
{
    m_knockback = knockback;
}

auto CMobSkill::getValidTargets() const -> xi::TargetType
{
    return m_ValidTarget;
}

auto CMobSkill::getAnimationTime() const -> Maybe<timer::duration>
{
    return m_AnimationTime;
}

auto CMobSkill::getActivationTime() const -> timer::duration
{
    return m_ActivationTime;
}

auto CMobSkill::getPrimarySkillchain() const -> uint8
{
    return m_primarySkillchain;
}

auto CMobSkill::getSecondarySkillchain() const -> uint8
{
    return m_secondarySkillchain;
}

auto CMobSkill::getTertiarySkillchain() const -> uint8
{
    return m_tertiarySkillchain;
}

void CMobSkill::setPrimarySkillchain(uint8 skillchain)
{
    m_primarySkillchain = skillchain;
}

void CMobSkill::setSecondarySkillchain(uint8 skillchain)
{
    m_secondarySkillchain = skillchain;
}

void CMobSkill::setTertiarySkillchain(uint8 skillchain)
{
    m_tertiarySkillchain = skillchain;
}

auto CMobSkill::getAttackType() const -> xi::AttackType
{
    return m_attackType;
}

void CMobSkill::setAttackType(const xi::AttackType attackType)
{
    m_attackType = attackType;
}

auto CMobSkill::isCritical() const -> bool
{
    return m_isCritical;
}

void CMobSkill::setCritical(const bool isCritical)
{
    m_isCritical = isCritical;
}
