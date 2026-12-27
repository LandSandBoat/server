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

#include "ability_state.h"

#include "ability.h"
#include "action/action.h"
#include "ai/ai_container.h"
#include "common/utils.h"
#include "data/enums/msg_basic.h"
#include "enmity_container.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/pet_entity.h"
#include "lua/luautils.h"
#include "packets/s2c/0x028_battle2.h"
#include "packets/s2c/0x029_battle_message.h"
#include "petskill.h"
#include "recast_container.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "utils/charutils.h"
#include "zone/zone.h"

namespace
{

// Handle Blood Pacts and Ready distance checks separately.
// They come in as the final ability to be used through the packets but must pass the intermediary ability distance before triggering
// Examples:
// Predator Claws in packet -> PC must pass Blood Pact: Rage (20y) distance check
// Lamb Chop in packet -> PC must pass Ready (4y) distance check
auto PetSkillDistanceCheck(CCharEntity* PChar, CBaseEntity* PTarget, const CAbility* PAbility) -> bool
{
    auto*            PPet      = dynamic_cast<CPetEntity*>(PChar->PPet);
    const CPetSkill* PPetSkill = battleutils::GetPetSkill(std::to_underlying(PAbility->getID()));

    if (!PPet || !PPetSkill)
    {
        return false;
    }

    if (PPetSkill->isBloodPactRage() || PPetSkill->isBloodPactWard())
    {
        // Blood Pacts:
        // 1 - PC must be within 20y + hitboxes from target
        // 2 - Avatar must be within skill range + hitboxes from target
        if (PChar != PTarget && distance(PChar->loc.p, PTarget->loc.p) > 20.0f + PChar->modelHitboxSize + PTarget->modelHitboxSize)
        {
            return false;
        }

        if (distance(PPet->loc.p, PTarget->loc.p) > PPetSkill->getDistance() + PPet->modelHitboxSize + PTarget->modelHitboxSize)
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PTarget, 0, 0, xi::MsgBasic::TargetOutOfRange);
            return false;
        }
    }
    else if (PPetSkill->getMobSkillID() > 0)
    {
        // Jug pet skills:
        // 1 - PC must be within 4y + hitboxes from pet
        // 2 - Pet must be within skill range + hitboxes from enemy (if skill targets enemy)
        if (distance(PChar->loc.p, PPet->loc.p) > 4.0f + PChar->modelHitboxSize + PPet->modelHitboxSize)
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::TargetOutOfRange);
            return false;
        }

        if ((PPetSkill->getValidTargets() & xi::TargetType::Enemy) != xi::TargetType::None)
        {
            if (auto* PPetTarget = PPet->GetBattleTarget(); PPetTarget && distance(PPet->loc.p, PPetTarget->loc.p) > PPetSkill->getDistance() + PPet->modelHitboxSize + PPetTarget->modelHitboxSize)
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PPetTarget, 0, 0, xi::MsgBasic::TargetOutOfRange);
                return false;
            }
        }
    }

    return true;
}

} // namespace

CAbilityState::CAbilityState(xi::Badge<CState>, CBattleEntity* PEntity, const EntityId& target, const uint16 abilityid)
: CState(PEntity, target)
, m_PEntity(PEntity)
, m_abilityId(abilityid)
{
    // Capture constructor arguments into members and nothing else. All other logic goes into init().
}

auto CAbilityState::init() -> StateErrorOr<void>
{
    CAbility* PAbility = ability::GetAbility(static_cast<xi::JobAbility>(m_abilityId));

    if (!PAbility)
    {
        return Error{ std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, 0, 0, xi::MsgBasic::UnableToUseJa) };
    }
    auto* PTarget = m_PEntity->IsValidTarget(target(), PAbility->getValidTarget(), m_errorMsg);

    if (!PTarget || this->HasErrorMsg())
    {
        return refuseWithErrorMsg();
    }
    m_PAbility = std::make_unique<CAbility>(*PAbility);
    m_castTime = PAbility->getCastTime();

    if (m_castTime > 0s && CanUseAbility())
    {
        action_t action{
            .actorId    = m_PEntity->id,
            .actiontype = xi::ActionCategory::AbilityStart,
            .targets    = {
                {
                    .actorId = PTarget->id,
                    .results = {
                        {
                            .animation = ActionAnimation::SkillStart,
                            .param     = std::to_underlying(PAbility->getID()),
                            .messageID = xi::MsgBasic::ReadiesSkill2,
                        },
                    },
                },
            }
        };

        m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));
        m_PEntity->PAI->EventHandler.triggerListener("ABILITY_START", m_PEntity, PAbility);

        // face toward target
        battleutils::turnTowardsTarget(m_PEntity, PTarget);
    }
    else
    {
        m_PEntity->PAI->EventHandler.triggerListener("ABILITY_START", m_PEntity, PAbility);
    }

    return Success();
}

auto CAbilityState::GetAbility() const -> CAbility*
{
    return m_PAbility.get();
}

void CAbilityState::ApplyEnmity() const
{
    auto* PTarget = target().resolve();
    if (PTarget)
    {
        if ((m_PAbility->getValidTarget() & xi::TargetType::Enemy) != xi::TargetType::None && PTarget->allegiance != m_PEntity->allegiance)
        {
            if (PTarget->objtype == TYPE_MOB && !(m_PAbility->getCE() == 0 && m_PAbility->getVE() == 0))
            {
                CMobEntity* mob = static_cast<CMobEntity*>(PTarget);
                mob->PEnmityContainer->UpdateEnmity(m_PEntity, m_PAbility->getCE(), m_PAbility->getVE(), false, m_PAbility->getID() == xi::JobAbility::Charm);
                battleutils::ClaimMob(mob, m_PEntity);
            }
        }
        else if (PTarget->allegiance == m_PEntity->allegiance)
        {
            battleutils::GenerateInRangeEnmity(m_PEntity, m_PAbility->getCE(), m_PAbility->getVE());
        }
    }
}

auto CAbilityState::CanChangeState() -> bool
{
    return IsCompleted();
}

auto CAbilityState::Update(const timer::time_point tick) -> bool
{
    // Rotate towards target during ability
    if (m_castTime > 0s && tick < GetEntryTime() + m_castTime)
    {
        CBaseEntity* PTarget = target().resolve();
        if (PTarget)
        {
            battleutils::turnTowardsTarget(m_PEntity, PTarget);
        }
    }

    if (!IsCompleted() && tick > GetEntryTime() + m_castTime)
    {
        // A failed validity check exits immediately and doesn't serve out the animation lock.
        if (!CanUseAbility())
        {
            return true;
        }

        action_t action{};
        m_PEntity->OnAbility(*this, action);
        m_PEntity->PAI->EventHandler.triggerListener("ABILITY_USE", m_PEntity, target().resolve(), m_PAbility.get(), &action);
        // Only send packet if action was populated (e.g. interrupts return early)
        if (!action.targets.empty())
        {
            m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));
        }

        // Listeners can add targets to the action, which reallocates the list.
        const auto targetCount = action.targets.size();
        for (size_t i = 0; i < targetCount; ++i)
        {
            auto* PActionTarget = dynamic_cast<CBattleEntity*>(m_PEntity->loc.zone->GetEntityByID(action.targets[i].actorId));
            if (PActionTarget)
            {
                PActionTarget->PAI->EventHandler.triggerListener("ABILITY_TAKE", m_PEntity, PActionTarget, m_PAbility.get(), &action);
            }
        }

        m_animationLock = [&]() -> timer::duration
        {
            if (action.targets.empty() || action.targets.front().results.empty())
            {
                return battleutils::GetAnimationLock(m_PAbility->getActionType(), std::to_underlying(m_PAbility->getAnimationID())).value_or(0ms);
            }

            return battleutils::GetAnimationLock(action.actiontype, std::to_underlying(action.targets.front().results.front().animation)).value_or(0ms);
        }();

        Complete();
    }

    if (IsCompleted() && tick > GetEntryTime() + m_castTime + m_animationLock)
    {
        if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity))
        {
            PChar->m_charHistory.abilitiesUsed++;
        }
        m_PEntity->PAI->EventHandler.triggerListener("ABILITY_STATE_EXIT", m_PEntity, m_PAbility.get());
        return true;
    }

    return false;
}

auto CAbilityState::CanUseAbility() const -> bool
{
    CAbility*    PAbility = GetAbility();
    CBaseEntity* PTarget  = target().resolve();

    std::unique_ptr<CBasicPacket> errMsg;

    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity))
    {
        const bool isLuopanAbility = PAbility->getID() >= xi::JobAbility::ConcentricPulse && PAbility->getID() <= xi::JobAbility::RadialArcana;

        if (PChar->PRecastContainer->HasRecast(xi::RecastType::Ability, PAbility->getRecastId(), PAbility->getRecastTime()))
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::WaitLonger);
            return false;
        }

        if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Amnesia) ||
            (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Impairment) && (PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Impairment)->GetPower() == 0x01 || PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Impairment)->GetPower() == 0x03)) ||
            ((!PAbility->isPetAbility() || isLuopanAbility) && !charutils::hasAbility(PChar, std::to_underlying(PAbility->getID()))) ||
            (PAbility->isPetAbility() && PAbility->getID() >= xi::JobAbility::HealingRuby && !charutils::hasPetAbility(PChar, std::to_underlying(PAbility->getID()) - std::to_underlying(xi::JobAbility::HealingRuby))))
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToUseJa2);
            return false;
        }

        if (PTarget && PChar->IsValidTarget(PTarget->targid, PAbility->getValidTarget(), errMsg))
        {
            // TODO: Rework the way abilities and pet abilities are laid out so it can all go through the same block and have the pet special checks done in lua
            const CPetSkill* PPetSkill = PAbility->isPetAbility() ? battleutils::GetPetSkill(std::to_underlying(PAbility->getID())) : nullptr;
            if (PPetSkill && !isLuopanAbility && (PPetSkill->isBloodPactRage() || PPetSkill->isBloodPactWard() || PPetSkill->getMobSkillID() > 0))
            {
                if (!PetSkillDistanceCheck(PChar, PTarget, PAbility))
                {
                    return false;
                }
            }
            else if (PChar != PTarget && distance(PChar->loc.p, PTarget->loc.p) > PAbility->getRange() + PChar->modelHitboxSize + PTarget->modelHitboxSize)
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PTarget, 0, 0, xi::MsgBasic::TooFarAway);
                return false;
            }

            if (m_PEntity->loc.zone->CanUseMisc(xi::ZoneMisc::LosPlayerBlock) && !m_PEntity->CanSeeTarget(PTarget))
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PTarget, 0, 0, xi::MsgBasic::UnableToSeeTarget);
                return false;
            }

            CBaseEntity* PMsgTarget = PChar;
            int32        errNo      = luautils::OnAbilityCheck(PChar, PTarget, PAbility, &PMsgTarget);
            if (errNo != 0)
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PMsgTarget, std::to_underlying(PAbility->getID()), std::to_underlying(PAbility->getID()), static_cast<xi::MsgBasic>(errNo));
                return false;
            }
            return true;
        }
        return false;
    }
    else
    {
        bool   cancelAbility   = false;
        bool   hasAmnesia      = m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Amnesia);
        bool   hasImpairment   = m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Impairment);
        uint16 impairmentPower = hasImpairment ? m_PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Impairment)->GetPower() : 0;

        if (!PTarget)
        {
            cancelAbility = true;
        }

        if (hasAmnesia ||
            (hasImpairment && (impairmentPower == 0x01 || impairmentPower == 0x03)))
        {
            cancelAbility = true;
        }

        if (PTarget && m_PEntity->IsValidTarget(PTarget->targid, PAbility->getValidTarget(), errMsg))
        {
            if (m_PEntity != PTarget && distance(m_PEntity->loc.p, PTarget->loc.p) > PAbility->getRange() + m_PEntity->modelHitboxSize + PTarget->modelHitboxSize)
            {
                cancelAbility = true;
            }
        }

        if (cancelAbility)
        {
            return false;
        }

        // TODO: should luautils::OnAbilityCheck go here too?
    }
    return true;
}

auto CAbilityState::CanFollowPath() -> bool
{
    return true;
}

auto CAbilityState::CanInterrupt() -> bool
{
    return true;
}

void CAbilityState::Cleanup(timer::time_point tick)
{
}
