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

#include "range_state.h"

#include "enums/four_cc.h"

#include "action/action.h"
#include "action/interrupts.h"
#include "ai/ai_container.h"
#include "common/settings.h"
#include "data/enums/action_category.h"
#include "data/enums/msg_basic.h"
#include "entities/char_entity.h"
#include "entities/trust_entity.h"
#include "items/item_weapon.h"
#include "packets/s2c/0x028_battle2.h"
#include "packets/s2c/0x029_battle_message.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "utils/charutils.h"
#include "zone/zone.h"

CRangeState::CRangeState(xi::Badge<CState>, CBattleEntity* PEntity, const EntityId& target)
: CState(PEntity, target)
, m_PEntity(PEntity)
{
    // Capture constructor arguments into members and nothing else. All other logic goes into init().
}

auto CRangeState::init() -> StateErrorOr<void>
{
    auto* PTarget = m_PEntity->IsValidTarget(target(), xi::TargetType::Enemy, m_errorMsg);

    if (!PTarget || this->HasErrorMsg())
    {
        return refuseWithErrorMsg();
    }

    // Configured in main : Default is 500ms
    m_freePhaseTimePlayer = std::chrono::milliseconds(settings::get<uint32>("main.RANGED_ATTACK_FREE_PHASE_DELAY"));

    if (!CanUseRangedAttack(PTarget, false))
    {
        return refuseWithErrorMsg();
    }

    if (distance(m_PEntity->loc.p, PTarget->loc.p) > m_PEntity->GetRangedAttackRange())
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, 0, 0, xi::MsgBasic::TooFarAway);
        return refuseWithErrorMsg();
    }

    // https://www.bg-wiki.com/ffxi/Delay#Ranged_Delay
    // GetRangedDelayReduction is 2 of the 3 steps of `Ranged Weapon Delay x (1 - Snapshot) x (1 - Velocity Shot) x (1 - Rapid Shot)`
    // If Rapid Shot fires it will do the third multiplicative step
    auto delay = m_PEntity->GetRangedWeaponDelay(false);
    delay      = battleutils::GetRangedDelayReduction(m_PEntity, delay);

    // Rapid Shot
    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity); PChar || m_PEntity->objtype == TYPE_TRUST)
    {
        const CItemWeapon* weapon     = dynamic_cast<CItemWeapon*>(m_PEntity->m_Weapons[SLOT_RANGED]);
        const CItemWeapon* ammo       = dynamic_cast<CItemWeapon*>(m_PEntity->m_Weapons[SLOT_AMMO]);
        const bool         isThrowing = (weapon && weapon->isThrowing()) || (ammo && ammo->isThrowing());
        // Do not apply Rapid Shot to throwing weapons (Covers both Chakrams and Shurikens)
        if (!isThrowing)
        {
            auto chance{ m_PEntity->getMod(xi::Mod::RAPID_SHOT) };

            if (PChar)
            {
                chance += PChar->PMeritPoints->GetMeritValue(xi::Merit::RapidShotRate, PChar);
            }

            // Don't bother if we cant even proc
            if (chance > 0)
            {
                if (xirand::GetRandomNumber(100) < chance)
                {
                    // reduce delay by 2-50%
                    // https://www.bg-wiki.com/ffxi/Rapid_Shot
                    // https://www.ffxiah.com/forum/topic/49806/ranger-firing-range-testing/4/#3233650
                    delay       = (int16)(delay * (1.0f - xirand::GetRandomNumber<uint16>(2, 50) / 100.0f));
                    m_rapidShot = true;
                }
            }
        }
    }

    if (m_PEntity->objtype == TYPE_MOB)
    {
        // Mobs have different delay returns for pulling out their weapon
        m_returnWeaponDelay = 2850ms;

        if (distance(m_PEntity->loc.p, PTarget->loc.p) <= m_PEntity->GetMeleeRange(PTarget))
        {
            m_freePhaseTimeMob = 6500ms + std::chrono::milliseconds(xirand::GetRandomNumber(0, 1500)); // Seems to have a random factor on to when it can shoot next. 1 or 2 melee auto attacks
        }
    }

    m_aimTime  = std::chrono::milliseconds(delay);
    m_startPos = m_PEntity->loc.p;

    action_t action{
        .actorId    = m_PEntity->id,
        .actiontype = xi::ActionCategory::RangedStart,
        .actionid   = static_cast<uint32_t>(FourCC::RangedStart),
        .targets    = {
            {
                .actorId = m_PEntity->id,
                .results = {
                    {
                        // Empty result
                    },
                },
            },
        },
    };

    m_PEntity->PAI->EventHandler.triggerListener("RANGE_START", m_PEntity, &action);
    m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));

    return Success();
}

void CRangeState::SpendCost() const
{
}

auto CRangeState::CanChangeState() -> bool
{
    return false;
}

auto CRangeState::Update(const timer::time_point tick) -> bool
{
    if (m_PEntity && m_PEntity->isAlive() && (tick > GetEntryTime() + m_aimTime && !IsCompleted()))
    {
        auto* PTarget = m_PEntity->IsValidTarget(target(), xi::TargetType::Enemy, m_errorMsg);

        CanUseRangedAttack(PTarget, true);

        if (HasMoved())
        {
            m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, 0, 0, xi::MsgBasic::MoveAndInterrupt);
        }

        action_t action{};
        auto*    cast_errorMsg = dynamic_cast<GP_SERV_COMMAND_BATTLE_MESSAGE*>(m_errorMsg.get());

        // Target is untargetable (e.g., Super Jump, Worm roaming, Antlion burrowing etc.)
        if (PTarget && PTarget->PAI->IsUntargetable())
        {
            InterruptRangedAttack(action);
        }
        else if (m_errorMsg && (!cast_errorMsg || cast_errorMsg->getMessageId() != xi::MsgBasic::CannotSee))
        {
            if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity))
            {
                PChar->pushPacket(m_errorMsg->copy());
            }
            InterruptRangedAttack(action);
        }
        else
        {
            m_errorMsg.reset();

            if (!PTarget || distance(m_PEntity->loc.p, PTarget->loc.p) > m_PEntity->GetRangedAttackRange())
            {
                m_isOutOfRange = true;
            }

            m_PEntity->OnRangedAttack(*this, action);
            // Only send packet if action was populated (e.g. interrupts return early)
            if (!action.targets.empty())
            {
                m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));
            }
            m_PEntity->PAI->EventHandler.triggerListener("RANGE_STATE_EXIT", m_PEntity, PTarget, &action);
        }

        Complete();
    }

    if (IsCompleted() && tick > GetEntryTime() + m_aimTime + m_returnWeaponDelay)
    {
        if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity))
        {
            PChar->m_LastRangedAttackTime = GetEntryTime() + m_aimTime + m_returnWeaponDelay;
        }
        else if (auto* PMob = dynamic_cast<CMobEntity*>(m_PEntity))
        {
            PMob->m_LastRangedAttackTime = GetEntryTime() + m_aimTime + m_freePhaseTimeMob;
        }
        return true;
    }

    return false;
}

void CRangeState::Cleanup(timer::time_point tick)
{
}

auto CRangeState::CanUseRangedAttack(CBattleEntity* PTarget, const bool isEndOfAttack) -> bool
{
    if (!PTarget)
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, 0, 0, xi::MsgBasic::CannotAttackTarget);
        return false;
    }

    if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity))
    {
        CItemWeapon* PRanged = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));
        CItemWeapon* PAmmo   = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));

        if (!((PRanged && PRanged->isType(ITEM_WEAPON)) || (PAmmo && PAmmo->isThrowing())))
        {
            m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::NoRangedWeapon);
            return false;
        }

        auto SkillType = PRanged ? PRanged->getSkillType() : PAmmo->getSkillType();

        switch (SkillType)
        {
            case xi::SkillType::Throwing:
            {
                // remove barrage, doesn't work here
                PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Barrage);
                break;
            }
            case xi::SkillType::Archery:
            case xi::SkillType::Marksmanship:
            {
                PRanged = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));
                if (PRanged != nullptr && PRanged->isType(ITEM_WEAPON))
                {
                    break;
                }
                else
                {
                    m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::NoRangedWeapon);
                    return false;
                }
            }
            default:
            {
                m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::NoRangedWeapon);
                return false;
            }
        }
    }

    if (!facing(m_PEntity->loc.p, PTarget->loc.p, 64))
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, 0, 0, xi::MsgBasic::CannotSee);
        return false;
    }

    if (!isEndOfAttack && !m_PEntity->CanSeeTarget(PTarget))
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, 0, 0, xi::MsgBasic::CannotPerform);
        return false;
    }

    // make sure player is waiting the appropriate time between ranged attacks
    if (auto PChar = dynamic_cast<CCharEntity*>(m_PEntity))
    {
        if (m_PEntity->PAI->getTick() - PChar->m_LastRangedAttackTime < m_freePhaseTimePlayer)
        {
            m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, 0, 0, xi::MsgBasic::WaitLonger);
            return false;
        }
    }

    const auto anim = m_PEntity->animation;
    if (anim != xi::Animation::None && anim != xi::Animation::Attack)
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, 0, 0, xi::MsgBasic::CannotPerform);
        return false;
    }

    return true;
}

void CRangeState::InterruptRangedAttack(action_t& action)
{
    // reset aim time so interrupted players only have to wait the correct 2s until next shot
    m_aimTime = 0s;
    ActionInterrupts::RangedInterrupt(m_PEntity);
    m_PEntity->PAI->EventHandler.triggerListener("RANGE_STATE_EXIT", m_PEntity, nullptr, &action);
}

auto CRangeState::HasMoved() const -> bool
{
    if (dynamic_cast<const CCharEntity*>(m_PEntity) == nullptr)
    {
        return false;
    }

    float charDistance = distance(m_startPos, m_PEntity->loc.p, true);

    return charDistance > 0.3;
}

auto CRangeState::IsRapidShot() const -> bool
{
    return m_rapidShot;
}

auto CRangeState::IsOutOfRange() const -> bool
{
    return m_isOutOfRange;
}

auto CRangeState::CanFollowPath() -> bool
{
    return false;
}

auto CRangeState::CanInterrupt() -> bool
{
    return true;
}
