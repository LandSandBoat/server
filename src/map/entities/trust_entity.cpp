/*
===========================================================================

  Copyright (c) 2018 Darkstar Dev Teams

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

#include <map/entities/trust_entity.h>

#include "action/action.h"
#include "action/interrupts.h"
#include "ai/ai_container.h"
#include "ai/controllers/trust_controller.h"
#include "ai/helpers/pathfind.h"
#include "ai/helpers/targetfind.h"
#include "ai/states/magic_state.h"
#include "ai/states/weaponskill_state.h"
#include "data/enums/mob_mod.h"
#include "data/enums/msg_basic.h"
#include "enmity_container.h"
#include "entities/char_entity.h"
#include "lua/luautils.h"
#include "packets/entity_set_name.h"
#include "packets/s2c/0x0df_group_attr.h"
#include "recast_container.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "zone/zone.h"

namespace
{

constexpr int8 kTrustDefaultShieldSize = 3;

} // namespace

CTrustEntity::CTrustEntity(CCharEntity* PChar, uint32 trustId, IsPassiveTrust isPassiveTrust)
: CMobEntity()
, trustID_(trustId)
, passiveTrust_(isPassiveTrust)
{
    objtype                     = TYPE_TRUST;
    m_EcoSystem                 = xi::Ecosystem::Unclassified;
    allegiance                  = xi::Allegiance::Player;
    m_MobSkillList              = 0;
    PMaster                     = PChar;
    m_bReleaseTargIDOnDisappear = true;
    spawnAnimation              = xi::SpawnAnimation::Special; // Initial spawn has the special spawn-in animation

    PAI = std::make_unique<CAIContainer>(this,
                                         std::make_unique<CPathFind>(this),
                                         std::make_unique<CTrustController>(PChar, this),
                                         std::make_unique<CTargetFind>(this));
}

CTrustEntity::~CTrustEntity()
{
    TracyZoneScoped;
}

auto CTrustEntity::trustID() const -> uint32
{
    return trustID_;
}

auto CTrustEntity::shieldSize() -> int8
{
    const auto shieldSizeMod = static_cast<int8>(getMobMod(xi::MobMod::TrustShieldSize));
    return shieldSizeMod > 0 ? shieldSizeMod : kTrustDefaultShieldSize;
}

auto CTrustEntity::released() const -> bool
{
    return released_;
}

void CTrustEntity::setReleased(bool released)
{
    released_ = released;
}

auto CTrustEntity::passiveTrust() -> IsPassiveTrust
{
    return passiveTrust_;
}

void CTrustEntity::PostTick()
{
    // CMobEntity::PostTick has no Disappear guard, and its pet sync only fires for a charmed mob. Trusts
    // send party HP updates instead, and none while despawning.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBattleEntity::PostTick();
    timer::time_point now = timer::now();
    if (loc.zone && updatemask && status != xi::Status::Disappear && now > m_nextUpdateTimer)
    {
        m_nextUpdateTimer = now + 250ms;
        loc.zone->UpdateEntityPacket(this, ENTITY_UPDATE, updatemask);

        if (PMaster && PMaster->PParty && updatemask & UPDATE_HP)
        {
            PMaster->ForParty(
                [this](auto PMember)
                {
                    static_cast<CCharEntity*>(PMember)->pushPacket<GP_SERV_COMMAND_GROUP_ATTR>(this);
                });
        }

        updatemask = 0;
    }
}

void CTrustEntity::FadeOut()
{
    // CMobEntity::FadeOut also clears enmity. Die clears it for a defeated trust, and a released
    // trust is never reused, since every summon builds a new entity.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBaseEntity::FadeOut();
    loc.zone->UpdateEntityPacket(this, ENTITY_DESPAWN, UPDATE_NONE);
}

void CTrustEntity::Die()
{
    luautils::OnMobDeath(this, nullptr);
    PEnmityContainer->Clear();
    PAI->ClearStateStack();
    PAI->Internal_Die(0s);
    static_cast<CCharEntity*>(PMaster)->RemoveTrust(this);
    m_OwnerID.clean();

    // CMobEntity::Die runs battlefield and spawn slot deaths, exp, drops and the defeat message, and
    // starts a 15 s death timer. Trusts give no rewards, and the steps above replace the rest.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBattleEntity::Die();
}

void CTrustEntity::Spawn()
{
    // CMobEntity::Spawn rolls a level, recalculates stats from mob data, moves to the spawn point and
    // starts roaming. A trust's level and stats are set at summon, and it spawns next to its master.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBattleEntity::Spawn();
    luautils::OnMobSpawn(this);

    // Recompute derived HP/MP after spawn-time modifiers (e.g. HPP/MPP)
    // and force current HP/MP to max so trusts start in a fully synchronized state.
    UpdateHealth();
    health.hp = GetMaxHP();
    health.mp = GetMaxMP();
    updatemask |= UPDATE_HP;

    static_cast<CCharEntity*>(PMaster)->pushPacket<CEntitySetNamePacket>(this);
}

auto CTrustEntity::ValidTarget(CBattleEntity* PInitiator, xi::TargetType targetFlags) -> bool
{
    // Passive GEO trusts like Sakura etc are basically walking indicolures and cant be targeted
    if (passiveTrust_)
    {
        return false;
    }

    if (PInitiator->objtype == TYPE_TRUST && PMaster == PInitiator->PMaster)
    {
        return true;
    }

    if ((targetFlags & xi::TargetType::PlayerPartyPianissimo) != xi::TargetType::None && PInitiator->allegiance == allegiance && PMaster && PInitiator != this)
    {
        if (PInitiator->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Pianissimo))
        {
            return true;
        }
    }

    if ((targetFlags & xi::TargetType::PlayerPartyEntrust) != xi::TargetType::None && PInitiator->allegiance == allegiance && PMaster && PInitiator != this)
    {
        return true;
    }

    if ((targetFlags & xi::TargetType::PlayerParty) != xi::TargetType::None && PInitiator->objtype == TYPE_PET && PInitiator->allegiance == allegiance)
    {
        return true;
    }

    if ((targetFlags & xi::TargetType::PlayerParty) != xi::TargetType::None && PInitiator->allegiance == allegiance && PMaster)
    {
        return PInitiator->PParty == PMaster->PParty;
    }

    return CMobEntity::ValidTarget(PInitiator, targetFlags);
}

void CTrustEntity::OnDespawn(CDespawnState& /*unused*/)
{
    if (GetHPP() > 0)
    {
        // Don't call this when despawning after being killed
        luautils::OnMobDespawn(this);
    }
    FadeOut();
    PAI->EventHandler.triggerListener("DESPAWN", this);
}

void CTrustEntity::OnCastFinished(CMagicState& state, action_t& action)
{
    // CMobEntity::OnCastFinished sets the MagicCool cooldown and taps the deaggro timer. CTrustController
    // replaces the mob ticks that read both, and trusts gate spells on the recast below instead.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBattleEntity::OnCastFinished(state, action);

    auto* PSpell = state.GetSpell();

    PRecastContainer->Add(xi::RecastType::Magic, static_cast<xi::Recast>(PSpell->getID()), action.recast);
}

void CTrustEntity::OnMobSkillFinished(CMobSkillState& state, action_t& action)
{
    CMobEntity::OnMobSkillFinished(state, action);
}

void CTrustEntity::OnWeaponSkillFinished(CWeaponSkillState& state, action_t& action)
{
    // CMobEntity::OnWeaponSkillFinished only taps the deaggro timer. CTrustController replaces the mob
    // ticks that read it.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): Grandparent call, skips CMobEntity's impl on purpose.
    CBattleEntity::OnWeaponSkillFinished(state, action);

    auto* PWeaponSkill  = state.GetSkill();
    auto* PBattleTarget = state.target().resolve<CBattleEntity>();
    if (!PBattleTarget)
    {
        return;
    }

    int16 tp = state.GetSpentTP();
    tp       = battleutils::CalculateWeaponSkillTP(this, PWeaponSkill, tp);

    if (distance(loc.p, PBattleTarget->loc.p) <= PWeaponSkill->getRange() + PBattleTarget->modelHitboxSize + modelHitboxSize)
    {
        PAI->TargetFind->reset();
        if (PWeaponSkill->isAoE())
        {
            PAI->TargetFind->findWithinArea(PBattleTarget, AOE_RADIUS::TARGET, PWeaponSkill->getRadius(), FINDFLAGS_NONE, xi::TargetType::None);
        }
        else
        {
            PAI->TargetFind->findSingleTarget(PBattleTarget, FINDFLAGS_NONE, xi::TargetType::None);
        }

        if (PAI->TargetFind->m_targets.empty())
        {
            // There used to be an assumed interrupt handler
            // Add a test and capture before reintroducing.
            return;
        }

        for (auto&& PTarget : PAI->TargetFind->m_targets)
        {
            bool             primary      = PTarget == PBattleTarget;
            action_target_t& actionTarget = action.addTarget(PTarget->id);
            action_result_t& actionResult = actionTarget.addResult();

            uint16         tpHitsLanded    = 0;
            uint16         extraHitsLanded = 0;
            int32          damage          = 0;
            CBattleEntity* taChar          = battleutils::getAvailableTrickAttackChar(this, PTarget);

            actionResult.resolution                         = ActionResolution::Hit;
            actionResult.animation                          = PWeaponSkill->getAnimationId();
            std::tie(damage, tpHitsLanded, extraHitsLanded) = luautils::OnUseWeaponSkill(this, PTarget, PWeaponSkill, tp, primary, action, taChar);

            if (!battleutils::isValidSelfTargetWeaponskill(PWeaponSkill->getID()))
            {
                if (primary && PBattleTarget->objtype == TYPE_MOB)
                {
                    luautils::OnWeaponskillHit(PBattleTarget, this, PWeaponSkill->getID());
                }
            }
            else // Self-targetting WS restoring MP
            {
                actionResult.messageID  = primary ? xi::MsgBasic::SkillRecoversMp : xi::MsgBasic::TargetRecoversMp;
                actionResult.resolution = ActionResolution::Hit;
                damage                  = std::max(damage, 0);
                actionResult.param      = addMP(damage);
            }

            if (primary)
            {
                if (actionResult.resolution == ActionResolution::Hit)
                {
                    if (PBattleTarget->health.hp > 0 && PWeaponSkill->getPrimarySkillchain() != 0)
                    {
                        // NOTE: GetSkillChainEffect is INSIDE this if statement because it
                        //  ALTERS the state of the resonance, which misses and non-elemental skills should NOT do.
                        const auto effect = battleutils::GetSkillChainEffect(
                            PBattleTarget,
                            PWeaponSkill->getPrimarySkillchain(),
                            PWeaponSkill->getSecondarySkillchain(),
                            PWeaponSkill->getTertiarySkillchain());
                        if (effect != ActionProcSkillChain::None)
                        {
                            actionResult.recordSkillchain(effect, battleutils::TakeSkillchainDamage(this, PBattleTarget, damage, taChar));
                        }
                    }
                }
            }
        }
    }
    else
    {
        ActionInterrupts::WeaponSkillOutOfRange(this, PBattleTarget);
    }

    this->processActionEffectFlags(action);
}

auto CTrustEntity::GetUntargetable() const -> bool
{
    // Passive GEO trusts like Sakura etc are basically walking indicolures and cant be targeted
    if (passiveTrust_)
    {
        return true;
    }

    return CMobEntity::GetUntargetable();
}
