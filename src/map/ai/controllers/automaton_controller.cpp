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

#include "automaton_controller.h"

#include "ai/ai_container.h"
#include "ai/states/ability_state.h"
#include "ai/states/weaponskill_state.h"
#include "common/utils.h"
#include "common/xirand.h"
#include "data/enums/automaton_frame.h"
#include "data/enums/automaton_head.h"
#include "data/enums/weapon_sub_skill.h"
#include "enmity_container.h"
#include "entities/trust_entity.h"
#include "lua/luautils.h"
#include "mob_spell_container.h"
#include "mobskill.h"
#include "navmesh/navmesh.h"
#include "recast_container.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "utils/dataset_loader.h"
#include "utils/itemutils.h"
#include "utils/puppetutils.h"
#include "zone.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <numbers>
#include <utility>
#include <vector>

CAutomatonController::CAutomatonController(CAutomatonEntity* PPet)
: CPetController(PPet)
, PAutomaton(PPet)
{
    setCooldowns();
}

void CAutomatonController::setCooldowns()
{
    switch (PAutomaton->frame())
    {
        case xi::AutomatonFrame::Sharpshot:
        {
            switch (PAutomaton->head())
            {
                case xi::AutomatonHead::Sharpshot:
                    m_rangedCooldown = 20s;
                    break;
                case xi::AutomatonHead::Harlequin:
                    m_rangedCooldown = 25s;
                    break;
                default:
                    m_rangedCooldown = 36s;
            }
        }
        break;
        case xi::AutomatonFrame::Harlequin:
        case xi::AutomatonFrame::Stormwaker:
        {
            setMagicCooldowns();
        }
        break;
        case xi::AutomatonFrame::Valoredge:
        {
            m_shieldbashCooldown = 3min;
        }
        break;
        case xi::AutomatonFrame::None:
            break;
    }
}

// Automaton magic cooldowns, looked up once on automaton creation and stored as variables.
void CAutomatonController::setMagicCooldowns()
{
    const auto maybeCooldowns = lua["xi"]["pets"]["automaton"]["magicCooldowns"].get<sol::optional<sol::table>>();
    if (!maybeCooldowns)
    {
        ShowError("CAutomatonController::setMagicCooldowns() - Missing xi.pets.automaton.magicCooldowns");
        return;
    }

    const auto head = static_cast<uint8>(PAutomaton->head());

    const auto maybeHeadCooldowns = (*maybeCooldowns)[head].get<sol::optional<sol::table>>();
    if (!maybeHeadCooldowns)
    {
        ShowErrorFmt("CAutomatonController::setMagicCooldowns() - Missing magic cooldowns for head {}", static_cast<uint16>(head));
        return;
    }

    const auto& headCooldowns = *maybeHeadCooldowns;

    const auto categoryCooldown = [&headCooldowns](const char* key) -> timer::duration
    {
        return std::chrono::seconds(headCooldowns[key].get<sol::optional<int32>>().value_or(0));
    };

    m_magicCooldown     = categoryCooldown("global");
    m_healCooldown      = categoryCooldown("healing");
    m_enfeebleCooldown  = categoryCooldown("enfeebling");
    m_elementalCooldown = categoryCooldown("elemental");
    m_enhanceCooldown   = categoryCooldown("enhancing");
    m_statusCooldown    = categoryCooldown("statusRemoval");
}

auto CAutomatonController::hasTypeTwoAnimator() const -> bool
{
    const CBattleEntity* PMaster = PAutomaton->PMaster;
    if (!PMaster)
    {
        return false;
    }

    const auto* PAnimator = dynamic_cast<CItemWeapon*>(PMaster->m_Weapons[SLOT_RANGED]);

    return PAnimator && PAnimator->getSubSkillType() == std::to_underlying(xi::WeaponSubSkill::AnimatorIi);
}

auto CAutomatonController::GetCurrentManeuvers() const -> CurrentManeuvers
{
    const auto& statuses = PAutomaton->PMaster->StatusEffectContainer;
    return {
        .fire    = statuses->GetEffectsCount(xi::StatusEffect::FireManeuver),
        .ice     = statuses->GetEffectsCount(xi::StatusEffect::IceManeuver),
        .wind    = statuses->GetEffectsCount(xi::StatusEffect::WindManeuver),
        .earth   = statuses->GetEffectsCount(xi::StatusEffect::EarthManeuver),
        .thunder = statuses->GetEffectsCount(xi::StatusEffect::ThunderManeuver),
        .water   = statuses->GetEffectsCount(xi::StatusEffect::WaterManeuver),
        .light   = statuses->GetEffectsCount(xi::StatusEffect::LightManeuver),
        .dark    = statuses->GetEffectsCount(xi::StatusEffect::DarkManeuver),
    };
}

auto CAutomatonController::DoCombatTick(timer::time_point tick) -> Task<void>
{
    if ((PAutomaton->PMaster == nullptr || PAutomaton->PMaster->isDead()) && PAutomaton->isAlive())
    {
        PAutomaton->Die();
        co_return;
    }

    setTarget(PAutomaton->battleTarget().resolve<CBattleEntity>());

    if (TryDeaggro())
    {
        Disengage();
        co_return;
    }

    // Automatons only attempt actions in 3 second intervals (Reduced by the Tactical Processor)
    if (TryAction())
    {
        const auto maneuvers = GetCurrentManeuvers();

        if (TryShieldBash())
        {
            m_LastShieldBashTime = m_Tick;
            co_return;
        }

        if (TrySpellcast(maneuvers))
        {
            m_LastMagicTime = m_Tick;
            co_return;
        }

        if (TryTPMove())
        {
            co_return;
        }

        if (TryRangedAttack())
        {
            m_LastRangedTime = m_Tick;
            co_return;
        }

        if (TryAttachment())
        {
            co_return;
        }
    }

    Move();
}

void CAutomatonController::Move()
{
    if (m_Tick <= m_LastCastEndTime + CastRecoveryTime)
    {
        return;
    }

    auto* PTarget = target().resolve<CBattleEntity>();

    if (PTarget && hasTypeTwoAnimator())
    {
        MoveToRing(PTarget);
        return;
    }

    const bool isMeleeBuild = PAutomaton->frame() == xi::AutomatonFrame::Valoredge || PAutomaton->head() < xi::AutomatonHead::Sharpshot;
    const bool isOutOfMP    = PAutomaton->health.mp < 8 && PAutomaton->health.maxmp > 8;
    const bool isSilenced   = PAutomaton->health.maxmp > 8 && PAutomaton->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Silence, xi::StatusEffect::Mute });
    const bool isOutOfRange = PTarget && !isWithinDistance(PAutomaton->loc.p, PTarget->loc.p, 21.0f);

    if (isMeleeBuild || isOutOfMP || isSilenced || isOutOfRange)
    {
        PAutomaton->m_Behavior &= ~xi::Behavior::Standback;
    }
    else if (!PAutomaton->PAI->PathFind->IsFollowingPath())
    {
        PAutomaton->m_Behavior |= xi::Behavior::Standback;
    }

    CPetController::Move();
}

// Runs in short straight legs of random direction and length until it stands on the ring.
// After too many legs it stays put until it casts or the target moves.
void CAutomatonController::MoveToRing(CBattleEntity* PTarget)
{
    if (!PAutomaton->PAI->CanFollowPath())
    {
        return;
    }

    if (!isWithinDistance(m_ringTargetPosition, PTarget->loc.p, 1.0f))
    {
        m_ringTargetPosition = PTarget->loc.p;
        m_ringLegs           = 0;
    }

    const auto& PPathFind       = PAutomaton->PAI->PathFind;
    const float currentDistance = distance(PAutomaton->loc.p, PTarget->loc.p);
    const bool  canSeeTarget    = CanSeeTargetCached();
    const bool  isOnRing        = canSeeTarget && currentDistance >= RingMinDistance && currentDistance <= RingMaxDistance;
    const bool  isTargeted      = PTarget->battleTarget() == PAutomaton;

    if (isOnRing || isTargeted || PAutomaton->GetSpeed() == 0)
    {
        m_ringLegs = 0;
        PPathFind->Clear();
        FaceTarget();
        return;
    }

    if (currentDistance > RingMaxDistance || !canSeeTarget)
    {
        if (!m_isApproachingRing || !PPathFind->IsFollowingPath() || !isWithinDistance(PPathFind->GetDestination(), PTarget->loc.p, 2.0f))
        {
            PPathFind->PathInRange(PTarget->loc.p, 2.0f, PATHFLAG_RUN);
            m_isApproachingRing = true;
        }

        // Never step past the ring while the target is in sight.
        const float stepCap = [&]() -> float
        {
            if (canSeeTarget)
            {
                return currentDistance - RingInwardStop;
            }

            return std::numeric_limits<float>::max();
        }();

        PPathFind->FollowPath(m_Tick, stepCap);
        return;
    }

    if (m_isApproachingRing || !PPathFind->IsFollowingPath())
    {
        PPathFind->Clear();
        m_isApproachingRing = false;

        if (m_ringLegs >= RingMaxLegs)
        {
            FaceTarget();
            return;
        }

        ++m_ringLegs;

        if (!StartRingLeg(PTarget))
        {
            FaceTarget();
            return;
        }
    }

    PPathFind->FollowPath(m_Tick);
}

auto CAutomatonController::StartRingLeg(CBattleEntity* PTarget) -> bool
{
    const position_t start      = PAutomaton->loc.p;
    const float      heading    = xirand::GetRandomNumber(0.0f, 2.0f * std::numbers::pi_v<float>);
    const float      directionX = std::cos(heading);
    const float      directionZ = std::sin(heading);
    const float      offsetX    = start.x - PTarget->loc.p.x;
    const float      offsetZ    = start.z - PTarget->loc.p.z;

    // Distance along the heading at which the leg crosses the ring.
    const float along      = offsetX * directionX + offsetZ * directionZ;
    const float toRing     = std::sqrt(along * along + RingOutwardStop * RingOutwardStop - offsetX * offsetX - offsetZ * offsetZ) - along;
    const float legLength  = std::min(toRing, xirand::GetRandomNumber(0.0f, RingMaxLegLength));
    const auto& PPathFind  = PAutomaton->PAI->PathFind;
    position_t  legEnd     = start;
    position_t  surfaceEnd = start;

    legEnd.x += directionX * legLength;
    legEnd.z += directionZ * legLength;

    // The leg ends early where the walkable ground does.
    if (PAutomaton->loc.zone->navMesh()->moveAlongSurface(start, legEnd, surfaceEnd))
    {
        legEnd = surfaceEnd;
    }
    else if (!PPathFind->ValidPosition(legEnd) || !PAutomaton->CanSeeTarget(legEnd))
    {
        return false;
    }

    return !isWithinDistance(start, legEnd, RingMinLegLength) &&
           PTarget->CanSeeTarget(legEnd) &&
           PPathFind->PathTo(legEnd, PATHFLAG_RUN);
}

auto CAutomatonController::TryAction() -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    if (m_Tick > m_LastActionTime + (m_actionCooldown - std::chrono::milliseconds(PAutomaton->getMod(xi::Mod::AUTO_DECISION_DELAY) * 10)))
    {
        m_LastActionTime = m_Tick;
        PAutomaton->PAI->EventHandler.triggerListener("AUTOMATON_AI_TICK", PAutomaton, PTarget);

        return true;
    }

    return false;
}

auto CAutomatonController::TryShieldBash() -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    CState* PState = PTarget->PAI->GetCurrentState();

    if (m_shieldbashCooldown > 0s && PState && PState->CanInterrupt() &&
        m_Tick > m_LastShieldBashTime + (m_shieldbashCooldown - std::chrono::seconds(PAutomaton->getMod(xi::Mod::AUTO_SHIELD_BASH_DELAY))))
    {
        return MobSkill(PTarget->entityId(), xi::MobSkill::ShieldBashAutomaton, std::nullopt);
    }

    return false;
}

auto CAutomatonController::TrySpellcast(const CurrentManeuvers& maneuvers) -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    // Apparently the automaton has nothing in its spell list, so CanCastSpells must ignore spell lists and recasts?
    if (!PAutomaton->PMaster || m_magicCooldown == 0s ||
        m_Tick <= m_LastMagicTime + (m_magicCooldown + std::chrono::seconds(PAutomaton->getMod(xi::Mod::AUTO_MAGIC_COOLDOWN))) || !CanCastSpells(IgnoreRecastsAndCosts::Yes))
    {
        return false;
    }

    switch (PAutomaton->head())
    {
        case xi::AutomatonHead::Valoredge:
        {
            if (TryHeal(maneuvers))
            {
                m_LastHealTime = m_Tick;
                return true;
            }
        }
        break;
        case xi::AutomatonHead::Sharpshot:
        case xi::AutomatonHead::Harlequin:
        {
            if (maneuvers.light && TryHeal(maneuvers)) // Light -> Heal
            {
                m_LastHealTime = m_Tick;
                return true;
            }

            if (TryEnfeeble(maneuvers))
            {
                m_LastEnfeebleTime = m_Tick;
                return true;
            }
            else if (!maneuvers.light && TryHeal(maneuvers))
            {
                m_LastHealTime = m_Tick;
                return true;
            }
        }
        break;
        case xi::AutomatonHead::Stormwaker:
        {
            bool lowHP = PTarget->GetHPP() <= 30 && PTarget->health.hp <= 300;
            if (lowHP && TryElemental(maneuvers)) // Mob low HP -> Nuke
            {
                m_LastElementalTime = m_Tick;
                return true;
            }

            if (maneuvers.light && TryHeal(maneuvers)) // Light -> Heal
            {
                m_LastHealTime = m_Tick;
                return true;
            }
            else if (!lowHP && maneuvers.ice && TryElemental(maneuvers)) // Ice -> Nuke
            {
                m_LastElementalTime = m_Tick;
                return true;
            }

            if (TryEnfeeble(maneuvers))
            {
                m_LastEnfeebleTime = m_Tick;
                return true;
            }
            else if (!maneuvers.light && TryHeal(maneuvers))
            {
                m_LastHealTime = m_Tick;
                return true;
            }
            else if (!lowHP && !maneuvers.ice && TryElemental(maneuvers))
            {
                m_LastElementalTime = m_Tick;
                return true;
            }
            else if (TryEnhance())
            {
                m_LastEnhanceTime = m_Tick;
                return true;
            }
        }
        break;
        case xi::AutomatonHead::Soulsoother:
        {
            if (maneuvers.light && TryHeal(maneuvers)) // Light -> Heal
            {
                m_LastHealTime = m_Tick;
                return true;
            }

            if (TryStatusRemoval(maneuvers))
            {
                m_LastStatusTime = m_Tick;
                return true;
            }
            else if (!maneuvers.light && TryHeal(maneuvers))
            {
                m_LastHealTime = m_Tick;
                return true;
            }
            else if (TryEnhance())
            {
                m_LastEnhanceTime = m_Tick;
                return true;
            }
            else if (TryEnfeeble(maneuvers))
            {
                m_LastEnfeebleTime = m_Tick;
                return true;
            }
        }
        break;
        case xi::AutomatonHead::Spiritreaver:
        {
            if (maneuvers.ice && TryElemental(maneuvers)) // Ice -> Nuke
            {
                m_LastElementalTime = m_Tick;
                return true;
            }
            else if (maneuvers.dark && TryEnhance())
            {
                m_LastEnhanceTime = m_Tick;
                return true;
            }
            else if ((maneuvers.dark || PAutomaton->GetHPP() < 75 || PAutomaton->GetMPP() < 75) &&
                     TryEnfeeble(maneuvers)) // Dark or self HPP/MPP < 75 -> Enfeeble
            {
                m_LastEnfeebleTime = m_Tick;
                return true;
            }

            if (!maneuvers.ice && TryElemental(maneuvers))
            {
                m_LastElementalTime = m_Tick;
                return true;
            }
        }
        break;
        case xi::AutomatonHead::None:
            break;
    }
    return false;
}

auto CAutomatonController::TryHeal(const CurrentManeuvers& maneuvers) -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    if (!PAutomaton->PMaster || m_healCooldown == 0s ||
        m_Tick <= m_LastHealTime + (m_healCooldown - std::chrono::seconds(PAutomaton->getMod(xi::Mod::AUTO_HEALING_DELAY))))
    {
        return false;
    }

    float threshold = 0;
    switch (maneuvers.light) // Light -> Higher healing threshold
    {
        case 1:
            threshold = 40;
            break;
        case 2:
            threshold = 50;
            break;
        case 3:
            threshold = 75;
            break;
        default:
            threshold = 30;
            break;
    }

    const auto healingThreshold = PAutomaton->getMod(xi::Mod::AUTO_HEALING_THRESHOLD);
    if (healingThreshold > 0)
    {
        threshold = static_cast<float>(healingThreshold);
    }

    CBattleEntity* PCastTarget = nullptr;

    bool          haveHate   = false;
    EnmityList_t* enmityList = nullptr;

    auto* PMob = dynamic_cast<CMobEntity*>(PTarget);
    if (PMob)
    {
        enmityList            = PMob->PEnmityContainer->GetEnmityList();
        auto masterEnmity_obj = enmityList->find(PAutomaton->PMaster->id);
        auto selfEnmity_obj   = enmityList->find(PAutomaton->id);

        if (masterEnmity_obj == enmityList->end())
        {
            haveHate = true;
        }
        else if (selfEnmity_obj == enmityList->end())
        {
            haveHate = false;
        }
        else
        {
            int32 selfEnmity   = selfEnmity_obj->second.CE + selfEnmity_obj->second.VE;
            int32 masterEnmity = masterEnmity_obj->second.CE + masterEnmity_obj->second.VE;
            haveHate           = selfEnmity > masterEnmity;
        }
    }

    // Prioritize hate
    if (haveHate)
    {
        if (PAutomaton->GetHPP() <= 50)
        { // Automaton only heals itself when <= 50%
            PCastTarget = PAutomaton;
        }
        else if (PAutomaton->PMaster->GetHPP() <= threshold && distance(PAutomaton->loc.p, PAutomaton->PMaster->loc.p) < 20)
        {
            PCastTarget = PAutomaton->PMaster;
        }
    }
    else
    {
        if (PAutomaton->PMaster->GetHPP() <= threshold)
        {
            PCastTarget = PAutomaton->PMaster;
        }
        else if (PAutomaton->GetHPP() <= 50)
        { // Automaton only heals itself when <= 50%
            PCastTarget = PAutomaton;
        }
    }

    if (maneuvers.light && !PCastTarget && PAutomaton->head() == xi::AutomatonHead::Soulsoother && PAutomaton->PMaster->PParty) // Light + Soulsoother head -> Heal party
    {
        // clang-format off
        if (PMob)
        {
            uint16 highestEnmity = 0;
            static_cast<CCharEntity*>(PAutomaton->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
            {
                if (PMember->id != PAutomaton->PMaster->id)
                {
                    auto enmity_obj = enmityList->find(PMember->id);
                    if (enmity_obj != enmityList->end() && highestEnmity < enmity_obj->second.CE + enmity_obj->second.VE && PMember->GetHPP() <= threshold &&
                        distance(PAutomaton->loc.p, PAutomaton->PMaster->loc.p) < 20)
                    {
                        highestEnmity = enmity_obj->second.CE + enmity_obj->second.VE;
                        PCastTarget   = PMember;
                    }
                }
            });
        }
        else
        {
            static_cast<CCharEntity*>(PAutomaton->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
            {
                if (PMember->id != PAutomaton->PMaster->id && distance(PAutomaton->loc.p, PAutomaton->PMaster->loc.p) < 20)
                {
                    if (PMember->GetHPP() <= threshold)
                    {
                        PCastTarget = PMember;
                    }
                }
            });
        }
        // clang-format on
    }

    // This might be wrong
    if (PCastTarget)
    {
        const auto missinghp = PCastTarget->GetMaxHP() - PCastTarget->health.hp;
        if (missinghp > 850 && Cast(PCastTarget->entityId(), xi::Spell::CureVi))
        {
            return true;
        }

        if (missinghp > 600 && Cast(PCastTarget->entityId(), xi::Spell::CureV))
        {
            return true;
        }

        if (missinghp > 350 && Cast(PCastTarget->entityId(), xi::Spell::CureIv))
        {
            return true;
        }

        if (missinghp > 190 && Cast(PCastTarget->entityId(), xi::Spell::CureIii))
        {
            return true;
        }

        if (missinghp > 120 && Cast(PCastTarget->entityId(), xi::Spell::CureIi))
        {
            return true;
        }

        return Cast(PCastTarget->entityId(), xi::Spell::Cure);
    }

    return false;
}

namespace
{

inline auto resistanceComparator(const std::pair<xi::Spell, int16>& firstElem, const std::pair<xi::Spell, int16>& secondElem) -> bool
{
    return firstElem.second < secondElem.second;
}

} // namespace

auto CAutomatonController::Disengage() -> bool
{
    setTarget(nullptr);
    return CMobController::Disengage();
}

void CAutomatonController::OnCastStopped(CMagicState& state, action_t& action)
{
    CPetController::OnCastStopped(state, action);

    m_LastCastEndTime = m_Tick;
    m_ringLegs        = 0;
}

auto CAutomatonController::CanCastSpells(const IgnoreRecastsAndCosts ignoreRecastsAndCosts) -> bool
{
    // Check for spell blockers e.g. silence
    if (PAutomaton->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Silence, xi::StatusEffect::Mute }))
    {
        return false;
    }

    if (!ignoreRecastsAndCosts && !PAutomaton->SpellContainer->IsAnySpellAvailable())
    {
        return false;
    }

    // Check if we can change states!
    return PAutomaton->PAI->CanChangeState();
}

auto CAutomatonController::Cast(const EntityId target, xi::Spell spellid) -> bool
{
    if (!automaton::CanUseSpell(PAutomaton, spellid) || PAutomaton->PRecastContainer->HasRecast(xi::RecastType::Magic, static_cast<xi::Recast>(spellid), 0s))
    {
        return false;
    }

    return CPetController::Cast(target, spellid);
}

auto CAutomatonController::MobSkill(const EntityId target, const xi::MobSkill wsid, const Maybe<timer::duration> castTimeOverride) -> bool
{
    if (PAutomaton->PRecastContainer->HasRecast(xi::RecastType::Ability, static_cast<xi::Recast>(wsid), 0s))
    {
        return false;
    }
    return CPetController::MobSkill(target, wsid, castTimeOverride);
}

auto CAutomatonController::TryElemental(const CurrentManeuvers& maneuvers) -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    if (!PAutomaton->PMaster || m_elementalCooldown == 0s || m_Tick <= m_LastElementalTime + m_elementalCooldown)
    {
        return false;
    }

    std::vector<xi::Spell> castPriority;
    std::vector<xi::Spell> defaultPriority;

    int8        tier   = 4;
    const int32 hp     = PTarget->health.hp;
    const int32 selfmp = PAutomaton->health.mp; // Shortcut for wasting less time
    if (selfmp < 4)
    {
        return false;
    }
    else if (hp <= 50 || selfmp < 16)
    {
        tier = 0;
    }
    else if (hp <= 150 || selfmp < 40)
    {
        tier = 1;
    }
    else if (hp <= 200 || selfmp < 88)
    {
        tier = 2;
    }
    else if (hp <= 600 || selfmp < 156)
    {
        tier = 3;
    }

    if (PAutomaton->getMod(xi::Mod::AUTO_SCAN_RESISTS))
    {
        std::vector<std::pair<xi::Spell, int16>> reslist{
            std::make_pair(xi::Spell::Fire, PTarget->getMod(xi::Mod::FIRE_RES_RANK)),
            std::make_pair(xi::Spell::Blizzard, PTarget->getMod(xi::Mod::ICE_RES_RANK)),
            std::make_pair(xi::Spell::Aero, PTarget->getMod(xi::Mod::WIND_RES_RANK)),
            std::make_pair(xi::Spell::Stone, PTarget->getMod(xi::Mod::EARTH_RES_RANK)),
            std::make_pair(xi::Spell::Thunder, PTarget->getMod(xi::Mod::THUNDER_RES_RANK)),
            std::make_pair(xi::Spell::Water, PTarget->getMod(xi::Mod::WATER_RES_RANK)),
        };
        std::ranges::stable_sort(reslist, resistanceComparator);
        for (std::pair<xi::Spell, int16>& res : reslist)
        {
            castPriority.emplace_back(res.first);
        }
    }
    else if (PAutomaton->head() == xi::AutomatonHead::Spiritreaver)
    {
        if (maneuvers.thunder)
        { // Thunder -> Thunder spells
            castPriority.emplace_back(xi::Spell::Thunder);
        }
        else
        {
            defaultPriority.emplace_back(xi::Spell::Thunder);
        }

        if (maneuvers.ice)
        { // Ice -> Blizzard spells
            castPriority.emplace_back(xi::Spell::Blizzard);
        }
        else
        {
            defaultPriority.emplace_back(xi::Spell::Blizzard);
        }

        if (maneuvers.fire)
        { // Fire -> Fire spells
            castPriority.emplace_back(xi::Spell::Fire);
        }
        else
        {
            defaultPriority.emplace_back(xi::Spell::Fire);
        }

        if (maneuvers.wind)
        { // Wind -> Aero spells
            castPriority.emplace_back(xi::Spell::Aero);
        }
        else
        {
            defaultPriority.emplace_back(xi::Spell::Aero);
        }

        if (maneuvers.water)
        { // Water -> Water spells
            castPriority.emplace_back(xi::Spell::Water);
        }
        else
        {
            defaultPriority.emplace_back(xi::Spell::Water);
        }

        if (maneuvers.earth)
        { // Earth -> Stone spells
            castPriority.emplace_back(xi::Spell::Stone);
        }
        else
        {
            defaultPriority.emplace_back(xi::Spell::Stone);
        }
    }
    else
    {
        defaultPriority = { xi::Spell::Thunder, xi::Spell::Blizzard, xi::Spell::Fire, xi::Spell::Aero, xi::Spell::Water, xi::Spell::Stone };
    }

    for (int8 i = tier; i >= 0; --i)
    {
        for (xi::Spell& id : castPriority)
        {
            if (Cast(PTarget->entityId(), static_cast<xi::Spell>(static_cast<uint16>(id) + i)))
            {
                return true;
            }
        }

        for (xi::Spell& id : defaultPriority)
        {
            if (Cast(PTarget->entityId(), static_cast<xi::Spell>(static_cast<uint16>(id) + i)))
            {
                return true;
            }
        }
    }

    return false;
}

auto CAutomatonController::TryEnfeeble(const CurrentManeuvers& maneuvers) -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    if (!PAutomaton->PMaster || m_enfeebleCooldown == 0s || m_Tick <= m_LastEnfeebleTime + m_enfeebleCooldown)
    {
        return false;
    }

    std::vector<xi::Spell> castPriority;
    std::vector<xi::Spell> defaultPriority;

    switch (PAutomaton->head())
    {
        case xi::AutomatonHead::Stormwaker:
        {
            bool dispel = false;
            PTarget->StatusEffectContainer->ForEachEffect(
                [&dispel](const CStatusEffect& PStatus)
                {
                    if (!dispel && PStatus.GetDuration() > 0s)
                    {
                        if (PStatus.HasEffectFlag(xi::StatusEffectFlag::Dispelable))
                        {
                            dispel = true;
                            return;
                        }
                    }
                });
            if (dispel)
            {
                castPriority.emplace_back(xi::Spell::Dispel);
            }
            [[fallthrough]];
        }
        default:
        {
            if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Dia))
            {
                if (maneuvers.dark) // Dark -> Bio
                {
                    castPriority.emplace_back(xi::Spell::BioIi);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::BioIi);
                }
            }

            if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Bio))
            {
                if (maneuvers.light)
                {
                    castPriority.emplace_back(xi::Spell::DiaIi);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::DiaIi);
                }
            }

            if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Dia))
            {
                if (maneuvers.dark) // Dark -> Bio
                {
                    castPriority.emplace_back(xi::Spell::Bio);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::Bio);
                }
            }

            if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Bio))
            {
                if (maneuvers.light)
                {
                    castPriority.emplace_back(xi::Spell::Dia);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::Dia);
                }
            }

            if (maneuvers.water) // Water -> Poison
            {
                castPriority.emplace_back(xi::Spell::PoisonIi);
                castPriority.emplace_back(xi::Spell::Poison);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::PoisonIi);
                defaultPriority.emplace_back(xi::Spell::Poison);
            }

            if (maneuvers.wind)
            { // Wind -> Silence
                castPriority.emplace_back(xi::Spell::Silence);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Silence);
            }

            if (maneuvers.earth)
            { // Earth -> Slow
                castPriority.emplace_back(xi::Spell::Slow);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Slow);
            }

            if (maneuvers.dark)
            { // Dark -> Blind
                castPriority.emplace_back(xi::Spell::Blind);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Blind);
            }

            if (maneuvers.ice)
            { // Ice -> Paralyze
                castPriority.emplace_back(xi::Spell::Paralyze);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Paralyze);
            }

            if (maneuvers.fire)
            { // Fire -> Addle
                castPriority.emplace_back(xi::Spell::Addle);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Addle);
            }
            break;
        }
        case xi::AutomatonHead::Spiritreaver:
        {
            if (PAutomaton->GetMPP() < 75 && PTarget->health.mp > 0) // MPP < 75 -> Aspir
            {
                castPriority.emplace_back(xi::Spell::AspirIi);
                castPriority.emplace_back(xi::Spell::Aspir);
            }

            if (PAutomaton->GetHPP() < 75 && PTarget->m_EcoSystem != xi::Ecosystem::Undead)
            { // HPP <= 75 -> Drain
                castPriority.emplace_back(xi::Spell::Drain);
            }

            if (maneuvers.dark) // Dark -> Access to Enfeebles
            {
                if (!PAutomaton->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::IntBoost))
                { // Use it ASAP
                    defaultPriority.emplace_back(xi::Spell::AbsorbInt);
                }

                // Not prioritizable since it requires 1 Dark to access Enfeebles and requires 2 of another element to prioritize another
                defaultPriority.emplace_back(xi::Spell::Blind);
                if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Dia))
                {
                    defaultPriority.emplace_back(xi::Spell::BioIi);
                }

                if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Bio))
                {
                    if (maneuvers.light >= 2) // 2 Light -> Dia
                    {
                        castPriority.emplace_back(xi::Spell::DiaIi);
                    }
                    else
                    {
                        defaultPriority.emplace_back(xi::Spell::DiaIi);
                    }
                }
                if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Dia))
                {
                    defaultPriority.emplace_back(xi::Spell::Bio);
                }

                if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Bio))
                {
                    if (maneuvers.light >= 2) // 2 Light -> Dia
                    {
                        castPriority.emplace_back(xi::Spell::Dia);
                    }
                    else
                    {
                        defaultPriority.emplace_back(xi::Spell::Dia);
                    }
                }

                if (maneuvers.water >= 2) // 2 Water -> Poison
                {
                    castPriority.emplace_back(xi::Spell::PoisonIi);
                    castPriority.emplace_back(xi::Spell::Poison);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::PoisonIi);
                    defaultPriority.emplace_back(xi::Spell::Poison);
                }

                if (maneuvers.wind >= 2)
                { // 2 Wind -> Silence
                    castPriority.emplace_back(xi::Spell::Silence);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::Silence);
                }

                if (maneuvers.earth >= 2)
                { // 2 Earth -> Slow
                    castPriority.emplace_back(xi::Spell::Slow);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::Slow);
                }

                if (maneuvers.ice >= 2)
                { // 2 Ice -> Paralyze
                    castPriority.emplace_back(xi::Spell::Paralyze);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::Paralyze);
                }

                if (maneuvers.fire >= 2)
                { // 2 Fire -> Addle
                    castPriority.emplace_back(xi::Spell::Addle);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::Addle);
                }
            }
            break;
        }
        case xi::AutomatonHead::Soulsoother:
        {
            if (maneuvers.earth)
            { // Earth -> Slow
                castPriority.emplace_back(xi::Spell::Slow);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Slow);
            }

            if (maneuvers.water) // 2 Water -> Poison
            {
                castPriority.emplace_back(xi::Spell::PoisonIi);
                castPriority.emplace_back(xi::Spell::Poison);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::PoisonIi);
                defaultPriority.emplace_back(xi::Spell::Poison);
            }

            if (maneuvers.dark) // Dark -> Blind > Bio
            {
                castPriority.emplace_back(xi::Spell::Blind);
                if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Dia))
                {
                    castPriority.emplace_back(xi::Spell::BioIi);
                }
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Blind);
                if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Dia))
                {
                    defaultPriority.emplace_back(xi::Spell::BioIi);
                }
            }

            if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Bio))
            {
                if (maneuvers.light) // Light -> Dia
                {
                    castPriority.emplace_back(xi::Spell::DiaIi);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::DiaIi);
                }
            }

            if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Dia))
            {
                if (maneuvers.dark) // Dark -> Blind > Bio
                {
                    castPriority.emplace_back(xi::Spell::Bio);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::Bio);
                }
            }

            if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Bio))
            {
                if (maneuvers.light) // Light -> Dia
                {
                    castPriority.emplace_back(xi::Spell::Dia);
                }
                else
                {
                    defaultPriority.emplace_back(xi::Spell::Dia);
                }
            }

            if (maneuvers.wind)
            { // Wind -> Silence
                castPriority.emplace_back(xi::Spell::Silence);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Silence);
            }

            if (maneuvers.ice)
            { // Ice -> Paralyze
                castPriority.emplace_back(xi::Spell::Paralyze);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Paralyze);
            }

            if (maneuvers.fire)
            { // Fire -> Addle
                castPriority.emplace_back(xi::Spell::Addle);
            }
            else
            {
                defaultPriority.emplace_back(xi::Spell::Addle);
            }
            break;
        }
    }

    for (xi::Spell& id : castPriority)
    {
        if (automaton::CanUseEnfeeble(PTarget, id) && Cast(PTarget->entityId(), id))
        {
            return true;
        }
    }

    for (xi::Spell& id : defaultPriority)
    {
        if (automaton::CanUseEnfeeble(PTarget, id) && Cast(PTarget->entityId(), id))
        {
            return true;
        }
    }

    return false;
}

auto CAutomatonController::TryStatusRemoval(const CurrentManeuvers& maneuvers) -> bool
{
    if (!PAutomaton->PMaster || m_statusCooldown == 0s || m_Tick <= m_LastStatusTime + m_statusCooldown)
    {
        return false;
    }

    std::vector<xi::Spell> castPriority;

    PAutomaton->PMaster->StatusEffectContainer->ForEachEffect(
        [&castPriority](const CStatusEffect& PStatus)
        {
            if (PStatus.GetDuration() > 0s)
            {
                auto id = automaton::FindNaSpell(&PStatus);
                if (id.has_value())
                {
                    castPriority.emplace_back(id.value());
                }
            }
        });

    for (xi::Spell& id : castPriority)
    {
        if (Cast(PAutomaton->PMaster->entityId(), id))
        {
            return true;
        }
    }

    castPriority.clear();

    PAutomaton->StatusEffectContainer->ForEachEffect(
        [&castPriority](const CStatusEffect& PStatus)
        {
            if (PStatus.GetDuration() > 0s)
            {
                auto id = automaton::FindNaSpell(&PStatus);
                if (id.has_value())
                {
                    castPriority.emplace_back(id.value());
                }
            }
        });

    for (xi::Spell& id : castPriority)
    {
        if (Cast(PAutomaton->entityId(), id))
        {
            return true;
        }
    }

    if (maneuvers.water && PAutomaton->head() == xi::AutomatonHead::Soulsoother && PAutomaton->PMaster->PParty) // Water + Soulsoother head -> Remove party's statuses
    {
        for (auto member : PAutomaton->PMaster->PParty->members)
        {
            if (member->id != PAutomaton->PMaster->id)
            {
                castPriority.clear();

                member->StatusEffectContainer->ForEachEffect(
                    [&castPriority](const CStatusEffect& PStatus)
                    {
                        if (PStatus.GetDuration() > 0s)
                        {
                            auto id = automaton::FindNaSpell(&PStatus);
                            if (id.has_value())
                            {
                                castPriority.emplace_back(id.value());
                            }
                        }
                    });

                for (auto id : castPriority)
                {
                    if (Cast(member->entityId(), id))
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

auto CAutomatonController::TryEnhance() -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    if (!PAutomaton->PMaster || m_enhanceCooldown == 0s || m_Tick <= m_LastEnhanceTime + m_enhanceCooldown)
    {
        return false;
    }

    if (PAutomaton->head() == xi::AutomatonHead::Spiritreaver)
    {
        return Cast(PAutomaton->entityId(), xi::Spell::DreadSpikes);
    }

    uint16 highestEnmity = 0;

    CBattleEntity* PRegenTarget     = nullptr;
    CBattleEntity* PProtectTarget   = nullptr;
    CBattleEntity* PShellTarget     = nullptr;
    CBattleEntity* PHasteTarget     = nullptr;
    CBattleEntity* PStoneSkinTarget = nullptr;
    CBattleEntity* PPhalanxTarget   = nullptr;

    bool  protect      = false;
    uint8 protectcount = 0;
    bool  shell        = false;
    uint8 shellcount   = 0;
    bool  haste        = false;
    bool  stoneskin    = false;
    bool  phalanx      = false;

    bool isEngaged = false;

    if (distance(PAutomaton->loc.p, PAutomaton->PMaster->loc.p) < 20)
    {
        if (auto* PMob = dynamic_cast<CMobEntity*>(PTarget))
        {
            const auto enmityList = PMob->PEnmityContainer->GetEnmityList();
            if (auto enmity_obj = enmityList->find(PAutomaton->PMaster->id);
                enmity_obj != enmityList->end())
            {
                isEngaged = true;
                if (highestEnmity < enmity_obj->second.CE + enmity_obj->second.VE)
                {
                    highestEnmity = enmity_obj->second.CE + enmity_obj->second.VE;
                    PRegenTarget  = PAutomaton->PMaster;
                }
            }
            else
            {
                isEngaged = true; // Assume everyone is engaged if the target isn't a mob
            }
        }

        PAutomaton->PMaster->StatusEffectContainer->ForEachEffect(
            [&protect, &protectcount, &shell, &shellcount, &haste, &stoneskin, &phalanx](const CStatusEffect& PStatus)
            {
                if (PStatus.GetDuration() > 0s)
                {
                    if (PStatus.GetStatusID() == xi::StatusEffect::Protect)
                    {
                        protect = true;
                        ++protectcount;
                    }

                    if (PStatus.GetStatusID() == xi::StatusEffect::Shell)
                    {
                        shell = true;
                        ++shellcount;
                    }

                    if (PStatus.GetStatusID() == xi::StatusEffect::Haste || PStatus.GetStatusID() == xi::StatusEffect::GeoHaste)
                    {
                        haste = true;
                    }

                    if (PStatus.GetStatusID() == xi::StatusEffect::Stoneskin)
                    {
                        stoneskin = true;
                    }

                    if (PStatus.GetStatusID() == xi::StatusEffect::Phalanx)
                    {
                        phalanx = true;
                    }
                }
            });

        if (isEngaged)
        {
            if (!protect)
            {
                PProtectTarget = PAutomaton->PMaster;
            }

            if (!shell)
            {
                PShellTarget = PAutomaton->PMaster;
            }

            if (!haste)
            {
                PHasteTarget = PAutomaton->PMaster;
            }

            if (!stoneskin)
            {
                PStoneSkinTarget = PAutomaton->PMaster;
            }

            if (!phalanx)
            {
                PPhalanxTarget = PAutomaton->PMaster;
            }
        }
    }

    protect   = false;
    shell     = false;
    haste     = false;
    stoneskin = false;
    phalanx   = false;

    if (auto* PMob = dynamic_cast<CMobEntity*>(PTarget))
    {
        const auto enmityList = PMob->PEnmityContainer->GetEnmityList();
        auto       enmity_obj = enmityList->find(PAutomaton->id);
        if (enmity_obj != enmityList->end() && highestEnmity < enmity_obj->second.CE + enmity_obj->second.VE)
        {
            highestEnmity = enmity_obj->second.CE + enmity_obj->second.VE;
            PRegenTarget  = PAutomaton;
        }
    }

    PAutomaton->StatusEffectContainer->ForEachEffect(
        [&protect, &shell, &haste](const CStatusEffect& PStatus)
        {
            if (PStatus.GetDuration() > 0s)
            {
                if (PStatus.GetStatusID() == xi::StatusEffect::Protect)
                {
                    protect = true;
                }

                if (PStatus.GetStatusID() == xi::StatusEffect::Shell)
                {
                    shell = true;
                }

                if (PStatus.GetStatusID() == xi::StatusEffect::Haste || PStatus.GetStatusID() == xi::StatusEffect::GeoHaste)
                {
                    haste = true;
                }
            }
        });

    if (!PProtectTarget && !protect)
    {
        PProtectTarget = PAutomaton;
    }

    if (!PShellTarget && !shell)
    {
        PShellTarget = PAutomaton;
    }

    if (!PHasteTarget && !haste)
    {
        PHasteTarget = PAutomaton;
    }

    size_t members = 0;

    // Unknown whether it only applies buffs to other members if they have hate or if the Soulsoother head is needed
    if (PAutomaton->PMaster->PParty)
    {
        members = PAutomaton->PMaster->PParty->members.size();
        // clang-format off
        static_cast<CCharEntity*>(PAutomaton->PMaster)->ForPartyWithTrusts([&](CBattleEntity* PMember)
        {
            if (PMember->id != PAutomaton->PMaster->id && distance(PAutomaton->loc.p, PMember->loc.p) < 20)
            {
                protect = false;
                shell   = false;
                haste   = false;

                isEngaged = false;

                if (auto* PMob = dynamic_cast<CMobEntity*>(PTarget))
                {
                    const auto enmityList = PMob->PEnmityContainer->GetEnmityList();
                    auto enmity_obj = enmityList->find(PMember->id);
                    if (enmity_obj != enmityList->end())
                    {
                        isEngaged = true;
                        if (highestEnmity < enmity_obj->second.CE + enmity_obj->second.VE)
                        {
                            highestEnmity = enmity_obj->second.CE + enmity_obj->second.VE;
                            PRegenTarget  = PMember;
                        }
                    }
                }
                else
                {
                    isEngaged = true; // Assume everyone is engaged if the target isn't a mob
                }

                PMember->StatusEffectContainer->ForEachEffect([&protect, &protectcount, &shell, &shellcount, &haste](const CStatusEffect& PStatus)
                {
                    if (PStatus.GetDuration() > 0s)
                    {
                        if (PStatus.GetStatusID() == xi::StatusEffect::Protect)
                        {
                            protect = true;
                            ++protectcount;
                        }

                        if (PStatus.GetStatusID() == xi::StatusEffect::Shell)
                        {
                            shell = true;
                            ++shellcount;
                        }

                        if (PStatus.GetStatusID() == xi::StatusEffect::Haste || PStatus.GetStatusID() == xi::StatusEffect::GeoHaste)
                        {
                            haste = true;
                        }
                    }
                });

                if (isEngaged)
                {
                    if (!PProtectTarget && !protect)
                    {
                        PProtectTarget = PMember;
                    }

                    if (!PShellTarget && !shell)
                    {
                        PShellTarget = PMember;
                    }

                    if (!PHasteTarget && !haste)
                    {
                        PHasteTarget = PMember;
                    }
                }
            }
        });
        // clang-format on
    }

    // No info on how this spell worked
    if ((members - protectcount) >= 4)
    {
        Cast(PAutomaton->entityId(), xi::Spell::ProtectraV);
    }

    // No info on how this spell worked
    if ((members - shellcount) >= 4)
    {
        Cast(PAutomaton->entityId(), xi::Spell::ShellraV);
    }

    if (PRegenTarget &&
        !(PRegenTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Regen) || PRegenTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::GeoRegen)))
    {
        if (Cast(PRegenTarget->entityId(), xi::Spell::RegenIii) || Cast(PRegenTarget->entityId(), xi::Spell::RegenIi) || Cast(PRegenTarget->entityId(), xi::Spell::Regen))
        {
            return true;
        }
    }

    if (PProtectTarget)
    {
        if (Cast(PProtectTarget->entityId(), xi::Spell::ProtectV) || Cast(PProtectTarget->entityId(), xi::Spell::ProtectIv) ||
            Cast(PProtectTarget->entityId(), xi::Spell::ProtectIii) || Cast(PProtectTarget->entityId(), xi::Spell::ProtectIi) ||
            Cast(PProtectTarget->entityId(), xi::Spell::Protect))
        {
            return true;
        }
    }

    if (PShellTarget)
    {
        if (Cast(PShellTarget->entityId(), xi::Spell::ShellV) || Cast(PShellTarget->entityId(), xi::Spell::ShellIv) || Cast(PShellTarget->entityId(), xi::Spell::ShellIii) ||
            Cast(PShellTarget->entityId(), xi::Spell::ShellIi) || Cast(PShellTarget->entityId(), xi::Spell::Shell))
        {
            return true;
        }
    }

    if (PHasteTarget)
    {
        if (Cast(PHasteTarget->entityId(), xi::Spell::HasteIi) || Cast(PHasteTarget->entityId(), xi::Spell::Haste))
        {
            return true;
        }
    }

    if (PStoneSkinTarget)
    {
        if (Cast(PStoneSkinTarget->entityId(), xi::Spell::Stoneskin))
        {
            return true;
        }
    }

    if (PPhalanxTarget)
    {
        if (Cast(PPhalanxTarget->entityId(), xi::Spell::Phalanx))
        {
            return true;
        }
    }

    return false;
}

auto CAutomatonController::TryTPMove() -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    if (PAutomaton->health.tp >= 1000)
    {
        std::vector<std::pair<CMobSkill*, uint16>> validSkills; // skill and the level it needs

        // load the skills that the automaton has access to with it's skill
        xi::SkillType skilltype = xi::SkillType::AutomatonMelee;

        if (PAutomaton->frame() == xi::AutomatonFrame::Sharpshot)
        {
            skilltype = xi::SkillType::AutomatonRanged;
        }

        for (const auto& weaponSkill : automaton::GetWeaponSkills())
        {
            if (!std::ranges::contains(weaponSkill.Frames, PAutomaton->frame()) || PAutomaton->GetSkill(skilltype) < weaponSkill.SkillLevel)
            {
                continue;
            }

            auto* PSkill = battleutils::GetMobSkill(weaponSkill.Id);
            if (PSkill && distance(PAutomaton->loc.p, PTarget->loc.p) < PSkill->getRadius())
            {
                validSkills.emplace_back(PSkill, weaponSkill.SkillLevel);
            }
        }

        uint16     currentSkillLevel = 0;
        CMobSkill* PWSkill           = nullptr;
        int8       currentManeuvers  = -1;

        // Follows most matching maneuvers, then highest skill requirement, then highest skill ID.
        auto hasSkillPriority = [&](const CMobSkill* PNewSkill, uint16 newSkillLevel, int8 newManeuvers)
        {
            if (newManeuvers != currentManeuvers)
            {
                return newManeuvers > currentManeuvers;
            }

            if (newSkillLevel != currentSkillLevel)
            {
                return newSkillLevel > currentSkillLevel;
            }

            return PWSkill && PNewSkill->getID() > PWSkill->getID();
        };

        bool attemptChain = (PAutomaton->getMod(xi::Mod::AUTO_TP_EFFICIENCY) != 0);

        const CStatusEffect* PSCEffect = PTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain, 0);

        // Skillchain has been started, wait 3 seconds until skillchain window is open before executing weaponskill.
        if (attemptChain && PSCEffect && PSCEffect->GetStartTime() + 3s >= timer::now())
        {
            return false;
        }

        if (attemptChain)
        {
            if (PSCEffect)
            {
                std::list<xi::SkillchainType> resonanceProperties;

                if (const uint16 power = PSCEffect->GetPower())
                {
                    if (PSCEffect->GetTier() == 0)
                    {
                        resonanceProperties.emplace_back(static_cast<xi::SkillchainType>(power & 0xF));
                        resonanceProperties.emplace_back(static_cast<xi::SkillchainType>((power >> 4) & 0xF));
                        resonanceProperties.emplace_back(static_cast<xi::SkillchainType>(power >> 8));
                    }
                    else
                    {
                        resonanceProperties.emplace_back(static_cast<xi::SkillchainType>(power));
                    }
                }

                for (const auto& [PSkill, skillLevel] : validSkills)
                {
                    if (hasSkillPriority(PSkill, skillLevel, 1))
                    {
                        std::list<xi::SkillchainType> skillProperties;
                        skillProperties.emplace_back(static_cast<xi::SkillchainType>(PSkill->getPrimarySkillchain()));
                        skillProperties.emplace_back(static_cast<xi::SkillchainType>(PSkill->getSecondarySkillchain()));
                        skillProperties.emplace_back(static_cast<xi::SkillchainType>(PSkill->getTertiarySkillchain()));
                        if (battleutils::FormSkillchain(resonanceProperties, skillProperties) != xi::SkillchainType::None)
                        {
                            currentManeuvers  = 1;
                            currentSkillLevel = skillLevel;
                            PWSkill           = PSkill;
                        }
                    }
                }
            }
        }

        if (!attemptChain || (currentManeuvers == -1 && PAutomaton->PMaster && PAutomaton->PMaster->health.tp < PAutomaton->getMod(xi::Mod::AUTO_TP_EFFICIENCY)))
        {
            for (const auto& [PSkill, skillLevel] : validSkills)
            {
                int8 maneuvers = luautils::OnAutomatonAbilityCheck(PTarget, PAutomaton, PSkill);
                if (maneuvers > -1 && hasSkillPriority(PSkill, skillLevel, maneuvers))
                {
                    currentManeuvers  = maneuvers;
                    currentSkillLevel = skillLevel;
                    PWSkill           = PSkill;
                }
            }
        }

        // No WS was chosen (waiting on master's TP to skillchain probably)
        if (currentManeuvers == -1)
        {
            return false;
        }

        if (PWSkill)
        {
            return MobSkill(PTarget->entityId(), PWSkill->getID(), std::nullopt);
        }
    }
    return false;
}

auto CAutomatonController::TryRangedAttack() -> bool // TODO: Find the animation for its ranged attack
{
    auto* PTarget = target().resolve<CBattleEntity>();

    if (PAutomaton->frame() == xi::AutomatonFrame::Sharpshot)
    {
        timer::duration minDelay   = PAutomaton->head() == xi::AutomatonHead::Sharpshot ? 5s : 10s;
        timer::duration attackTime = m_rangedCooldown - std::chrono::seconds(PAutomaton->getMod(xi::Mod::AUTO_RANGED_DELAY));

        if (m_rangedCooldown > 0s && m_Tick > m_LastRangedTime + std::max(attackTime, minDelay))
        {
            return MobSkill(PTarget->entityId(), xi::MobSkill::RangedAttackAutomaton, std::nullopt);
        }
    }

    return false;
}

auto CAutomatonController::TryAttachment() -> bool
{
    auto* PTarget = target().resolve<CBattleEntity>();

    if (!PAutomaton->PAI->CanChangeState())
    {
        return false;
    }

    PAutomaton->PAI->EventHandler.triggerListener("AUTOMATON_ATTACHMENT_CHECK", PAutomaton, PTarget);

    return false;
}

namespace automaton
{

namespace
{

// Both sorted by id.
std::vector<xi::data::AutomatonWeaponSkillData> weaponSkills;
std::vector<xi::data::AutomatonSpellData>       spells;

auto findSpell(const xi::Spell spellId) -> const xi::data::AutomatonSpellData*
{
    const auto it = std::ranges::find(spells, spellId, &xi::data::AutomatonSpellData::Id);
    if (it == spells.end())
    {
        return nullptr;
    }

    return &*it;
}

} // namespace

void LoadAutomatonData()
{
    auto pets    = xi::data::loadDataset<xi::data::datasets::pets::Dataset>();
    weaponSkills = std::move(pets.AutomatonWeaponSkills);
    spells       = std::move(pets.AutomatonSpells);

    for (const auto& entry : sorted_directory_iterator<std::filesystem::directory_iterator>("./scripts/actions/abilities/pets/automaton"))
    {
        if (entry.extension() == ".lua")
        {
            luautils::LoadLuaObjectFromFile(entry.relative_path().generic_string());
        }
    }
}

auto GetWeaponSkills() -> const std::vector<xi::data::AutomatonWeaponSkillData>&
{
    return weaponSkills;
}

auto CanUseSpell(CAutomatonEntity* PCaster, const xi::Spell spellid) -> bool
{
    const auto* PSpell = findSpell(spellid);
    return PSpell && PCaster->GetSkill(xi::SkillType::AutomatonMagic) >= PSpell->SkillLevel && std::ranges::contains(PSpell->Heads, PCaster->head());
}

auto CanUseEnfeeble(CBattleEntity* PTarget, const xi::Spell spell) -> bool
{
    const auto* PSpell = findSpell(spell);
    return PSpell && !PTarget->StatusEffectContainer->HasStatusEffect(PSpell->Enfeeble) && !PTarget->hasImmunity(PSpell->Immunity);
}

auto FindNaSpell(const CStatusEffect* PStatus) -> Maybe<xi::Spell>
{
    for (const auto& spell : spells)
    {
        if (std::ranges::contains(spell.Removes, PStatus->GetStatusID()))
        {
            return spell.Id;
        }
    }

    if (PStatus->HasEffectFlag(xi::StatusEffectFlag::Erasable))
    {
        return xi::Spell::Erase;
    }

    return std::nullopt;
}

} // namespace automaton
