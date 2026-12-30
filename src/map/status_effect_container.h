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

#pragma once

#include "common/cbasetypes.h"
#include "common/macros.h"

#include <memory>
#include <set>
#include <utility>

#include "persist_batch.h"
#include "status_effect.h"

/************************************************************************
 *                                                                       *
 *                                                                       *
 *                                                                       *
 ************************************************************************/

class CBattleEntity;

enum class EffectNotice : uint8
{
    ShowMessage = 0, // Display the "effect wears off" or "gains effect" message to the player
    Silent      = 1, // Suppress the message entirely
};

class CStatusEffectContainer final
{
public:
    CStatusEffectContainer(CBattleEntity* PEntity);
    ~CStatusEffectContainer();

    DISALLOW_COPY_AND_MOVE(CStatusEffectContainer);

    template <typename T = CStatusEffect, typename... Args>
    auto AddStatusEffect(Args&&... args) -> bool;

    template <typename T = CStatusEffect, typename... Args>
    auto AddStatusEffectSilent(Args&&... args) -> bool;

    template <typename F, typename... Args>
    void ForEachEffect(F func, Args&&... args);

    auto ApplyBardEffect(CStatusEffect* PStatusEffect, uint8 maxSongs) -> bool;
    auto CanGainStatusEffect(CStatusEffect* PStatusEffect) -> bool; // returns true if the status effect will take effect

    auto DelStatusEffect(xi::StatusEffect StatusID) -> bool;
    auto DelStatusEffectSilent(xi::StatusEffect StatusID) -> bool;
    auto DelStatusEffect(xi::StatusEffect StatusID, uint16 SubID) -> bool;
    auto DelStatusEffectBySource(xi::StatusEffect StatusID, EffectSourceType EffectSourceType, uint16 SourceTypeParam) -> bool;
    void DelStatusEffectsByFlag(xi::StatusEffectFlag flag, EffectNotice notice = EffectNotice::ShowMessage); // Remove all the status effects with the specified type
    void DelStatusEffectsByIcon(uint16 BuffNo);                                                              // Remove all effects with the specified icon
    void DelStatusEffectsByType(uint16 Type);
    void DelStatusEffectsForLevelSync();
    auto DelStatusEffectByTier(xi::StatusEffect StatusID, uint16 power) -> bool;
    void KillAllStatusEffect();
    void HandleEffectGainSideEffects(CStatusEffect* StatusEffect);

    auto HasStatusEffect(xi::StatusEffect StatusID) const -> bool;               // We check the presence of the effect
    auto HasStatusEffect(xi::StatusEffect StatusID, uint16 SubID) const -> bool; // Check the presence of an effect with a unique Subid
    auto HasStatusEffect(std::initializer_list<xi::StatusEffect>) const -> bool;
    auto HasLevelSyncRestriction() -> bool;
    auto HasStatusEffectByFlag(xi::StatusEffectFlag flag) const -> bool;

    auto EraseStatusEffect() -> xi::StatusEffect;                                                             // We delete the first negative effect
    auto HealingWaltz() -> xi::StatusEffect;                                                                  // dancers healing waltz
    auto EraseAllStatusEffect() -> uint8;                                                                     // erases all status effects
    auto DispelStatusEffect(xi::StatusEffectFlag flag) -> xi::StatusEffect;                                   // We delete the first positive effect
    auto DispelAllStatusEffect(xi::StatusEffectFlag flag) -> uint8;                                           // dispels all status effects
    auto StealStatusEffect(xi::StatusEffectFlag flag, EffectNotice notice) -> std::unique_ptr<CStatusEffect>; // dispels one effect and hands ownership to the caller

    auto GetStatusEffect(xi::StatusEffect StatusID) -> CStatusEffect*;
    auto GetStatusEffect(xi::StatusEffect StatusID, uint32 SubID) -> CStatusEffect*;
    auto GetStatusEffectBySource(xi::StatusEffect StatusID, EffectSourceType Sourcetype, uint16 SourceTypeParam) -> CStatusEffect*;

    auto GetStatusEffectsInIDRange(xi::StatusEffect start, xi::StatusEffect end) -> std::vector<xi::StatusEffect>;

    auto GetStatusEffectCountInIDRange(xi::StatusEffect start, xi::StatusEffect end) -> uint8;
    auto GetNewestStatusEffectInIDRange(xi::StatusEffect start, xi::StatusEffect end) -> xi::StatusEffect;
    void RemoveOldestStatusEffectInIDRange(xi::StatusEffect start, xi::StatusEffect end);
    void RemoveNewestStatusEffectInIDRange(xi::StatusEffect start, xi::StatusEffect end);
    void RemoveAllStatusEffectsInIDRange(xi::StatusEffect start, xi::StatusEffect end);

    void UpdateStatusIcons(); // We recall the effects of the effects
    void CheckEffectsExpiry(timer::time_point tick);
    void TickEffects(timer::time_point tick);
    void TickRegen(timer::time_point tick);

    void LoadStatusEffects();                       // We load the character effects
    void DropEffectsForTransition(IsLogout logout); // Remove the effects that don't survive a zone change or logout
    auto BuildPersistRows(IsLogout logout) -> std::vector<PersistedEffect>;

    auto GetEffectsCount(xi::StatusEffect ID) -> uint8;               // We get the number of effects with the specified ID
    auto GetEffectsCountWithFlag(xi::StatusEffectFlag flag) -> uint8; // We get the number of effects with the specified flag
    auto GetLowestFreeSlot() -> uint8;                                // returns the lowest free slot for songs/rolls

    auto CheckForElevenRoll() -> bool;
    auto HasBustEffect(uint16 id) const -> bool;

    auto GetActiveManeuverCount() -> uint8;
    void RemoveOldestManeuver();
    void RemoveAllManeuvers();

    auto GetAllRuneEffects() -> std::vector<xi::StatusEffect>;

    auto GetActiveRuneCount() -> uint8;
    auto GetHighestRuneEffect() -> xi::StatusEffect;
    auto GetNewestRuneEffect() -> xi::StatusEffect;
    void RemoveOldestRune();
    void RemoveNewestRune();
    void RemoveAllRunes();

    void WakeUp(); // remove sleep effects
    auto IsAsleep() const -> bool;
    auto HasPreventActionEffect(bool ignoreCharm = false) const -> bool;              // checks if owner has an effect that prevents actions, like stun, petrify, sleep etc
    auto HasPreventActionEffectExceptPenalty(bool ignoreCharm = false) const -> bool; // Penalty still lets a player quarry in a Conflict match

    auto GetConfrontationEffect() -> uint16;              // gets confrontation number (bcnm, confrontation, campaign, reive mark)
    auto GetConfrontationSubPower() const -> uint16;      // Fenced content GateId
    void CopyConfrontationEffect(CBattleEntity* PEntity); // copies confrontation status (pet summoning, etc)

    [[nodiscard]] auto statusIcons() const -> const uint8*;
    [[nodiscard]] auto statusBits() const -> const uint64&;

private:
    CBattleEntity* m_POwner = nullptr;

    uint64 m_Flags{ 0 };        // Bits of overflow of bytes m_statusicons (two battles for each effect)
    uint8  m_StatusIcons[32]{}; // Icons status effects

    auto AddStatusEffect(std::unique_ptr<CStatusEffect> StatusEffect, EffectNotice = EffectNotice::ShowMessage) -> bool;

    // void ReplaceStatusEffect(xi::StatusEffect effect); //this needs to be implemented
    void RemoveStatusEffect(CStatusEffect* PStatusEffect, EffectNotice notice = EffectNotice::ShowMessage); // We remove the effect by its number in the container
    void DeleteStatusEffects();
    auto SetEffectParams(CStatusEffect* StatusEffect) -> void; // We set the effect of the effect
    void HandleAura(CStatusEffect* PStatusEffect);

    void OverwriteStatusEffect(CStatusEffect* StatusEffect);

    // The container owns the lifetime of its status effects. External access is handed out as
    // observing CStatusEffect* (nullable lookups) or CStatusEffect& (iteration via ForEachEffect).
    std::multiset<std::unique_ptr<CStatusEffect>, bool (*)(const std::unique_ptr<CStatusEffect>&, const std::unique_ptr<CStatusEffect>&)> m_StatusEffectSet;
};

//
// Inline impls
//

// TODO: Now that we've extracted these into helpers, we can pre-allocate or pool these allocations

template <typename T, typename... Args>
auto CStatusEffectContainer::AddStatusEffect(Args&&... args) -> bool
{
    TracyZoneScoped;

    return AddStatusEffect(std::make_unique<T>(std::forward<Args>(args)...), EffectNotice::ShowMessage);
}

// As above, but suppresses the gain/loss messages (the EffectNotice::Silent path).
template <typename T, typename... Args>
auto CStatusEffectContainer::AddStatusEffectSilent(Args&&... args) -> bool
{
    TracyZoneScoped;

    return AddStatusEffect(std::make_unique<T>(std::forward<Args>(args)...), EffectNotice::Silent);
}

template <typename F, typename... Args>
void CStatusEffectContainer::ForEachEffect(F func, Args&&... args)
{
    TracyZoneScoped;

    // The container owns each effect; hand callers a reference to the underlying effect.
    for (auto&& PEffect : m_StatusEffectSet)
    {
        func(*PEffect, std::forward<Args>(args)...);
    }
}

//
// Helpers
//

namespace effects
{

void LoadEffectsParameters();
auto GetEffectElement(uint16 effect) -> uint16;
auto GetEffectName(uint16 effect) -> std::string;

void SaveEffectRows(const std::vector<uint32>& replaceFor, const std::vector<PersistedEffect>& rows);

}; // namespace effects
