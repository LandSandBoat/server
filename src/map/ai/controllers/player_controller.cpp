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

#include "player_controller.h"

#include "ability.h"
#include "ai/ai_container.h"
#include "data/enums/msg_basic.h"
#include "entities/char_entity.h"
#include "items/item_weapon.h"
#include "latent_effect_container.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x058_assist.h"
#include "recast_container.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "utils/charutils.h"
#include "weapon_skill.h"

CPlayerController::CPlayerController(CCharEntity* character)
: CController(character)
{
}

CPlayerController::~CPlayerController() = default;

auto CPlayerController::Tick(timer::time_point /*tick*/) -> Task<void>
{
    co_return;
}

auto CPlayerController::Cast(const EntityId target, xi::Spell spellid) -> bool
{
    auto* PChar = static_cast<CCharEntity*>(POwner);
    if (canAct() && !PChar->PRecastContainer->HasRecast(xi::RecastType::Magic, static_cast<xi::Recast>(spellid), 0s))
    {
        if (const auto PTarget = target.resolve<CBattleEntity>(); PTarget && PTarget->PAI->IsUntargetable())
        {
            return false;
        }

        return CController::Cast(target, spellid);
    }

    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToCast);
    return false;
}

auto CPlayerController::Engage(const EntityId& target) -> bool
{
    // TODO: pet engage/disengage
    std::unique_ptr<CBasicPacket> errMsg;
    auto*                         PChar   = static_cast<CCharEntity*>(POwner);
    auto*                         PTarget = PChar->IsValidTarget(target, xi::TargetType::Enemy, errMsg);

    if (PTarget)
    {
        if (distance(PChar->loc.p, PTarget->loc.p) < 30)
        {
            if (timer::now() >= m_engageLockedUntil)
            {
                if (CController::Engage(target))
                {
                    PChar->PLatentEffectContainer->CheckLatentsWeaponDraw(true);
                    PChar->pushPacket<GP_SERV_COMMAND_ASSIST>(PChar, PTarget);
                    return true;
                }
            }
            else
            {
                errMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PTarget, 0, 0, xi::MsgBasic::WaitLonger);
            }
        }
        else
        {
            errMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PTarget, 0, 0, xi::MsgBasic::TooFarAway);
        }
    }
    if (errMsg)
    {
        PChar->HandleErrorMessage(errMsg);
    }
    return false;
}

auto CPlayerController::ChangeTarget(const EntityId& target) -> bool
{
    return CController::ChangeTarget(target);
}

auto CPlayerController::Disengage() -> bool
{
    return CController::Disengage();
}

auto CPlayerController::WeaponSkill(EntityId target, uint16 wsid) -> bool
{
    auto* PChar = static_cast<CCharEntity*>(POwner);
    if (canAct() && PChar->PAI->CanChangeState())
    {
        // TODO: put all this in weaponskill_state
        CWeaponSkill* PWeaponSkill = battleutils::GetWeaponSkill(wsid);

        if (PWeaponSkill == nullptr)
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CannotUseWeaponskill);
            return false;
        }

        if (!charutils::hasWeaponSkill(PChar, PWeaponSkill->getID()) || !charutils::canUseWeaponSkill(PChar, wsid))
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CannotUseWeaponskill);
            return false;
        }

        if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Amnesia) || (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Impairment) && (PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Impairment)->GetPower() == 0x02 || PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Impairment)->GetPower() == 0x03)))
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CannotUseAnyWeaponskill);
            return false;
        }

        if (PChar->health.tp < 1000)
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::NotEnoughTp);
            return false;
        }

        if (static_cast<xi::SkillType>(PWeaponSkill->getType()) == xi::SkillType::Archery || static_cast<xi::SkillType>(PWeaponSkill->getType()) == xi::SkillType::Marksmanship)
        {
            auto* PItem  = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));
            auto* weapon = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[SLOT_RANGED]);
            auto* ammo   = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[SLOT_AMMO]);

            // before allowing ranged weapon skill...
            if (PItem == nullptr || !weapon || !weapon->isRanged() || !ammo || !ammo->isRanged() || !PChar->getEquip(SLOT_AMMO))
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::NoRangedWeapon);
                return false;
            }
        }

        std::unique_ptr<CBasicPacket> errMsg;

        auto* PTarget = PChar->IsValidTarget(target, battleutils::isValidSelfTargetWeaponskill(wsid) ? xi::TargetType::Self : xi::TargetType::Enemy, errMsg);
        if (PTarget)
        {
            if (PTarget->PAI->IsUntargetable())
            {
                return false;
            }

            if (!facing(PChar->loc.p, PTarget->loc.p, 64) && PTarget != PChar)
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PTarget, 0, 0, xi::MsgBasic::CannotSee);
                return false;
            }

            m_lastWeaponSkill = PWeaponSkill;

            return CController::WeaponSkill(target, wsid);
        }
        else if (errMsg)
        {
            PChar->pushPacket(std::move(errMsg));
        }
    }
    else
    {
        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToUseWeaponskill);
    }
    return false;
}

auto CPlayerController::Ability(EntityId target, const uint16 abilityid) -> bool
{
    auto* PChar = static_cast<CCharEntity*>(POwner);
    if (canAct() && PChar->PAI->CanChangeState())
    {
        CAbility* PAbility = ability::GetAbility(static_cast<xi::JobAbility>(abilityid));
        if (!PAbility)
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToUseJa);
            return false;
        }
        if (PChar->PRecastContainer->HasRecast(xi::RecastType::Ability, PAbility->getRecastId(), PAbility->getRecastTime()))
        {
            Recast_t* recast = PChar->PRecastContainer->GetRecast(xi::RecastType::Ability, PAbility->getRecastId());
            // Set recast time to the normal recast time minus any charge time.
            // Abilities without a charge will have zero chargeTime
            timer::duration currentRecast = recast->TimeStamp - timer::now() + recast->RecastTime;
            // Abilities with a single charge (low-level scholar stratagems) behave like abilities without a charge
            if (recast->maxCharges > 1)
            {
                currentRecast -= recast->chargeTime * (recast->maxCharges - 1);
            }

            currentRecast = std::chrono::ceil<std::chrono::seconds>(currentRecast);
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToUseJa2);
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, static_cast<uint32>(std::max<int64>(timer::count_seconds(currentRecast), 0)), 0, xi::MsgBasic::TimeLeft);
            return false;
        }

        if (const auto PTarget = target.resolve<CBattleEntity>(); PTarget && PTarget->PAI->IsUntargetable())
        {
            return false;
        }

        return PChar->PAI->Internal_Ability(target, abilityid);
    }

    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::UnableToUseJa);
    return false;
}

auto CPlayerController::RangedAttack(const EntityId target) -> bool
{
    auto* PChar = static_cast<CCharEntity*>(POwner);
    if (canAct() && PChar->PAI->CanChangeState())
    {
        if (const auto PTarget = target.resolve<CBattleEntity>(); PTarget && PTarget->PAI->IsUntargetable())
        {
            return false;
        }

        return PChar->PAI->Internal_RangedAttack(target);
    }

    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::WaitLonger);
    return false;
}

auto CPlayerController::UseItem(const EntityId& target, const uint8 loc, const uint8 slotid) -> bool
{
    const auto* PChar = static_cast<CCharEntity*>(POwner);
    if (canAct() && PChar->PAI->CanChangeState())
    {
        if (const auto PTarget = target.resolve<CBattleEntity>(); PTarget && PTarget->PAI->IsUntargetable())
        {
            return false;
        }

        return PChar->PAI->Internal_UseItem(target, loc, slotid);
    }
    return false;
}

auto CPlayerController::getLastAttackTime() -> timer::time_point
{
    return m_lastAttackTime;
}

void CPlayerController::setLastAttackTime(timer::time_point _lastAttackTime)
{
    m_lastAttackTime = _lastAttackTime;
}

void CPlayerController::setEngageLockedUntil(const timer::time_point engageLockedUntil)
{
    m_engageLockedUntil = engageLockedUntil;
}

auto CPlayerController::getLastSpellFinishedTime() -> timer::time_point
{
    return m_spellFinishedTime;
}

void CPlayerController::setLastSpellFinishedTime(timer::time_point _spellFinishedTime)
{
    m_spellFinishedTime = _spellFinishedTime;
}

void CPlayerController::setLastErrMsgTime(timer::time_point errMsgTime)
{
    m_errMsgTime = errMsgTime;
}

auto CPlayerController::getLastErrMsgTime() -> timer::time_point
{
    return m_errMsgTime;
}

auto CPlayerController::getLastWeaponSkill() -> CWeaponSkill*
{
    return m_lastWeaponSkill;
}

// Spells, JAs, ranged attacks and items can't be used instantly after a spell finishes
// Engaging seems to be immune to this
// TODO: there seems to be a penalty or rate limit to incoming 0x01As if you act too early
auto CPlayerController::canAct() -> bool
{
    auto timeSinceLastSpell = timer::now() - getLastSpellFinishedTime();

    return timeSinceLastSpell > 2.5s;
}
