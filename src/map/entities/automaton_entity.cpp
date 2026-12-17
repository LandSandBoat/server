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

#include "automaton_entity.h"

#include "action/action.h"
#include "ai/ai_container.h"
#include "ai/controllers/automaton_controller.h"
#include "ai/states/magic_state.h"
#include "ai/states/mobskill_state.h"
#include "common/tracy.h"
#include "common/utils.h"
#include "data/enums/automaton_frame.h"
#include "data/enums/automaton_head.h"
#include "enmity_container.h"
#include "lua/luautils.h"
#include "recast_container.h"
#include "status_effect_container.h"
#include "utils/charutils.h"
#include "utils/mobutils.h"
#include "utils/puppetutils.h"

#include <algorithm>

CAutomatonEntity::CAutomatonEntity(xi::PetId petID)
: CPetEntity(xi::PetType::Automaton, petID)
{
    TracyZoneScoped;

    PAI->SetController(nullptr);
}

CAutomatonEntity::~CAutomatonEntity()
{
    TracyZoneScoped;
}

auto CAutomatonEntity::frame() const -> xi::AutomatonFrame
{
    return equip_.frame;
}

auto CAutomatonEntity::head() const -> xi::AutomatonHead
{
    return equip_.head;
}

auto CAutomatonEntity::attachment(const uint8 slotid) const -> uint8
{
    return equip_.attachments[slotid];
}

auto CAutomatonEntity::hasAttachment(const uint8 attachment) const -> bool
{
    return std::ranges::contains(equip_.attachments, attachment);
}

void CAutomatonEntity::setEquip(const AutomatonEquip& equip)
{
    equip_ = equip;
}

void CAutomatonEntity::burdenTick()
{
    for (auto&& burden : burden_)
    {
        if (burden > 0)
        {
            burden -= std::clamp<uint8>(1 + PMaster->getMod(xi::Mod::BURDEN_DECAY) + this->getMod(xi::Mod::BURDEN_DECAY), 1, burden);
        }
    }
}

auto CAutomatonEntity::burden() const -> const std::array<uint8, 8>&
{
    return burden_;
}

void CAutomatonEntity::setAllBurden(const uint8 burden)
{
    burden_.fill(burden);
}

void CAutomatonEntity::setBurdenArray(const std::array<uint8, 8> burdenArray)
{
    burden_ = burdenArray;
}

auto CAutomatonEntity::addBurden(const uint8 element, int8 burden) -> uint8
{
    // Handle Kenkonken Suppress Overload
    if (PMaster->getMod(xi::Mod::SUPPRESS_OVERLOAD) > 0)
    {
        // TODO: Retail research, this is a best guess
        burden /= 3;
    }

    burden_[element] = std::clamp(burden_[element] + burden, 0, 255);

    if (burden > 0)
    {
        // check for overload
        const int16 thresh = 30 + PMaster->getMod(xi::Mod::OVERLOAD_THRESH);
        if (burden_[element] > thresh)
        {
            if (xirand::GetRandomNumber(100) < (burden_[element] - thresh + 5))
            {
                // return overload duration
                return burden_[element] - thresh;
            }
        }
    }
    return 0;
}

auto CAutomatonEntity::overloadChance(const uint8 element) const -> uint8
{
    const int16 thresh = 30 + PMaster->getMod(xi::Mod::OVERLOAD_THRESH);

    return std::clamp(burden_[element] - thresh + 5, 0, 255);
}

void CAutomatonEntity::PostTick()
{
    auto pre_mask = updatemask;
    CPetEntity::PostTick();
    if (pre_mask && status != xi::Status::Disappear)
    {
        if (auto* PChar = dynamic_cast<CCharEntity*>(PMaster))
        {
            charutils::SendExtendedJobPackets(PChar);
        }
    }
}

void CAutomatonEntity::Die()
{
    if (PMaster != nullptr)
    {
        PMaster->StatusEffectContainer->RemoveAllManeuvers();
    }
    CPetEntity::Die();
}

auto CAutomatonEntity::ValidTarget(CBattleEntity* PInitiator, xi::TargetType targetFlags) -> bool
{
    if ((targetFlags & xi::TargetType::Player) != xi::TargetType::None && this == PInitiator)
    {
        return true;
    }
    return CPetEntity::ValidTarget(PInitiator, targetFlags);
}

void CAutomatonEntity::OnCastFinished(CMagicState& state, action_t& action)
{
    CMobEntity::OnCastFinished(state, action);

    auto* PSpell  = state.GetSpell();
    auto* PTarget = state.target().resolve<CBattleEntity>();

    PRecastContainer->Add(xi::RecastType::Magic, static_cast<xi::Recast>(PSpell->getID()), action.recast);

    if (PSpell->tookEffect())
    {
        puppetutils::TrySkillUP(this, xi::SkillType::AutomatonMagic, PTarget->GetMLevel());

        if (PTarget && PTarget->objtype == TYPE_MOB && PTarget->allegiance != xi::Allegiance::Player)
        {
            auto* PMob    = static_cast<CMobEntity*>(PTarget);
            auto* PMaster = dynamic_cast<CBattleEntity*>(this->PMaster);
            if (PMaster && dynamic_cast<const CCharEntity*>(PMaster) != nullptr)
            {
                PMob->PEnmityContainer->AddBaseEnmity(PMaster);
            }
        }
    }
}

void CAutomatonEntity::OnMobSkillFinished(CMobSkillState& state, action_t& action)
{
    CMobEntity::OnMobSkillFinished(state, action);

    auto* PSkill  = state.GetSkill();
    auto* PTarget = state.target().resolve<CBattleEntity>();

    if (PTarget && PTarget->objtype == TYPE_MOB && PTarget->allegiance != xi::Allegiance::Player)
    {
        auto* PMob    = static_cast<CMobEntity*>(PTarget);
        auto* PMaster = dynamic_cast<CBattleEntity*>(this->PMaster);
        if (PMaster && dynamic_cast<const CCharEntity*>(PMaster) != nullptr)
        {
            PMob->PEnmityContainer->AddBaseEnmity(PMaster);
        }
    }

    // Ranged attack skill up
    if (PSkill->getID() == xi::MobSkill::RangedAttackAutomaton && !PSkill->hasMissMsg())
    {
        puppetutils::TrySkillUP(this, xi::SkillType::AutomatonRanged, PTarget->GetMLevel());
    }

    // Weaponskill skill up - TODO: This should be able to happen on every hit of the weaponskill, but the fix isn't that simple at the moment.
    else if (PTarget && !PSkill->hasMissMsg() && std::ranges::contains(automaton::GetWeaponSkills(), PSkill->getID(), &xi::data::AutomatonWeaponSkillData::Id))
    {
        const auto skillType = [&]
        {
            if (frame() == xi::AutomatonFrame::Sharpshot)
            {
                return xi::SkillType::AutomatonRanged;
            }

            return xi::SkillType::AutomatonMelee;
        }();

        puppetutils::TrySkillUP(this, skillType, PTarget->GetMLevel());
    }
}

void CAutomatonEntity::Spawn()
{
    status = allegiance == xi::Allegiance::Mob ? xi::Status::Update : xi::Status::Normal;
    updatemask |= UPDATE_HP;
    PAI->Reset();
    PAI->EventHandler.triggerListener("SPAWN", this);
    animation = xi::Animation::None;
    m_OwnerID.clean();
    HideName(false);
    luautils::OnMobSpawn(this);
}
