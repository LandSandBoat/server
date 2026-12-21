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

#include "common/cbasetypes.h"
#include "common/earth_time.h"
#include "data/datasets/weather/dataset.h"
#include "data/enums/weather.h"

#include <chrono>
#include <vector>

namespace xi::weather
{

class WeatherStream;

// Weather repeats every 2160 Vana'diel days.
inline constexpr uint32 kCycleMinutes = 2160 * 1440;

struct WeatherChange
{
    uint32      startMinute{}; // counted from the start of the cycle
    xi::Weather weather{};
    uint16      fade{}; // how long the client takes to change to it

    auto operator==(const WeatherChange&) const -> bool = default;
};

// How likely each weather in the pool is at this minute.
auto weightsAt(const xi::data::WeatherPoolData& pool, uint32 minute) -> std::vector<uint64>;

// Uses a random number to pick the weather for this minute.
auto pickWeather(const xi::data::WeatherPoolData& pool, uint32 minute, xi::Weather previous, uint32 number) -> const xi::data::PooledWeatherData&;

// Every roll of one cycle, starting at the pool's StartRoll.
auto rollCycle(const xi::data::WeatherPoolData& pool, WeatherStream& stream) -> std::vector<WeatherChange>;

// The weather changes players see over one cycle.
class WeatherSchedule
{
public:
    explicit WeatherSchedule(const std::vector<WeatherChange>& rolls);

    auto at(uint32 minute) const -> const WeatherChange&;

    // The change before that one. For the first change of a cycle, it is the last one of the cycle before.
    auto before(uint32 minute) const -> const WeatherChange&;

    // Time left until the weather changes or a new cycle starts.
    auto untilNext(earth_time::time_point time) const -> std::chrono::milliseconds;

private:
    std::vector<WeatherChange> changes_;
};

// How many minutes into the cycle this time is.
auto cycleMinute(earth_time::time_point time) -> uint32;

} // namespace xi::weather
