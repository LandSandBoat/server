/*
===========================================================================

  Copyright (c) 2025 LandSandBoat Dev Teams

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
#include "common/settings.h"
#include "lua_client_entity_pair.h"

#include "data/enums/nation.h"
#include "data/enums/region.h"
#include "data/enums/zone.h"

#include <sol/forward.hpp>

enum class TickType : uint8_t;
class InMemorySink;
class MapEngine;
class CLuaBaseEntity;

enum class ClientScope : uint8_t
{
    Suite,   // Created during setup() - persists for duration of suite
    TestCase // Created during before_each() or test - cleaned up after each test case
};

struct ClientInfo
{
    std::unique_ptr<CLuaClientEntityPair> client;
    ClientScope                           scope{ ClientScope::TestCase };
};

class CLuaSimulation
{
public:
    CLuaSimulation(MapEngine* _mapServer, const std::shared_ptr<InMemorySink>& _sink);

    ~CLuaSimulation() = default;

    CLuaSimulation(const CLuaSimulation&)                    = delete;
    auto operator=(const CLuaSimulation&) -> CLuaSimulation& = delete;
    CLuaSimulation(CLuaSimulation&&) noexcept                = default;
    auto operator=(CLuaSimulation&&) -> CLuaSimulation&      = default;

    void cleanClients(Maybe<ClientScope> scope = std::nullopt);
    void tick(Maybe<TickType> boundary = std::nullopt) const;
    void processClientUpdates() const;
    void tickEntity(CLuaBaseEntity& entity) const;
    void skipTime(uint32 seconds) const;
    auto getSteadyTime() const -> double;
    auto getLogs() const -> sol::table;
    void setVanaTime(uint8 vanaHour, uint8 vanaMinute) const;
    void setVanaDay(uint8 day) const;
    void skipToNextVanaDay() const;
    void skipVanaDays(uint32 days) const;
    void setRegionOwner(xi::Region region, xi::Nation nation) const;
    void disembarkAll(xi::ZoneId zoneId, const std::string& transport) const;
    void transportDepart(xi::ZoneId zoneId, uint16 boundary, xi::ZoneId prevZoneId, const std::string& transport) const;
    void setSeed(uint64 seed) const;
    auto getSetting(const std::string& key) const -> sol::object;
    void setSetting(const std::string& key, const sol::object& value);
    void restoreSettings();
    void seed() const;
    void resetWeather() const;
    void setSetupContext(bool inSetup);
    auto spawnPlayer(sol::optional<sol::table> params) -> CLuaClientEntityPair*;
    auto getSpawnSlot(xi::ZoneId zoneId, uint32 slotId) const -> sol::table;
    void setSlotChance(CLuaBaseEntity& entity, uint8 chance) const;

    static void Register();

private:
    std::vector<ClientInfo>       clients_;
    settings::SettingsMap         settingOverrides_;
    bool                          inSetupContext_{ false };
    MapEngine*                    engine_{ nullptr };
    std::shared_ptr<InMemorySink> sink_{ nullptr };
};
