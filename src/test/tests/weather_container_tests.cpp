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

#include "data/enums/weather.h"
#include "data/enums/weather_pool.h"
#include "map/data/datasets/weather/dataset.h"
#include "map/data/yaml/merge.h"
#include "map/weather/container.h"
#include "map/weather/schedule.h"
#include "map/weather/stream.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <vector>

using namespace std::chrono_literals;
using xi::weather::kCycleMinutes;
using xi::weather::WeatherChange;
using xi::weather::WeatherSchedule;
using xi::weather::WeatherStream;

namespace
{

auto find(const xi::WeatherPool id) -> const xi::data::WeatherPoolData&
{
    static const auto pools = xi::data::datasets::weather::Dataset::decode(xi::data::loadMergedYaml("data/weather.yaml", {}));

    const auto it = std::ranges::find(pools, id, &xi::data::WeatherPoolData::Id);
    REQUIRE(it != pools.end());
    return *it;
}

auto scheduleOf(const xi::WeatherPool id) -> WeatherSchedule
{
    WeatherStream stream;
    return WeatherSchedule(xi::weather::rollCycle(find(id), stream));
}

constexpr WeatherChange kClouds{ 0, xi::Weather::Clouds, 10 };
constexpr WeatherChange kRain{ 100, xi::Weather::Rain, 20 };
constexpr WeatherChange kFog{ 250, xi::Weather::Fog, 15 };
constexpr WeatherChange kHidden{ 400, xi::Weather::Snow, 12 }; // the last change of a cycle is never shown

} // namespace

TEST_CASE("Weather random numbers match retail", "[weather]")
{
    WeatherStream stream;

    const auto first = stream.roll(0);
    CHECK(first.weather == 2867219139U);
    CHECK(first.duration == 1585203162U);
    CHECK(first.fade == 3113124129U);

    const auto second = stream.roll(1);
    CHECK(second.weather == 2953900839U);
    CHECK(second.duration == 2463794868U);

    const auto later = stream.roll(2093);
    CHECK(later.weather == 3590887837U);
    CHECK(later.duration == 1341669867U);
    CHECK(later.fade == 2589196798U);
}

TEST_CASE("Weather roll 2093 of Ronfaure is fog", "[weather]")
{
    const auto& ronfaure = find(xi::WeatherPool::Base01);

    // none, sunshine, clouds, fog
    CHECK(xi::weather::weightsAt(ronfaure, 442246) == std::vector<uint64>{ 50602, 11564, 99824, 135218 });

    // Sunshine is too unlikely, and clouds only follow sunshine. That leaves none and fog.
    CHECK(xi::weather::pickWeather(ronfaure, 442246, xi::Weather::None, 0).Id == xi::Weather::None);
    CHECK(xi::weather::pickWeather(ronfaure, 442246, xi::Weather::None, 27231).Id == xi::Weather::None);
    CHECK(xi::weather::pickWeather(ronfaure, 442246, xi::Weather::None, 27232).Id == xi::Weather::Fog);
    CHECK(xi::weather::pickWeather(ronfaure, 442246, xi::Weather::None, 99999).Id == xi::Weather::Fog);

    WeatherStream stream;
    const auto    rolls = xi::weather::rollCycle(ronfaure, stream);
    CHECK(rolls[2092].weather == xi::Weather::None);
    CHECK(rolls[2093] == WeatherChange{ 442246, xi::Weather::Fog, 28 });
    CHECK(rolls[2094].startMinute == 442246 + 207);
}

TEST_CASE("Weather clock counts 2.4f seconds per minute", "[weather]")
{
    const auto epoch = earth_time::vanadiel_epoch;

    CHECK(xi::weather::cycleMinute(epoch) == 0);
    CHECK(xi::weather::cycleMinute(epoch + 2400ms) == 0);
    CHECK(xi::weather::cycleMinute(epoch + 2401ms) == 1);
    CHECK(xi::weather::cycleMinute(epoch - 1ms) == kCycleMinutes - 1);
}

TEST_CASE("Weather schedule waits until the next change", "[weather]")
{
    const WeatherSchedule schedule({ kClouds, kRain, kFog, kHidden });

    for (const auto& [time, minute] : { std::pair{ 0s, 100U }, std::pair{ 241s, 250U }, std::pair{ 601s, 0U } })
    {
        CAPTURE(minute);
        const auto now  = earth_time::vanadiel_epoch + time;
        const auto wake = now + schedule.untilNext(now);
        CHECK(xi::weather::cycleMinute(wake) == minute);
        CHECK(xi::weather::cycleMinute(wake - 1ms) == (minute + kCycleMinutes - 1) % kCycleMinutes);
    }
}

TEST_CASE("Weather schedule skips repeated weather and the last change", "[weather]")
{
    const WeatherSchedule schedule({ kClouds, kRain, { 180, xi::Weather::Rain, 9 }, kFog, kHidden });

    CHECK(schedule.at(0) == kClouds);
    CHECK(schedule.at(99) == kClouds);
    CHECK(schedule.at(100) == kRain);
    CHECK(schedule.at(180) == kRain);
    CHECK(schedule.at(249) == kRain);
    CHECK(schedule.at(250) == kFog);
    CHECK(schedule.at(kCycleMinutes - 1) == kFog);

    CHECK(schedule.before(120) == kClouds);
    CHECK(schedule.before(250) == kRain);
    CHECK(schedule.before(0) == kFog);
    CHECK(schedule.before(99) == kFog);
}

TEST_CASE("Weather schedule of a pool with one weather never changes", "[weather]")
{
    const auto dynamis = scheduleOf(xi::WeatherPool::Zilart02);
    CHECK(dynamis.at(1234567).weather == xi::Weather::Darkness);
    CHECK(dynamis.at(1234567).startMinute == 0);
    CHECK(dynamis.before(1234567) == dynamis.at(1234567));

    CHECK(scheduleOf(xi::WeatherPool::Adoulin07).at(0).weather == xi::Weather::Sunshine);
}

TEST_CASE("Weather schedule matches retail zone-ins", "[weather]")
{
    struct ZoneIn
    {
        xi::WeatherPool           pool{};
        std::chrono::milliseconds time{};
        WeatherChange             latest{};
        WeatherChange             previous{};
    };

    const std::array zoneIns{
        ZoneIn{ xi::WeatherPool::Base01, 1790454431188ms, { 1786460, xi::Weather::Sunshine, 15 }, { 1786207, xi::Weather::None, 16 } },
        ZoneIn{ xi::WeatherPool::Base07, 1797629367035ms, { 1665684, xi::Weather::Rain, 18 }, { 1665592, xi::Weather::Thunder, 21 } },
        ZoneIn{ xi::WeatherPool::Base18, 1778637986385ms, { 0, xi::Weather::Sunshine, 22 }, { 0, xi::Weather::Sunshine, 22 } },
        ZoneIn{ xi::WeatherPool::Cop05, 1796780656579ms, { 1312016, xi::Weather::Clouds, 56 }, { 1311855, xi::Weather::Sunshine, 42 } },
        ZoneIn{ xi::WeatherPool::Cop03, 1793631517141ms, { 3109124, xi::Weather::Thunder, 30 }, { 3109038, xi::Weather::Wind, 42 } }, // just before a new cycle
        ZoneIn{ xi::WeatherPool::Cop03, 1793631682595ms, { 0, xi::Weather::Gloom, 22 }, { 3109124, xi::Weather::Thunder, 30 } },      // just after
        ZoneIn{ xi::WeatherPool::Toau06, 1792552492247ms, { 2658930, xi::Weather::Rain, 27 }, { 2658723, xi::Weather::Gloom, 22 } },
        ZoneIn{ xi::WeatherPool::Wotg12, 1796421943254ms, { 1162513, xi::Weather::Clouds, 26 }, { 1161842, xi::Weather::Snow, 7 } },
        ZoneIn{ xi::WeatherPool::Adoulin04, 1795991721680ms, { 983262, xi::Weather::Clouds, 58 }, { 983143, xi::Weather::DustStorm, 28 } },
        ZoneIn{ xi::WeatherPool::Rov02, 1797813396806ms, { 1742251, xi::Weather::Sunshine, 5 }, { 1742160, xi::Weather::None, 7 } },
    };

    for (const auto& zoneIn : zoneIns)
    {
        CAPTURE(find(zoneIn.pool).Name);

        const auto schedule = scheduleOf(zoneIn.pool);
        const auto minute   = xi::weather::cycleMinute(earth_time::time_point{ zoneIn.time });
        CHECK(schedule.at(minute) == zoneIn.latest);
        CHECK(schedule.before(minute) == zoneIn.previous);
    }
}

TEST_CASE("Weather set by hand lasts until the next scheduled change", "[weather]")
{
    const WeatherSchedule schedule({ kClouds, kRain, kFog, kHidden });

    WeatherContainer weather;
    CHECK(weather.current() == xi::Weather::None);

    weather.set(schedule.at(120));
    CHECK(weather.latest() == kRain);

    const WeatherChange byHand{ 130, xi::Weather::Darkness, 6 };
    weather.set(byHand);
    CHECK(weather.current() == xi::Weather::Darkness);
    CHECK(weather.previous() == kRain);

    weather.set(schedule.at(250));
    CHECK(weather.latest() == kFog);
    CHECK(weather.previous() == byHand);
}
