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

#include "magic_state.h"

#include "action/action.h"
#include "action/interrupts.h"
#include "ai/ai_container.h"
#include "ai/controllers/pet_controller.h"
#include "ai/states/inactive_state.h"
#include "common/utils.h"
#include "data/enums/mob_mod.h"
#include "data/enums/msg_basic.h"
#include "enmity_container.h"
#include "entities/battle_entity.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/pet_entity.h"
#include "job_points.h"
#include "lua/luautils.h"
#include "packets/s2c/0x028_battle2.h"
#include "packets/s2c/0x029_battle_message.h"
#include "spell.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "zone/zone.h"

namespace
{

// distance a player has to cover before a cast counts them as having moved
constexpr float movementThreshold = 0.3f;

} // namespace

CMagicState::CMagicState(xi::Badge<CState>, CBattleEntity* PEntity, const EntityId& target, xi::Spell spellid, uint8 flags)
: CState(PEntity, target)
, m_PEntity(PEntity)
, m_spellId(spellid)
, m_PSpell(nullptr)
, m_flags(flags)
{
    // Capture constructor arguments into members and nothing else. All other logic goes into init().
}

auto CMagicState::init() -> StateErrorOr<void>
{
    if (const auto* PMob = dynamic_cast<CMobEntity*>(m_PEntity))
    {
        if (PMob->getMobMod(xi::MobMod::NoSpellCost) > 0)
        {
            m_flags |= MAGICFLAGS_IGNORE_MP;
        }
    }

    auto* PSpell = spell::GetSpell(m_spellId);
    if (PSpell == nullptr)
    {
        return Error{ std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, static_cast<uint16>(m_spellId), 0, xi::MsgBasic::CannotCastSpell) };
    }

    m_PSpell = PSpell->clone();

    const auto* PPet = dynamic_cast<const CPetEntity*>(m_PEntity);
    if (m_PEntity->objtype == TYPE_MOB || (PPet && PPet->getPetType() == xi::PetType::Avatar))
    {
        m_PSpell->setCastTime(m_PSpell->getMobCastTime());
    }

    auto* PTarget = m_PEntity->IsValidTarget(target(), m_PSpell->getValidTarget(), m_errorMsg);
    if (!PTarget || this->HasErrorMsg())
    {
        return refuseWithErrorMsg();
    }

    if (!CanCastSpell(PTarget, false))
    {
        return refuseWithErrorMsg();
    }

    auto errorMsg = luautils::OnMagicCastingCheck(m_PEntity, PTarget, GetSpell());
    if (errorMsg)
    {
        return Error{ std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, static_cast<uint16>(m_PSpell->getID()), 0, errorMsg == 1 ? xi::MsgBasic::CannotCastSpell : static_cast<xi::MsgBasic>(errorMsg)) };
    }

    m_castTime = battleutils::CalculateSpellCastTime(m_PEntity, this);
    m_startPos = m_PEntity->loc.p;

    if (const auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity))
    {
        m_startedMoving = PChar->m_lastMoveDistance > movementThreshold;
    }

    auto targetID = PTarget->id;

    if (dynamic_cast<const CCharEntity*>(m_PEntity) == nullptr && settings::get<bool>("map.HIDE_READIES_TARGET"))
    {
        targetID = m_PEntity->id;
    }

    action_t action{
        .actorId    = m_PEntity->id,
        .actiontype = xi::ActionCategory::MagicStart,
        .actionid   = static_cast<uint32_t>(m_PSpell->getFourCC()),
        .spellgroup = m_PSpell->getSpellGroup(),
        .targets    = {
            {
                .actorId = targetID,
                .results = {
                    {
                        .param     = static_cast<int32_t>(m_PSpell->getID()),
                        .messageID = dynamic_cast<const CCharEntity*>(m_PEntity) == nullptr ? xi::MsgBasic::StartsCastingSelf : xi::MsgBasic::MagicStartsCastingTarget,
                    },
                },
            },
        },
    };

    // TODO: weaponskill lua object
    luautils::OnSpellCastStart(m_PEntity, PTarget, m_PSpell.get());
    m_PEntity->PAI->EventHandler.triggerListener("MAGIC_START", m_PEntity, PTarget, m_PSpell.get(), &action);

    // if spell:setFlag(xi.magic.spellFlag.NO_START_MSG) is called, don't give spell start packet
    if (GetSpell()->getFlag() & SPELLFLAG_NO_START_MSG)
    {
        action.ForEachResult(
            [&](action_result_t& result)
            {
                result.messageID = xi::MsgBasic::None;
            });
    }

    m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));

    return Success();
}

auto CMagicState::Update(timer::time_point tick) -> bool
{
    action_t   action;
    auto*      PTarget = m_PEntity->IsValidTarget(target(), m_PSpell->getValidTarget(), m_errorMsg);
    const auto msg     = xi::MsgBasic::IsInterrupted;

    // mobs, pets and trusts only print the interrupted message when a hit or status interrupted them
    const bool quiet = dynamic_cast<const CCharEntity*>(m_PEntity) == nullptr;

    auto isTargetValid = [&]()
    {
        // m_PEntity->IsValidTarget checks if the target is dead and returns nullptr if so, so we don't need to duplicate it here.
        if (!PTarget || m_errorMsg)
        {
            return false;
        }

        // Check hide if we're a mob and the target isn't ourselves
        if (PTarget && PTarget->id != m_PEntity->id && m_PEntity->objtype == TYPE_MOB)
        {
            if (auto petController = dynamic_cast<CMobController*>(m_PEntity->PAI->GetController()))
            {
                if (petController->CheckHide(PTarget)) // Returns true if cant detect target
                {
                    return false;
                }
            }
        }
        return true;
    };

    // Check if target is still valid during mid-cast (mostly to check if the target has died and to cancel.)
    if (!IsCompleted())
    {
        if (!isTargetValid())
        {
            // guessed, but cancels correctly.
            m_PEntity->OnCastInterrupted(*this, action, msg, quiet);
            m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));

            Complete();
            return false;
        }

        auto& PSpell = m_PSpell;

        // Bard songs do not get interrupted here
        if (PSpell && PSpell->getSpellGroup() != xi::SpellGroup::Song && m_PEntity->StatusEffectContainer->HasPreventActionEffect())
        {
            m_interrupted = true;
        }
    }

    if (tick > GetEntryTime() + m_castTime && !IsCompleted())
    {
        // CanCastSpell also does a range check which we don't want to check during midcast - mobs don't cancel spells during casting for being out of range
        if (!isTargetValid() || !CanCastSpell(PTarget, true) || HasMoved())
        {
            m_PEntity->OnCastInterrupted(*this, action, msg, quiet);

            Complete();
            return false;
        }
        else if (auto* PChar = dynamic_cast<CCharEntity*>(PTarget))
        {
            if (PChar->m_Locked)
            {
                m_PEntity->OnCastInterrupted(*this, action, msg, true);

                Complete();
                return false;
            }

            if (m_PSpell.get()->getSpellGroup() == xi::SpellGroup::Trust)
            {
                if (!luautils::OnTrustSpellCastCheckBattlefieldTrusts(PChar))
                {
                    m_PEntity->OnCastInterrupted(*this, action, xi::MsgBasic::TrustNoCastTrust, true);
                    action.recast = 2s; // seems hardcoded to 2

                    Complete();
                    return false;
                }
            }
        }
        else if (PTarget->objtype == TYPE_PET)
        {
            CPetEntity*  PPet  = dynamic_cast<CPetEntity*>(PTarget);
            CCharEntity* PChar = dynamic_cast<CCharEntity*>(PPet->PMaster);

            if (PChar == nullptr)
            {
                return false;
            }

            if (PChar->m_Locked)
            {
                m_PEntity->OnCastInterrupted(*this, action, msg, true);

                Complete();
                return false;
            }
        }

        // Super Jump or otherwise untargetable
        if (PTarget->PAI->IsUntargetable())
        {
            m_PEntity->OnCastInterrupted(*this, action, msg, true);

            Complete();
            return false;
        }

        if (battleutils::IsParalyzed(m_PEntity))
        {
            ActionInterrupts::MagicParalyzed(m_PEntity, m_PSpell.get(), PTarget);

            // If Paralyzed entity is a mob, reset their magic cooldown.
            if (auto* mobController = dynamic_cast<CMobController*>(m_PEntity->PAI->GetController()))
            {
                mobController->OnCastStopped(*this, action);
            }

            Complete();
            return false;
        }

        if (battleutils::IsIntimidated(m_PEntity, PTarget))
        {
            ActionInterrupts::MagicIntimidated(m_PEntity, m_PSpell.get(), PTarget);

            // If Intimidated entity is a mob, reset their magic cooldown.
            if (auto* mobController = dynamic_cast<CMobController*>(m_PEntity->PAI->GetController()))
            {
                mobController->OnCastStopped(*this, action);
            }

            Complete();
            return false;
        }

        // Slept/stunned/petrified/etc. at the moment of completion: the cast is interrupted.
        if (m_PEntity->StatusEffectContainer->HasPreventActionEffect())
        {
            m_interrupted = true;
        }

        if (m_interrupted)
        {
            m_PEntity->OnCastInterrupted(*this, action, msg, false);
            m_PEntity->PAI->EventHandler.triggerListener("MAGIC_INTERRUPTED", m_PEntity, PTarget, m_PSpell.get(), &action);
        }
        else
        {
            m_PEntity->OnCastFinished(*this, action);
            m_PEntity->PAI->EventHandler.triggerListener("MAGIC_USE", m_PEntity, PTarget, m_PSpell.get(), &action);
            // Listeners can add targets to the action, which reallocates the list.
            const auto targetCount = action.targets.size();
            for (size_t i = 0; i < targetCount; ++i)
            {
                auto* PActionTarget = dynamic_cast<CBattleEntity*>(m_PEntity->loc.zone->GetEntityByID(action.targets[i].actorId));
                if (PActionTarget)
                {
                    PActionTarget->PAI->EventHandler.triggerListener("MAGIC_TAKE", PActionTarget, m_PEntity, m_PSpell.get(), &action);
                }
            }
        }

        // Zero messageID so spells dont emit messages
        if (GetSpell()->getFlag() & SPELLFLAG_NO_FINISH_MSG)
        {
            action.ForEachResult(
                [&](action_result_t& result)
                {
                    result.messageID = xi::MsgBasic::None;
                });
        }

        m_PEntity->loc.zone->PushPacket(m_PEntity, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE2>(action));

        Complete();
    }
    else if (IsCompleted() && tick > GetEntryTime() + m_castTime + m_PSpell->getAnimationTime())
    {
        if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity))
        {
            PChar->m_charHistory.spellsCast++;
        }
        m_PEntity->PAI->EventHandler.triggerListener("MAGIC_STATE_EXIT", m_PEntity, m_PSpell.get());
        return true;
    }
    return false;
}

void CMagicState::Cleanup(timer::time_point tick)
{
    if (!IsCompleted())
    {
        action_t   action{};
        const bool quiet = dynamic_cast<const CCharEntity*>(m_PEntity) == nullptr;
        m_PEntity->OnCastInterrupted(*this, action, xi::MsgBasic::IsInterrupted, quiet);
    }
}

auto CMagicState::CanChangeState() -> bool
{
    return false;
}

auto CMagicState::GetSpell() const -> CSpell*
{
    return m_PSpell.get();
}

auto CMagicState::CanCastSpell(CBattleEntity* PTarget, bool isEndOfCast) -> bool
{
    auto ret = m_PEntity->CanUseSpell(GetSpell());

    if (!ret)
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::CannotCastSpell);
        return ret;
    }

    if (!m_PEntity->loc.zone->CanUseMisc(m_PSpell->getZoneMisc()))
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::CannotInThisArea);
        return false;
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Silence, xi::StatusEffect::Mute }))
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::UnableToCastSpells);
        return false;
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Omerta))
    {
        int16 power = m_PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Omerta)->GetPower();
        if ((1 << (std::to_underlying(m_PSpell->getSpellGroup()) - 1)) & power)
        {
            m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::UnableToCastSpells);
            return false;
        }
    }

    if (!HasCost())
    {
        return false;
    }

    if (!PTarget)
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::CannotOnThatTarg);
        return false;
    }

    if (PTarget->IsNameHidden())
    {
        return false;
    }

    if (m_PEntity == PTarget)
    {
        // Remaining checks are distance/visibility checks, which aren't needed if target is self.
        return true;
    }

    if (distance(m_PEntity->loc.p, PTarget->loc.p) > 40)
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::TooFarAway);
        return false;
    }

    if (dynamic_cast<const CCharEntity*>(m_PEntity) != nullptr)
    {
        float spellRange = m_PSpell->getRange() + PTarget->modelHitboxSize + m_PEntity->modelHitboxSize;

        // Entrust has a 25 yalm range for Indi spells (not affected by hitboxes)
        const auto spellFamily = m_PSpell->getSpellFamily();
        if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Entrust) &&
            (spellFamily == xi::SpellFamily::IndiBuff || spellFamily == xi::SpellFamily::IndiDebuff))
        {
            spellRange = 25.0f;
        }

        if (distance(m_PEntity->loc.p, PTarget->loc.p) > spellRange)
        {
            m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::OutOfRangeUnableCast);
            return false;
        }
    }

    if (dynamic_cast<CMobEntity*>(m_PEntity))
    {
        if (!isWithinDistance(m_PEntity->loc.p, PTarget->loc.p, 28.5f))
        {
            return false;
        }
    }

    if (!isEndOfCast && dynamic_cast<const CCharEntity*>(m_PEntity) != nullptr && m_PEntity->loc.zone->CanUseMisc(xi::ZoneMisc::LosPlayerBlock) && !m_PEntity->CanSeeTarget(PTarget))
    {
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, PTarget, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::CannotPerform);
        return false;
    }

    return true;
}

auto CMagicState::HasCost() -> bool
{
    if (m_PSpell->getSpellGroup() == xi::SpellGroup::Ninjutsu)
    {
        if (dynamic_cast<const CCharEntity*>(m_PEntity) != nullptr && !(m_flags & MAGICFLAGS_IGNORE_TOOLS) && !battleutils::HasNinjaTool(m_PEntity, GetSpell(), false))
        {
            m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::NoNinjaTools);
            return false;
        }
    }
    // check has mp available
    else if (!battleutils::CanAffordSpell(m_PEntity, GetSpell(), m_flags))
    {
        if (m_PEntity->objtype == TYPE_MOB && m_PEntity->health.maxmp == 0)
        {
            ShowWarning("CMagicState::ValidCast Mob (%u) tried to cast magic with no mp!", m_PEntity->id);
        }
        m_errorMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(m_PEntity, m_PEntity, static_cast<uint16>(m_PSpell->getID()), 0, xi::MsgBasic::NotEnoughMp);
        return false;
    }
    return true;
}

void CMagicState::SpendCost()
{
    if (m_PSpell->getSpellGroup() == xi::SpellGroup::Ninjutsu)
    {
        if (!(m_flags & MAGICFLAGS_IGNORE_TOOLS))
        {
            // handle ninja tools
            battleutils::HasNinjaTool(m_PEntity, GetSpell(), true);
        }
    }
    else if (m_PSpell->hasMPCost() && !m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Manafont) && !(m_flags & MAGICFLAGS_IGNORE_MP))
    {
        int16 cost = battleutils::CalculateSpellCost(m_PEntity, GetSpell());

        // RDM Job Point: Quick Magic Effect
        if (auto* PChar = dynamic_cast<CCharEntity*>(m_PEntity); IsInstantCast() && PChar)
        {
            cost = (int16)(cost * (1.0f - (PChar->PJobPoints->GetJobPointValue(xi::JobPoint::QuickMagicEffect) * 2) / 100.0f));
        }

        // conserve mp
        int16 rate = m_PEntity->getMod(xi::Mod::CONSERVE_MP);

        if (xirand::GetRandomNumber(100) < rate)
        {
            cost = (int16)(cost * (xirand::GetRandomNumber(8.0f, 16.0f) / 16.0f));
        }

        m_PEntity->addMP(-cost);
    }
}

auto CMagicState::GetRecast() const -> timer::duration
{
    if (!m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Chainspell) && !m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Spontaneity) &&
        !m_instantCast)
    {
        return battleutils::CalculateSpellRecastTime(m_PEntity, GetSpell());
    }
    return 0s;
}

void CMagicState::ApplyEnmity(CBattleEntity* PTarget, int ce, int ve) const
{
    bool enmityApplied = false;

    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Tranquility) && m_PSpell->getSpellGroup() == xi::SpellGroup::White)
    {
        m_PEntity->addModifier(xi::Mod::ENMITY, -m_PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Tranquility)->GetPower());
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Equanimity) && m_PSpell->getSpellGroup() == xi::SpellGroup::Black)
    {
        m_PEntity->addModifier(xi::Mod::ENMITY, -m_PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Equanimity)->GetPower());
    }

    if (m_PSpell->isNa())
    {
        m_PEntity->addModifier(xi::Mod::ENMITY, -(m_PEntity->getMod(xi::Mod::DIVINE_BENISON) >> 1)); // Half of divine benison mod amount = -enmity
    }

    // Subtle Sorcery sets Cumulative Enmity of spells to 0
    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::SubtleSorcery))
    {
        ce = 0;
    }

    // If The player is under the effect of Yonin, the Base Enmity generated by Utsusemi spells is increased.
    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Yonin) && m_PSpell->getSpellFamily() == xi::SpellFamily::Utsusemi &&
        m_PEntity->getMod(xi::Mod::YONIN_UTSUSEMI_ENMITY) > 0)
    {
        ce = 160;
        ve = 480;
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::DivineEmblem) && m_PSpell->getSkillType() == xi::SkillType::DivineMagic)
    {
        ve = ve * (1.0f + (m_PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::DivineEmblem)->GetPower() / 100.0f));
        ce = ce * (1.0f + (m_PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::DivineEmblem)->GetPower() / 100.0f));
    }

    if (PTarget != nullptr)
    {
        if (PTarget->objtype == TYPE_MOB && PTarget->allegiance != m_PEntity->allegiance)
        {
            if (auto* mob = dynamic_cast<CMobEntity*>(PTarget))
            {
                if (PTarget->isDead())
                {
                    mob->m_DropItemTime = m_PSpell->getAnimationTime();
                }

                // Skip enmity generation for summoning magic
                // Retail does not generate enmity for summoning pets on a target and does not claim.
                if (m_PSpell->getSpellGroup() == xi::SpellGroup::Summoning)
                {
                    return;
                }

                if (!(m_PSpell->isHeal()) || m_PSpell->tookEffect()) // can't claim mob with cure unless it does damage
                {
                    bool isMob = (m_PEntity->objtype == TYPE_MOB);

                    if (isMob && !m_PEntity->isCharmed)
                    {
                        return;
                    }

                    mob->PEnmityContainer->UpdateEnmity(m_PEntity, ce, ve);
                    enmityApplied = true;
                    if (PTarget->isDead() && (!isMob || (isMob && m_PEntity->isCharmed)))
                    { // claim mob only on death (for aoe)
                        battleutils::ClaimMob(PTarget, m_PEntity);
                    }
                    battleutils::DirtyExp(PTarget, m_PEntity);
                }
            }
        }
        else if (PTarget->allegiance == m_PEntity->allegiance)
        {
            battleutils::GenerateInRangeEnmity(m_PEntity, ce, ve);
            enmityApplied = true;
        }
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Tranquility) && m_PSpell->getSpellGroup() == xi::SpellGroup::White)
    {
        m_PEntity->delModifier(xi::Mod::ENMITY, -m_PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Tranquility)->GetPower());

        if (enmityApplied)
        {
            m_PEntity->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Tranquility);
        }
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Equanimity) && m_PSpell->getSpellGroup() == xi::SpellGroup::Black)
    {
        m_PEntity->delModifier(xi::Mod::ENMITY, -m_PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Equanimity)->GetPower());

        if (enmityApplied)
        {
            m_PEntity->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Equanimity);
        }
    }

    if (m_PSpell->isNa())
    {
        m_PEntity->delModifier(xi::Mod::ENMITY, -(m_PEntity->getMod(xi::Mod::DIVINE_BENISON) >> 1)); // Half of divine benison mod amount = -enmity
    }

    if (m_PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::DivineEmblem) &&
        m_PSpell->getSkillType() == xi::SkillType::DivineMagic &&
        enmityApplied)
    {
        m_PEntity->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::DivineEmblem);
    }
}

auto CMagicState::HasMoved() const -> bool
{
    // non-players can't get interrupted via movement due to edge case shenanigans seen from SE
    if (dynamic_cast<const CCharEntity*>(m_PEntity) == nullptr)
    {
        return false;
    }

    if (m_startedMoving)
    {
        return true;
    }

    float charDistance = distance(m_startPos, m_PEntity->loc.p, true);

    return charDistance > movementThreshold;
}

void CMagicState::TryInterrupt(CBattleEntity* PAttacker)
{
    if (battleutils::TryInterruptSpell(PAttacker, m_PEntity, m_PSpell.get()))
    {
        m_interrupted = true;
    }
}

void CMagicState::ApplyMagicCoverEnmity(CBattleEntity* PCoverAbilityTarget, CBattleEntity* PCoverAbilityUser, CMobEntity* PMob) const
{
    PMob->PEnmityContainer->UpdateEnmityFromCover(PCoverAbilityTarget, PCoverAbilityUser);
}

auto CMagicState::CanFollowPath() -> bool
{
    return false;
}

auto CMagicState::CanInterrupt() -> bool
{
    return true;
}

void CMagicState::SetInstantCast(const bool bInstantCast)
{
    m_instantCast = bInstantCast;
}

auto CMagicState::IsInstantCast() const -> bool
{
    return m_instantCast;
}
