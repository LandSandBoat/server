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

#pragma once

#include "data/enums/zone_overlay.h"
#include "zone/zone.h"
#include <common/macros.h>

#include <map>

struct InstanceRecord;

// An instance: a live zone for the players on its list, with a time limit.
class CInstance final : public CZone
{
public:
    CInstance(Scheduler& scheduler, MapConfig config, ZoneRoot& root, const InstanceRecord& record);
    ~CInstance() override;

    DISALLOW_COPY_AND_MOVE(CInstance);

    // Overrides of CZone
    auto instance() -> CInstance* override;
    auto admits(const CCharEntity* PChar) const -> bool override; // on the list
    auto isOver() const -> bool override;                         // failed or completed, and everyone has left
    void IncreaseZoneCounter(CCharEntity* PChar) override;
    auto ZoneServer(timer::time_point tick) -> Task<void> override;

    // Entry in instances.yaml
    auto instanceName() const -> const std::string&; // getName() is the name of the zone
    auto scriptPath() const -> const std::string&;
    auto entranceZone() const -> xi::ZoneId;
    auto GetEntryLoc() const -> position_t;
    auto overlay() const -> xi::ZoneOverlay;

    // Players
    void RegisterChar(CCharEntity*);                           // Also takes them off the list of any other instance
    auto isWaitingFor(const CCharEntity* PChar) const -> bool; // Registered, but never entered

    // Progress
    auto GetProgress() const -> uint32; // Tracks the progress through the current stage
    void SetProgress(uint32 progress);
    auto GetStage() const -> uint32; // Tracks the progress through the instance (eg. floor #)
    void SetStage(uint32 stage);

    // Time
    auto GetTimeLimit() const -> timer::duration;
    void SetTimeLimit(timer::duration time);
    auto GetLastTimeUpdate() const -> timer::duration; // When a "Time Remaining:" message was last displayed
    void SetLastTimeUpdate(timer::duration time);
    auto GetWipeTime() const -> timer::duration; // Time from the start until everyone was dead or gone, 0 while someone is alive
    void SetWipeTime(timer::duration time);

    // Outcome
    void Fail();                    // Fails the instance (onInstanceFailure)
    auto Failed() const -> bool;    // Checks if instance is failed
    void Complete();                // Completes the instance (onInstanceComplete)
    auto Completed() const -> bool; // Checks if instance is completed

private:
    struct RegisteredChar
    {
        uint64 Serial{}; // changes when they zone or log back in
        bool   HasEntered{};
        bool   HasRunOnEnter{}; // the script's onEnter runs a moment after they arrive
    };

    enum class Status : uint8
    {
        Running,
        Failed,
        Completed,
    };

    void onEnter(CCharEntity* PChar) override; // onInstanceZoneIn of the zone's script

    void ClearEntities(); // Interrupts everyone and every mob

    const InstanceRecord&            record_; // owned by instanceutils, which keeps it for the life of the process
    timer::duration                  m_timeLimit{ timer::duration::zero() };
    timer::time_point                m_startTime;
    timer::duration                  m_lastTimeUpdate{ timer::duration::zero() };
    timer::time_point                m_lastTimeCheck;
    timer::duration                  m_wipeTime{ timer::duration::zero() };
    uint32                           m_progress{ 0 };
    uint32                           m_stage{ 0 };
    Status                           status_{ Status::Running };
    std::map<uint32, RegisteredChar> registeredChars_;
};
