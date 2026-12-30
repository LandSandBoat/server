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

#include "conflict_entry.h"

#include "conflict_instance.h"
#include "conflict_team.h"

#include "common/database.h"
#include "common/logging.h"
#include "common/timer.h"

#include "data/enums/key_item.h"
#include "data/enums/msg_basic.h"
#include "data/enums/status_effect.h"

#include "enums/msg_std.h"

#include "common/utils.h"
#include "entities/char_entity.h"
#include "linkshell.h"
#include "lua/luautils.h"
#include "packets/char_status.h"
#include "packets/s2c/0x01c_item_max.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x053_systemmes.h"
#include "packets/s2c/0x0b4_config.h"
#include "packets/s2c/0x0e6_ballista.h"

#include "status_effect_container.h"
#include "utils/charutils.h"
#include "utils/zoneutils.h"
#include "zone.h"

#include <algorithm>
#include <chrono>
#include <utility>

using namespace std::chrono_literals;

namespace
{

// The JP wiki: half of the 3000 TP ceiling survives a revival in place, and 30 s of preparations follow either revival.
constexpr auto kMaxReviveTP        = int16{ 1500 };
constexpr auto kRevivePreparations = 30s;

// Sprint mirrors Flee. The effect script applies the power as MOVE_SPEED_FLEE.
constexpr auto kSprintPower = uint16{ 10000 };

// Per the JP wiki.
constexpr auto kSprintDuration = 10s;

// TODO: Capture needed. A lower bound on retail awards.
constexpr auto kPointsPerPetra = uint32{ 2 };

} // namespace

namespace conflict
{

auto SnapshotEquipment(const CCharEntity* PChar) -> Maybe<EquipmentSnapshot>
{
    if (PChar->conflictEntry == nullptr)
    {
        return std::nullopt;
    }

    auto snapshot = EquipmentSnapshot{};
    for (auto slot = std::size_t{ 0 }; slot < snapshot.size(); ++slot)
    {
        snapshot[slot] = PChar->getEquip(static_cast<SLOTTYPE>(slot));
    }

    return snapshot;
}

} // namespace conflict

auto ConflictEntry::Create(CCharEntity* player, ConflictInstance* instance, const uint8 teamIdx, const xi::ConflictEntryType entryType) -> ErrorOr<Box<ConflictEntry>>
{
    const auto rset = db::preparedStmt("INSERT INTO conflict_entries (instanceid, charid, allegiance, type, job) VALUES (?, ?, ?, ?, ?)",
                                       instance->GetId(),
                                       player->id,
                                       std::to_underlying(instance->GetTeam(teamIdx)->allegiance),
                                       std::to_underlying(entryType),
                                       std::to_underlying(player->GetMJob()));
    if (!rset || rset->rowsAffected() == 0)
    {
        return Error(fmt::format("could not persist the entry of {} in match {}", player->id, instance->GetId()));
    }

    return makeBox<ConflictEntry>(xi::Badge<ConflictEntry>{}, player, instance, teamIdx, entryType);
}

ConflictEntry::ConflictEntry(const xi::Badge<ConflictEntry>&, CCharEntity* player, ConflictInstance* instance, const uint8 teamIdx, const xi::ConflictEntryType entryType)
: player_(player)
, charid_(player->id)
, teamIdx_(teamIdx)
, instance_(instance)
, job_(player->GetMJob())
, entryType_(entryType)
{
}

ConflictEntry::ConflictEntry(const xi::Badge<ConflictInstance>&, const uint32 charid, ConflictInstance* instance, const uint8 teamIdx, const xi::Job job, const xi::ConflictEntryType entryType, const uint32 points, const uint32 score, const uint32 totalScore)
: charid_(charid)
, teamIdx_(teamIdx)
, instance_(instance)
, ballistaPoints_(points)
, score_(score)
, totalScoredPetras_(totalScore)
, job_(job)
, entryType_(entryType)
{
}

ConflictEntry::~ConflictEntry()
{
    // A refused sign-up builds an entry it never seats, and that entry owns nothing to undo.
    if (player_ != nullptr && player_->conflictEntry == this)
    {
        player_->conflictEntry = nullptr;
        charutils::ClearTempItems(player_, SendUpdate::Yes);
    }
}

void ConflictEntry::SendStatusUpdate() const
{
    if (player_)
    {
        player_->pushPacket<GP_SERV_COMMAND_BALLISTA::SCOREBOARD>(player_);
    }
}

void ConflictEntry::Tick(const timer::time_point tick)
{
    gateBreachTimeline_.Tick(tick);

    if (player_ == nullptr)
    {
        return;
    }

    // Outside combat, normal death rules apply.
    if (instance_->IsCombatEnabled() && player_->isDead())
    {
        if (!awardedBreachForDeath_)
        {
            awardedBreachForDeath_ = true;

            SetGateBreach(GateBreachOn::No, Silence::No);

            instance_->AwardGateBreachForKill(player_);
        }

        if (!reraiseTime_)
        {
            reraiseTime_ = tick + conflict::kReraiseDelay + conflict::kReraiseDelayPerRR * autoRaiseCounter_;
        }
        else if (tick >= *reraiseTime_)
        {
            Reraise();
        }

        return;
    }

    reraiseTime_.reset();
    awardedBreachForDeath_ = false;

    // Dying resets allegiance so the corpse does not auto-homepoint.
    if (instance_->IsCombatEnabled())
    {
        const auto* team = GetTeam();
        if (player_->allegiance != team->allegiance)
        {
            player_->changeAllegiance(team->allegiance);
        }
    }

    if (instance_->IsCombatEnabled() && tick >= nextHint_)
    {
        nextHint_ = timer::time_point::max();
        luautils::ConflictGameHint(player_);
    }
}

void ConflictEntry::Reraise()
{
    reraiseTime_.reset();

    if (player_ == nullptr || !player_->isDead())
    {
        return;
    }

    ++autoRaiseCounter_;

    Revive();

    // Per the JP wiki: back where they fell with full HP, at least half MP and at most half TP.
    player_->health.hp = player_->GetMaxHP();
    player_->health.mp = std::max(player_->health.mp, player_->GetMaxMP() / 2);
    player_->health.tp = std::min<int16>(player_->health.tp, kMaxReviveTP);
    player_->updatemask |= UPDATE_HP;
}

void ConflictEntry::ReturnToCamp()
{
    if (player_ == nullptr || !player_->isDead())
    {
        return;
    }

    reraiseTime_.reset();

    // The camp is the way to reset the in-place revival delay.
    autoRaiseCounter_ = 0;

    Revive();

    player_->health.hp = player_->GetMaxHP();
    player_->health.mp = player_->GetMaxMP();
    player_->health.tp = 0;
    player_->updatemask |= UPDATE_HP;

    luautils::ConflictReturnToCamp(player_);
}

void ConflictEntry::Revive()
{
    // A pending Raise or Reraise would otherwise bring Weakness and the raise EXP path with it.
    player_->m_hasRaise = 0;
    player_->m_hasArise = false;

    player_->Raise();

    if (instance_->IsCombatEnabled())
    {
        player_->changeAllegiance(GetTeam()->allegiance);
    }

    // Held petras fall with the player.
    const auto hadPetras = heldPetras_ > 0;
    DropHeldPetras();

    if (hadPetras)
    {
        SendStatusUpdate();
    }

    StartPreparations();
}

void ConflictEntry::StartPreparations()
{
    auto* effects = player_->StatusEffectContainer.get();

    effects->AddStatusEffect(xi::StatusEffect::Preparations, std::to_underlying(xi::StatusEffect::Preparations), 0, 0s, kRevivePreparations);
    effects->AddStatusEffect(xi::StatusEffect::Invisible, std::to_underlying(xi::StatusEffect::Invisible), 0, 10s, kRevivePreparations);
    effects->AddStatusEffect(xi::StatusEffect::Sneak, std::to_underlying(xi::StatusEffect::Sneak), 0, 10s, kRevivePreparations);
}

void ConflictEntry::RejoinPlayer(CCharEntity* rejoining)
{
    if (player_ == rejoining)
    {
        return;
    }

    player_                  = rejoining;
    rejoining->conflictEntry = this;

    if (job_ != rejoining->GetMJob())
    {
        job_ = rejoining->GetMJob();

        if (!db::preparedStmt("UPDATE conflict_entries SET job = ? WHERE instanceid = ? AND charid = ?", std::to_underlying(job_), instance_->GetId(), charid_))
        {
            ShowErrorFmt("Failed to save the job of {} in match {}.", charid_, instance_->GetId());
        }
    }

    PerformJoinUpdates();
}

void ConflictEntry::ChangeTeam(const uint8 newTeamIdx)
{
    if (newTeamIdx == teamIdx_)
    {
        return;
    }

    auto* newTeam = instance_->GetTeam(newTeamIdx);
    if (newTeam == nullptr)
    {
        ShowErrorFmt("Invalid team index {} for {}.", newTeamIdx, charid_);
        return;
    }

    std::erase(GetTeam()->entries, this);
    newTeam->entries.emplace_back(this);
    teamIdx_ = newTeamIdx;

    // Written synchronously: a pooled write can land after a later swap.
    if (!db::preparedStmt("UPDATE conflict_entries SET allegiance = ? WHERE instanceid = ? AND charid = ?", std::to_underlying(newTeam->allegiance), instance_->GetId(), charid_))
    {
        ShowErrorFmt("Failed to save the side of {} in match {}.", charid_, instance_->GetId());
    }
}

void ConflictEntry::PerformJoinUpdates()
{
    if (player_ == nullptr)
    {
        return;
    }

    EnsureNonAnon();
    EnableCombat(conflict::CombatEnabled{ instance_->IsCombatEnabled() });

    if (instance_->IsLevelRestrictionEnabled())
    {
        charutils::SetLevelRestriction(player_, instance_->GetSettings().levelCap);
    }

    if (!IsInActiveConflict())
    {
        return;
    }

    SetupBattleCommunication();
    SetupTemporaryInventory(SendUpdate::Yes);

    if (instance_->GetState() != xi::ConflictState::Active)
    {
        return;
    }

    instance_->UpdateOpenRooks();

    DistributeInitialItems();
}

void ConflictEntry::DistributeInitialItems()
{
    if (player_ == nullptr || gotInitialItems_ || !instance_->GetSettings().initialTempItems)
    {
        return;
    }

    gotInitialItems_ = luautils::ConflictDistributeInitialItems(player_);
}

void ConflictEntry::MarkInitialItemsGiven()
{
    gotInitialItems_ = true;
}

auto ConflictEntry::Leave() -> Maybe<uint32>
{
    if (!HasActiveEntry())
    {
        return std::nullopt;
    }

    // First, because it is the only step that can refuse.
    const auto payout = instance_->RemoveEntryAndTakeGilFromHerald(this);
    if (!payout)
    {
        return std::nullopt;
    }

    if (player_)
    {
        if (instance_->IsLevelRestrictionEnabled())
        {
            player_->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelRestriction);
        }

        charutils::ClearTempItems(player_, SendUpdate::Yes);
    }

    if (instance_->IsCombatEnabled())
    {
        EnableCombat(conflict::CombatEnabled::No);
        RestoreHealth();
    }

    if (player_ != nullptr)
    {
        player_->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Preparations);

        // An offer left open must not carry into the next match.
        player_->SetLocalVar("[Conflict]PetraOffer", 0);
        player_->conflictEntry = nullptr;
        player_                = nullptr;
    }

    return payout;
}

void ConflictEntry::ZoneOut()
{
    // Otherwise a player serves the reraise delay while away.
    reraiseTime_.reset();

    if (player_ != nullptr)
    {
        if (instance_->IsLevelRestrictionEnabled())
        {
            player_->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelRestriction);
        }

        player_->changeAllegiance(xi::Allegiance::Player);

        player_->conflictEntry = nullptr;
        player_                = nullptr;
    }

    instance_->UpdateOpenRooks();
}

auto ConflictEntry::AddPetras(const int32 amount) -> int32
{
    const auto hadPetras = heldPetras_ > 0;

    heldPetras_ = static_cast<uint32>(std::clamp<int64>(static_cast<int64>(heldPetras_) + amount, 0, std::numeric_limits<int32>::max()));
    SendStatusUpdate();

    if (showsHints_ && player_ != nullptr && instance_->IsCombatEnabled() && !hadPetras && heldPetras_ > 0)
    {
        luautils::ConflictGameHint(player_);
    }

    return static_cast<int32>(heldPetras_);
}

auto ConflictEntry::ScorePetras() -> int32
{
    const auto toScore = [&]
    {
        const auto limit = instance_->GetSettings().maxPetrasPerScore;
        if (limit == 0)
        {
            return heldPetras_;
        }

        return std::min(heldPetras_, static_cast<uint32>(limit));
    }();

    if (toScore == 0)
    {
        return 0;
    }

    auto* team = GetTeam();

    score_ += toScore;
    heldPetras_ -= toScore;
    team->score += static_cast<int32>(toScore);
    instance_->ScoreUpdate(this);
    SetGateBreach(GateBreachOn::No, Silence::No);

    AddBallistaPoints(toScore * kPointsPerPetra);

    if (showsHints_)
    {
        nextHint_ = timer::now() + conflict::kScoreHintDelay;
    }

    return static_cast<int32>(toScore);
}

void ConflictEntry::SetGateBreach(const GateBreachOn on, const Silence silence)
{
    const auto had = hasGateBreach_;

    hasGateBreach_ = static_cast<bool>(on);

    if (player_ && had != static_cast<bool>(on))
    {
        player_->updatemask |= UPDATE_HP;
    }

    if (player_ && !silence && had && !on)
    {
        player_->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::GateBreachDisengaged);
    }

    if (player_ && !silence && !had && on)
    {
        player_->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(player_, player_, 0, 0, xi::MsgBasic::ActorAchievesGateBreachStatus);
    }

    gateBreachTimeline_.Clean();

    if (!on)
    {
        return;
    }

    const auto* otherTeam      = instance_->GetTeam(toOtherTeamIndex(teamIdx_));
    const auto  scoreAdvantage = GetTeam()->score - otherTeam->score;
    luautils::OnConflictGateBreach(this, &gateBreachTimeline_, luautils::ShortGateBreach{ scoreAdvantage > 0 }, luautils::HadGateBreach{ had });
}

void ConflictEntry::AddBallistaPoints(const uint32 points)
{
    ballistaPoints_ += points;
    PersistScore();
}

auto ConflictEntry::ClaimKillPoints(const uint32 victimId, const timer::time_point now) -> bool
{
    if (const auto it = lastKillPointsByVictim_.find(victimId); it != lastKillPointsByVictim_.end() && now < it->second + conflict::kKillPointsCooldown)
    {
        return false;
    }

    lastKillPointsByVictim_[victimId] = now;

    return true;
}

void ConflictEntry::PersistScore() const
{
    // Written synchronously: a pooled write can land after the round roll-up and count this round twice.
    if (!db::preparedStmt("UPDATE conflict_entries SET score = ?, points = ? WHERE instanceid = ? AND charid = ?", score_, ballistaPoints_, instance_->GetId(), charid_))
    {
        ShowErrorFmt("Failed to save the score of {} in match {}.", charid_, instance_->GetId());
    }
}

void ConflictEntry::BankRoundScore()
{
    totalScoredPetras_ += score_;
    score_ = 0;
}

void ConflictEntry::Quarry()
{
    if (player_ == nullptr)
    {
        return;
    }

    // Combat, not the entry: a GM match started with !ballista never leaves Setup.
    if (!instance_->IsCombatEnabled() || !HasActiveEntry())
    {
        return;
    }

    // TODO: Capture needed. Which line retail sends here is unknown.
    if (player_->animation == xi::Animation::Attack)
    {
        return;
    }

    const auto now = timer::now();
    if (now < nextQuarry_)
    {
        const auto remaining = std::chrono::ceil<std::chrono::seconds>(nextQuarry_ - now).count();
        player_->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(static_cast<uint32>(remaining), 0, MsgStd::WaitLonger);

        return;
    }

    player_->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Invisible);

    nextQuarry_ = now + conflict::kQuarryCooldown;

    luautils::OnConflictQuarry(player_);
}

void ConflictEntry::Sprint()
{
    if (player_ == nullptr)
    {
        return;
    }

    if (!instance_->IsCombatEnabled() || !HasActiveEntry())
    {
        return;
    }

    if (player_->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Flee) || player_->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Weight))
    {
        return;
    }

    if (heldPetras_ > 0)
    {
        player_->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::CannotPerformPetra);

        return;
    }

    const auto now = timer::now();
    if (now < nextSprint_)
    {
        const auto remaining = std::chrono::ceil<std::chrono::seconds>(nextSprint_ - now).count();
        player_->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(static_cast<uint32>(remaining), 0, MsgStd::WaitLonger);

        return;
    }

    nextSprint_ = now + conflict::kSprintCooldown;
    player_->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::Sprint, std::to_underlying(xi::StatusEffect::Sprint), kSprintPower, 0s, kSprintDuration);
}

void ConflictEntry::PenalizeEquipmentChanges(const conflict::EquipmentSnapshot& before)
{
    if (player_ == nullptr || !instance_->IsCombatEnabled())
    {
        return;
    }

    for (auto slot = std::size_t{ 0 }; slot < before.size(); ++slot)
    {
        const auto* PAfter = player_->getEquip(static_cast<SLOTTYPE>(slot));
        if (PAfter == before[slot])
        {
            continue;
        }

        if (slot == SLOT_AMMO && PAfter != nullptr)
        {
            continue;
        }

        // One penalty covers the whole request.
        player_->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::Penalty,
                                                        std::to_underlying(xi::StatusEffect::Penalty),
                                                        0,
                                                        0s,
                                                        conflict::kEquipmentPenalty);
        return;
    }
}

void ConflictEntry::Scout()
{
    if (player_ == nullptr)
    {
        return;
    }

    if (!instance_->IsCombatEnabled() || !HasActiveEntry())
    {
        return;
    }

    if (heldPetras_ < 1)
    {
        player_->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::CannotPerformNoPetra);

        return;
    }

    const auto now = timer::now();
    if (now < nextScout_)
    {
        return;
    }

    nextScout_ = now + conflict::kScoutCooldown;

    const auto* rook = ClosestRook();
    if (rook == nullptr)
    {
        player_->pushPacket<GP_SERV_COMMAND_BALLISTA::SCOUT>(nullptr, 0.0f);
        return;
    }

    player_->pushPacket<GP_SERV_COMMAND_BALLISTA::SCOUT>(rook, distance(player_->loc.p, rook->loc.p));
}

void ConflictEntry::EnableCombat(const conflict::CombatEnabled enable)
{
    if (player_ == nullptr)
    {
        return;
    }

    player_->changeAllegiance(
        [&]
        {
            if (!enable)
            {
                return xi::Allegiance::Player;
            }

            return GetTeam()->allegiance;
        }());

    showsHints_ = enable && charutils::hasKeyItem(player_, xi::KeyItem::BallistaEarring);
    nextHint_   = timer::time_point::max();

    if (enable)
    {
        // TODO: Capture needed. Retail reduces PvP damage and extends melee reach in matches.

        // TODO: Capture needed. Retail refuses a call mid-match, but no source shows those already out.
        player_->ClearTrusts();

        player_->health.tp = 0;
        player_->updatemask |= UPDATE_HP;

        SendStatusUpdate();
    }
    else
    {
        // Retail keeps the board up through the breaks and the result, frozen at the last score.
        if (instance_->GetState() >= xi::ConflictState::Active)
        {
            player_->pushPacket<GP_SERV_COMMAND_BALLISTA::SCOREBOARD>(player_);
        }
    }
}

void ConflictEntry::DropHeldPetras()
{
    heldPetras_ = 0;

    if (player_ != nullptr)
    {
        player_->SetLocalVar("[Conflict]PetraOffer", 0);
    }
}

void ConflictEntry::RestoreHealth()
{
    if (player_ == nullptr)
    {
        return;
    }

    if (player_->isDead())
    {
        reraiseTime_.reset();
        player_->m_hasRaise = 0;
        player_->m_hasArise = false;
        player_->Raise();
    }

    player_->UpdateHealth();
    player_->health.hp = player_->GetMaxHP();
    player_->health.mp = player_->GetMaxMP();
    player_->updatemask |= UPDATE_HP;
}

void ConflictEntry::EnsureNonAnon()
{
    if (player_ == nullptr || !player_->isAnon())
    {
        return;
    }

    // Anonymous hides the flag that tells other players which side someone is on.
    player_->playerConfig.AnonymityFlg = false;
    player_->pushPacket<GP_SERV_COMMAND_CONFIG>(player_);
    player_->pushPacket<CCharStatusPacket>(player_);
    player_->updatemask |= UPDATE_HP;

    charutils::SaveCharStats(player_);
    charutils::SavePlayerSettings(player_);
}

void ConflictEntry::SetupBattleCommunication()
{
    if (player_)
    {
        for (auto linkshellId = uint8{ 1 }; linkshellId <= 2; ++linkshellId)
        {
            if (auto* PItemLinkshell = player_->getLinkshell(static_cast<SLOTTYPE>(SLOT_BACK + linkshellId)))
            {
                linkshell::Unequip(player_, PItemLinkshell, linkshellId);
            }
        }

        // TODO: Send the menu config packet that locks chat during a match.
    }
}

void ConflictEntry::SetupTemporaryInventory(const SendUpdate sendUpdate)
{
    if (player_ == nullptr)
    {
        return;
    }

    // A container refuses to shrink below what it holds, and the Herald collects it all anyway.
    auto* temp = player_->getStorage(xi::Container::TempItems);
    if (temp->GetSize() - temp->GetFreeSlotsCount() > instance_->GetSettings().tempItemSize)
    {
        charutils::ClearTempItems(player_, SendUpdate::No);
    }

    temp->SetSize(instance_->GetSettings().tempItemSize);

    if (sendUpdate)
    {
        player_->pushPacket<GP_SERV_COMMAND_ITEM_MAX>(player_);
    }
}

auto ConflictEntry::ClosestRook() const -> CBaseEntity*
{
    if (player_ == nullptr)
    {
        return nullptr;
    }

    CBaseEntity* closest         = nullptr;
    auto         closestDistance = 0.0f;

    for (const auto rookId : instance_->GetActiveRooks())
    {
        auto* rook = zoneutils::GetEntity(rookId, TYPE_NPC);
        if (rook == nullptr)
        {
            continue;
        }

        const auto rookDistance = distance(player_->loc.p, rook->loc.p);
        if (closest == nullptr || rookDistance < closestDistance)
        {
            closest         = rook;
            closestDistance = rookDistance;
        }
    }

    return closest;
}

auto ConflictEntry::ClosestRookDistance() const -> Maybe<float>
{
    const auto* rook = ClosestRook();
    if (rook == nullptr)
    {
        return std::nullopt;
    }

    return distance(player_->loc.p, rook->loc.p);
}

auto ConflictEntry::HasActiveEntry() const -> bool
{
    return entryType_ == xi::ConflictEntryType::Temporary || entryType_ == xi::ConflictEntryType::Locked;
}

auto ConflictEntry::IsInActiveConflict() const -> bool
{
    return instance_->IsActive() && HasActiveEntry();
}

void ConflictEntry::PersistEntryType(const xi::ConflictEntryType newEntryType) const
{
    if (!db::preparedStmt("UPDATE conflict_entries SET type = ? WHERE instanceid = ? AND charid = ?",
                          std::to_underlying(newEntryType),
                          instance_->GetId(),
                          charid_))
    {
        throw std::runtime_error(fmt::format("Conflict: the entry type of {} in match {} could not be written", charid_, instance_->GetId()));
    }
}

void ConflictEntry::SetEntryType(const xi::ConflictEntryType newEntryType)
{
    entryType_ = newEntryType;
}

auto ConflictEntry::GetEntryType() const -> xi::ConflictEntryType
{
    return entryType_;
}

auto ConflictEntry::GetIndex() const -> Maybe<uint8>
{
    if (player_ == nullptr)
    {
        return std::nullopt;
    }

    // Only entries with a player in the zone count, matching the list the Herald's ceremony walks.
    auto index = uint8{ 0 };
    for (const auto* candidate : GetTeam()->entries)
    {
        if (candidate == this)
        {
            return index;
        }

        if (candidate->player_ != nullptr)
        {
            ++index;
        }
    }

    return std::nullopt;
}

auto ConflictEntry::GetTeam() const -> ConflictTeam*
{
    return instance_->GetTeam(teamIdx_);
}

auto ConflictEntry::GetPlayer() const -> CCharEntity*
{
    return player_;
}

auto ConflictEntry::GetCharId() const -> uint32
{
    return charid_;
}

auto ConflictEntry::GetTeamIndex() const -> uint8
{
    return teamIdx_;
}

auto ConflictEntry::GetInstance() const -> ConflictInstance*
{
    return instance_;
}

auto ConflictEntry::GetJob() const -> xi::Job
{
    return job_;
}

auto ConflictEntry::GetBallistaPoints() const -> uint32
{
    return ballistaPoints_;
}

auto ConflictEntry::GetHeldPetras() const -> uint32
{
    return heldPetras_;
}

auto ConflictEntry::GetScore() const -> uint32
{
    return score_;
}

auto ConflictEntry::GetMatchTotal() const -> uint32
{
    return totalScoredPetras_ + score_;
}

auto ConflictEntry::HasGateBreach() const -> bool
{
    return hasGateBreach_;
}
