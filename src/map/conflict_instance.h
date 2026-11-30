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
#include "common/types/cached.h"
#include "common/types/error_or.h"
#include "common/types/flat_hash_map.h"
#include "common/types/maybe.h"

#include "data/enums/allegiance.h"
#include "data/enums/conflict_signup_state.h"
#include "data/enums/conflict_state.h"
#include "data/enums/conflict_type.h"
#include "data/enums/zone.h"

#include "conflict_entry.h"
#include "conflict_team.h"
#include "conflict_timeline.h"

#include <array>
#include <vector>

class CZone;
class CCharEntity;

constexpr auto kConflictTeamCount = uint8{ 2 };

// A throw scores at most this many petras. The Diorama MC can pick another limit, or none.
constexpr auto kDefaultMaxPetrasPerScore = uint8{ 5 };

constexpr auto toOtherTeamIndex(const uint8 teamIdx) -> uint8
{
    return static_cast<uint8>(kConflictTeamCount - 1 - teamIdx);
}

// A finished match is kept a full day so stragglers can still collect from the Herald.
constexpr auto kCleanupGraceVanaMinutes = static_cast<uint32>(conflict::VanaMinutes{ conflict::VanaDays{ 1 } }.count());

struct ConflictSettings
{
    xi::ZoneId       zoneId = xi::ZoneId::Unknown;
    xi::Allegiance   team1  = xi::Allegiance::Mob;
    xi::Allegiance   team2  = xi::Allegiance::Mob;
    xi::ConflictType type   = xi::ConflictType::AllOrNothing;

    uint8  levelCap            = 0;
    bool   restrictNormalItems = true;
    uint8  tempItemSize        = 0;
    bool   initialTempItems    = false;
    uint16 signupFee           = 0;
    uint8  maxPetrasPerScore   = kDefaultMaxPetrasPerScore; // 0 is no limit.
    bool   paysRewards         = true;                      // The Diorama pays nothing.

    // A scheduled match runs the Herald sign-up flow. An ad-hoc match skips straight to play.
    bool   isScheduled = true;
    uint32 matchStart  = 0; // Vana'diel timestamp
    uint32 matchLength = 0; // Vana'diel minutes
};

// One Conflict (Ballista) match. Owns its teams and every entry, including those of players who left.
class ConflictInstance
{
public:
    // Recovers the match's database row, or creates one.
    [[nodiscard]] static auto Create(ConflictSettings settings, CZone* zone) -> ErrorOr<Box<ConflictInstance>>;
    ConflictInstance(const xi::Badge<ConflictInstance>&, ConflictSettings settings, CZone* zone, uint32 id);

    // Detaches from the zone, tears the match down in Lua, and drops an ad-hoc match's database row.
    ~ConflictInstance();

    ConflictInstance(const ConflictInstance&)                    = delete;
    auto operator=(const ConflictInstance&) -> ConflictInstance& = delete;
    ConflictInstance(ConflictInstance&&)                         = delete;
    auto operator=(ConflictInstance&&) -> ConflictInstance&      = delete;

    // Returns the index of the team the player joined.
    [[nodiscard]] auto AddPlayer(CCharEntity* player, Maybe<uint8> requestedTeamIdx) -> Maybe<uint8>;
    [[nodiscard]] auto TryRejoinPlayer(CCharEntity* player) -> bool;

    void Tick(timer::time_point tick);
    void BroadcastStatusUpdate() const;
    void MarkScoreboardDirty();
    void DiscardEntryRow(const ConflictEntry* entry) const;
    void AwardGateBreachForKill(CCharEntity* victim);
    void ScoreUpdate(ConflictEntry* entry);
    void SetPhase(uint8 newPhase);
    auto AddTeamRounds(uint8 teamIdx, uint8 rounds) -> bool;
    void ConfigureGameSetup(uint8 maxTeamSize, uint8 rookCount);

    void SetCombatEnabled(conflict::CombatEnabled enable);
    void SetLevelRestrictionEnabled(conflict::LevelRestrictionEnabled enable);
    void SetState(xi::ConflictState newState);
    void SetSignupState(xi::ConflictSignupState newState);

    void UpdateOpenRooks();

    [[nodiscard]] auto RemoveEntryAndTakeGilFromHerald(ConflictEntry* entry) -> Maybe<uint32>;

    // The pot cannot be rebuilt from the entries, since a winner who already collected took more than they paid.
    [[nodiscard]] auto PersistGilOnHerald() const -> bool;

    [[nodiscard]] auto GetWinningTeamIndex() const -> Maybe<uint8>;
    [[nodiscard]] auto GetId() const -> uint32;
    [[nodiscard]] auto GetState() const -> xi::ConflictState;
    [[nodiscard]] auto GetSignupState() const -> xi::ConflictSignupState;
    [[nodiscard]] auto GetSettings() const -> const ConflictSettings&;
    [[nodiscard]] auto GetSignupFee() const -> uint32;
    [[nodiscard]] auto GetGilOnHerald() const -> uint32;
    [[nodiscard]] auto GetZone() const -> CZone*;
    [[nodiscard]] auto GetTimeline() -> conflict::Timeline&;
    [[nodiscard]] auto GetCleanupTime() const -> timer::time_point;
    [[nodiscard]] auto GetPhase() const -> uint8;
    [[nodiscard]] auto GetMaxTeamSize() const -> uint8;
    [[nodiscard]] auto GetRookCount() const -> uint8;
    [[nodiscard]] auto GetActiveRooks() const -> const std::vector<uint32>&;
    [[nodiscard]] auto GetHighScorer() const -> ConflictEntry*;
    [[nodiscard]] auto GetEntries() const -> const FlatHashMap<uint32, Box<ConflictEntry>>&;
    [[nodiscard]] auto HasPlayerLeft(uint32 charId) const -> bool;
    [[nodiscard]] auto GetEntrantCount(uint8 teamIdx) const -> std::size_t; // Still seated, or left once the match began
    [[nodiscard]] auto IsActive() const -> bool;
    [[nodiscard]] auto IsTicking() const -> bool;
    [[nodiscard]] auto IsCombatEnabled() const -> bool;
    [[nodiscard]] auto IsLevelRestrictionEnabled() const -> bool;
    [[nodiscard]] auto HasOpenRooks() const -> bool;
    [[nodiscard]] auto GetTeam(uint8 teamIdx) const -> ConflictTeam*;

private:
    void RemovePlayerEntry(uint32 charId);
    void FinishMatch();
    void PayMatchAwards(const std::vector<ConflictEntry*>& entries);
    void MarkLastMatch() const;

    // A script can rehash entries_ mid-walk. Discharged entries move to oldEntries_, so pointers stay good.
    [[nodiscard]] auto SnapshotEntries() const -> std::vector<ConflictEntry*>;

    ConflictSettings        settings_;
    timer::time_point       cleanupTime_;
    conflict::Timeline      timeline_;
    xi::ConflictSignupState signupState_ = xi::ConflictSignupState::Nations;

    CZone*                                            zone_ = nullptr;
    std::array<Box<ConflictTeam>, kConflictTeamCount> teams_;
    FlatHashMap<uint32, Box<ConflictEntry>>           entries_;
    FlatHashMap<uint32, Box<ConflictEntry>>           oldEntries_;
    std::vector<ConflictEntry*>                       tickEntries_; // Reused by Tick, which never re-enters

    uint8               maxTeamSize_ = 0;
    uint8               rookCount_   = 0;
    std::vector<uint32> activeRooks_;

    uint8 gamePhase_ = 0;

    ConflictEntry* highScorer_      = nullptr;
    bool           scoreboardDirty_ = false;
    bool           isTicking_       = false; // A match replaced mid-tick would be walked after it was freed

    uint32            id_    = 0;
    xi::ConflictState state_ = xi::ConflictState::Setup;

    bool combatEnabled_           = false;
    bool combatEverEnabled_       = false;
    bool levelRestrictionEnabled_ = false;
    bool openRooks_               = false;
    bool endedWhileDown_          = false; // Recovered past its end, so nobody absent at the end walked out

    // Outer: whether the result has been worked out yet. Inner: no value for a draw.
    mutable Cached<Maybe<uint8>> winningTeam_;

    uint32 gilOnHerald_ = 0;
};
