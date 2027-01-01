/*
===========================================================================

  Copyright (c) 2026 LandSandBoat Dev Teams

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

#include "zone/instance.h"

#include "common/timer.h"

#include "ai/ai_container.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/pet_entity.h"
#include "entities/trust_entity.h"
#include "lua/lua_instance.h"
#include "lua/luautils.h"
#include "map_session.h"
#include "status_effect_container.h"
#include "utils/charutils.h"
#include "utils/instanceutils.h"
#include "utils/zoneutils.h"
#include "zone/entities.h"

#include <algorithm>
#include <utility>

namespace
{

auto nextRunId() -> RunId
{
    static uint32 lastRunId = 0;

    return static_cast<RunId>(++lastRunId);
}

} // namespace

CInstance::CInstance(Scheduler& scheduler, MapConfig config, ZoneRoot& root, const InstanceRecord& record)
: CZone(scheduler, config, root, nextRunId())
, record_(record)
, entryLoc_(record.Data.Start)
, exit_(record.Data.Exit)
, m_timeLimit(std::chrono::minutes(record.Data.TimeLimit))
, m_startTime(timer::now())
{
    TracyZoneScoped;

    if (const auto& track = record.Data.Music)
    {
        music() = { .Day = *track, .Night = *track, .BattleSolo = *track, .BattleParty = *track };
    }
}

CInstance::~CInstance()
{
    TracyZoneScoped;

    CLuaInstance::resetData(this);
}

auto CInstance::instance() -> CInstance*
{
    return this;
}

void CInstance::IncreaseZoneCounter(CCharEntity* PChar)
{
    CZone::IncreaseZoneCounter(PChar);

    if (PChar->loc.zone != this)
    {
        return;
    }

    updateCharLevelRestriction(PChar);

    auto&       registered   = registeredChars_[PChar->id];
    const auto& pos          = PChar->loc.p;
    const bool  isFirstEntry = !std::exchange(registered.HasEntered, true);
    const bool  isLeftBehind = leftBehind_.erase(PChar->id) > 0;
    if (isFirstEntry || isLeftBehind || (pos.x == 0 && pos.y == 0 && pos.z == 0))
    {
        PChar->loc.p = GetEntryLoc();
        onEntityMoved(PChar);
    }

    if (isFirstEntry && !record_.Data.KeepsBuffs)
    {
        charutils::RemoveBuffs(PChar);
    }

    if (!registered.HasRunOnEnter)
    {
        const auto runOnEnter = [this](CBaseEntity* PEntity)
        {
            registeredChars_[PEntity->id].HasRunOnEnter = true;
            luautils::AfterInstanceRegister(PEntity);
        };

        PChar->PAI->QueueAction(queueAction_t(400ms, false, runOnEnter));
    }
}

void CInstance::DecreaseZoneCounter(CCharEntity* PChar)
{
    // Not for a logout, as those players can come back.
    const bool isZoning = PChar->PSession && PChar->PSession->shuttingDown == 2;
    if (isZoning && PChar->loc.destination != GetID())
    {
        luautils::RunInstanceHook(this, "onLeave", PChar);
    }

    CZone::DecreaseZoneCounter(PChar);
}

void CInstance::onEnter(CCharEntity* PChar)
{
    luautils::OnInstanceZoneIn(PChar, this);
}

auto CInstance::ZoneServer(const timer::time_point tick) -> Task<void>
{
    co_await CZone::ZoneServer(tick);

    // The tick can be older than the instance when the server is behind.
    const auto elapsed = static_cast<uint32>(timer::count_seconds(std::max(timer::duration(0s), tick - m_startTime)));

    // The entrance event can take 35 seconds, so the first check waits for the players.
    if (ticks_ == 0)
    {
        if (elapsed == 0 || (elapsed < 40 && GetZoneEntities()->CharListEmpty()))
        {
            co_return;
        }

        ticks_ = elapsed - 1;
    }

    // Catches up when the server is behind, so that no second is skipped.
    while (ticks_ < elapsed && !Failed())
    {
        luautils::OnInstanceTimeUpdate(this, ++ticks_);
    }
}

auto CInstance::record() const -> const InstanceRecord&
{
    return record_;
}

auto CInstance::scriptPath() const -> const std::string&
{
    return record_.ScriptPath;
}

auto CInstance::entranceZone() const -> xi::ZoneId
{
    return record_.Data.Entrance;
}

auto CInstance::exit() const -> const Maybe<xi::data::InstanceExitData>&
{
    return exit_;
}

void CInstance::SetExit(const position_t& at)
{
    if (exit_)
    {
        exit_->At = at;
    }
}

auto CInstance::GetProgress() const -> uint32
{
    return m_progress;
}

auto CInstance::GetStage() const -> uint32
{
    return m_stage;
}

void CInstance::RegisterChar(CCharEntity* PChar)
{
    zoneutils::ForEachZone(
        [&](CZone* PZone)
        {
            auto* PInstance = PZone->instance();
            if (PInstance && PInstance != this)
            {
                PInstance->registeredChars_.erase(PChar->id);
            }
        });

    registeredChars_[PChar->id].Serial = PChar->serial();
}

auto CInstance::isWaitingFor(const CCharEntity* PChar) const -> bool
{
    const auto it = registeredChars_.find(PChar->id);

    return !isClosed_ && it != registeredChars_.end() && !it->second.HasEntered && it->second.Serial == PChar->serial();
}

auto CInstance::instanceName() const -> const std::string&
{
    return record_.Data.Name;
}

auto CInstance::GetEntryLoc() const -> position_t
{
    return entryLoc_;
}

void CInstance::SetEntryLoc(const position_t& at)
{
    entryLoc_ = at;

    // Whoever logs back in would arrive where they left, away from the others.
    for (const auto& [charId, registered] : registeredChars_)
    {
        if (registered.HasEntered && !GetCharByID(charId))
        {
            leftBehind_.insert(charId);
        }
    }
}

auto CInstance::GetTimeLimit() const -> timer::duration
{
    return m_timeLimit;
}

void CInstance::SetTimeLimit(timer::duration time)
{
    m_timeLimit = time;
}

auto CInstance::GetLastTimeUpdate() const -> timer::duration
{
    return m_lastTimeUpdate;
}

auto CInstance::GetWipeTime() const -> timer::duration
{
    return m_wipeTime;
}

void CInstance::SetLastTimeUpdate(timer::duration lastTime)
{
    m_lastTimeUpdate = lastTime;
}

void CInstance::SetProgress(uint32 progress)
{
    m_progress = progress;
    luautils::OnInstanceProgressUpdate(this);
}

void CInstance::SetStage(uint32 stage)
{
    m_stage = stage;
}

void CInstance::SetWipeTime(timer::duration time)
{
    m_wipeTime = time;
}

auto CInstance::admits(const CCharEntity* PChar) const -> bool
{
    return !isClosed_ && registeredChars_.contains(PChar->id);
}

void CInstance::ClearEntities()
{
    auto clearStates = [](CBattleEntity* entity)
    {
        if (entity->isAlive())
        {
            entity->PAI->ClearStateStack();
        }
    };

    ForEachChar(clearStates);
    ForEachMob(clearStates);
    ForEachPet(clearStates);
    ForEachTrust(clearStates);
}

void CInstance::Fail()
{
    // Scripts of the old kind send players out with this, also after a win.
    const bool isWonOldRun = Completed() && !instanceutils::IsClassScript(scriptPath());
    if (status_ != Status::Running && !isWonOldRun)
    {
        return;
    }

    status_ = Status::Failed;

    ClearEntities();

    luautils::OnInstanceFailure(this);
}

auto CInstance::Failed() const -> bool
{
    return status_ == Status::Failed;
}

void CInstance::Complete()
{
    if (status_ != Status::Running)
    {
        return;
    }

    status_ = Status::Completed;

    ClearEntities();

    luautils::OnInstanceComplete(this);
}

auto CInstance::Completed() const -> bool
{
    return status_ == Status::Completed;
}

void CInstance::Close()
{
    isClosed_ = true;
}

// A run that was won also ends when the last player inside disconnects.
// Capture needed.
auto CInstance::isOver() const -> bool
{
    return status_ != Status::Running && GetZoneEntities()->CharListEmpty();
}

// Certain instances with multiple sub-maps use alternative entity lists replacing the base list
// The client needs it to know which DATs to load.
auto CInstance::overlay() const -> xi::ZoneOverlay
{
    return record_.Data.Overlay;
}
