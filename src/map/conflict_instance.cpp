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

#include "conflict_instance.h"

#include "conflict_entry.h"
#include "conflict_team.h"

#include "common/database.h"
#include "common/logging.h"
#include "common/settings.h"
#include "common/timer.h"

#include "data/enums/status_effect.h"

#include "entities/char_entity.h"
#include "items/transactions/item_claim.h"
#include "lua/luautils.h"
#include "status_effect_container.h"
#include "utils/char_points_queries.h"
#include "utils/charutils.h"
#include "zone.h"

#include <algorithm>
#include <chrono>
#include <ranges>
#include <utility>

using namespace std::chrono_literals;

namespace
{

// A party member this far from the body shares the killer's Gate Breach, per the JP wiki.
constexpr auto kGateBreachShareRange = 30.0f;

// TODO: Capture needed. A lower bound on retail awards.
constexpr auto kWinnerPoints  = uint32{ 60 };
constexpr auto kLoserPoints   = uint32{ 30 };
constexpr auto kPointsPerKill = uint32{ 2 };

constexpr auto kBallistaPointQueries = []
{
    for (const auto& queries : charutils::charPointsQueries)
    {
        if (queries.column.name == "ballista_point")
        {
            return queries;
        }
    }

    throw "ballista_point is not a char_points column";
}();

} // namespace

ConflictInstance::ConflictInstance(const xi::Badge<ConflictInstance>&, ConflictSettings settings, CZone* zone, const uint32 id)
: settings_(settings)
, cleanupTime_(conflict::GetTimePointFromVanaTimestamp(settings_.matchStart + settings_.matchLength + kCleanupGraceVanaMinutes))
, zone_(zone)
, id_(id)
{
    teams_[0] = makeBox<ConflictTeam>(settings_.team1);
    teams_[1] = makeBox<ConflictTeam>(settings_.team2);
}

auto ConflictInstance::Create(ConflictSettings settings, CZone* zone) -> ErrorOr<Box<ConflictInstance>>
{
    const auto rset = db::preparedStmt("SELECT instanceid, state, phase, rounds_team1, rounds_team2, max_team_size, rook_count, "
                                       "combat_enabled, gil_on_herald "
                                       "FROM conflict_instances WHERE zoneid = ? AND start = ? AND scheduled = ?",
                                       std::to_underlying(settings.zoneId),
                                       settings.matchStart,
                                       settings.isScheduled);
    if (!rset)
    {
        return Error(fmt::format("could not look up the match in zone {}", std::to_underlying(settings.zoneId)));
    }

    if (!rset->next())
    {
        const auto insertRset = db::preparedStmt("INSERT INTO conflict_instances (scheduled, zoneid, start, length) VALUES (?, ?, ?, ?)",
                                                 settings.isScheduled,
                                                 std::to_underlying(settings.zoneId),
                                                 settings.matchStart,
                                                 settings.matchLength);
        if (!insertRset || insertRset->rowsAffected() == 0)
        {
            return Error(fmt::format("could not persist the match in zone {}", std::to_underlying(settings.zoneId)));
        }

        const auto idRset = db::preparedStmt("SELECT LAST_INSERT_ID() AS id");
        if (!idRset || !idRset->next())
        {
            return Error(fmt::format("could not read back the id of the match in zone {}", std::to_underlying(settings.zoneId)));
        }

        // A reconnect between the two statements loses the id.
        const auto instanceId = idRset->get<uint32>("id");
        if (instanceId == 0)
        {
            return Error(fmt::format("lost the id of the match in zone {}", std::to_underlying(settings.zoneId)));
        }

        return makeBox<ConflictInstance>(xi::Badge<ConflictInstance>{}, settings, zone, instanceId);
    }

    // Recover a match that was already running before the last restart.
    auto instance = makeBox<ConflictInstance>(xi::Badge<ConflictInstance>{}, settings, zone, rset->get<uint32>("instanceid"));

    instance->state_               = rset->get<xi::ConflictState>("state");
    instance->gamePhase_           = rset->get<uint8>("phase");
    instance->teams_[0]->roundsWon = rset->get<uint8>("rounds_team1");
    instance->teams_[1]->roundsWon = rset->get<uint8>("rounds_team2");
    instance->maxTeamSize_         = rset->get<uint8>("max_team_size");
    instance->rookCount_           = rset->get<uint8>("rook_count");
    instance->combatEnabled_       = rset->get<bool>("combat_enabled");
    instance->gilOnHerald_         = rset->get<uint32>("gil_on_herald");

    // Neither has a column. Reaching Active says combat has run, and a capped match caps while under way.
    const auto matchIsActive           = instance->IsActive();
    instance->combatEverEnabled_       = instance->combatEnabled_ || matchIsActive;
    instance->levelRestrictionEnabled_ = instance->settings_.levelCap > 0 && matchIsActive;
    instance->activeRooks_             = luautils::ConflictGetRookIds(instance.get());
    instance->endedWhileDown_          = timer::now() >= conflict::GetTimePointFromVanaTimestamp(instance->settings_.matchStart + instance->settings_.matchLength);

    // An empty roster would strand the fees the Herald still holds.
    const auto entryRset = db::preparedStmt("SELECT charid, allegiance, type, job, points, score, total_score FROM conflict_entries WHERE instanceid = ?", instance->id_);
    if (!entryRset)
    {
        return Error(fmt::format("could not read the entrants of match {}", instance->id_));
    }

    while (entryRset->next())
    {
        const auto charid     = entryRset->get<uint32>("charid");
        const auto allegiance = entryRset->get<xi::Allegiance>("allegiance");
        const auto entryType  = entryRset->get<xi::ConflictEntryType>("type");
        const auto job        = entryRset->get<xi::Job>("job");
        const auto points     = entryRset->get<uint32>("points");
        const auto score      = entryRset->get<uint32>("score");
        const auto totalScore = entryRset->get<uint32>("total_score");

        const auto teamIdx = [&]() -> Maybe<uint8>
        {
            for (uint8 idx = 0; idx < kConflictTeamCount; ++idx)
            {
                if (instance->teams_[idx]->allegiance == allegiance)
                {
                    return idx;
                }
            }

            return std::nullopt;
        }();

        if (!teamIdx)
        {
            return Error(fmt::format("entrant {} of match {} fights for neither side", charid, instance->id_));
        }

        instance->teams_[*teamIdx]->score += static_cast<int32>(score);

        auto  entry     = makeBox<ConflictEntry>(xi::Badge<ConflictInstance>{}, charid, instance.get(), *teamIdx, job, entryType, points, score, totalScore);
        auto* entryView = entry.get();

        if (entryView->HasActiveEntry())
        {
            instance->entries_[charid] = std::move(entry);
            instance->teams_[*teamIdx]->entries.emplace_back(entryView);
        }
        else
        {
            instance->oldEntries_[charid] = std::move(entry);
        }

        // Whether the initial items were handed out is not persisted, so assume they were.
        if (matchIsActive)
        {
            entryView->MarkInitialItemsGiven();
        }

        if (instance->highScorer_ == nullptr || entryView->GetMatchTotal() > instance->highScorer_->GetMatchTotal())
        {
            instance->highScorer_ = entryView;
        }
    }

    return instance;
}

ConflictInstance::~ConflictInstance()
{
    luautils::ConflictCleanup(this);
    SetLevelRestrictionEnabled(conflict::LevelRestrictionEnabled::No);
    SetCombatEnabled(conflict::CombatEnabled::No);

    // An ad-hoc match has no calendar slot to recover into, so its row goes with it.
    if (!settings_.isScheduled)
    {
        if (const auto rset = db::preparedStmt("DELETE FROM conflict_instances WHERE instanceid = ?", id_); !rset)
        {
            ShowErrorFmt("Unable to clean up the ad hoc Conflict match {}.", id_);
        }

        return;
    }

    // A scheduled match nobody joined holds nothing its timeline can't rebuild on the next start.
    if (const auto rset = db::preparedStmt("DELETE FROM conflict_instances WHERE instanceid = ? AND instanceid NOT IN (SELECT instanceid FROM conflict_entries)", id_); !rset)
    {
        ShowErrorFmt("Unable to clean up the unjoined Conflict match {}.", id_);
    }
}

auto ConflictInstance::AddPlayer(CCharEntity* player, const Maybe<uint8> requestedTeamIdx) -> Maybe<uint8>
{
    if (player->loc.zone != zone_)
    {
        return std::nullopt;
    }

    if (TryRejoinPlayer(player))
    {
        return player->conflictEntry->GetTeamIndex();
    }

    // The entry pointer is cleared when they zone, so the record of who left decides this.
    if (player->conflictEntry || oldEntries_.contains(player->id))
    {
        return std::nullopt;
    }

    if (state_ > xi::ConflictState::Active)
    {
        return std::nullopt;
    }

    // TODO: Capture needed. A Monipulator already fights on a side of its own.
    if (player->m_PMonstrosity != nullptr)
    {
        return std::nullopt;
    }

    const auto teamIdx = [&]() -> uint8
    {
        if (requestedTeamIdx && *requestedTeamIdx < kConflictTeamCount)
        {
            return *requestedTeamIdx;
        }

        // No preference, so even the sides up.
        if (teams_[0]->entries.size() > teams_[1]->entries.size())
        {
            return 1;
        }

        return 0;
    }();

    const auto entryType = [&]
    {
        // Nation and guest entries are committed, and auto-balance will not move them.
        if (signupState_ == xi::ConflictSignupState::Nations || signupState_ == xi::ConflictSignupState::Guest)
        {
            return xi::ConflictEntryType::Locked;
        }

        return xi::ConflictEntryType::Temporary;
    }();

    // The fee goes on the Herald only once there is a row to claim it back with.
    auto maybeEntry = ConflictEntry::Create(player, this, teamIdx, entryType);
    if (!maybeEntry)
    {
        ShowErrorFmt("Could not seat a player: {}", maybeEntry.error());
        return std::nullopt;
    }

    auto  entry     = std::move(*maybeEntry);
    auto* entryView = entry.get();

    if (settings_.signupFee > 0)
    {
        // The seat and the fee have to agree, or a draw refunds a fee that was never paid.
        auto payment = ItemClaimTransaction::start(player);
        if (!payment || !payment->pay(settings_.signupFee) || !payment->commit())
        {
            DiscardEntryRow(entryView);
            return std::nullopt;
        }

        gilOnHerald_ += settings_.signupFee;

        if (!PersistGilOnHerald())
        {
            gilOnHerald_ -= settings_.signupFee;

            auto refund = ItemClaimTransaction::start(player);
            if (!refund || !refund->earn(settings_.signupFee) || !refund->commit())
            {
                ShowErrorFmt("{} paid the fee for match {} and could not be refunded.", player->id, id_);
            }

            DiscardEntryRow(entryView);
            return std::nullopt;
        }
    }

    entries_[player->id] = std::move(entry);
    teams_[teamIdx]->entries.emplace_back(entryView);
    player->conflictEntry = entryView;

    entryView->EnsureNonAnon();

    if (state_ >= xi::ConflictState::Preparing)
    {
        entryView->PerformJoinUpdates();

        if (state_ == xi::ConflictState::Active)
        {
            entryView->StartPreparations();
        }
    }

    return teamIdx;
}

auto ConflictInstance::TryRejoinPlayer(CCharEntity* player) -> bool
{
    const auto existingEntry = entries_.find(player->id);
    if (existingEntry == entries_.end())
    {
        return false;
    }

    existingEntry->second->RejoinPlayer(player);

    return true;
}

auto ConflictInstance::SnapshotEntries() const -> std::vector<ConflictEntry*>
{
    auto snapshot = std::vector<ConflictEntry*>();
    snapshot.reserve(entries_.size());

    for (const auto& entry : entries_ | std::views::values)
    {
        snapshot.emplace_back(entry.get());
    }

    return snapshot;
}

void ConflictInstance::RemovePlayerEntry(const uint32 charId)
{
    const auto entry = entries_.find(charId);
    if (entry == entries_.end())
    {
        return;
    }

    std::erase(entry->second->GetTeam()->entries, entry->second.get());

    oldEntries_[charId] = std::move(entry->second);
    entries_.erase(entry);
}

auto ConflictInstance::GetId() const -> uint32
{
    return id_;
}

auto ConflictInstance::GetState() const -> xi::ConflictState
{
    return state_;
}

auto ConflictInstance::GetSignupState() const -> xi::ConflictSignupState
{
    return signupState_;
}

void ConflictInstance::SetSignupState(const xi::ConflictSignupState newState)
{
    signupState_ = newState;
}

auto ConflictInstance::GetSettings() const -> const ConflictSettings&
{
    return settings_;
}

auto ConflictInstance::GetZone() const -> CZone*
{
    return zone_;
}

auto ConflictInstance::GetTimeline() -> conflict::Timeline&
{
    return timeline_;
}

auto ConflictInstance::GetCleanupTime() const -> timer::time_point
{
    return cleanupTime_;
}

auto ConflictInstance::GetPhase() const -> uint8
{
    return gamePhase_;
}

auto ConflictInstance::GetMaxTeamSize() const -> uint8
{
    return maxTeamSize_;
}

auto ConflictInstance::GetRookCount() const -> uint8
{
    return rookCount_;
}

auto ConflictInstance::GetActiveRooks() const -> const std::vector<uint32>&
{
    return activeRooks_;
}

auto ConflictInstance::GetHighScorer() const -> ConflictEntry*
{
    return highScorer_;
}

auto ConflictInstance::GetEntries() const -> const FlatHashMap<uint32, Box<ConflictEntry>>&
{
    return entries_;
}

auto ConflictInstance::HasPlayerLeft(const uint32 charId) const -> bool
{
    return oldEntries_.contains(charId);
}

auto ConflictInstance::GetEntrantCount(const uint8 teamIdx) const -> std::size_t
{
    const auto* team = GetTeam(teamIdx);
    if (team == nullptr)
    {
        return 0;
    }

    // A refunded discharge left before the match began, so it never joined.
    const auto departed = std::ranges::count_if(
        oldEntries_ | std::views::values,
        [&](const Box<ConflictEntry>& entry)
        {
            return entry->GetTeamIndex() == teamIdx && entry->GetEntryType() != xi::ConflictEntryType::DischargedRefund;
        });

    return team->entries.size() + static_cast<std::size_t>(departed);
}

auto ConflictInstance::IsTicking() const -> bool
{
    return isTicking_;
}

auto ConflictInstance::GetTeam(const uint8 teamIdx) const -> ConflictTeam*
{
    if (teamIdx >= kConflictTeamCount)
    {
        return nullptr;
    }

    return teams_[teamIdx].get();
}

void ConflictInstance::SetState(const xi::ConflictState newState)
{
    // A match only ever moves forward.
    if (newState <= state_)
    {
        return;
    }

    // An entrant out of the zone at the end walked out, and forfeits like a mid-match discharge.
    if (newState == xi::ConflictState::PostGame && !endedWhileDown_)
    {
        for (auto* entry : SnapshotEntries())
        {
            if (entry->GetPlayer() == nullptr)
            {
                std::ignore = entry->Leave();
            }
        }
    }

    state_ = newState;

    // PostGame commits its state with the award instead.
    if (newState != xi::ConflictState::PostGame)
    {
        if (!db::preparedStmt("UPDATE conflict_instances SET state = ? WHERE instanceid = ?", std::to_underlying(newState), id_))
        {
            ShowErrorFmt("Failed to save the state of match {}.", id_);
        }
    }

    if (newState == xi::ConflictState::Preparing)
    {
        for (auto* entry : SnapshotEntries())
        {
            entry->SetupBattleCommunication();
            entry->SetupTemporaryInventory(SendUpdate::Yes);
        }
    }
    else if (newState == xi::ConflictState::Active)
    {
        for (auto* entry : SnapshotEntries())
        {
            if (entry->GetPlayer() == nullptr)
            {
                continue;
            }

            entry->DistributeInitialItems();
        }

        UpdateOpenRooks();
    }
    else if (newState == xi::ConflictState::PostGame)
    {
        FinishMatch();

        // A decided Best of Three shows its match points in place of the petras.
        MarkScoreboardDirty();
    }
}

void ConflictInstance::FinishMatch()
{
    SetLevelRestrictionEnabled(conflict::LevelRestrictionEnabled::No);
    SetCombatEnabled(conflict::CombatEnabled::No);

    const auto entries = SnapshotEntries();

    for (auto* entry : entries)
    {
        entry->SetGateBreach(ConflictEntry::GateBreachOn::No, Silence::Yes);

        if (combatEverEnabled_)
        {
            entry->RestoreHealth();
        }

        if (entry->GetPlayer())
        {
            charutils::ClearTempItems(entry->GetPlayer(), SendUpdate::Yes);
        }
    }

    // A match that never fought, such as one cancelled at sign-up, pays nothing.
    if (!settings_.paysRewards || !combatEverEnabled_)
    {
        if (!db::preparedStmt("UPDATE conflict_instances SET state = ? WHERE instanceid = ?", std::to_underlying(xi::ConflictState::PostGame), id_))
        {
            ShowErrorFmt("Failed to save the state of match {}.", id_);
        }

        return;
    }

    // Bars everyone who fought, gone or not, from the next match's priority entry.
    MarkLastMatch();

    PayMatchAwards(entries);
}

// A finished match is never paid again after a restart, so the award and the state commit together.
void ConflictInstance::PayMatchAwards(const std::vector<ConflictEntry*>& entries)
{
    const auto winningIdx = GetWinningTeamIndex();

    // Strict mode refuses a value the column can't hold, so the cap never exceeds the column.
    const auto cap = std::clamp<int64>(settings::get<int32>("main.CAP_CURRENCY_BALLISTA"), 0, kBallistaPointQueries.column.max);

    const auto paid = db::transaction(
        [&]()
        {
            db::executeBulk(
                kBallistaPointQueries.add,
                entries,
                [&](const ConflictEntry* entry)
                {
                    // TODO: Capture needed. A draw pays the losing rate to both sides.
                    const auto matchAward = [&]
                    {
                        if (winningIdx == entry->GetTeamIndex())
                        {
                            return kWinnerPoints;
                        }

                        return kLoserPoints;
                    }();

                    return std::make_tuple(static_cast<int32>(entry->GetBallistaPoints() + matchAward), cap, entry->GetCharId());
                });

            if (!db::preparedStmt("UPDATE conflict_instances SET state = ? WHERE instanceid = ?", std::to_underlying(xi::ConflictState::PostGame), id_))
            {
                throw std::runtime_error(fmt::format("Conflict: the finished state of match {} could not be written", id_));
            }
        });

    if (!paid)
    {
        ShowErrorFmt("Failed to pay the Ballista points for match {}.", id_);
    }
}

void ConflictInstance::MarkLastMatch() const
{
    const auto stamp = static_cast<int32>(settings_.matchStart);

    for (const auto& entry : entries_ | std::views::values)
    {
        charutils::SetCharVar(entry->GetCharId(), "[Conflict]LastMatch", stamp);
    }

    // A refunded discharge left before the fighting began.
    for (const auto& entry : oldEntries_ | std::views::values)
    {
        if (entry->GetEntryType() != xi::ConflictEntryType::DischargedRefund)
        {
            charutils::SetCharVar(entry->GetCharId(), "[Conflict]LastMatch", stamp);
        }
    }
}

auto ConflictInstance::PersistGilOnHerald() const -> bool
{
    if (!db::preparedStmt("UPDATE conflict_instances SET gil_on_herald = ? WHERE instanceid = ?", gilOnHerald_, id_))
    {
        ShowErrorFmt("Failed to persist the pot for match {}.", id_);
        return false;
    }

    return true;
}

// Where a refused seat's row cannot be dropped, it is left looking like a player who has gone.
void ConflictInstance::DiscardEntryRow(const ConflictEntry* entry) const
{
    if (db::preparedStmt("DELETE FROM conflict_entries WHERE instanceid = ? AND charid = ?", id_, entry->GetCharId()))
    {
        return;
    }

    ShowErrorFmt("Could not drop the refused entry for {} in match {}.", entry->GetCharId(), id_);

    try
    {
        entry->PersistEntryType(xi::ConflictEntryType::Finalized);
    }
    catch (const std::exception& error)
    {
        ShowErrorFmt("{}", error.what());
    }
}

auto ConflictInstance::GetSignupFee() const -> uint32
{
    return settings_.signupFee;
}

auto ConflictInstance::GetGilOnHerald() const -> uint32
{
    return gilOnHerald_;
}

auto ConflictInstance::IsActive() const -> bool
{
    return state_ >= xi::ConflictState::Preparing && state_ <= xi::ConflictState::Active;
}

void ConflictInstance::Tick(const timer::time_point tick)
{
    isTicking_ = true;

    timeline_.Tick(tick);

    tickEntries_.clear();
    for (const auto& entry : entries_ | std::views::values)
    {
        tickEntries_.emplace_back(entry.get());
    }

    for (auto* entry : tickEntries_)
    {
        entry->Tick(tick);
    }

    if (scoreboardDirty_)
    {
        scoreboardDirty_ = false;
        BroadcastStatusUpdate();
    }

    isTicking_ = false;
}

// Throws within one tick go out as a single scoreboard each.
void ConflictInstance::MarkScoreboardDirty()
{
    scoreboardDirty_ = true;
}

void ConflictInstance::BroadcastStatusUpdate() const
{
    for (const auto& entry : entries_ | std::views::values)
    {
        entry->SendStatusUpdate();
    }
}

auto ConflictInstance::IsCombatEnabled() const -> bool
{
    return combatEnabled_;
}

void ConflictInstance::SetCombatEnabled(const conflict::CombatEnabled enable)
{
    if (combatEnabled_ == static_cast<bool>(enable))
    {
        return;
    }

    combatEnabled_ = static_cast<bool>(enable);

    if (!db::preparedStmt("UPDATE conflict_instances SET combat_enabled = ? WHERE instanceid = ?", combatEnabled_, id_))
    {
        ShowErrorFmt("Failed to save the combat flag of match {}.", id_);
    }

    if (enable)
    {
        combatEverEnabled_ = true;
    }

    for (const auto& entry : entries_ | std::views::values)
    {
        entry->EnableCombat(enable);
    }
}

auto ConflictInstance::IsLevelRestrictionEnabled() const -> bool
{
    return levelRestrictionEnabled_;
}

void ConflictInstance::SetLevelRestrictionEnabled(const conflict::LevelRestrictionEnabled enable)
{
    // An uncapped match has nothing to restrict, so the flag stays off.
    const auto enabled = static_cast<bool>(enable) && settings_.levelCap > 0;
    if (levelRestrictionEnabled_ == enabled)
    {
        return;
    }

    levelRestrictionEnabled_ = enabled;

    // Both branches run an effect script.
    for (auto* entry : SnapshotEntries())
    {
        auto* player = entry->GetPlayer();
        if (player == nullptr)
        {
            continue;
        }

        if (enable)
        {
            charutils::SetLevelRestriction(player, settings_.levelCap);
        }
        else
        {
            player->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelRestriction);
            player->UpdateHealth();
            player->health.hp = player->GetMaxHP();
            player->health.mp = player->GetMaxMP();
        }
    }
}

void ConflictInstance::AwardGateBreachForKill(CCharEntity* victim)
{
    if (victim == nullptr || victim->conflictEntry == nullptr)
    {
        return;
    }

    auto* lastAttacker = dynamic_cast<CBattleEntity*>(victim->lastAttackerId_.resolve());
    if (lastAttacker == nullptr)
    {
        return;
    }

    // A pet scores the kill for whoever owns it.
    auto* killer = [&]() -> CCharEntity*
    {
        if (auto* owner = dynamic_cast<CCharEntity*>(lastAttacker->PMaster))
        {
            return owner;
        }

        return dynamic_cast<CCharEntity*>(lastAttacker);
    }();

    if (killer == nullptr || killer->conflictEntry == nullptr || killer->conflictEntry->GetInstance() != this)
    {
        return;
    }

    const auto killerTeam = killer->conflictEntry->GetTeamIndex();
    if (killerTeam == victim->conflictEntry->GetTeamIndex())
    {
        return;
    }

    // Not retail: see conflict::kKillPointsCooldown. Gate Breach still applies.
    if (killer->conflictEntry->ClaimKillPoints(victim->id, timer::now()))
    {
        killer->conflictEntry->AddBallistaPoints(kPointsPerKill);
    }

    killer->conflictEntry->SetGateBreach(ConflictEntry::GateBreachOn::Yes, Silence::No);

    if (killer->PParty == nullptr)
    {
        return;
    }

    for (auto* member : killer->PParty->members)
    {
        auto* PMember = dynamic_cast<CCharEntity*>(member);
        if (PMember == nullptr || PMember == killer || PMember->conflictEntry == nullptr)
        {
            continue;
        }

        if (PMember->conflictEntry->GetInstance() != this || PMember->conflictEntry->GetTeamIndex() != killerTeam)
        {
            continue;
        }

        if (distance(PMember->loc.p, victim->loc.p) <= kGateBreachShareRange)
        {
            PMember->conflictEntry->SetGateBreach(ConflictEntry::GateBreachOn::Yes, Silence::No);
        }
    }
}

void ConflictInstance::ScoreUpdate(ConflictEntry* entry)
{
    if (entry && (highScorer_ == nullptr || entry->GetMatchTotal() > highScorer_->GetMatchTotal()))
    {
        highScorer_ = entry;
    }

    // TODO: Swap the zone's four music slots to the leading or trailing team track.

    MarkScoreboardDirty();

    // A score can change which side is ahead, and so whether the gates stand open.
    UpdateOpenRooks();
}

void ConflictInstance::SetPhase(const uint8 newPhase)
{
    if (newPhase <= gamePhase_)
    {
        return;
    }

    gamePhase_ = newPhase;
    MarkScoreboardDirty();

    // Only the even phases are round boundaries.
    const auto isRoundEnd = gamePhase_ % 2 == 0;

    // Retail holds the finished round's score on the board through the break, and clears it as the next starts.
    if (!isRoundEnd)
    {
        for (const auto& team : teams_)
        {
            team->ResetRound();
        }

        UpdateOpenRooks();
    }

    for (const auto& entry : entries_ | std::views::values)
    {
        entry->DropHeldPetras();
        entry->SetGateBreach(ConflictEntry::GateBreachOn::No, Silence::Yes);
    }

    // Odd phases are written too, so a restart does not replay a round start into the totals.
    const auto saved = db::transaction(
        [&]()
        {
            if (!db::preparedStmt("UPDATE conflict_instances SET phase = ? WHERE instanceid = ?", gamePhase_, id_))
            {
                throw std::runtime_error(fmt::format("Conflict: the phase of match {} could not be written", id_));
            }

            if (isRoundEnd && !db::preparedStmt("UPDATE conflict_entries SET total_score = total_score + score, score = 0 WHERE instanceid = ?", id_))
            {
                throw std::runtime_error(fmt::format("Conflict: the round scores of match {} could not be written", id_));
            }
        });

    if (!saved)
    {
        ShowErrorFmt("Failed to save phase {} of match {}.", gamePhase_, id_);
    }

    if (!isRoundEnd)
    {
        return;
    }

    for (const auto& entry : entries_ | std::views::values)
    {
        entry->BankRoundScore();

        // The JP wiki: HP and MP are fully restored when a round ends.
        entry->RestoreHealth();
    }

    for (const auto& entry : oldEntries_ | std::views::values)
    {
        entry->BankRoundScore();
    }
}

auto ConflictInstance::AddTeamRounds(const uint8 teamIdx, const uint8 rounds) -> bool
{
    if (teamIdx >= kConflictTeamCount)
    {
        ShowErrorFmt("Invalid team index given when trying to add {} rounds: {}.", rounds, teamIdx);
        return false;
    }

    if (rounds == 0)
    {
        return true;
    }

    // Held at the column's ceiling, so memory and the row cannot disagree.
    teams_[teamIdx]->roundsWon = static_cast<uint8>(std::min<uint32>(teams_[teamIdx]->roundsWon + rounds, 255));

    const auto query = [&]() -> db::Query
    {
        if (teamIdx == 0)
        {
            return "UPDATE conflict_instances SET rounds_team1 = ? WHERE instanceid = ?";
        }

        return "UPDATE conflict_instances SET rounds_team2 = ? WHERE instanceid = ?";
    }();

    if (const auto rset = db::preparedStmt(db::selected(query), teams_[teamIdx]->roundsWon, id_); !rset)
    {
        ShowErrorFmt("Failed to update rounds for team {}.", teamIdx + 1);
    }

    // The board carries the match points.
    MarkScoreboardDirty();

    return true;
}

void ConflictInstance::ConfigureGameSetup(const uint8 newMaxTeamSize, const uint8 newRookCount)
{
    if (maxTeamSize_ != newMaxTeamSize || rookCount_ != newRookCount)
    {
        if (!db::preparedStmt("UPDATE conflict_instances SET max_team_size = ?, rook_count = ? WHERE instanceid = ?", newMaxTeamSize, newRookCount, id_))
        {
            ShowErrorFmt("Failed to save the setup of match {}.", id_);
        }
    }

    maxTeamSize_ = newMaxTeamSize;
    rookCount_   = newRookCount;
    activeRooks_ = luautils::ConflictGetRookIds(this);
}

auto ConflictInstance::GetWinningTeamIndex() const -> Maybe<uint8>
{
    if (state_ != xi::ConflictState::PostGame)
    {
        return std::nullopt;
    }

    // No value means a draw, which refunds the entry fee.
    return winningTeam_.getOrCompute(
        [&]() -> Maybe<uint8>
        {
            const auto scoreOf = [&](const uint8 teamIdx) -> int32
            {
                if (settings_.type == xi::ConflictType::BestOfThree)
                {
                    return teams_[teamIdx]->roundsWon;
                }

                return teams_[teamIdx]->score;
            };

            if (scoreOf(0) > scoreOf(1))
            {
                return 0;
            }

            if (scoreOf(0) < scoreOf(1))
            {
                return 1;
            }

            return std::nullopt;
        });
}

void ConflictInstance::UpdateOpenRooks()
{
    // The rulebook opens the gates once the side ahead has too few players left in the area, so the
    // side behind can catch up. A level score keeps them shut.
    const auto newValue = [&]
    {
        if (teams_[0]->score == teams_[1]->score)
        {
            return false;
        }

        const auto* leader = [&]
        {
            if (teams_[0]->score > teams_[1]->score)
            {
                return teams_[0].get();
            }

            return teams_[1].get();
        }();

        const auto present = std::ranges::count_if(
            leader->entries,
            [](const ConflictEntry* entry)
            {
                return entry->GetPlayer() != nullptr;
            });

        // TODO: Capture needed for the proportion. A third is a guess.
        return static_cast<std::size_t>(present) * 3 <= leader->entries.size();
    }();

    if (newValue != openRooks_)
    {
        openRooks_ = newValue;
        luautils::ConflictUpdateRookState(this);
    }
}

auto ConflictInstance::HasOpenRooks() const -> bool
{
    return openRooks_;
}

auto ConflictInstance::RemoveEntryAndTakeGilFromHerald(ConflictEntry* entry) -> Maybe<uint32>
{
    // Checked before the credit, so a failed removal cannot pay and leave the claim standing.
    if (!entry->HasActiveEntry() || !entries_.contains(entry->GetCharId()))
    {
        return std::nullopt;
    }

    // Counted before the entry is removed, or the first claimant takes a bigger share.
    const auto winnerCount = std::max<std::size_t>(1, entry->GetTeam()->entries.size());

    auto newEntryType = xi::ConflictEntryType::DischargedNoRefund;
    auto gilToGive    = uint32{ 0 };

    switch (state_)
    {
        case xi::ConflictState::Setup:
        case xi::ConflictState::SignUp:
            // Leaving before the match starts is free.
            newEntryType = xi::ConflictEntryType::DischargedRefund;
            gilToGive    = settings_.signupFee;
            break;

        case xi::ConflictState::Preparing:
        case xi::ConflictState::Active:
            // Walking out of a live match forfeits the fee.
            newEntryType = xi::ConflictEntryType::DischargedNoRefund;
            break;

        case xi::ConflictState::PostGame:
        case xi::ConflictState::Cancelled:
        {
            newEntryType = xi::ConflictEntryType::Finalized;

            const auto winningTeamIndex = GetWinningTeamIndex();
            if (!winningTeamIndex)
            {
                // A draw or a cancelled match returns the entry fee.
                gilToGive = settings_.signupFee;
            }
            else if (*winningTeamIndex == entry->GetTeamIndex())
            {
                gilToGive = gilOnHerald_ / static_cast<uint32>(winnerCount);
            }

            break;
        }

        case xi::ConflictState::Finished:
            break;
    }

    gilToGive = std::min(gilToGive, gilOnHerald_);

    // Nobody to pay is a refusal, not a payout of nothing.
    if (gilToGive > 0 && entry->GetPlayer() == nullptr)
    {
        return std::nullopt;
    }

    // The claim is spent before the gil is paid, so refuse a share the gil cap would cut.
    if (gilToGive > 0)
    {
        const auto* PGil = entry->GetPlayer()->getStorage(xi::Container::Inventory)->GetItem(0);
        if (PGil == nullptr || static_cast<uint64>(PGil->getQuantity()) + gilToGive > PGil->getStackSize())
        {
            return std::nullopt;
        }
    }

    // Pot and entry type land together, or the same share can be claimed twice. Gil is paid after.
    const auto claimSpent = db::transaction(
        [&]()
        {
            const auto remainingGil = gilOnHerald_ - gilToGive;
            if (!db::preparedStmt("UPDATE conflict_instances SET gil_on_herald = ? WHERE instanceid = ?", remainingGil, id_))
            {
                throw std::runtime_error(fmt::format("Conflict: the pot of match {} could not be written", id_));
            }

            entry->PersistEntryType(newEntryType);
        });

    if (!claimSpent)
    {
        return std::nullopt;
    }

    if (gilToGive > 0)
    {
        auto payout = ItemClaimTransaction::start(entry->GetPlayer());
        if (!payout || !payout->earn(gilToGive) || !payout->commit())
        {
            ShowErrorFmt("Match {} spent charid {}'s claim but could not credit {} gil.", id_, entry->GetCharId(), gilToGive);
        }
    }

    RemovePlayerEntry(entry->GetCharId());

    gilOnHerald_ -= gilToGive;
    entry->SetEntryType(newEntryType);

    // Last, because it re-enters Lua, which must not see the entry removed but not yet retyped.
    UpdateOpenRooks();

    return gilToGive;
}
