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

#include "schedule.h"

#include "stream.h"

#include <algorithm>
#include <iterator>
#include <numeric>
#include <ratio>

namespace xi::weather
{

namespace
{

constexpr uint32 kMinutesPerDay = 1440;
constexpr uint32 kDaysPerYear   = 360;

// A Vana'diel minute is 2.4 Earth seconds. Retail stores that as a float, which is slightly longer.
using Minutes = std::chrono::duration<int64, std::ratio<5033165, 2097152>>;

} // namespace

auto weightsAt(const xi::data::WeatherPoolData& pool, const uint32 minute) -> std::vector<uint64>
{
    struct Between
    {
        uint32 left{};
        uint32 right{};
        uint64 leftShare{};
        uint64 rightShare{};
    };

    // Finds the table entries on either side of a position, and how much each one counts.
    const auto findBetween = [](const uint32 position, const uint32 length, const uint32 entries) -> Between
    {
        const auto spacing = length / entries;
        const auto left    = position / spacing;
        return {
            .left       = left,
            .right      = (left + 1) % entries,
            .leftShare  = spacing - position % spacing,
            .rightShare = position % spacing,
        };
    };

    // Step 1. Find the table rows on either side of today.
    const auto row = findBetween(minute / kMinutesPerDay % kDaysPerYear, kDaysPerYear, pool.Days);

    // Step 2. Find the columns on either side of the time of day.
    const auto column = findBetween(minute % kMinutesPerDay, kMinutesPerDay, pool.Times);

    // Step 3. Blend the four values around this minute, for each weather.
    std::vector<uint64> weights;
    weights.reserve(pool.Weathers.size());
    for (const auto& entry : pool.Weathers)
    {
        const auto blendRow = [&](const uint32 index)
        {
            const auto* values = &entry.Weights[index * pool.Times];
            return values[column.left] * column.leftShare + values[column.right] * column.rightShare;
        };

        weights.emplace_back(blendRow(row.left) * row.leftShare + blendRow(row.right) * row.rightShare);
    }

    return weights;
}

auto pickWeather(const xi::data::WeatherPoolData& pool, const uint32 minute, const xi::Weather previous, const uint32 number) -> const xi::data::PooledWeatherData&
{
    // Step 1. Get the odds of each weather at this minute.
    auto weights = weightsAt(pool, minute);

    // Step 2. Exclude weather with odds below 10/256.
    const auto total = std::accumulate(weights.begin(), weights.end(), uint64{});
    for (auto& weight : weights)
    {
        if (weight * 256 < total * 10)
        {
            weight = 0;
        }
    }

    // Step 3. Exclude weather that can't follow the previous one.
    // This has to come after step 2, or the smaller total would let unlikely weather through.
    for (std::size_t i = 0; i < weights.size(); ++i)
    {
        if (!pool.Weathers[i].canFollow(previous))
        {
            weights[i] = 0;
        }
    }

    // Step 4. Turn the random number into a share of the odds left, out of 100000.
    const auto   remaining = std::accumulate(weights.begin(), weights.end(), uint64{});
    const uint64 share     = number % 100000;

    // Step 5. Add up the odds, in weather order, until they pass that share.
    uint64 reached = 0;
    for (std::size_t i = 0; i < weights.size(); ++i)
    {
        reached += weights[i];
        if (share * remaining < reached * 100000)
        {
            return pool.Weathers[i];
        }
    }

    // Step 6. If no weather is left, use the last one in the pool.
    return pool.Weathers.back();
}

auto rollCycle(const xi::data::WeatherPoolData& pool, WeatherStream& stream) -> std::vector<WeatherChange>
{
    std::vector<WeatherChange> rolls;

    const auto* current = &*std::ranges::find(pool.Weathers, pool.InitialWeather, &xi::data::PooledWeatherData::Id);
    uint32      minute  = 0;
    for (auto index = pool.StartRoll; minute < kCycleMinutes; ++index)
    {
        // Step 1. Take this roll's three random numbers.
        const auto roll = stream.roll(index);

        // Step 2. Pick the weather. The first one of the cycle is fixed.
        if (minute > 0)
        {
            current = &pickWeather(pool, minute, current->Id, roll.weather);
        }

        rolls.push_back({
            .startMinute = minute,
            .weather     = current->Id,
            .fade        = static_cast<uint16>(current->Fade.Base + roll.fade % current->Fade.Span),
        });

        // Step 3. Move to the minute it ends.
        minute += current->Duration.Base + roll.duration % current->Duration.Span;
    }

    return rolls;
}

WeatherSchedule::WeatherSchedule(const std::vector<WeatherChange>& rolls)
{
    // Step 1. Skip rolls that repeat the weather before them.
    std::ranges::unique_copy(rolls, std::back_inserter(changes_), {}, &WeatherChange::weather);

    // Step 2. Drop the last change. Retail never shows it. The one before it stays until the next cycle.
    if (changes_.size() > 1)
    {
        changes_.pop_back();
    }

    changes_.shrink_to_fit();
}

auto WeatherSchedule::at(const uint32 minute) const -> const WeatherChange&
{
    return *std::prev(std::ranges::upper_bound(changes_, minute, {}, &WeatherChange::startMinute));
}

auto WeatherSchedule::before(const uint32 minute) const -> const WeatherChange&
{
    const auto start = at(minute).startMinute;
    if (start == 0)
    {
        return changes_.back();
    }

    return at(start - 1);
}

auto WeatherSchedule::untilNext(const earth_time::time_point time) const -> std::chrono::milliseconds
{
    // Step 1. Find the minute of the next change. If none is left, use the end of the cycle.
    const auto minute     = cycleMinute(time);
    const auto nextMinute = [&]
    {
        const auto next = std::ranges::upper_bound(changes_, minute, {}, &WeatherChange::startMinute);
        if (next == changes_.end())
        {
            return kCycleMinutes;
        }

        return next->startMinute;
    }();

    // Step 2. Turn that minute into Earth time. Round up, so the change has started by then.
    const auto elapsed = std::chrono::floor<std::chrono::milliseconds>(time - earth_time::vanadiel_epoch);
    const auto start   = std::chrono::floor<Minutes>(elapsed) + Minutes(nextMinute - minute);
    return std::chrono::ceil<std::chrono::milliseconds>(start) - elapsed;
}

auto cycleMinute(const earth_time::time_point time) -> uint32
{
    const auto elapsed = std::chrono::floor<std::chrono::milliseconds>(time - earth_time::vanadiel_epoch);
    const auto minute  = std::chrono::floor<Minutes>(elapsed).count() % kCycleMinutes;
    return static_cast<uint32>((minute + kCycleMinutes) % kCycleMinutes);
}

} // namespace xi::weather
