/*
===========================================================================

  Copyright (c) 2025 LandSandBoat Dev Teams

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

#include "gambits_container.h"

#include "ability.h"
#include "ai/states/ability_state.h"
#include "ai/states/magic_state.h"
#include "ai/states/mobskill_state.h"
#include "ai/states/petskill_state.h"
#include "ai/states/range_state.h"
#include "ai/states/weaponskill_state.h"
#include "enmity_container.h"
#include "notoriety_container.h"
#include "spell.h"
#include "utils/battleutils.h"
#include "weapon_skill.h"

#include "ai/controllers/player_controller.h"
#include "ai/controllers/trust_controller.h"

#include "packets/s2c/0x038_schedulor.h"
#include "zone/zone.h"

#include <algorithm>

namespace gambits
{

// Return a new unique identifier for a gambit
auto CGambitsContainer::NewGambitIdentifier(const Gambit_t& gambit) const -> std::string
{
    return fmt::format("{}_{}_{}", gambits.size(), gambit.predicate_groups.size(), gambit.actions.size());
}

// Validate gambit before it's inserted into the gambit list
// Check levels, etc.
auto CGambitsContainer::AddGambit(const Gambit_t& gambit) -> std::string
{
    TracyZoneScoped;

    bool available = true;
    for (const auto& action : gambit.actions)
    {
        if (action.reaction == G_REACTION::MA && action.select == G_SELECT::SPECIFIC)
        {
            if (!spell::CanUseSpell(static_cast<CBattleEntity*>(POwner), static_cast<xi::Spell>(action.select_arg)))
            {
                available = false;
                break;
            }
        }
    }

    if (!available)
    {
        return "";
    }

    // Make a modifiable copy, assign a new identifier and store it
    Gambit_t stored   = gambit;
    stored.identifier = NewGambitIdentifier(stored);
    gambits.emplace_back(std::move(stored));
    return gambits.back().identifier;
}

void CGambitsContainer::RemoveGambit(const std::string& id)
{
    std::erase_if(gambits,
                  [&id](const Gambit_t& gambit)
                  {
                      return gambit.identifier == id;
                  });

    const auto prefix = fmt::format("{}:", id);
    std::erase_if(m_timerConditionLastTrigger, [&](const auto& kv)
                  {
                      return kv.first.starts_with(prefix);
                  });
}

void CGambitsContainer::RemoveAllGambits()
{
    gambits.clear();
    m_timerConditionLastTrigger.clear();
}

auto CGambitsContainer::Tick(timer::time_point tick) -> Task<void>
{
    TracyZoneScoped;

    auto* controller      = static_cast<CTrustController*>(POwner->PAI->GetController());
    uint8 currentPartyPos = controller->GetPartyPosition();
    auto  position_offset = static_cast<std::chrono::milliseconds>(currentPartyPos * 100);

    if ((tick + position_offset) < m_lastAction)
    {
        co_return;
    }

    // TODO: Is this necessary?
    // Not already doing something
    if (POwner->PAI->IsCurrentState<CAbilityState>() || POwner->PAI->IsCurrentState<CRangeState>() || POwner->PAI->IsCurrentState<CMagicState>() ||
        POwner->PAI->IsCurrentState<CWeaponSkillState>() || POwner->PAI->IsCurrentState<CMobSkillState>() ||
        POwner->PAI->IsCurrentState<CPetSkillState>())
    {
        co_return;
    }

    auto random_offset = static_cast<std::chrono::milliseconds>(xirand::GetRandomNumber(2000, 3000));
    m_lastAction       = tick + random_offset;

    // Deal with TP skills before any gambits
    // TODO: Should this be its own special gambit?
    if (POwner->health.tp >= 1000 && TryTrustSkill())
    {
        co_return;
    }

    // Didn't WS/MS, go for other Gambits
    for (auto& gambit : gambits)
    {
        if (tick < gambit.last_used + std::chrono::seconds(gambit.retry_delay))
        {
            continue;
        }

        auto isValidMember = [this](CBattleEntity* PSettableTarget, CBattleEntity* PPartyTarget)
        {
            return !PSettableTarget && PPartyTarget->isAlive() && POwner->loc.zone == PPartyTarget->loc.zone &&
                   distance(POwner->loc.p, PPartyTarget->loc.p) <= 15.0f;
        };

        G_TARGET targetType = gambit.target_selector;

        CBattleEntity* target = nullptr;

        // Capture all potential targets
        std::vector<CBattleEntity*> potentialTargets;

        if (targetType == G_TARGET::SELF || targetType == G_TARGET::TRIGGER_SELF_ACTION_TARGET)
        {
            potentialTargets.push_back(POwner);
        }
        else if (targetType == G_TARGET::TARGET || targetType == G_TARGET::TRIGGER_TARGET_ACTION_SELF)
        {
            auto* mob = POwner->GetBattleTarget();
            potentialTargets.push_back(mob);
        }
        else if (targetType == G_TARGET::PARTY)
        {
            // clang-format off
                static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
                {
                    if (isValidMember(target, PMember))
                    {
                        potentialTargets.push_back(PMember);
                    }
                });
            // clang-format on
        }
        else if (targetType == G_TARGET::MASTER)
        {
            potentialTargets.push_back(POwner->PMaster);
        }
        else if (targetType == G_TARGET::PARTY_DEAD)
        {
            auto* mob = POwner->GetBattleTarget();
            if (mob != nullptr)
            {
                // clang-format off
                    static_cast<CCharEntity*>(POwner->PMaster)->ForParty([&](CBattleEntity* PMember) {
                        if (PMember->isDead())
                        {
                            potentialTargets.push_back(PMember);
                        }
                    });
                // clang-format on
            }
        }
        else if (targetType == G_TARGET::TANK)
        {
            // clang-format off
                static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
                {
                    if (isValidMember(target, PMember) &&
                        (PMember->GetMJob() == xi::Job::PLD || PMember->GetMJob() == xi::Job::RUN))
                    {
                        potentialTargets.push_back(PMember);
                    }
                });
            // clang-format on
        }
        else if (targetType == G_TARGET::MELEE)
        {
            // clang-format off
                static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
                {
                    if (isValidMember(target, PMember) &&
                        melee_jobs.contains(PMember->GetMJob()))
                    {
                        potentialTargets.push_back(PMember);
                    }
                });
            // clang-format on
        }
        else if (targetType == G_TARGET::RANGED)
        {
            // clang-format off
                static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
                {
                    if (isValidMember(target, PMember) &&
                        (PMember->GetMJob() == xi::Job::RNG || PMember->GetMJob() == xi::Job::COR))
                    {
                        potentialTargets.push_back(PMember);
                    }
                });
            // clang-format on
        }
        else if (targetType == G_TARGET::CASTER)
        {
            // clang-format off
                static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
                {
                    if (isValidMember(target, PMember) &&
                        caster_jobs.contains(PMember->GetMJob()))
                    {
                        potentialTargets.push_back(PMember);
                    }
                });
            // clang-format on
        }
        else if (targetType == G_TARGET::TOP_ENMITY)
        {
            if (auto* PMob = dynamic_cast<CMobEntity*>(POwner->GetBattleTarget()))
            {
                // clang-format off
                    static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
                    {
                        if (isValidMember(target, PMember) &&
                            PMob->PEnmityContainer->GetHighestEnmity() == PMember)
                        {
                            potentialTargets.push_back(PMember);
                        }
                    });
                // clang-format on
            }
        }
        else if (targetType == G_TARGET::CURILLA)
        {
            // clang-format off
                static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
                {
                    if (isValidMember(target, PMember))
                    {
                        const auto& name = PMember->getName();
                        if (strcmpi(name.c_str(), "curilla") == 0)
                        {
                            potentialTargets.push_back(PMember);
                        }
                    }
                });
            // clang-format on
        }

        // For each potential target, check if the predicates resolves
        for (auto& potentialTarget : potentialTargets)
        {
            // All predicate groups must resolve successfully for the target to be considered
            bool targetMatchAllPredicates = true;
            for (size_t predicateGroupIndex = 0; predicateGroupIndex < gambit.predicate_groups.size(); ++predicateGroupIndex)
            {
                auto& predicateGroup = gambit.predicate_groups[predicateGroupIndex];
                if (!CheckTrigger(potentialTarget, gambit, predicateGroupIndex, predicateGroup))
                {
                    targetMatchAllPredicates = false;
                }
            }

            if (targetMatchAllPredicates)
            {
                if (gambit.target_selector == G_TARGET::TRIGGER_SELF_ACTION_TARGET)
                {
                    target = POwner->GetBattleTarget(); // switch back to target before action for correct target selection in actions
                    break;
                }
                else if (gambit.target_selector == G_TARGET::TRIGGER_TARGET_ACTION_SELF)
                {
                    target = POwner; // switch to self before action for correct target selection in actions
                    break;
                }
                target = potentialTarget;
                break;
            }
        }

        // No target matched, continue to next gambit
        if (!target)
        {
            continue;
        }

        // Pre resolve actions and perform simple recast/availability checks.
        // This prevents attempting to cast multiple spells in the same tick (which doesn't work)
        // and ensures all actions are available before starting.
        std::vector<bool>             canExecute(gambit.actions.size(), true);
        std::vector<Maybe<xi::Spell>> resolvedSpells(gambit.actions.size(), std::nullopt);

        // Helper to resolve a spell action to a valid xi::Spell if possible.
        auto ResolveMA = [&](const Action_t& action, CBattleEntity* resolvedTarget) -> Maybe<xi::Spell>
        {
            if (action.select == G_SELECT::SPECIFIC)
            {
                return POwner->SpellContainer->GetAvailable(static_cast<xi::Spell>(action.select_arg));
            }
            else if (action.select == G_SELECT::HIGHEST)
            {
                return POwner->SpellContainer->GetBestAvailable(static_cast<xi::SpellFamily>(action.select_arg));
            }
            else if (action.select == G_SELECT::LOWEST)
            {
                // Not implemented yet: treat as unavailable
                return std::nullopt;
            }
            else if (action.select == G_SELECT::BEST_INDI)
            {
                auto* PMaster = static_cast<CCharEntity*>(POwner->PMaster);
                return POwner->SpellContainer->GetBestIndiSpell(PMaster);
            }
            else if (action.select == G_SELECT::ENTRUSTED)
            {
                auto* PMaster = static_cast<CCharEntity*>(POwner->PMaster);
                // Entrusted spells target master
                return POwner->SpellContainer->GetBestEntrustedSpell(PMaster);
            }
            else if (action.select == G_SELECT::BEST_AGAINST_TARGET)
            {
                auto spell_to_cast = static_cast<xi::Spell>(action.select_arg);
                return POwner->SpellContainer->GetBestAgainstTargetWeakness(resolvedTarget, spell_to_cast);
            }
            else if (action.select == G_SELECT::DEF_BAR_ELEMENT)
            {
                auto maybeSpellId = POwner->SpellContainer->GetAvailable(xi::Spell::Barfire);
                auto element      = POwner->GetLocalVar("[Gambit]CastElement");

                if (element != 0)
                {
                    switch (static_cast<xi::Element>(element))
                    {
                        case xi::Element::Fire:
                            maybeSpellId = xi::Spell::Barfire;
                            break;
                        case xi::Element::Ice:
                            maybeSpellId = xi::Spell::Barblizzard;
                            break;
                        case xi::Element::Wind:
                            maybeSpellId = xi::Spell::Baraero;
                            break;
                        case xi::Element::Earth:
                            maybeSpellId = xi::Spell::Barstone;
                            break;
                        case xi::Element::Thunder:
                            maybeSpellId = xi::Spell::Barthunder;
                            break;
                        case xi::Element::Water:
                            maybeSpellId = xi::Spell::Barwater;
                            break;
                        default:
                            break;
                    }
                }
                return maybeSpellId;
            }
            else if (action.select == G_SELECT::STORM_DAY)
            {
                return POwner->SpellContainer->GetStormDay();
            }
            else if (action.select == G_SELECT::HELIX_DAY)
            {
                return POwner->SpellContainer->GetHelixDay();
            }
            else if (action.select == G_SELECT::EN_MOB_WEAKNESS)
            {
                CBattleEntity* battleTarget = POwner->GetBattleTarget();
                return POwner->SpellContainer->EnSpellAgainstTargetWeakness(battleTarget);
            }
            else if (action.select == G_SELECT::STORM_MOB_WEAKNESS)
            {
                return POwner->SpellContainer->StormDayAgainstTargetWeakness(resolvedTarget);
            }
            else if (action.select == G_SELECT::HELIX_MOB_WEAKNESS)
            {
                return POwner->SpellContainer->HelixAgainstTargetWeakness(resolvedTarget);
            }
            else if (action.select == G_SELECT::RANDOM)
            {
                return POwner->SpellContainer->GetSpell();
            }
            else if (action.select == G_SELECT::MB_ELEMENT)
            {
                CStatusEffect* PSCEffect = resolvedTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain, 0);
                if (PSCEffect == nullptr)
                {
                    return std::nullopt;
                }

                std::list<xi::SkillchainType> resonanceProperties;
                if (uint16 power = PSCEffect->GetPower())
                {
                    resonanceProperties.emplace_back((xi::SkillchainType)(power & 0xF));
                    resonanceProperties.emplace_back((xi::SkillchainType)(power >> 4 & 0xF));
                    resonanceProperties.emplace_back((xi::SkillchainType)(power >> 8));
                }

                Maybe<xi::Spell> spell_id;
                for (auto& resonance_element : resonanceProperties)
                {
                    for (auto& chain_element : battleutils::GetSkillchainMagicElement(resonance_element))
                    {
                        for (size_t ii = POwner->SpellContainer->m_damageList.size(); ii > 0; --ii)
                        {
                            auto       spell         = POwner->SpellContainer->m_damageList[ii - 1];
                            const auto spell_element = spell::GetSpell(spell)->getElement();
                            if (spell_element == chain_element)
                            {
                                spell_id = spell;
                                break;
                            }
                        }
                    }
                }
                return spell_id;
            }

            return std::nullopt;
        };

        // First pass: validate availability and prevent executing multiple spells in the same tick.
        int firstMAIndex = -1;
        for (size_t i = 0; i < gambit.actions.size(); ++i)
        {
            const auto& action = gambit.actions[i];
            if (action.reaction == G_REACTION::MA)
            {
                if (firstMAIndex == -1)
                {
                    firstMAIndex    = static_cast<int>(i);
                    auto maybeSpell = ResolveMA(action, target);
                    if (!maybeSpell.has_value())
                    {
                        // Couldn't resolve first spell -> cannot use this gambit now
                        canExecute[i] = false;
                    }
                    else
                    {
                        resolvedSpells[i] = maybeSpell;
                    }
                }
                else
                {
                    // More than one spell present: skip additional spells to avoid casting two spells in a row.
                    canExecute[i] = false;
                }
            }
            else if (action.reaction == G_REACTION::JA)
            {
                // Basic validation: SPECIFIC must exist
                if (action.select == G_SELECT::SPECIFIC)
                {
                    if (ability::GetAbility(static_cast<xi::JobAbility>(action.select_arg)) == nullptr)
                    {
                        canExecute[i] = false;
                    }
                }
                // Other JA selects rely on TP checks; allow for now.
            }
            else if (action.reaction == G_REACTION::MS)
            {
                if (action.select == G_SELECT::SPECIFIC)
                {
                    // No further pre-check available here; assume ok.
                }
            }
            else if (action.reaction == G_REACTION::RATTACK)
            {
                // Always available
            }
        }

        // If none of the actions are executable, skip this gambit
        bool anyExecutable = std::ranges::any_of(canExecute, [](bool v)
                                                 {
                                                     return v;
                                                 });
        if (!anyExecutable)
        {
            continue;
        }

        // Execute actions that passed the pre-checks. Use resolvedSpells for spells where available.
        bool executedAnyAction = false;
        for (size_t i = 0; i < gambit.actions.size(); ++i)
        {
            if (!canExecute[i])
            {
                continue;
            }

            const auto& action = gambit.actions[i];

            if (action.reaction == G_REACTION::RATTACK)
            {
                controller->RangedAttack(target->entityId());
                executedAnyAction = true;
            }
            else if (action.reaction == G_REACTION::MA)
            {
                // Use the pre resolved spell if present, otherwise fall back
                if (resolvedSpells[i].has_value())
                {
                    controller->Cast(target->entityId(), resolvedSpells[i].value());
                    executedAnyAction = true;
                }
                else
                {
                    // Fallback to original, keeps existing behavior for selection
                    if (action.select == G_SELECT::SPECIFIC)
                    {
                        auto spell_id = POwner->SpellContainer->GetAvailable(static_cast<xi::Spell>(action.select_arg));
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::HIGHEST)
                    {
                        auto spell_id = POwner->SpellContainer->GetBestAvailable(static_cast<xi::SpellFamily>(action.select_arg));
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::BEST_INDI)
                    {
                        auto* PMaster  = static_cast<CCharEntity*>(POwner->PMaster);
                        auto  spell_id = POwner->SpellContainer->GetBestIndiSpell(PMaster);
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::ENTRUSTED)
                    {
                        auto* PMaster  = static_cast<CCharEntity*>(POwner->PMaster);
                        auto  spell_id = POwner->SpellContainer->GetBestEntrustedSpell(PMaster);
                        target         = PMaster;
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::BEST_AGAINST_TARGET)
                    {
                        auto spell_to_cast = static_cast<xi::Spell>(action.select_arg);
                        auto spell_id      = POwner->SpellContainer->GetBestAgainstTargetWeakness(target, spell_to_cast);
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::DEF_BAR_ELEMENT)
                    {
                        auto maybeSpellId = POwner->SpellContainer->GetAvailable(xi::Spell::Barfire);
                        auto element      = POwner->GetLocalVar("[Gambit]CastElement");

                        if (element != 0)
                        {
                            switch (static_cast<xi::Element>(element))
                            {
                                case xi::Element::Fire:
                                    maybeSpellId = xi::Spell::Barfire;
                                    break;
                                case xi::Element::Ice:
                                    maybeSpellId = xi::Spell::Barblizzard;
                                    break;
                                case xi::Element::Wind:
                                    maybeSpellId = xi::Spell::Baraero;
                                    break;
                                case xi::Element::Earth:
                                    maybeSpellId = xi::Spell::Barstone;
                                    break;
                                case xi::Element::Thunder:
                                    maybeSpellId = xi::Spell::Barthunder;
                                    break;
                                case xi::Element::Water:
                                    maybeSpellId = xi::Spell::Barwater;
                                    break;
                                default:
                                    break;
                            }

                            if (maybeSpellId.has_value())
                            {
                                controller->Cast(target->entityId(), maybeSpellId.value());
                                executedAnyAction = true;
                            }
                        }
                    }
                    else if (action.select == G_SELECT::STORM_DAY)
                    {
                        auto spell_id = POwner->SpellContainer->GetStormDay();
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::HELIX_DAY)
                    {
                        auto spell_id = POwner->SpellContainer->GetHelixDay();
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::EN_MOB_WEAKNESS)
                    {
                        CBattleEntity* battleTarget = POwner->GetBattleTarget();
                        auto           spell_id     = POwner->SpellContainer->EnSpellAgainstTargetWeakness(battleTarget);
                        if (spell_id.has_value())
                        {
                            controller->Cast(POwner->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::STORM_MOB_WEAKNESS)
                    {
                        auto spell_id = POwner->SpellContainer->StormDayAgainstTargetWeakness(target);
                        if (spell_id.has_value())
                        {
                            controller->Cast(POwner->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::HELIX_MOB_WEAKNESS)
                    {
                        auto spell_id = POwner->SpellContainer->HelixAgainstTargetWeakness(target);
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::RANDOM)
                    {
                        auto spell_id = POwner->SpellContainer->GetSpell();
                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                    else if (action.select == G_SELECT::MB_ELEMENT)
                    {
                        CStatusEffect* PSCEffect = target->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain, 0);

                        if (PSCEffect == nullptr)
                        {
                            ShowError("G_SELECT::MB_ELEMENT: PSCEffect was null.");
                            co_return;
                        }

                        std::list<xi::SkillchainType> resonanceProperties;
                        if (uint16 power = PSCEffect->GetPower())
                        {
                            resonanceProperties.emplace_back((xi::SkillchainType)(power & 0xF));
                            resonanceProperties.emplace_back((xi::SkillchainType)(power >> 4 & 0xF));
                            resonanceProperties.emplace_back((xi::SkillchainType)(power >> 8));
                        }

                        Maybe<xi::Spell> spell_id;
                        for (auto& resonance_element : resonanceProperties)
                        {
                            for (auto& chain_element : battleutils::GetSkillchainMagicElement(resonance_element))
                            {
                                // NOTE: Iterating this list in reverse guarantees finding the best match
                                for (size_t ii = POwner->SpellContainer->m_damageList.size(); ii > 0; --ii)
                                {
                                    auto       spell         = POwner->SpellContainer->m_damageList[ii - 1];
                                    const auto spell_element = spell::GetSpell(spell)->getElement();
                                    if (spell_element == chain_element)
                                    {
                                        spell_id = spell;
                                        break;
                                    }
                                }
                            }
                        }

                        if (spell_id.has_value())
                        {
                            controller->Cast(target->entityId(), spell_id.value());
                            executedAnyAction = true;
                        }
                    }
                }
            }
            else if (action.reaction == G_REACTION::JA)
            {
                auto* PAbility = ability::GetAbility(static_cast<xi::JobAbility>(action.select_arg));
                if (PAbility == nullptr)
                {
                    // If SPECIFIC was validated earlier this shouldn't happen; skip this action.
                    continue;
                }

                auto mLevel = POwner->GetMLevel();

                if (action.select == G_SELECT::HIGHEST_WALTZ)
                {
                    auto currentTP = POwner->health.tp;

                    // clang-format off
                        xi::JobAbility wlist[5] =
                        {
                            xi::JobAbility::CuringWaltzV,
                            xi::JobAbility::CuringWaltzIv,
                            xi::JobAbility::CuringWaltzIii,
                            xi::JobAbility::CuringWaltzIi,
                            xi::JobAbility::CuringWaltz,
                        };
                    // clang-format on

                    for (const auto& waltzId : wlist)
                    {
                        auto* PWaltzAbility = ability::GetAbility(waltzId);
                        if (PWaltzAbility == nullptr)
                        {
                            continue;
                        }

                        auto   waltzLevel = PWaltzAbility->getLevel();
                        uint16 tpCost     = 0;

                        if (mLevel >= waltzLevel)
                        {
                            switch (PWaltzAbility->getID())
                            {
                                case xi::JobAbility::CuringWaltzV:
                                    tpCost = 800;
                                    break;
                                case xi::JobAbility::CuringWaltzIv:
                                    tpCost = 650;
                                    break;
                                case xi::JobAbility::CuringWaltzIii:
                                    tpCost = 500;
                                    break;
                                case xi::JobAbility::CuringWaltzIi:
                                    tpCost = 350;
                                    break;
                                case xi::JobAbility::CuringWaltz:
                                    tpCost = 200;
                                    break;
                                default:
                                    break;
                            }

                            if (tpCost != 0 && currentTP >= tpCost)
                            {
                                PAbility = PWaltzAbility;
                                controller->Ability(target->entityId(), std::to_underlying(PAbility->getID()));
                                executedAnyAction = true;
                            }
                        }
                    }
                }

                if (PAbility->getValidTarget() == xi::TargetType::Self)
                {
                    target = POwner;
                }
                else
                {
                    target = POwner->GetBattleTarget();
                }

                if (action.select == G_SELECT::SPECIFIC)
                {
                    if (target != nullptr)
                    {
                        controller->Ability(target->entityId(), std::to_underlying(PAbility->getID()));
                        executedAnyAction = true;
                    }
                }

                if (action.select == G_SELECT::BEST_SAMBA)
                {
                    auto   currentTP = POwner->health.tp;
                    uint16 tpCost    = 0;

                    if (mLevel >= 5)
                    {
                        if (mLevel > 65)
                        {
                            if (PartyHasHealer())
                            {
                                if (auto* PSambaAbility = ability::GetAbility(xi::JobAbility::HasteSamba))
                                {
                                    PAbility = PSambaAbility;
                                    tpCost   = 350;
                                }
                            }
                            else
                            {
                                if (auto* PSambaAbility = ability::GetAbility(xi::JobAbility::DrainSambaIii))
                                {
                                    PAbility = PSambaAbility;
                                    tpCost   = 400;
                                }
                            }
                        }
                        else if (mLevel < 65 && mLevel > 45)
                        {
                            if (PartyHasHealer())
                            {
                                if (auto* PSambaAbility = ability::GetAbility(xi::JobAbility::HasteSamba))
                                {
                                    PAbility = PSambaAbility;
                                    tpCost   = 350;
                                }
                            }
                            else
                            {
                                if (auto* PSambaAbility = ability::GetAbility(xi::JobAbility::DrainSambaIi))
                                {
                                    PAbility = PSambaAbility;
                                    tpCost   = 250;
                                }
                            }
                        }
                        else if (mLevel < 45 && mLevel > 35)
                        {
                            if (auto* PSambaAbility = ability::GetAbility(xi::JobAbility::DrainSambaIi))
                            {
                                PAbility = PSambaAbility;
                                tpCost   = 250;
                            }
                        }
                        else
                        {
                            if (auto* PSambaAbility = ability::GetAbility(xi::JobAbility::DrainSamba))
                            {
                                PAbility = PSambaAbility;
                                tpCost   = 100;
                            }
                        }
                    }

                    if (tpCost != 0 && (currentTP >= tpCost))
                    {
                        controller->Ability(target->entityId(), std::to_underlying(PAbility->getID()));
                        executedAnyAction = true;
                    }
                }
                else if (action.select == G_SELECT::RUNE_DAY)
                {
                    uint32 localVarElement = POwner->GetLocalVar("[Gambit]CastElement");
                    uint32 element         = std::to_underlying(battleutils::GetDayElement());
                    auto   ability         = xi::JobAbility::Ignis;

                    if (localVarElement > 0)
                    {
                        element = localVarElement;
                    }

                    switch (static_cast<xi::Element>(element))
                    {
                        case xi::Element::Fire:
                            ability = xi::JobAbility::Unda;
                            break;
                        case xi::Element::Ice:
                            ability = xi::JobAbility::Ignis;
                            break;
                        case xi::Element::Wind:
                            ability = xi::JobAbility::Gelus;
                            break;
                        case xi::Element::Earth:
                            ability = xi::JobAbility::Flabra;
                            break;
                        case xi::Element::Thunder:
                            ability = xi::JobAbility::Tellus;
                            break;
                        case xi::Element::Water:
                            ability = xi::JobAbility::Sulpor;
                            break;
                        case xi::Element::Light:
                            ability = xi::JobAbility::Tenebrae;
                            break;
                        case xi::Element::Dark:
                            ability = xi::JobAbility::Lux;
                            break;
                        default:
                            ability = xi::JobAbility::Ignis;
                            break;
                    }
                    controller->Ability(target->entityId(), std::to_underlying(ability));
                    executedAnyAction = true;
                }
            }
            else if (action.reaction == G_REACTION::MS)
            {
                if (action.select == G_SELECT::SPECIFIC)
                {
                    controller->MobSkill(target->entityId(), static_cast<xi::MobSkill>(action.select_arg), std::nullopt);
                    executedAnyAction = true;
                }
            }
            else if (action.reaction == G_REACTION::ANIM_STRING)
            {
                static constexpr std::array<const char*, 5> animationList = {
                    "sp00",
                    "sp10",
                    "sp20",
                    "sp30",
                    "sp40"
                };

                if (POwner->loc.zone == nullptr || !POwner->PMaster || POwner->PAI->PathFind->IsFollowingPath())
                {
                    continue;
                }

                if (action.select == G_SELECT::RANDOM_ANIMATION)
                {
                    // action.select_arg is the number of animations to include from the animationList.
                    // Clamp to [1, animationList.size()].
                    size_t usableCount = static_cast<size_t>(action.select_arg);
                    usableCount        = std::clamp<size_t>(usableCount, 1, animationList.size());

                    const auto  randomIndex = xirand::GetRandomNumber<size_t>(0, usableCount);
                    const auto* animString  = animationList[randomIndex];

                    POwner->loc.zone->PushPacket(
                        POwner,
                        CHAR_INRANGE,
                        std::make_unique<GP_SERV_COMMAND_SCHEDULOR>(POwner, target, animString));

                    executedAnyAction = true;
                }
                else if (action.select == G_SELECT::SPECIFIC)
                {
                    size_t animIndex = static_cast<size_t>(action.select_arg);

                    if (animIndex >= animationList.size())
                    {
                        animIndex = xirand::GetRandomNumber<size_t>(0, 3);
                    }

                    const auto* animString = animationList[animIndex];

                    POwner->loc.zone->PushPacket(
                        POwner,
                        CHAR_INRANGE,
                        std::make_unique<GP_SERV_COMMAND_SCHEDULOR>(POwner, target, animString));

                    executedAnyAction = true;
                }
            }
        }

        // If we executed any action and the gambit has a retry_delay, set last_used
        if (executedAnyAction && gambit.retry_delay != 0)
        {
            gambit.last_used = tick;
        }
    }
}

auto CGambitsContainer::CheckTrigger(const CBattleEntity* triggerTarget, const Gambit_t& gambit, size_t predicateGroupIndex, PredicateGroup_t& predicateGroup) -> bool
{
    TracyZoneScoped;

    if (triggerTarget == nullptr)
    {
        return false;
    }

    auto*             controller = static_cast<CTrustController*>(POwner->PAI->GetController());
    std::vector<bool> predicateResults;

    // Iterate and collect results from all predicates in the group
    for (size_t predicateIndex = 0; predicateIndex < predicateGroup.predicates.size(); ++predicateIndex)
    {
        auto& predicate = predicateGroup.predicates[predicateIndex];
        switch (predicate.condition)
        {
            case G_CONDITION::ALWAYS:
            {
                predicateResults.push_back(true);
                continue;
            }
            case G_CONDITION::HPP_LT:
            {
                predicateResults.push_back(triggerTarget->GetHPP() < predicate.condition_arg);
                continue;
            }
            case G_CONDITION::HPP_GTE:
            {
                predicateResults.push_back(triggerTarget->GetHPP() >= predicate.condition_arg);
                continue;
            }
            case G_CONDITION::MPP_LT:
            {
                predicateResults.push_back(triggerTarget->GetMPP() < predicate.condition_arg);
                continue;
            }
            case G_CONDITION::MPP_GTE:
            {
                predicateResults.push_back(triggerTarget->GetMPP() >= predicate.condition_arg);
                continue;
            }
            case G_CONDITION::TP_LT:
            {
                predicateResults.push_back(triggerTarget->health.tp < (int16)predicate.condition_arg);
                continue;
            }
            case G_CONDITION::TP_GTE:
            {
                predicateResults.push_back(triggerTarget->health.tp >= (int16)predicate.condition_arg);
                continue;
            }
            case G_CONDITION::STATUS:
            {
                predicateResults.push_back(triggerTarget->StatusEffectContainer->HasStatusEffect(static_cast<xi::StatusEffect>(predicate.condition_arg)));
                continue;
            }
            case G_CONDITION::NOT_STATUS:
            {
                predicateResults.push_back(!triggerTarget->StatusEffectContainer->HasStatusEffect(static_cast<xi::StatusEffect>(predicate.condition_arg)));
                continue;
            }
            case G_CONDITION::TIMER:
            {
                if (predicate.condition_arg == 0)
                {
                    predicateResults.push_back(true);
                    continue;
                }

                const auto key      = fmt::format("{}:{}:{}", gambit.identifier, predicateGroupIndex, predicateIndex);
                const auto interval = std::chrono::seconds(predicate.condition_arg);
                const auto now      = timer::now();

                auto [it, inserted] = m_timerConditionLastTrigger.try_emplace(key, now);

                if (inserted)
                {
                    // first evaluation is true, then gated by interval
                    predicateResults.push_back(true);
                }
                else if (now - it->second >= interval)
                {
                    it->second = now;
                    predicateResults.push_back(true);
                }
                else
                {
                    predicateResults.push_back(false);
                }
                continue;
            }
            case G_CONDITION::JA_ON_COOLDOWN:
            {
                auto* PAbility = ability::GetAbility(static_cast<xi::JobAbility>(predicate.condition_arg));
                predicateResults.push_back(PAbility->getRecastTime() > 0s);
                continue;
            }
            case G_CONDITION::LVL_LT:
            {
                predicateResults.push_back(triggerTarget->GetMLevel() < predicate.condition_arg);
                continue;
            }
            case G_CONDITION::LVL_GTE:
            {
                predicateResults.push_back(triggerTarget->GetMLevel() >= predicate.condition_arg);
                continue;
            }
            case G_CONDITION::HAS_RUNES:
            {
                bool hasRunes = !triggerTarget->StatusEffectContainer->GetAllRuneEffects().empty();
                predicateResults.push_back(hasRunes);
                continue;
            }
            case G_CONDITION::NO_MAX_RUNE:
            {
                auto maxRuneEffect = 1;
                bool canUseRunes   = true;

                if (POwner->GetMJob() == xi::Job::RUN)
                {
                    if (POwner->GetMLevel() >= 65)
                    {
                        maxRuneEffect = 3;
                    }
                    else if (POwner->GetMLevel() >= 35)
                    {
                        maxRuneEffect = 2;
                    }
                }

                if (triggerTarget->StatusEffectContainer->GetAllRuneEffects().size() >= maxRuneEffect)
                {
                    canUseRunes = false;
                }

                predicateResults.push_back(canUseRunes);
                continue;
            }
            case G_CONDITION::NO_SAMBA:
            {
                bool noSamba = true;
                if (triggerTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::DrainSamba) ||
                    triggerTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::HasteSamba))
                {
                    noSamba = false;
                }
                predicateResults.push_back(noSamba);
                continue;
            }
            case G_CONDITION::NO_STORM:
            {
                bool noStorm = true;
                // clang-format off
                    if (triggerTarget->StatusEffectContainer->HasStatusEffect(
                    {
                        xi::StatusEffect::Firestorm,
                        xi::StatusEffect::Hailstorm,
                        xi::StatusEffect::Windstorm,
                        xi::StatusEffect::Sandstorm,
                        xi::StatusEffect::Thunderstorm,
                        xi::StatusEffect::Rainstorm,
                        xi::StatusEffect::Aurorastorm,
                        xi::StatusEffect::Voidstorm,
                        xi::StatusEffect::FirestormIi,
                        xi::StatusEffect::HailstormIi,
                        xi::StatusEffect::WindstormIi,
                        xi::StatusEffect::SandstormIi,
                        xi::StatusEffect::ThunderstormIi,
                        xi::StatusEffect::RainstormIi,
                        xi::StatusEffect::AurorastormIi,
                        xi::StatusEffect::VoidstormIi,
                    }))
                    {
                        noStorm = false;
                    }
                // clang-format on
                predicateResults.push_back(noStorm);
                continue;
            }
            case G_CONDITION::PT_HAS_TANK:
            {
                predicateResults.push_back(PartyHasTank());
                continue;
            }
            case G_CONDITION::NOT_PT_HAS_TANK:
            {
                predicateResults.push_back(!PartyHasTank());
                continue;
            }
            case G_CONDITION::STATUS_FLAG:
            {
                predicateResults.push_back(triggerTarget->StatusEffectContainer->HasStatusEffectByFlag(static_cast<xi::StatusEffectFlag>(predicate.condition_arg)));
                continue;
            }
            case G_CONDITION::HAS_TOP_ENMITY:
            {
                predicateResults.push_back((controller->GetTopEnmity()) ? controller->GetTopEnmity()->targid == POwner->targid : false);
                continue;
            }
            case G_CONDITION::NOT_HAS_TOP_ENMITY:
            {
                predicateResults.push_back((controller->GetTopEnmity()) ? controller->GetTopEnmity()->targid != POwner->targid : false);
                continue;
            }
            case G_CONDITION::SC_AVAILABLE:
            {
                auto* PSCEffect = triggerTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain);
                predicateResults.push_back(PSCEffect && PSCEffect->GetStartTime() + 3s < timer::now() && PSCEffect->GetTier() == 0);
                continue;
            }
            case G_CONDITION::NOT_SC_AVAILABLE:
            {
                auto* PSCEffect = triggerTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain);
                predicateResults.push_back(PSCEffect == nullptr);
                continue;
            }
            case G_CONDITION::MB_AVAILABLE:
            {
                auto* PSCEffect = triggerTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain);
                predicateResults.push_back(PSCEffect && PSCEffect->GetStartTime() + 3s < timer::now() && PSCEffect->GetTier() > 0);
                continue;
            }
            case G_CONDITION::LUNGE_MB_AVAILABLE:
            {
                auto* PSCEffect     = triggerTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain);
                bool  maybeUseLunge = false;

                if (PSCEffect && PSCEffect->GetStartTime() + 3s < timer::now() && PSCEffect->GetTier() > 0)
                {
                    xi::SkillchainType sc = static_cast<xi::SkillchainType>(PSCEffect->GetPower());

                    if (sc != xi::SkillchainType::None)
                    {
                        // Only consider tier 3 or 4 skillchains (Light/Dark are tier 3/4)
                        const auto tier = battleutils::GetSkillchainTier(sc);
                        if (tier >= 3)
                        {
                            // Match Light/Dark enums (covers Light, Light II, Darkness, Darkness II)
                            if (sc == xi::SkillchainType::Light || sc == xi::SkillchainType::LightIi)
                            {
                                if (POwner->StatusEffectContainer->HasStatusEffect(
                                        {
                                            xi::StatusEffect::Lux,
                                            xi::StatusEffect::Ignis,
                                            xi::StatusEffect::Flabra,
                                            xi::StatusEffect::Sulpor,
                                        }))
                                {
                                    maybeUseLunge = true;
                                }
                            }
                            else if (sc == xi::SkillchainType::Darkness || sc == xi::SkillchainType::DarknessIi)
                            {
                                if (POwner->StatusEffectContainer->HasStatusEffect(
                                        {
                                            xi::StatusEffect::Tenebrae,
                                            xi::StatusEffect::Tellus,
                                            xi::StatusEffect::Unda,
                                            xi::StatusEffect::Gelus,
                                        }))
                                {
                                    maybeUseLunge = true;
                                }
                            }
                        }
                    }
                }

                predicateResults.push_back(maybeUseLunge);
                continue;
            }
            case G_CONDITION::READYING_WS:
            {
                predicateResults.push_back(triggerTarget->PAI->IsCurrentState<CWeaponSkillState>());
                continue;
            }
            case G_CONDITION::READYING_MS:
            {
                predicateResults.push_back(triggerTarget->PAI->IsCurrentState<CMobSkillState>());
                continue;
            }
            case G_CONDITION::READYING_JA:
            {
                predicateResults.push_back(triggerTarget->PAI->IsCurrentState<CAbilityState>());
                continue;
            }
            case G_CONDITION::CASTING_MA:
            {
                predicateResults.push_back(triggerTarget->PAI->IsCurrentState<CMagicState>());
                continue;
            }
            case G_CONDITION::CASTING_DEBUFF:
            {
                // Check if the target is currently casting a debuff magic spell
                bool isDebuff = false;
                if (triggerTarget->PAI->IsCurrentState<CMagicState>())
                {
                    auto spell = static_cast<CMagicState*>(triggerTarget->PAI->GetCurrentState())->GetSpell();

                    if (spell->isDebuff())
                    {
                        isDebuff = true;
                    }
                }
                predicateResults.push_back(isDebuff);
                continue;
            }
            case G_CONDITION::CASTING_ELE_MA_AOE:
            {
                bool isAOE = false;
                if (triggerTarget->PAI->IsCurrentState<CMagicState>())
                {
                    auto spellElement  = static_cast<CMagicState*>(triggerTarget->PAI->GetCurrentState())->GetSpell()->getElement();
                    auto isElementalMA = spellElement >= xi::Element::Fire && spellElement <= xi::Element::Water;
                    auto spellAOEType  = static_cast<CMagicState*>(triggerTarget->PAI->GetCurrentState())->GetSpell()->getAOE();
                    if (isElementalMA && spellAOEType == xi::SpellAoe::Radial)
                    {
                        isAOE = true;
                    }
                }
                predicateResults.push_back(isAOE);
                continue;
            }
            case G_CONDITION::CASTING_ELEMENT_MA:
            {
                bool isElementalMA = false;
                if (triggerTarget->PAI->IsCurrentState<CMagicState>())
                {
                    auto spellElement = static_cast<CMagicState*>(triggerTarget->PAI->GetCurrentState())->GetSpell()->getElement();
                    isElementalMA     = spellElement >= xi::Element::Fire && spellElement <= xi::Element::Water;
                }
                predicateResults.push_back(isElementalMA);
                continue;
            }
            case G_CONDITION::CAST_ELE_MA_SELF:
            {
                bool isElementalMAOnSelf = false;
                if (triggerTarget->PAI->IsCurrentState<CMagicState>())
                {
                    const auto* PState        = static_cast<CMagicState*>(triggerTarget->PAI->GetCurrentState());
                    const auto  spellElement  = PState->GetSpell()->getElement();
                    const auto  isElementalMA = spellElement >= xi::Element::Fire && spellElement <= xi::Element::Water;
                    if (PState->target() == POwner && isElementalMA)
                    {
                        isElementalMAOnSelf = true;
                    }
                }
                predicateResults.push_back(isElementalMAOnSelf);
                continue;
            }
            case G_CONDITION::NEED_ELE_BAREFFECT:
            {
                bool needBarEffect = false;
                if (triggerTarget->PAI->IsCurrentState<CMagicState>())
                {
                    auto spellElement = static_cast<CMagicState*>(triggerTarget->PAI->GetCurrentState())->GetSpell()->getElement();

                    switch (spellElement)
                    {
                        case xi::Element::Fire:
                            needBarEffect = !POwner->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Barfire);
                            break;
                        case xi::Element::Ice:
                            needBarEffect = !POwner->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Barblizzard);
                            break;
                        case xi::Element::Wind:
                            needBarEffect = !POwner->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Baraero);
                            break;
                        case xi::Element::Earth:
                            needBarEffect = !POwner->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Barstone);
                            break;
                        case xi::Element::Thunder:
                            needBarEffect = !POwner->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Barthunder);
                            break;
                        case xi::Element::Water:
                            needBarEffect = !POwner->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Barwater);
                            break;
                        default:
                            needBarEffect = false;
                            spellElement  = battleutils::GetDayElement();
                            break;
                    }
                    POwner->SetLocalVar("[Gambit]CastElement", std::to_underlying(spellElement));
                }
                predicateResults.push_back(needBarEffect);
                continue;
            }
            case G_CONDITION::IS_ECOSYSTEM:
            {
                predicateResults.push_back(triggerTarget->m_EcoSystem == static_cast<xi::Ecosystem>(predicate.condition_arg));
                continue;
            }
            case G_CONDITION::RANDOM:
            {
                predicateResults.push_back(xirand::GetRandomNumber<uint16>(100) < (int16)predicate.condition_arg);
                continue;
            }
            case G_CONDITION::HP_MISSING:
            {
                predicateResults.push_back((triggerTarget->health.maxhp - triggerTarget->health.hp) >= (int16)predicate.condition_arg);
                continue;
            }
            case G_CONDITION::SUB_ANIMATION:
            {
                predicateResults.push_back(triggerTarget->animationsub == predicate.condition_arg);
                continue;
            }
            case G_CONDITION::VAL_URIEL_CHECK:
            {
                bool  canUseUriel = false;
                auto* PMaster     = dynamic_cast<CCharEntity*>(POwner->PMaster);
                auto* PMob        = dynamic_cast<CMobEntity*>(PMaster->GetBattleTarget());

                if (PMob != nullptr && PMob->PEnmityContainer != nullptr)
                {
                    bool masterHasEnmity         = PMob->PEnmityContainer->HasID(PMaster->id);
                    bool valHasEnmity            = PMob->PEnmityContainer->HasID(POwner->id);
                    bool valHasTopEnmity         = (controller->GetTopEnmity()) ? controller->GetTopEnmity()->targid == POwner->targid : false;
                    bool masterHasOffTargetAggro = false;

                    if (PMaster->PNotorietyContainer != nullptr && PMaster->PNotorietyContainer->hasEnmity())
                    {
                        for (auto it = PMaster->PNotorietyContainer->begin(); it != PMaster->PNotorietyContainer->end(); ++it)
                        {
                            if (masterHasOffTargetAggro)
                            {
                                break;
                            }

                            auto* PZoneMob = dynamic_cast<CMobEntity*>(*it);
                            if (!PZoneMob || !PZoneMob->isAlive())
                            {
                                continue;
                            }

                            if (distance(POwner->loc.p, PZoneMob->loc.p) > 10.0f)
                            {
                                continue;
                            }

                            const bool targetingMaster        = (PZoneMob->battleTarget() == PMaster);
                            const bool isMastersCurrentTarget = (PZoneMob->id == PMob->id);
                            const bool hostile                = (PZoneMob->allegiance != PMaster->allegiance);

                            if (targetingMaster && !isMastersCurrentTarget && hostile)
                            {
                                masterHasOffTargetAggro = true;
                            }
                        }
                    }

                    if ((masterHasEnmity && !valHasTopEnmity) || masterHasOffTargetAggro)
                    {
                        auto   timeNow          = std::chrono::system_clock::now();
                        uint32 lastUrielTime    = POwner->GetLocalVar("[Gambit]LastUrielTime");
                        auto   distanceToTarget = distance(POwner->loc.p, PMob->loc.p);

                        auto lastTimePoint = std::chrono::time_point<std::chrono::system_clock>(std::chrono::seconds(lastUrielTime));
                        auto timeDiff      = timeNow - lastTimePoint;
                        bool longCooldown  = (timeDiff >= std::chrono::seconds(30)); // Standard Cooldown
                        bool shortCooldown = (timeDiff >= std::chrono::seconds(5));  // New Target Cooldown

                        canUseUriel = (distanceToTarget <= 10.0f) &&
                                      ((valHasEnmity && longCooldown) || (!valHasEnmity && shortCooldown) || (masterHasOffTargetAggro && longCooldown));
                    }
                }
                predicateResults.push_back(canUseUriel);
                continue;
            }
            default:
            {
                predicateResults.push_back(false);
            }
        }
    }

    // Evaluate the group of predicates
    switch (predicateGroup.logic)
    {
        case G_LOGIC::AND:
        {
            return std::ranges::all_of(
                predicateResults,
                [](const bool result)
                {
                    return result;
                });
        }
        case G_LOGIC::OR:
        {
            return std::ranges::any_of(
                predicateResults,
                [](const bool result)
                {
                    return result;
                });
        }
        default:
            return false;
    }
}

auto CGambitsContainer::TryTrustSkill() -> bool
{
    TracyZoneScoped;

    auto* target = POwner->GetBattleTarget();

    if (!target)
    {
        return false;
    }

    auto checkTPTrigger = [&]() -> bool
    {
        if (POwner->health.tp >= 3000)
        {
            return true;
        } // Go, go, go!

        switch (tp_trigger)
        {
            case G_TP_TRIGGER::ASAP:
            {
                return true;
            }
            case G_TP_TRIGGER::RANDOM:
            {
                bool result = false;
                // clang-format off
                if (tp_value <= 1000) // If the value provided by the script is missing or too low
                {
                    tp_value = 1000; // Apply the minimum TP Hold Threshold
                }
                if (POwner->health.tp >= tp_value && xirand::GetRandomNumber<uint16>(10000) < tp_value)
                {
                    result = true;
                }
                // clang-format on
                return result;
            }
            case G_TP_TRIGGER::OPENER:
            {
                bool result = false;
                // clang-format off
                static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
                {
                    if (tp_value <= 1000) // If the value provided by the script is missing or too low
                    {
                        tp_value = 1000; // Apply the minimum TP Hold Threshold
                    }
                    if (PMember->health.tp >= tp_value && PMember != POwner)
                    {
                        result = true;
                    }
                });
                // clang-format on
                return result;
            }
            case G_TP_TRIGGER::CLOSER: // Hold TP indefinitely to close a SC.
            {
                auto* PSCEffect = target->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain);

                // TODO: ...and has a valid WS...

                return PSCEffect && PSCEffect->GetStartTime() + 3s < timer::now() && PSCEffect->GetTier() == 0;
            }
            case G_TP_TRIGGER::CLOSER_UNTIL_TP: // Will hold TP to close a SC, but WS immediately once specified value is reached.
            {
                if (tp_value <= 1500) // If the value provided by the script is missing or too low
                {
                    tp_value = 1500; // Apply the minimum TP Hold Threshold
                }
                if (POwner->health.tp >= tp_value) // tp_value reached
                {
                    return true; // Time to WS!
                }
                auto* PSCEffect = target->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain);

                // TODO: ...and has a valid WS...

                return PSCEffect && PSCEffect->GetStartTime() + 3s < timer::now() && PSCEffect->GetTier() == 0;
            }
            default:
            {
                return false;
            }
        }
    };

    Maybe<TrustSkill_t> chosen_skill;
    xi::SkillchainType  chosen_skillchain = xi::SkillchainType::None;
    if (checkTPTrigger() && !tp_skills.empty())
    {
        switch (tp_select)
        {
            case G_SELECT::RANDOM:
            {
                auto* PSCEffect = target->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain);

                if (!PSCEffect) // Opener, if no skillchain available select a random ws
                {
                    chosen_skill = xirand::GetRandomElement(tp_skills);
                    break;
                }

                // Closer, if a skillchain is available select a random ws that can close it, if multiple are available select the one that creates the best skillchain
                for (auto& skill : tp_skills)
                {
                    std::list<xi::SkillchainType> resonanceProperties;
                    if (uint16 power = PSCEffect->GetPower())
                    {
                        resonanceProperties.emplace_back((xi::SkillchainType)(power & 0xF));
                        resonanceProperties.emplace_back((xi::SkillchainType)(power >> 4 & 0xF));
                        resonanceProperties.emplace_back((xi::SkillchainType)(power >> 8));
                    }

                    std::list<xi::SkillchainType> skillProperties;
                    skillProperties.emplace_back((xi::SkillchainType)skill.primary);
                    skillProperties.emplace_back((xi::SkillchainType)skill.secondary);
                    skillProperties.emplace_back((xi::SkillchainType)skill.tertiary);
                    if (xi::SkillchainType possible_skillchain = battleutils::FormSkillchain(resonanceProperties, skillProperties);
                        possible_skillchain != xi::SkillchainType::None)
                    {
                        if (possible_skillchain >= chosen_skillchain)
                        {
                            chosen_skill      = skill;
                            chosen_skillchain = possible_skillchain;
                        }
                    }
                }
                break;
            }
            case G_SELECT::HIGHEST: // Form the best possible skillchain
            {
                auto* PSCEffect = target->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain);

                if (!PSCEffect) // Opener
                {
                    // TODO: This relies on the skills being passed in in some kind of correct order...
                    // Probably best to do this another way
                    chosen_skill = tp_skills.at(tp_skills.size() - 1);
                    break;
                }

                // Closer
                for (auto& skill : tp_skills)
                {
                    std::list<xi::SkillchainType> resonanceProperties;
                    if (uint16 power = PSCEffect->GetPower())
                    {
                        resonanceProperties.emplace_back((xi::SkillchainType)(power & 0xF));
                        resonanceProperties.emplace_back((xi::SkillchainType)(power >> 4 & 0xF));
                        resonanceProperties.emplace_back((xi::SkillchainType)(power >> 8));
                    }

                    std::list<xi::SkillchainType> skillProperties;
                    skillProperties.emplace_back((xi::SkillchainType)skill.primary);
                    skillProperties.emplace_back((xi::SkillchainType)skill.secondary);
                    skillProperties.emplace_back((xi::SkillchainType)skill.tertiary);
                    if (xi::SkillchainType possible_skillchain = battleutils::FormSkillchain(resonanceProperties, skillProperties);
                        possible_skillchain != xi::SkillchainType::None)
                    {
                        if (possible_skillchain >= chosen_skillchain)
                        {
                            chosen_skill      = skill;
                            chosen_skillchain = possible_skillchain;
                        }
                    }
                }
                break;
            }
            case G_SELECT::SPECIAL_AYAME:
            {
                auto* PMaster                = static_cast<CCharEntity*>(POwner->PMaster);
                auto* PMasterController      = static_cast<CPlayerController*>(PMaster->PAI->GetController());
                auto* PMasterLastWeaponSkill = PMasterController->getLastWeaponSkill();

                if (PMasterLastWeaponSkill != nullptr)
                {
                    for (auto& skill : tp_skills)
                    {
                        std::list<xi::SkillchainType> resonanceProperties;
                        resonanceProperties.emplace_back((xi::SkillchainType)skill.primary);
                        resonanceProperties.emplace_back((xi::SkillchainType)skill.secondary);
                        resonanceProperties.emplace_back((xi::SkillchainType)skill.tertiary);

                        std::list<xi::SkillchainType> skillProperties;
                        skillProperties.emplace_back((xi::SkillchainType)PMasterLastWeaponSkill->getPrimarySkillchain());
                        skillProperties.emplace_back((xi::SkillchainType)PMasterLastWeaponSkill->getSecondarySkillchain());
                        skillProperties.emplace_back((xi::SkillchainType)PMasterLastWeaponSkill->getTertiarySkillchain());
                        if (xi::SkillchainType possible_skillchain = battleutils::FormSkillchain(resonanceProperties, skillProperties);
                            possible_skillchain != xi::SkillchainType::None)
                        {
                            if (possible_skillchain >= chosen_skillchain)
                            {
                                chosen_skill      = skill;
                                chosen_skillchain = possible_skillchain;
                            }
                        }
                    }
                }
                else
                {
                    chosen_skill = tp_skills.at(tp_skills.size() - 1);
                }

                break;
            }
            case G_SELECT::SPECIAL_AUGUST:
            {
                static const uint32                     NO_QUARTER  = 3658;
                static const std::unordered_set<uint32> daybreak_ws = { 3656, 3657 };
                static const std::unordered_set<uint32> regular_ws  = { 3653, 3654, 3655 };

                bool   maybeDaybreakActive = POwner->animationsub == 5; // Daybreak active is sub animation 5, retail does the same thing.
                uint32 lastSkillUsed       = POwner->GetLocalVar("[Gambit]LastDaybreakSkill");

                std::vector<TrustSkill_t> candidates;

                if (maybeDaybreakActive)
                {
                    // Only trigger No Quarter if the last skill used was ACTUALLY a Daybreak opener
                    if (daybreak_ws.contains(lastSkillUsed))
                    {
                        for (const auto& tskill : tp_skills)
                        {
                            if (tskill.skill_id == NO_QUARTER)
                            {
                                chosen_skill = tskill;
                                break;
                            }
                        }
                    }

                    // If we didn't pick No Quarter (either lastSkill was 0 or a regular skill)
                    if (!chosen_skill)
                    {
                        for (const auto& tskill : tp_skills)
                        {
                            if (daybreak_ws.contains(tskill.skill_id))
                            {
                                candidates.push_back(tskill);
                            }
                        }
                    }
                }
                else
                {
                    // Normal state: use standard rotation
                    for (const auto& tskill : tp_skills)
                    {
                        if (regular_ws.contains(tskill.skill_id))
                        {
                            candidates.push_back(tskill);
                        }
                    }
                    // Clear the localVar so the next Daybreak starts fresh
                    if (lastSkillUsed != 0)
                    {
                        POwner->SetLocalVar("[Gambit]LastDaybreakSkill", 0);
                    }
                }

                if (!candidates.empty() && !chosen_skill)
                {
                    chosen_skill = xirand::GetRandomElement(candidates);
                }

                // Only update the localVar if actually picked a skill
                applyTo(chosen_skill, [&](const TrustSkill_t& skill)
                        {
                            POwner->SetLocalVar("[Gambit]LastDaybreakSkill", skill.skill_id);
                        });

                break;
            }
            default:
            {
                break;
            }
        }
    }

    if (chosen_skill)
    {
        auto* controller = static_cast<CTrustController*>(POwner->PAI->GetController());
        if (chosen_skill->skill_type == G_REACTION::WS)
        {
            CWeaponSkill* PWeaponSkill = battleutils::GetWeaponSkill(chosen_skill->skill_id);
            if (PWeaponSkill == nullptr)
            {
                ShowError("G_REACTION::WS: PWeaponSkill was null.");
                return false;
            }

            if ((chosen_skill->valid_targets & xi::TargetType::Self) != xi::TargetType::None)
            {
                target = POwner;
            }
            else
            {
                target = POwner->GetBattleTarget();
            }
            controller->WeaponSkill(target->entityId(), PWeaponSkill->getID());
        }
        else // Mobskill
        {
            if ((chosen_skill->valid_targets & xi::TargetType::Self) != xi::TargetType::None || (chosen_skill->valid_targets & xi::TargetType::PlayerParty) != xi::TargetType::None)
            {
                target = POwner;
            }
            else
            {
                target = POwner->GetBattleTarget();
            }
            controller->MobSkill(target->entityId(), static_cast<xi::MobSkill>(chosen_skill->skill_id), std::nullopt);
        }
        return true;
    }
    return false;
}

// currently only used for Uka Totlihn to determin what samba to use.
auto CGambitsContainer::PartyHasHealer() -> bool
{
    bool hasHealer = false;
    // clang-format off
        static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
        {
            auto jobType = PMember->GetMJob();

            if (jobType == xi::Job::WHM || jobType == xi::Job::RDM || jobType == xi::Job::PLD || jobType == xi::Job::SCH)
            {
                hasHealer = true;
            }
        });
    // clang-format on
    return hasHealer;
}

// used to check for tanks in party (Volker, AA Hume)
auto CGambitsContainer::PartyHasTank() -> bool
{
    bool hasTank = false;
    // clang-format off
        static_cast<CCharEntity*>(POwner->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
        {
            auto jobType = PMember->GetMJob();

            if (jobType == xi::Job::NIN || jobType == xi::Job::PLD || jobType == xi::Job::RUN)
            {
                hasTank = true;
            }
        });
    // clang-format on
    return hasTank;
}

} // namespace gambits
