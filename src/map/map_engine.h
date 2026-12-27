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

#include <common/application.h>
#include <common/ipp.h>
#include <common/macros.h>
#include <common/timer.h>

#include "map_config.h"
#include "zone/zone.h"

//
// Forward Declarations
//

class IPP;
class IPCClient;
class MapNetworking;
class MapStatistics;
class CZone;

//
// Exposed globals
//

extern std::map<xi::ZoneId, CZone*> g_PZoneList; // Global array of pointers for zones

class MapEngine final : public Engine
{
public:
    MapEngine(Application& application, MapConfig& config);
    ~MapEngine() override;

    DISALLOW_COPY_AND_MOVE(MapEngine);

    //
    // Tasks
    //

    auto init() -> Task<void>;
    auto watchdogUpdater() -> Task<void>;
    auto watchdogWatcher() -> Task<void>;

    //
    // Maintenance
    //

    // TODO: Turn these into real coroutines
    void sessionCleanup() const;
    void garbageCollect() const;

    auto persistSweep() -> Task<void>;

    //
    // Commands callbacks
    //

    void onStats(std::vector<std::string>& inputs) const;
    void onBacktrace(std::vector<std::string>& inputs) const;
    void onReloadRecipes(std::vector<std::string>& inputs) const;
    void onGM(const std::vector<std::string>& inputs) const;

    //
    // Accessors
    //

    auto networking() const -> MapNetworking&;
    auto statistics() const -> MapStatistics&;
    auto scheduler() -> Scheduler&;
    auto zones() const -> std::map<xi::ZoneId, CZone*>&; // g_PZoneList
    auto config() const -> MapConfig&;
    // TODO: gameState()

private:
    Application& application_;
    Scheduler&   scheduler_;

    Maybe<Scheduler::Token> mapCleanupToken_;
    Maybe<Scheduler::Token> mapGarbageCollectToken_;
    Maybe<Scheduler::Token> timeServerToken_;
    Maybe<Scheduler::Token> transportToken_;
    Maybe<Scheduler::Token> persistVolatileServerVarsToken_;
    Maybe<Scheduler::Token> pumpIPCToken_;
    Maybe<Scheduler::Token> flushStatisticsToken_;
    Maybe<Scheduler::Token> persistSweepToken_;

    std::unique_ptr<MapStatistics> mapStatistics_;
    std::unique_ptr<MapNetworking> networking_;
    std::unique_ptr<IPCClient>     ipcClient_;
    std::atomic<timer::time_point> watchdogLastUpdate_;
    MapConfig&                     config_;
};
