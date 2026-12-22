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
#include "data/enums/weather.h"
#include "data/enums/weather_pool.h"

#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace xi::data
{

// A length of time from Base to Base + Span - 1.
struct WeatherRangeData
{
    uint16 Base{};
    uint16 Span{};
};

struct PooledWeatherData
{
    xi::Weather        Id{};
    WeatherRangeData   Duration{};
    WeatherRangeData   Fade{};
    uint32             AllowedAfter{ std::numeric_limits<uint32>::max() }; // one bit for each weather it can come after
    std::vector<uint8> Weights{};                                          // Days rows of Times values each

    auto canFollow(const xi::Weather previous) const -> bool
    {
        return ((AllowedAfter >> static_cast<uint32>(previous)) & 1) != 0;
    }
};

struct WeatherPoolData
{
    xi::WeatherPool                Id{};
    std::string                    Name{};
    uint32                         StartRoll{};
    uint32                         EndRoll{};
    xi::Weather                    InitialWeather{};
    uint32                         Days{};     // rows in a weight table, spread evenly over the year
    uint32                         Times{};    // values in a row, spread evenly over the day
    std::vector<PooledWeatherData> Weathers{}; // ordered by weather
};

using WeatherPools = std::vector<WeatherPoolData>; // ordered by id

} // namespace xi::data

namespace xi::data::datasets::weather::wire
{

struct Document;

}

namespace xi::data::datasets::weather
{

struct Dataset
{
    using Records      = WeatherPools;
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "weather" };
    static constexpr std::string_view kTitle{ "Weather" };
    static constexpr std::string_view kDescription{ "The weather each group of zones can have, and how likely it is by season and time of day." };

    static auto decode(std::string_view text) -> Records;
};

} // namespace xi::data::datasets::weather
