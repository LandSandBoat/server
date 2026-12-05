/*
===========================================================================

  Copyright (c) 2021 Eden Dev Teams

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
#include "common/timer.h"
#include "common/types/badge.h"
#include "common/types/box.h"
#include "common/types/error_or.h"
#include "common/types/flag.h"
#include "common/types/hash_map.h"
#include "common/types/maybe.h"

#include "data/enums/conflict_entry_type.h"
#include "data/enums/job.h"

#include "conflict_timeline.h"
#include "entities/battle_entity.h"

#include <array>
#include <chrono>

class CBaseEntity;
class CCharEntity;
class CItemEquipment;
class ConflictInstance;
class ConflictTeam;

namespace conflict
{

// Quarry recast, per the JP wiki.
constexpr auto kQuarryCooldown = std::chrono::seconds{ 13 };
constexpr auto kSprintCooldown = std::chrono::seconds{ 45 };
constexpr auto kScoutCooldown  = std::chrono::seconds{ 5 };

// Observed on retail: the quarry hint follows a score by about a second.
constexpr auto kScoreHintDelay = std::chrono::seconds{ 1 };

// Not retail: stops two players trading kills to farm points from each other.
constexpr auto kKillPointsCooldown = std::chrono::minutes{ 5 };

// Changing gear in a live match roots the player for this long.
constexpr auto kEquipmentPenalty = std::chrono::seconds{ 10 };

// The revival delay grows with each revival already taken this match, per the JP wiki.
constexpr auto kReraiseDelay      = std::chrono::seconds{ 30 };
constexpr auto kReraiseDelayPerRR = std::chrono::seconds{ 15 };

using CombatEnabled           = xi::Flag<struct CombatEnabledTag>;
using LevelRestrictionEnabled = xi::Flag<struct LevelRestrictionEnabledTag>;

// The armour slots, main hand to back. Linkshells are not gear.
using EquipmentSnapshot = std::array<const CItemEquipment*, SLOT_BACK + 1>;

// One equip request can move gear in slots it never named. No value outside a match.
[[nodiscard]] auto SnapshotEquipment(const CCharEntity* PChar) -> Maybe<EquipmentSnapshot>;

} // namespace conflict

// One character's place in a match. Outlives the CCharEntity, so a player who leaves can rejoin.
class ConflictEntry
{
public:
    using GateBreachOn = xi::Flag<struct GateBreachOnTag>;

    // Seats a new entrant and writes their row.
    [[nodiscard]] static auto Create(CCharEntity* player, ConflictInstance* instance, uint8 teamIdx, xi::ConflictEntryType entryType) -> ErrorOr<Box<ConflictEntry>>;
    ConflictEntry(const xi::Badge<ConflictEntry>&, CCharEntity* player, ConflictInstance* instance, uint8 teamIdx, xi::ConflictEntryType entryType);
    // Recovers an entry from the database. score is the round in hand, totalScore the rounds already banked.
    ConflictEntry(const xi::Badge<ConflictInstance>&, uint32 charid, ConflictInstance* instance, uint8 teamIdx, xi::Job job, xi::ConflictEntryType entryType, uint32 points, uint32 score, uint32 totalScore);
    ~ConflictEntry();

    ConflictEntry(const ConflictEntry&)                    = delete;
    auto operator=(const ConflictEntry&) -> ConflictEntry& = delete;
    ConflictEntry(ConflictEntry&&)                         = delete;
    auto operator=(ConflictEntry&&) -> ConflictEntry&      = delete;

    void Tick(timer::time_point tick);
    void SendStatusUpdate() const;

    void RejoinPlayer(CCharEntity* player);
    void ChangeTeam(uint8 newTeamIdx);
    void PerformJoinUpdates();
    void ZoneOut();

    // Returns the gil the Herald hands back, if the entry is owed a refund.
    [[nodiscard]] auto Leave() -> Maybe<uint32>;

    auto AddPetras(int32 amount) -> int32;
    auto ScorePetras() -> int32;
    void SetGateBreach(GateBreachOn on, Silence silence);
    void AddBallistaPoints(uint32 points);

    // Records the kill, and says whether it pays points under kKillPointsCooldown.
    [[nodiscard]] auto ClaimKillPoints(uint32 victimId, timer::time_point now) -> bool;

    // Rolls the round in hand into the match total at a round boundary.
    void BankRoundScore();

    void Quarry();
    void Sprint();
    void Scout();

    void EnableCombat(conflict::CombatEnabled enable);

    // Swapping ammunition is free, taking it off is not, and every other slot costs either way.
    void PenalizeEquipmentChanges(const conflict::EquipmentSnapshot& before);

    // Raises the dead and refills HP and MP, at a round break or when the match lets the player go.
    void RestoreHealth();

    // Also withdraws a first-petra offer still open on the client.
    void DropHeldPetras();

    // Moving only, untargetable and hidden, as after either revival.
    void StartPreparations();

    void DistributeInitialItems();
    void MarkInitialItemsGiven();

    void Reraise();

    // The death menu's home point, which in a match returns the player to their camp instead.
    void ReturnToCamp();
    void EnsureNonAnon();
    void SetupBattleCommunication();
    void SetupTemporaryInventory(SendUpdate sendUpdate);

    // The active rook nearest the player, or nullptr when the player is out of the zone or no rooks are placed.
    [[nodiscard]] auto ClosestRook() const -> CBaseEntity*;
    [[nodiscard]] auto ClosestRookDistance() const -> Maybe<float>;

    [[nodiscard]] auto HasActiveEntry() const -> bool;
    [[nodiscard]] auto IsInActiveConflict() const -> bool;
    [[nodiscard]] auto GetEntryType() const -> xi::ConflictEntryType;
    [[nodiscard]] auto GetIndex() const -> Maybe<uint8>;
    [[nodiscard]] auto GetTeam() const -> ConflictTeam*;

    [[nodiscard]] auto GetPlayer() const -> CCharEntity*;
    [[nodiscard]] auto GetCharId() const -> uint32;
    [[nodiscard]] auto GetTeamIndex() const -> uint8;
    [[nodiscard]] auto GetInstance() const -> ConflictInstance*;
    [[nodiscard]] auto GetJob() const -> xi::Job;
    [[nodiscard]] auto GetBallistaPoints() const -> uint32;
    [[nodiscard]] auto GetHeldPetras() const -> uint32;
    [[nodiscard]] auto GetScore() const -> uint32; // The round in hand
    [[nodiscard]] auto GetMatchTotal() const -> uint32;
    [[nodiscard]] auto HasGateBreach() const -> bool;

    void SetEntryType(xi::ConflictEntryType entryType);

    // Writes the type without touching this object, so it can run inside a transaction. Throws on failure.
    void PersistEntryType(xi::ConflictEntryType newEntryType) const;

private:
    // Brings the dead player back into the fight. The caller sets HP, MP and TP.
    void Revive();
    void PersistScore() const;

    CCharEntity*      player_   = nullptr;
    uint32            charid_   = 0;
    uint8             teamIdx_  = 0;
    ConflictInstance* instance_ = nullptr;

    uint32 ballistaPoints_    = 0;
    uint32 heldPetras_        = 0;
    uint32 score_             = 0;
    uint32 totalScoredPetras_ = 0;
    uint8  autoRaiseCounter_  = 0;

    // The award belongs to the death, not to the pending reraise: combat going off clears that.
    bool    awardedBreachForDeath_ = false;
    bool    hasGateBreach_         = false;
    xi::Job job_                   = xi::Job::NONE;
    bool    gotInitialItems_       = false;

    timer::time_point nextSprint_;
    timer::time_point nextQuarry_;
    timer::time_point nextScout_;
    timer::time_point nextHint_   = timer::time_point::max();
    bool              showsHints_ = false;

    HashMap<uint32, timer::time_point> lastKillPointsByVictim_;

    // No value means no reraise is pending.
    Maybe<timer::time_point> reraiseTime_;

    conflict::Timeline gateBreachTimeline_;

    xi::ConflictEntryType entryType_ = xi::ConflictEntryType::None;
};
