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

#include "pet_entity.h"

#include "ai/ai_container.h"
#include "ai/controllers/pet_controller.h"
#include "ai/helpers/pathfind.h"
#include "ai/helpers/targetfind.h"
#include "ai/states/ability_state.h"
#include "ai/states/petskill_state.h"
#include "data/enums/mob_mod.h"
#include "packets/pet_sync.h"
#include "utils/battleutils.h"
#include "utils/messageutils.h"
#include "utils/mobutils.h"
#include "utils/petutils.h"

#include "common/timer.h"
#include "common/utils.h"

#include "action/action.h"
#include "action/interrupts.h"
#include "entities/char_entity.h"
#include "lua/luautils.h"
#include "packets/s2c/0x029_battle_message.h"
#include "zone/zone.h"

CPetEntity::CPetEntity(xi::PetType petType, xi::PetId petID)
: CMobEntity()
, petID_(petID)
, m_PetType(petType)
, m_spawnLevel(0)
, m_jugSpawnTime(timer::time_point{})
, m_jugDuration(timer::duration{})
{
    TracyZoneScoped;

    objtype                     = TYPE_PET;
    m_EcoSystem                 = xi::Ecosystem::Unclassified;
    allegiance                  = xi::Allegiance::Player;
    m_MobSkillList              = 0;
    m_bReleaseTargIDOnDisappear = true;
    spawnAnimation              = xi::SpawnAnimation::Special; // Initial spawn has the special spawn-in animation

    PAI = std::make_unique<CAIContainer>(this, std::make_unique<CPathFind>(this), std::make_unique<CPetController>(this), std::make_unique<CTargetFind>(this));
}

CPetEntity::~CPetEntity()
{
    TracyZoneScoped;
}

auto CPetEntity::petID() const -> xi::PetId
{
    return petID_;
}

auto CPetEntity::getPetType() const -> xi::PetType
{
    return m_PetType;
}

auto CPetEntity::getSpawnLevel() const -> uint8
{
    return m_spawnLevel;
}

void CPetEntity::setSpawnLevel(uint8 level)
{
    m_spawnLevel = level;
}

auto CPetEntity::isBstPet() const -> bool
{
    return getPetType() == xi::PetType::JugPet || objtype == TYPE_MOB;
}

auto CPetEntity::isAvatar() const -> bool
{
    return m_PetType == xi::PetType::Avatar && petID_ > xi::PetId::DarkSpirit;
}

auto CPetEntity::isTemporaryAvatar() const -> bool
{
    return petID_ == xi::PetId::Alexander || petID_ == xi::PetId::Odin || petID_ == xi::PetId::Atomos;
}

auto CPetEntity::getJugSpawnTime() -> timer::time_point
{
    if (m_PetType != xi::PetType::JugPet)
    {
        ShowWarning("Non-Jug Pet calling function (%d).", static_cast<uint8>(m_PetType));
    }

    return m_jugSpawnTime;
}

void CPetEntity::setJugSpawnTime(timer::time_point spawnTime)
{
    if (m_PetType != xi::PetType::JugPet)
    {
        ShowWarning("Non-Jug Pet calling function (%d).", static_cast<uint8>(m_PetType));
        return;
    }

    m_jugSpawnTime = spawnTime;
}

auto CPetEntity::getJugDuration() -> timer::duration
{
    if (m_PetType != xi::PetType::JugPet)
    {
        ShowWarning("Non-Jug Pet calling function (%d).", static_cast<uint8>(m_PetType));
        return 0s;
    }

    return m_jugDuration;
}

void CPetEntity::setJugDuration(timer::duration seconds)
{
    if (m_PetType != xi::PetType::JugPet)
    {
        ShowWarning("Non-Jug Pet calling function (%d).", static_cast<uint8>(m_PetType));
        return;
    }

    m_jugDuration = seconds;
}

auto CPetEntity::GetScriptName() const -> std::string
{
    switch (getPetType())
    {
        case xi::PetType::Avatar:
            return "avatar";
        case xi::PetType::Wyvern:
            return "wyvern";
        case xi::PetType::JugPet:
            return "jug";
        case xi::PetType::Automaton:
            return "automaton";
        case xi::PetType::Luopan:
            return "luopan";
        default:
            return "";
    }
}

auto CPetEntity::getWyvernType() -> WYVERN_TYPE
{
    if (PMaster == nullptr)
    {
        ShowWarning("PMaster is null.");
        return WYVERN_TYPE::NONE;
    }

    switch (PMaster->GetSJob())
    {
        case xi::Job::BLM:
        case xi::Job::BLU:
        case xi::Job::SMN:
        case xi::Job::WHM:
        case xi::Job::RDM:
        case xi::Job::SCH:
        case xi::Job::GEO:
            return WYVERN_TYPE::DEFENSIVE;
        case xi::Job::DRK:
        case xi::Job::PLD:
        case xi::Job::NIN:
        case xi::Job::BRD:
        case xi::Job::RUN:
            return WYVERN_TYPE::MULTIPURPOSE;
        case xi::Job::WAR:
        case xi::Job::SAM:
        case xi::Job::THF:
        case xi::Job::BST:
        case xi::Job::RNG:
        case xi::Job::COR:
        case xi::Job::DNC:
        default:
            return WYVERN_TYPE::OFFENSIVE;
    };
}

void CPetEntity::PostTick()
{
    // CMobEntity::PostTick sends the same update and pet sync packets, but has no Disappear guard,
    // so a despawning pet would keep sending updates.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBattleEntity::PostTick();
    timer::time_point now = timer::now();
    if (loc.zone && updatemask && status != xi::Status::Disappear && now > m_nextUpdateTimer)
    {
        m_nextUpdateTimer = now + 250ms;
        loc.zone->UpdateEntityPacket(this, ENTITY_UPDATE, updatemask);

        if (auto* PChar = dynamic_cast<CCharEntity*>(PMaster); PChar && PChar->PPet == this)
        {
            PChar->pushPacket<CPetSyncPacket>(PChar);
        }

        updatemask = 0;
    }
}

void CPetEntity::FadeOut()
{
    CMobEntity::FadeOut();
    loc.zone->UpdateEntityPacket(this, ENTITY_DESPAWN, UPDATE_NONE);
}

void CPetEntity::Die()
{
    PAI->ClearStateStack();

    // master is zoning, don't go to death state, instead despawn instantly
    if (auto* PChar = dynamic_cast<CCharEntity*>(PMaster); health.hp > 0 && PChar && PChar->petZoningInfo.respawnPet)
    {
        PAI->Internal_Despawn(true);
    }
    else
    {
        PAI->Internal_Die(2500ms);
    }

    luautils::OnMobDeath(this, nullptr);

    // CMobEntity::Die runs battlefield and spawn slot deaths, exp, drops and the defeat message, and
    // starts a 15 s death timer. Pets give no rewards and use the timer set above.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBattleEntity::Die();
    if (PMaster && PMaster->PPet == this && dynamic_cast<const CCharEntity*>(PMaster) != nullptr)
    {
        petutils::DetachPet(PMaster);
    }
}

void CPetEntity::Spawn()
{
    if (PMaster && dynamic_cast<const CCharEntity*>(PMaster) != nullptr && m_EcoSystem == xi::Ecosystem::Elemental)
    {
        this->defaultMobMod(xi::MobMod::MagicDelay, 12);
        this->defaultMobMod(xi::MobMod::MagicCool, 48);
        mobutils::GetAvailableSpells(this);
    }

    if (m_PetType == xi::PetType::JugPet)
    {
        m_jugSpawnTime = timer::now();
    }

    // CMobEntity::Spawn rolls a level, recalculates stats from mob data, moves to the spawn point and
    // starts roaming. A pet's level and stats are set at summon, and it spawns next to its master.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBattleEntity::Spawn();
    luautils::OnMobSpawn(this);
}

void CPetEntity::loadPetZoningInfo()
{
    if (!PAI->IsSpawned())
    {
        ShowWarning("Attempt to load info without Pet spawned.");
        return;
    }

    if (auto* master = dynamic_cast<CCharEntity*>(PMaster))
    {
        health.tp = static_cast<uint16>(master->petZoningInfo.petTP);
        health.hp = master->petZoningInfo.petHP;
        health.mp = master->petZoningInfo.petMP;

        if (m_PetType == xi::PetType::JugPet)
        {
            setJugDuration(master->petZoningInfo.jugDuration);
            setJugSpawnTime(master->petZoningInfo.jugSpawnTime);
        }
    }
}

void CPetEntity::OnAbility(CAbilityState& state, action_t& action)
{
    auto* PAbility = state.GetAbility();
    auto* PTarget  = state.target().resolve<CBattleEntity>();

    std::unique_ptr<CBasicPacket> errMsg;
    if (PTarget && IsValidTarget(PTarget->targid, PAbility->getValidTarget(), errMsg))
    {
        if (this != PTarget && distance(this->loc.p, PTarget->loc.p) > PAbility->getRange() + modelHitboxSize + PTarget->modelHitboxSize)
        {
            return;
        }

        // Currently, only the Wyvern uses abilities at all as of writing, but their abilities are not instant and are mob abilities.
        // Abilities are not subject to paralyze if they have non-zero cast time due to this corner case.
        if (state.GetAbility()->getCastTime() == 0s && battleutils::IsParalyzed(this))
        {
            ActionInterrupts::AbilityParalyzed(this, PTarget);
            return;
        }

        action.actorId                = this->id;
        action.actiontype             = PAbility->getActionType();
        action.actionid               = std::to_underlying(PAbility->getID());
        action_target_t& actionTarget = action.addTarget(PTarget->id);
        action_result_t& actionResult = actionTarget.addResult();
        actionResult.resolution       = ActionResolution::Hit;
        actionResult.animation        = PAbility->getAnimationID();
        actionResult.param            = 0;
        auto prevMsg                  = actionResult.messageID;

        int32 value = luautils::OnUseAbility(this, PTarget, PAbility, &action);
        if (prevMsg == actionResult.messageID)
        {
            actionResult.messageID = PAbility->getMessage();
        }

        if (actionResult.messageID == xi::MsgBasic::None)
        {
            actionResult.messageID = xi::MsgBasic::UsesJa;
        }

        actionResult.param = value;

        if (value < 0)
        {
            actionResult.messageID = messageutils::GetAbsorbVariant(actionResult.messageID);
            actionResult.param     = -value;
        }
    }
    else // Can't target anything, just cancel the animation.
    {
        ActionInterrupts::AbilityInterrupt(this);
    }

    this->processActionEffectFlags(action);
}

auto CPetEntity::ValidTarget(CBattleEntity* PInitiator, xi::TargetType targetFlags) -> bool
{
    if ((targetFlags & xi::TargetType::Player) != xi::TargetType::None && PInitiator->allegiance == allegiance)
    {
        return false;
    }
    return CMobEntity::ValidTarget(PInitiator, targetFlags);
}

auto CPetEntity::CanAttack(CBattleEntity* PTarget, std::unique_ptr<CBasicPacket>& errMsg) -> bool
{
    // prevent pets from attacking mobs that the PC master does not own
    if (this->PMaster)
    {
        auto* PChar = dynamic_cast<CCharEntity*>(this->PMaster);
        if (PChar && !PChar->IsMobOwner(PTarget))
        {
            errMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(this, PTarget, 0, 0, xi::MsgBasic::AlreadyClaimed);
            PAI->Disengage();
            return false;
        }
    }

    // CMobEntity::CanAttack repeats the claim check above, then adds the AttackSkillList reach, the
    // navmesh detour refusal and the line-of-sight check. Pets keep the plain melee range check.
    // TODO: Should pets get the detour and line-of-sight checks too?
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    return CBattleEntity::CanAttack(PTarget, errMsg);
}

void CPetEntity::OnPetSkillFinished(CPetSkillState& state, action_t& action)
{
    TracyZoneScoped;

    auto* PSkill  = state.GetPetSkill();
    auto* PTarget = state.target().resolve<CBattleEntity>();

    if (PTarget == nullptr)
    {
        ShowWarning("CMobEntity::OnMobSkillFinished: PTarget is null");
        return;
    }

    PAI->TargetFind->reset();
    uint8 findFlags = 0;

    // Mob buff abilities also hit monster's pets
    if ((PSkill->getValidTargets() & xi::TargetType::Self) != xi::TargetType::None)
    {
        findFlags |= FINDFLAGS_PET;
        // skill can target self and is aoe, add itself to targetfind first
        if (PSkill->isAoE())
        {
            PTarget = this;
        }
    }

    if ((PSkill->getValidTargets() & xi::TargetType::IgnoreBattleid) == xi::TargetType::IgnoreBattleid)
    {
        findFlags |= FINDFLAGS_IGNORE_BATTLEID;
    }

    if ((PSkill->getValidTargets() & xi::TargetType::PlayerDead) == xi::TargetType::PlayerDead)
    {
        findFlags |= FINDFLAGS_DEAD;
    }

    action.actorId    = id;
    action.actiontype = PSkill->getSkillFinishCategory();
    if (PSkill->getMobSkillID() > 0)
    {
        // jug pet skills emulate mob skills but still have the same flow as wyvern and smn pet skills
        action.actionid = PSkill->getMobSkillID();
    }
    else
    {
        action.actionid = PSkill->getID();
    }

    if (PAI->TargetFind->isWithinRange(&PTarget->loc.p, PSkill->getDistance() + this->modelHitboxSize + PTarget->modelHitboxSize))
    {
        if (PSkill->isAoE())
        {
            PAI->TargetFind->findWithinArea(PTarget, static_cast<AOE_RADIUS>(PSkill->getAoe()), PSkill->getRadius(), findFlags, PSkill->getValidTargets());
        }
        else if (PSkill->isConal())
        {
            float angle = 45.0f;
            PAI->TargetFind->findWithinCone(PTarget, PSkill->getRadius(), angle, findFlags, PSkill->getValidTargets());
        }
        else
        {
            if (this->objtype == TYPE_MOB && dynamic_cast<const CCharEntity*>(PTarget) != nullptr)
            {
                CBattleEntity* PCoverAbilityUser = battleutils::GetCoverAbilityUser(PTarget, this);
                if (PCoverAbilityUser != nullptr)
                {
                    PTarget = PCoverAbilityUser;
                }
            }

            PAI->TargetFind->findSingleTarget(PTarget, findFlags, PSkill->getValidTargets());
            // special jug pet skills that affect pet and owner: non-aoe-skill, primary target is the pet, and targetflag includes "actor's party"
            // If we didn't filter on pet type, skills like healing ruby would fit the condition
            if (this->getPetType() == xi::PetType::JugPet && this->PMaster != nullptr && PTarget == this && (PSkill->getValidTargets() & xi::TargetType::PlayerParty) != xi::TargetType::None)
            {
                // addEntity does not handle range checking
                if (PAI->TargetFind->isWithinRange(&this->PMaster->loc.p, PSkill->getRadius()))
                {
                    PAI->TargetFind->addEntity(this->PMaster, false);
                }
            }
        }
    }
    else // Out of range
    {
        if (this->getPetType() == xi::PetType::Avatar)
        {
            ActionInterrupts::AvatarOutOfRange(this, PSkill, PTarget);
        }
        else if (this->getPetType() == xi::PetType::Wyvern)
        {
            ActionInterrupts::WyvernOutOfRange(this, PSkill, PTarget);
        }

        return;
    }

    uint16 targets = (uint16)PAI->TargetFind->m_targets.size();

    // No targets, perhaps something like Super Jump or otherwise untargetable
    if (targets == 0)
    {
        // There used to be a specific interrupt here, but it's not clear in what conditions it should occur
        // Add a test and retail capture before reintroducing.
        return;
    }

    PSkill->setTotalTargets(targets);
    PSkill->setPrimaryTargetID(PTarget->id);
    PSkill->setTP(state.GetSpentTP());
    PSkill->setHP(health.hp);
    PSkill->setHPP(GetHPP());

    xi::MsgBasic msg            = xi::MsgBasic::None;
    xi::MsgBasic defaultMessage = PSkill->getMsg();

    bool first{ true };
    for (auto&& PTargetFound : PAI->TargetFind->m_targets)
    {
        action_target_t& actionTarget = action.addTarget(PTargetFound->id);
        action_result_t& actionResult = actionTarget.addResult();
        actionTarget.actorId          = PTargetFound->id;
        actionResult.resolution       = ActionResolution::Hit;
        actionResult.animation        = PSkill->getAnimationID();
        actionResult.messageID        = PSkill->getMsg();

        // reset the skill's message back to default
        PSkill->setMsg(defaultMessage);
        int32 damage = 0;

        /* if (petType == xi::PetType::Automaton) // TODO: figure out Automaton
        {
            damage = luautils::OnAutomatonAbility(PTarget, this, PSkill, PMaster, &action);
        }
        else*/
        {
            damage = luautils::OnPetAbility(PTargetFound, this, PSkill, PMaster, &action);
        }

        // primary target will have msg == 0
        if (msg == xi::MsgBasic::None)
        {
            msg = PSkill->getMsg();
        }
        else
        {
            // convert to aoe message
            msg = messageutils::GetAoEVariant(PSkill->getMsg());
        }

        // damage was absorbed
        if (damage < 0)
        {
            // TODO: verify this message does/does not vary depending on mob/avatar/automaton use
            //       furthermore, this likely needs to be PSkill->setMsg(xi::MsgBasic::SkillRecoversHp) and happen before the above code
            msg = xi::MsgBasic::SkillRecoversHp;
            actionResult.recordDamage(attack_outcome_t{
                .atkType = xi::AttackType::Physical,
                .damage  = std::clamp(-damage, 0, PTargetFound->GetMaxHP() - PTargetFound->health.hp),
                .target  = PTargetFound,
            });
        }
        else if (damage > 0 && PSkill->isDamageMsg())
        {
            // We use the skill to carry the critical flag and the attack type
            // This should be deprecated in favor of onPetAbility returning a table...
            actionResult.recordDamage(attack_outcome_t{
                .atkType    = PSkill->getAttackType(),
                .damage     = damage,
                .target     = PTargetFound,
                .isCritical = PSkill->isCritical(),
            });

            // Reset the flag
            PSkill->setCritical(false);
        }
        else
        {
            // Buffs/debuffs/status effects - just set param directly
            actionResult.param = damage;
        }

        actionResult.messageID = msg;

        if (PSkill->hasMissMsg())
        {
            actionResult.resolution = ActionResolution::Miss;
        }
        else
        {
            actionResult.resolution = ActionResolution::Hit;
        }

        if (actionResult.resolution != ActionResolution::Miss && actionResult.resolution != ActionResolution::Parry)
        {
            actionResult.knockback = PSkill->getKnockback();
            if (first && PTargetFound->health.hp > 0 && PSkill->getPrimarySkillchain() != 0)
            {
                const auto effect = battleutils::GetSkillChainEffect(
                    PTargetFound,
                    PSkill->getPrimarySkillchain(),
                    PSkill->getSecondarySkillchain(),
                    PSkill->getTertiarySkillchain());
                if (effect != ActionProcSkillChain::None)
                {
                    actionResult.recordSkillchain(effect, battleutils::TakeSkillchainDamage(this, PTargetFound, actionResult.param, nullptr));
                }

                first = false;
            }
        }

        if (PTargetFound->isDead())
        {
            battleutils::ClaimMob(PTargetFound, this);
        }
        battleutils::DirtyExp(PTargetFound, this);
    }

    PTarget = state.target().resolve<CBattleEntity>(); // TODO: why is this recast here? can state change between now and the original cast?

    if (PTarget)
    {
        if (PTarget->objtype == TYPE_MOB && PTarget->allegiance != this->allegiance)
        {
            bool isAtomosSkill = (PSkill->getID() == std::to_underlying(xi::JobAbility::Deconstruction));
            bool isDead        = PTarget->isDead();

            if (isDead || (isAvatar() && !isAtomosSkill))
            {
                battleutils::ClaimMob(PTarget, this);
            }
        }
        battleutils::DirtyExp(PTarget, this);
    }

    this->processActionEffectFlags(action);
}
