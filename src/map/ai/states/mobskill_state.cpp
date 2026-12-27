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

#include "mobskill_state.h"

#include "action/action.h"
#include "action/interrupts.h"
#include "ai/ai_container.h"
#include "ai/helpers/targetfind.h"
#include "data/enums/action_category.h"
#include "data/enums/msg_basic.h"
#include "enmity_container.h"
#include "entities/battle_entity.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "enums/four_cc.h"
#include "lua/luautils.h"
#include "mobskill.h"
#include "monstrosity.h"
#include "packets/s2c/0x028_battle2.h"
#include "packets/s2c/0x029_battle_message.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "zone/zone.h"

CMobSkillState::CMobSkillState(xi::Badge<CState>, CBattleEntity* PEntity, const EntityId& target, const xi::MobSkill wsid, const Maybe<timer::duration> castTimeOverride, const Maybe<uint16> tpCostOverride)
: CState(PEntity, target)
, m_PEntity(PEntity)
, m_wsid(wsid)
, m_castTimeOverride(castTimeOverride)
, m_tpCostOverride(tpCostOverride)
, m_spentTP(0)
{
    // Capture constructor arguments into members and nothing else. All other logic goes into init().
}

auto CMobSkillState::init() -> StateErrorOr<void>
{
    auto* skill = battleutils::GetMobSkill(m_wsid);
    if (!skill)
    {
        return RefuseSilently();
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Amnesia, xi::StatusEffect::Impairment }))
    {
        return RefuseSilently();
    }

    // Self-centered AoE: validate mob can target itself, but keep original targid for allegiance
    const bool   isSelfCenteredAoE = skill->getAoe() == static_cast<uint8>(AOE_RADIUS::ATTACKER);
    const auto   validTargets      = isSelfCenteredAoE ? xi::TargetType::Self : skill->getValidTargets();
    const uint16 validateTargid    = isSelfCenteredAoE ? m_PEntity->targid : target().ActIndex;
    auto*        PTarget           = m_PEntity->IsValidTarget(validateTargid, validTargets, m_errorMsg);

    if (!PTarget || this->HasErrorMsg())
    {
        return refuseWithErrorMsg();
    }

    // target() still holds the original targid, not validateTargid. For self-centered AoE
    // that preserves the battle target for allegiance checks.
    m_PSkill = std::make_unique<CMobSkill>(*skill);

    if (m_castTimeOverride.has_value())
    {
        m_castTime = m_castTimeOverride.value();
    }
    else
    {
        m_castTime = m_PSkill->getActivationTime();
    }

    if (m_castTime > 0s)
    {
        // For self-centered AoE damaging moves, show battle target in readies message
        // For true self-target buffs (TARGET_SELF), show self
        const bool isSelfBuff    = skill->getValidTargets() == xi::TargetType::Self;
        auto*      PActionTarget = isSelfBuff ? m_PEntity : (isSelfCenteredAoE ? m_PEntity->GetBattleTarget() : target().resolve());
        if (!PActionTarget)
        {
            PActionTarget = m_PEntity;
        }

        auto targetID = PActionTarget ? PActionTarget->id : m_PEntity->id;

        if (dynamic_cast<const CCharEntity*>(m_PEntity) == nullptr && settings::get<bool>("map.HIDE_READIES_TARGET"))
        {
            targetID = m_PEntity->id;
        }

        action_t action{
            .actorId    = m_PEntity->id,
            .actiontype = xi::ActionCategory::SkillStart,
            .actionid   = static_cast<uint32_t>(FourCC::SkillUse),
            .targets    = {
                {
                    .actorId = targetID,
                    .results = {
                        {
                            .param     = std::to_underlying(m_PSkill->getID()),
                            .messageID = m_PSkill->hasFlag(xi::MobSkillFlag::NoStartMsg) ? xi::MsgBasic::None : xi::MsgBasic::ReadiesWs,
                        },
                    },
                },
            },
        };

        m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));

        // face toward target // TODO : add force param to turnTowardsTarget on certain TP moves like Petro Eyes
        battleutils::turnTowardsTarget(m_PEntity, PTarget);
    }
    m_PEntity->PAI->EventHandler.triggerListener("WEAPONSKILL_STATE_ENTER", m_PEntity, m_PSkill->getID());
    SpendCost();

    // Probably ok to do this for all skills, but there's no need
    // This allows instant mobskills to actually be instant by processing the first tick immediately
    if (m_castTime == 0s)
    {
        DoUpdate(GetEntryTime());
    }

    return Success();
}

auto CMobSkillState::GetSkill() const -> CMobSkill*
{
    return m_PSkill.get();
}

void CMobSkillState::SpendCost()
{
    if (!m_PSkill->isTpFreeSkill())
    {
        if (m_tpCostOverride.has_value())
        {
            // Monstrosity skills each cost a fixed amount rather than the whole TP bar, paid when the skill fires.
            m_spentTP = m_tpCostOverride.value();
        }
        else if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Sekkanoki))
        {
            m_spentTP = m_PEntity->addTP(-1000);
            m_PEntity->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Sekkanoki);
        }
        else if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::MeikyoShisui) &&
                 m_PEntity->GetLocalVar("[MeikyoShisui]MobSkillCount") > 0)
        {
            auto currentCount = m_PEntity->GetLocalVar("[MeikyoShisui]MobSkillCount") - 1;
            m_PEntity->SetLocalVar("[MeikyoShisui]MobSkillCount", currentCount);

            m_spentTP = 3000; // Unknown how mobs behave like this

            if (currentCount == 0)
            {
                m_PEntity->health.tp = 0;
            }
        }
        else
        {
            m_spentTP            = m_PEntity->health.tp;
            m_PEntity->health.tp = 0;
        }
    }
}

auto CMobSkillState::Update(const timer::time_point tick) -> bool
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

    if (m_PEntity && m_PEntity->isAlive() && (tick >= GetEntryTime() + m_castTime && !IsCompleted()))
    {
        // Check for stun/sleep/hysteria/etc at the moment of skill completion - Cleanup handles the interrupt
        if (m_PEntity->StatusEffectContainer->HasPreventActionEffect() || m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Hysteria))
        {
            return true;
        }

        // JP wiki: Meikyo Shisui makes one Monstrosity skill free.
        if (m_tpCostOverride.has_value() && m_spentTP > 0)
        {
            if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::MeikyoShisui))
            {
                m_PEntity->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::MeikyoShisui);
            }
            else if (m_PEntity->health.tp < m_spentTP)
            {
                // Meikyo Shisui wore off during the ready and the TP no longer covers the cost.
                if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity))
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToUseWeaponskill);
                }

                return true;
            }
            else
            {
                m_PEntity->addTP(-m_spentTP);
            }
        }

        action_t action{};
        m_PEntity->OnMobSkillFinished(*this, action);

        // Zero message ID
        if (m_PSkill->hasFlag(xi::MobSkillFlag::NoFinishMsg))
        {
            action.ForEachResult(
                [&](action_result_t& result)
                {
                    result.messageID = xi::MsgBasic::None;
                });
        }

        // Only send packet if action was populated (e.g. interrupts return early)
        if (!action.targets.empty())
        {
            m_skillSuccess = true;
            m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));

            if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity); PChar && PChar->m_PMonstrosity)
            {
                monstrosity::HandleMobSkillFired(PChar, m_PSkill->getID());
            }
        }

        // scripts can change the category or animation, so the lock is looked up from what was sent
        const auto animationLock = [&]() -> timer::duration
        {
            if (const auto overrideTime = m_PSkill->getAnimationTime())
            {
                return *overrideTime;
            }

            const auto animation = [&]
            {
                if (action.targets.empty() || action.targets.front().results.empty())
                {
                    return m_PSkill->getAnimationID();
                }

                return action.targets.front().results.front().animation;
            }();

            return battleutils::GetAnimationLock(action.actiontype, std::to_underlying(animation)).value_or(2000ms);
        }();

        m_finishTime = tick + animationLock;
        Complete();
    }

    if (!m_PEntity)
    {
        ShowError("CMobSkillState: m_Pentity is nullptr");
        return false;
    }

    if (IsCompleted() && tick > m_finishTime)
    {
        auto* PTarget = target().resolve();
        if (m_skillSuccess && PTarget && PTarget->objtype == TYPE_MOB && PTarget != m_PEntity && m_PEntity->allegiance == xi::Allegiance::Player)
        {
            bool withMaster = m_PEntity->objtype == TYPE_PET || (m_PEntity->objtype == TYPE_MOB && m_PEntity->isCharmed);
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
        }

        return true;
    }
    return false;
}

void CMobSkillState::Cleanup(timer::time_point tick)
{
    if (!m_PEntity)
    {
        return;
    }

    // Interrupted.
    if (!IsCompleted())
    {
        ActionInterrupts::AbilityInterrupt(m_PEntity);
        reduceTpOnInterrupt();
    }

    // Not interrupted.
    else
    {
        if (const auto finalAnimationSub = m_PSkill->getFinalAnimationSub(); m_PEntity->isAlive() && finalAnimationSub.has_value())
        {
            m_PEntity->animationsub = *finalAnimationSub;
            m_PEntity->updatemask |= UPDATE_COMBAT;
        }

        luautils::OnMobSkillFinalize(m_PEntity, m_PSkill.get());
    }

    // Call listener. Feed skill result.
    if (m_PEntity->isAlive())
    {
        m_PEntity->PAI->EventHandler.triggerListener("WEAPONSKILL_STATE_EXIT", m_PEntity, m_PSkill->getID(), IsCompleted());
    }
}

void CMobSkillState::reduceTpOnInterrupt() const
{
    // A fixed-cost skill pays when it fires, so an interrupted one has nothing to give back.
    if (m_tpCostOverride.has_value())
    {
        return;
    }

    if (m_PEntity && m_PEntity->isAlive())
    {
        // On retail testing, mobs lose 33% of their TP at 2900 or higher TP
        // But lose 25% at < 2900 TP.
        // Testing was done via charm on a steelshell, methodology was the following on BST/DRK with a scythe
        // charm -> build tp -> leave -> stun -> interrupt TP move with weapon bash -> charm and check TP. Note that weapon bash incurs damage and thus adds TP.
        // Note: this is very incomplete. Further testing shows that other statuses also reduce TP but in addition it seems that specific mobskills may reduce TP more or less than these numbers
        // Thus while incomplete, is better than nothing.
        if (m_PEntity->StatusEffectContainer && m_PEntity->StatusEffectContainer->HasPreventActionEffect() && !m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::MeikyoShisui))
        {
            const auto refundedTP = [&]() -> int16
            {
                if (m_spentTP >= 2900)
                {
                    return static_cast<int16>(std::round(m_spentTP / 3.0f));
                }

                return static_cast<int16>(std::floor(0.25f * m_spentTP));
            }();

            m_PEntity->health.tp = refundedTP;
        }
    }
}

auto CMobSkillState::GetSpentTP() const -> int16
{
    return m_spentTP;
}

auto CMobSkillState::CanChangeState() -> bool
{
    return false;
}

auto CMobSkillState::CanFollowPath() -> bool
{
    return false;
}

auto CMobSkillState::CanInterrupt() -> bool
{
    return true;
}
