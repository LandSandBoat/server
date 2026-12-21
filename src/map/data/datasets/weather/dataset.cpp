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

#include "data/datasets/weather/dataset.h"

#include "data/datasets/weather/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>

namespace xi::data::datasets::weather
{

namespace
{

constexpr uint32 kDaysPerYear   = 360;
constexpr uint32 kMinutesPerDay = 1440;

auto convertRange(const wire::Range& source, const std::string_view pool) -> WeatherRangeData
{
    if (source.base == 0 || source.span == 0)
    {
        throw std::runtime_error(fmt::format("{} has a base or span of 0", pool));
    }

    return { .Base = source.base, .Span = source.span };
}

auto convertWeights(const std::map<uint16, std::vector<uint8>>& table, const WeatherPoolData& pool) -> std::vector<uint8>
{
    if (table.size() != pool.Days)
    {
        throw std::runtime_error(fmt::format("{} has a weight table with {} rows and another with {}", pool.Name, pool.Days, table.size()));
    }

    std::vector<uint8> weights;
    uint32             expectedDay = 0;
    for (const auto& [day, row] : table)
    {
        if (day != expectedDay || row.size() != pool.Times)
        {
            throw std::runtime_error(fmt::format("{} needs a weight row for day {} with {} values, but has day {} with {}", pool.Name, expectedDay, pool.Times, day, row.size()));
        }

        weights.insert(weights.end(), row.begin(), row.end());
        expectedDay += kDaysPerYear / pool.Days;
    }

    return weights;
}

auto convertWeather(const xi::Weather id, const wire::Weather& source, const WeatherPoolData& pool) -> PooledWeatherData
{
    PooledWeatherData weather{
        .Id       = id,
        .Duration = convertRange(source.duration, pool.Name),
        .Fade     = convertRange(source.fade, pool.Name),
        .Weights  = convertWeights(source.weights, pool),
    };

    if (source.after)
    {
        weather.AllowedAfter = 0;
        for (const auto& previous : *source.after)
        {
            weather.AllowedAfter |= 1U << static_cast<uint32>(yaml::resolveEnum(previous));
        }
    }

    return weather;
}

auto convertPool(const std::string& name, const wire::Pool& source) -> WeatherPoolData
{
    const auto weathers = yaml::resolveKeys(std::optional{ source.weathers });
    const auto initial  = weathers.find(yaml::resolveEnum(source.initial_weather));
    if (initial == weathers.end())
    {
        throw std::runtime_error(fmt::format("{} starts with a weather it does not have", name));
    }

    if (source.rolls[0] > source.rolls[1])
    {
        throw std::runtime_error(fmt::format("{} has its last roll before its first", name));
    }

    const auto& table = initial->second.weights;
    if (table.empty() || table.begin()->second.empty())
    {
        throw std::runtime_error(fmt::format("{} has an empty weight table", name));
    }

    WeatherPoolData pool{
        .Id             = static_cast<xi::WeatherPool>(source.id),
        .Name           = name,
        .StartRoll      = source.rolls[0],
        .EndRoll        = source.rolls[1],
        .InitialWeather = initial->first,
        .Days           = static_cast<uint32>(table.size()),
        .Times          = static_cast<uint32>(table.begin()->second.size()),
    };

    if (kDaysPerYear % pool.Days != 0 || kMinutesPerDay % pool.Times != 0)
    {
        throw std::runtime_error(fmt::format("{} has {} rows of {} weights, which do not divide the year and the day evenly", name, pool.Days, pool.Times));
    }

    for (const auto& [id, weather] : weathers)
    {
        pool.Weathers.emplace_back(convertWeather(id, weather, pool));
    }

    std::ranges::sort(pool.Weathers, {}, &PooledWeatherData::Id);
    return pool;
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records                    records;
    std::unordered_set<uint16> ids;

    for (const auto& [name, source] : document.weather)
    {
        yaml::verifyNamedMapEntry<xi::WeatherPool>(name, source.id);

        if (source.id == 0)
        {
            throw std::runtime_error(fmt::format("{} uses id 0, which means no pool", name));
        }

        if (!ids.insert(source.id).second)
        {
            throw std::runtime_error(fmt::format("two weather pools use id {}", source.id));
        }

        records.emplace_back(convertPool(name, source));
    }

    std::ranges::sort(records, {}, &WeatherPoolData::Id);
    return records;
}

} // namespace xi::data::datasets::weather
