/*
===========================================================================

  Copyright (c) 2022 LandSandBoat Dev Team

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

#include "petskill_state.h"

#include "action/action.h"
#include "action/interrupts.h"
#include "ai/ai_container.h"
#include "data/enums/msg_basic.h"
#include "enmity_container.h"
#include "entities/char_entity.h"
#include "entities/pet_entity.h"
#include "enums/four_cc.h"
#include "packets/s2c/0x028_battle2.h"
#include "petskill.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "utils/petutils.h"
#include "zone/zone.h"

CPetSkillState::CPetSkillState(xi::Badge<CState>, CPetEntity* PEntity, const EntityId& target, uint16 wsid)
: CState(PEntity, target)
, m_PEntity(PEntity)
, m_wsid(wsid)
, m_spentTP(0)
{
    // Capture constructor arguments into members and nothing else. All other logic goes into init().
}

auto CPetSkillState::init() -> StateErrorOr<void>
{
    auto* skill = battleutils::GetPetSkill(m_wsid);
    if (!skill)
    {
        return RefuseSilently();
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Amnesia, xi::StatusEffect::Impairment }))
    {
        return RefuseSilently();
    }

    const auto* PTarget = m_PEntity->IsValidTarget(target(), skill->getValidTargets(), m_errorMsg);

    if (!PTarget || this->HasErrorMsg())
    {
        return refuseWithErrorMsg();
    }

    m_PSkill = std::make_unique<CPetSkill>(*skill);

    m_castTime = m_PSkill->getActivationTime();

    auto targetID = PTarget->id;

    if (settings::get<bool>("map.HIDE_READIES_TARGET"))
    {
        targetID = m_PEntity->id;
    }

    if (m_castTime > 0s)
    {
        action_t action{
            .actorId    = m_PEntity->id,
            .actiontype = xi::ActionCategory::SkillStart,
            .actionid   = static_cast<uint32_t>(FourCC::SkillUse),
            .targets    = {
                {
                    .actorId = targetID,
                    .results = {
                        {
                            .param     = m_PSkill->getMobSkillID() > 0 ? m_PSkill->getMobSkillID() : m_PSkill->getID(),
                            .messageID = m_PSkill->getMobSkillID() > 0 ? xi::MsgBasic::ReadiesWs : xi::MsgBasic::ReadiesSkill2,
                        },
                    },
                },
            },
        };

        m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));

        // Wyverns immediately emit a skill interrupt packet.
        // This looks like a hack but is retail accurate.
        if (m_PEntity->getPetType() == xi::PetType::Wyvern && m_PEntity->getMod(xi::Mod::WYVERN_SHOW_READYING) == 0)
        {
            ActionInterrupts::WyvernSkillReady(m_PEntity);
        }
    }
    m_PEntity->PAI->EventHandler.triggerListener("WEAPONSKILL_STATE_ENTER", m_PEntity, m_PSkill->getID());
    SpendCost();

    return Success();
}

auto CPetSkillState::GetPetSkill() const -> CPetSkill*
{
    return m_PSkill.get();
}

void CPetSkillState::SpendCost()
{
    if (!m_PSkill->isTpFreeSkill())
    {
        m_spentTP            = m_PEntity->health.tp;
        m_PEntity->health.tp = 0;
    }
}

auto CPetSkillState::Update(const timer::time_point tick) -> bool
{
    // Reset the state for the current skill attempt
    m_skillSuccess = false;

    // Rotate towards target during ability // TODO : add force param to turnTowardsTarget on certain TP moves like Petro Eyes
    if (m_castTime > 0s && tick < GetEntryTime() + m_castTime)
    {
        if (CBaseEntity* PTarget = target().resolve())
        {
            battleutils::turnTowardsTarget(m_PEntity, PTarget);
        }
    }

    if (m_PEntity && m_PEntity->isAlive() && (tick > GetEntryTime() + m_castTime && !IsCompleted()))
    {
        // Check for stun/sleep/hysteria/etc at the moment of skill completion - Cleanup handles the interrupt
        if (m_PEntity->StatusEffectContainer->HasPreventActionEffect() || m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Hysteria))
        {
            return true;
        }

        action_t action{};
        m_PEntity->OnPetSkillFinished(*this, action);
        // Only send packet if action was populated (e.g. interrupts return early)
        if (!action.targets.empty())
        {
            m_skillSuccess = true;
            m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));
        }

        const auto animationLock = [&]() -> timer::duration
        {
            if (action.targets.empty() || action.targets.front().results.empty())
            {
                return battleutils::GetAnimationLock(m_PSkill->getSkillFinishCategory(), std::to_underlying(m_PSkill->getAnimationID())).value_or(0ms);
            }

            return battleutils::GetAnimationLock(action.actiontype, std::to_underlying(action.targets.front().results.front().animation)).value_or(0ms);
        }();

        m_finishTime = tick + animationLock;
        Complete();
    }

    if (!m_PEntity)
    {
        ShowError("CPetSkillState: m_Pentity is nullptr");
        return false;
    }

    if (IsCompleted() && tick > m_finishTime)
    {
        auto* PTarget = target().resolve();
        if (m_skillSuccess && PTarget && PTarget->objtype == TYPE_MOB && PTarget != m_PEntity && m_PEntity->allegiance != PTarget->allegiance)
        {
            // This generates enmity for the master when using a pet skill, excluding Automatons.
            // All player pets will generate base enmity for the master, which is retail accurate.
            bool withMaster = m_PEntity->objtype == TYPE_PET;
            static_cast<CMobEntity*>(PTarget)->PEnmityContainer->UpdateEnmity(m_PEntity, 0, 0, withMaster);
        }

        if (auto* PSummoner = dynamic_cast<CCharEntity*>(m_PEntity->PMaster); m_PEntity->objtype == TYPE_PET && PSummoner && (m_PSkill->isBloodPactRage() || m_PSkill->isBloodPactWard()))
        {
            if (PSummoner->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::AvatarsFavor))
            {
                auto power = PSummoner->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::AvatarsFavor)->GetPower();
                // Retail: Power is gained for BP use
                auto levelGained = m_PSkill->isBloodPactRage() ? 3 : 2;
                power += levelGained;
                PSummoner->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::AvatarsFavor)->SetPower(std::max<uint16>(power, 11));
            }

            if (PTarget && m_PEntity->getPetType() == xi::PetType::Avatar && m_PEntity->petID() != xi::PetId::Alexander && m_PEntity->petID() != xi::PetId::Atomos)
            {
                auto* PBattleTarget = dynamic_cast<CBattleEntity*>(PTarget);
                if (PBattleTarget &&
                    PBattleTarget->isAlive() &&
                    PBattleTarget->objtype == TYPE_MOB &&
                    PBattleTarget->allegiance != m_PEntity->allegiance)
                {
                    // Re-engage the target after blood pact
                    m_PEntity->PAI->Engage(PTarget->entityId());
                }
            }
        }
        return true;
    }
    return false;
}

void CPetSkillState::Cleanup(timer::time_point tick)
{
    if (!m_PEntity)
    {
        return;
    }

    // Interrupted.
    if (!IsCompleted())
    {
        ActionInterrupts::AbilityInterrupt(m_PEntity);
    }

    // Not interrupted.
    else
    {
        if (const auto finalAnimationSub = m_PSkill->getFinalAnimationSub(); m_PEntity->isAlive() && finalAnimationSub.has_value())
        {
            m_PEntity->animationsub = *finalAnimationSub;
            m_PEntity->updatemask |= UPDATE_COMBAT;
        }

        // luautils::OnMobSkillFinalize(m_PEntity, m_PSkill.get());
    }

    // Call listener. Feed skill result.
    if (m_PEntity->isAlive())
    {
        m_PEntity->PAI->EventHandler.triggerListener("WEAPONSKILL_STATE_EXIT", m_PEntity, m_PSkill->getID(), IsCompleted());
    }
}

auto CPetSkillState::GetSpentTP() const -> int16
{
    return m_spentTP;
}

auto CPetSkillState::CanChangeState() -> bool
{
    return false;
}

auto CPetSkillState::CanFollowPath() -> bool
{
    return false;
}

auto CPetSkillState::CanInterrupt() -> bool
{
    return true;
}
