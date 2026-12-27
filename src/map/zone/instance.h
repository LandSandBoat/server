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

// A live zone of its own for the players on its list, with a time limit.
class CInstance final : public CZone
{
public:
    CInstance(Scheduler& scheduler, MapConfig config, ZoneRoot& root, const InstanceRecord& record);
    ~CInstance() override;

    DISALLOW_COPY_AND_MOVE(CInstance);

    auto instance() -> CInstance* override;
    auto admits(const CCharEntity* PChar) const -> bool override; // on the list
    auto isOver() const -> bool override;                         // failed or completed, and everyone has left

    void IncreaseZoneCounter(CCharEntity* PChar) override;
    auto ZoneServer(timer::time_point tick) -> Task<void> override;

    void RegisterChar(CCharEntity*);                           // Also takes them off the list of any other instance
    auto isWaitingFor(const CCharEntity* PChar) const -> bool; // Registered, but never entered

    auto scriptPath() const -> const std::string&;
    auto entranceZone() const -> xi::ZoneId;

    auto instanceName() const -> const std::string&; // getName() is the name of the zone
    auto GetEntryLoc() -> position_t;                // Get entry location
    auto GetTimeLimit() -> timer::duration;          // Get instance time limit
    auto GetLastTimeUpdate() -> timer::duration;     // Get last time a "Time Remaining:" message was displayed
    auto GetProgress() const -> uint32;              // Tracks the progress through the current stage
    auto GetStage() const -> uint32;                 // Tracks the progress through the instance (eg. floor #)
    auto GetWipeTime() -> timer::duration;           // When everyone in it was dead or gone (elapsed since start), 0 when someone is alive

    void SetLastTimeUpdate(timer::duration time); // Set last time a "Time Remaining:" message was displayed
    void SetTimeLimit(timer::duration time);      // Set instance time limit
    void SetProgress(uint32 progress);            // Set progress through current stage
    void SetStage(uint32 stage);                  // Set current stage (eg. floor #)
    void SetWipeTime(timer::duration time);       // Set elapsed time when a wipe is detected

    void Fail();                    // Fails the instance (onInstanceFailure)
    auto Failed() const -> bool;    // Checks if instance is failed
    void Complete();                // Completes the instance (onInstanceComplete)
    auto Completed() const -> bool; // Checks if instance is completed

    auto overlay() const -> xi::ZoneOverlay;

private:
    enum class Status : uint8
    {
        Running,
        Failed,
        Completed,
    };

    void onEnter(CCharEntity* PChar) override; // onInstanceZoneIn of the zone's script

    void ClearEntities(); // Interrupts everyone and every mob

    const InstanceRecord&  record_; // owned by instanceutils, which keeps it for the life of the process
    timer::duration        m_timeLimit{ timer::duration::zero() };
    timer::time_point      m_startTime;
    timer::duration        m_lastTimeUpdate{ timer::duration::zero() };
    timer::time_point      m_lastTimeCheck;
    timer::duration        m_wipeTime{ timer::duration::zero() };
    uint32                 m_progress{ 0 };
    uint32                 m_stage{ 0 };
    Status                 status_{ Status::Running };
    std::map<uint32, bool> hasEntered_; // by the id of each registered character
};
