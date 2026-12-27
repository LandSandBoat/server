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

#include <algorithm>
#include <utility>

#include "zone/instance.h"

#include "ai/ai_container.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/pet_entity.h"
#include "entities/trust_entity.h"
#include "lua/luautils.h"
#include "status_effect_container.h"
#include "utils/instanceutils.h"
#include "utils/zoneutils.h"
#include "zone/entities.h"

#include "common/timer.h"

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
, m_timeLimit(std::chrono::minutes(record.Data.TimeLimit))
, m_startTime(timer::now())
, m_lastTimeCheck(m_startTime)
{
    TracyZoneScoped;

    const auto& own = record.Data.Music;

    music() = {
        .Day         = own.Day.value_or(music().Day),
        .Night       = own.Night.value_or(music().Night),
        .BattleSolo  = own.BattleSolo.value_or(music().BattleSolo),
        .BattleParty = own.BattleParty.value_or(music().BattleParty),
    };
}

CInstance::~CInstance()
{
    TracyZoneScoped;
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

    if (getLevelRestriction() > 0)
    {
        PChar->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::LevelRestriction, static_cast<uint16>(xi::StatusEffect::LevelRestriction), getLevelRestriction(), 0s, 0s);
    }

    // The entrance sends everyone to 0, 0, 0, also when they come back.
    const auto& pos          = PChar->loc.p;
    const bool  isFirstEntry = !std::exchange(hasEntered_[PChar->id], true);
    if (isFirstEntry || (pos.x == 0 && pos.y == 0 && pos.z == 0))
    {
        PChar->loc.p = GetEntryLoc();
        onEntityMoved(PChar);
    }

    if (isFirstEntry)
    {
        PChar->PAI->QueueAction(queueAction_t(400ms, false, luautils::AfterInstanceRegister));
    }
}

void CInstance::onEnter(CCharEntity* PChar)
{
    luautils::OnInstanceZoneIn(PChar, this);
}

auto CInstance::ZoneServer(const timer::time_point tick) -> Task<void>
{
    co_await CZone::ZoneServer(tick);

    // The entrance event can take 35 seconds, so the first check waits for the players.
    const auto checkFrequency = [&]
    {
        if (GetZoneEntities()->CharListEmpty() && m_startTime == m_lastTimeCheck)
        {
            return 40s;
        }

        return 1s;
    }();

    if (m_lastTimeCheck + checkFrequency <= tick && !Failed())
    {
        // never negative, though the tick can be older than the instance when the server is behind
        const auto elapsed = static_cast<uint32>(timer::count_seconds(std::max(timer::duration(0s), tick - m_startTime)));

        luautils::OnInstanceTimeUpdate(this, elapsed);
        m_lastTimeCheck = tick;
    }
}

auto CInstance::scriptPath() const -> const std::string&
{
    return record_.ScriptPath;
}

auto CInstance::entranceZone() const -> xi::ZoneId
{
    return record_.Data.Entrance;
}

auto CInstance::GetProgress() const -> uint32
{
    return m_progress;
}

auto CInstance::GetStage() const -> uint32
{
    return m_stage;
}

/************************************************************************
 *                                                                       *
 *  Registers a char to the char list                                    *
 *                                                                       *
 ************************************************************************/

void CInstance::RegisterChar(CCharEntity* PChar)
{
    zoneutils::ForEachZone(
        [&](CZone* PZone)
        {
            auto* PInstance = PZone->instance();
            if (PInstance && PInstance != this)
            {
                PInstance->hasEntered_.erase(PChar->id);
            }
        });

    hasEntered_.try_emplace(PChar->id, false);
}

auto CInstance::isWaitingFor(const CCharEntity* PChar) const -> bool
{
    const auto it = hasEntered_.find(PChar->id);

    return it != hasEntered_.end() && !it->second;
}

auto CInstance::instanceName() const -> const std::string&
{
    return record_.Data.Name;
}

auto CInstance::GetEntryLoc() -> position_t
{
    return record_.Data.Start;
}

auto CInstance::GetTimeLimit() -> timer::duration
{
    return m_timeLimit;
}

void CInstance::SetTimeLimit(timer::duration time)
{
    m_timeLimit = time;
}

auto CInstance::GetLastTimeUpdate() -> timer::duration
{
    return m_lastTimeUpdate;
}

auto CInstance::GetWipeTime() -> timer::duration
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
    return hasEntered_.contains(PChar->id);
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
    status_ = Status::Completed;

    ClearEntities();

    luautils::OnInstanceComplete(this);
}

auto CInstance::Completed() const -> bool
{
    return status_ == Status::Completed;
}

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
