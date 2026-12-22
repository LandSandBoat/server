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

#include "common/enum_traits.h"
#include "data/enums/weather.h"
#include "data/enums/weather_pool.h"
#include "data/enums/zone.h"
#include "map/data/datasets/weather/dataset.h"
#include "map/data/datasets/zones/settings/dataset.h"
#include "map/data/yaml/merge.h"
#include "map/weather/schedule.h"
#include "map/weather/stream.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace
{

using WeatherDataset      = xi::data::datasets::weather::Dataset;
using ZoneSettingsDataset = xi::data::datasets::zones::settings::Dataset;

auto pools() -> const xi::data::WeatherPools&
{
    static const auto data = WeatherDataset::decode(xi::data::loadMergedYaml("data/weather.yaml", {}));
    return data;
}

auto find(const xi::WeatherPool id) -> const xi::data::WeatherPoolData&
{
    const auto it = std::ranges::find(pools(), id, &xi::data::WeatherPoolData::Id);
    REQUIRE(it != pools().end());
    return *it;
}

// A valid pool with one part replaced.
auto poolWith(const std::string& from, const std::string& to) -> std::string
{
    std::string text = R"(
weather:
  base_01:
    id: 1
    rolls: [0, 10]
    initial_weather: none
    weathers:
      none:
        duration: {base: 60, span: 60}
        fade: {base: 6, span: 24}
        weights:
          0: [1, 2]
          180: [3, 4]
      rain:
        duration: {base: 60, span: 60}
        fade: {base: 6, span: 24}
        after: [none]
        weights:
          0: [1, 2]
          180: [3, 4]
)";

    const auto position = text.find(from);
    REQUIRE(position != std::string::npos);
    return text.replace(position, from.size(), to);
}

} // namespace

TEST_CASE("weather: read from data/weather.yaml", "[data][weather]")
{
    REQUIRE(pools().size() == 76);

    const auto& ronfaure = find(xi::WeatherPool::Base01);
    CHECK(ronfaure.StartRoll == 0);
    CHECK(ronfaure.EndRoll == 14656);
    CHECK(ronfaure.InitialWeather == xi::Weather::Clouds);
    CHECK(ronfaure.Days == 12);
    CHECK(ronfaure.Times == 24);
    REQUIRE(ronfaure.Weathers.size() == 4);
    CHECK(std::ranges::is_sorted(ronfaure.Weathers, {}, &xi::data::PooledWeatherData::Id));

    const auto& clouds = ronfaure.Weathers[2];
    CHECK(clouds.Id == xi::Weather::Clouds);
    CHECK(clouds.Duration.Base == 120);
    CHECK(clouds.Duration.Span == 240);
    CHECK(clouds.canFollow(xi::Weather::Sunshine));
    CHECK_FALSE(clouds.canFollow(xi::Weather::None));
    CHECK(clouds.Weights.size() == 12 * 24);

    CHECK(find(xi::WeatherPool::Base07).Days == 72);
    CHECK(find(xi::WeatherPool::Base07).Times == 1);
    CHECK(find(xi::WeatherPool::Rov01).Times == 144);
    CHECK(find(xi::WeatherPool::Adoulin01).Weathers[0].Fade.Base == 120);
    CHECK(std::ranges::count(pools(), 1U, [](const auto& pool)
                             {
                                 return pool.Weathers.size();
                             }) == 13);
}

TEST_CASE("weather: every zone names a pool", "[data][weather]")
{
    uint32 zones = 0;
    for (const auto& entry : std::filesystem::directory_iterator("data/zones"))
    {
        CAPTURE(entry.path().filename().string());

        const auto settings = ZoneSettingsDataset::decode(xi::data::loadMergedYaml((entry.path() / "zone.yaml").string(), {}));
        CHECK(std::ranges::contains(pools(), settings.Weather, &xi::data::WeatherPoolData::Id));
        ++zones;
    }

    CHECK(zones == 298);
}

TEST_CASE("weather: every pool ends its cycle on its last roll", "[data][weather]")
{
    xi::weather::WeatherStream stream;
    for (const auto& pool : pools())
    {
        CAPTURE(pool.Name);

        const auto rolls    = xi::weather::rollCycle(pool, stream);
        const auto lastRoll = pool.StartRoll + rolls.size() - 1;
        if (pool.Id == xi::WeatherPool::Rov01)
        {
            CHECK(lastRoll <= pool.EndRoll);
        }
        else
        {
            CHECK(lastRoll == pool.EndRoll);
        }
    }
}

TEST_CASE("weather: broken pools are rejected", "[data][weather]")
{
    CHECK_NOTHROW(WeatherDataset::decode(poolWith("id: 1", "id: 1")));

    CHECK_THROWS(WeatherDataset::decode(poolWith("id: 1", "id: 0")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("id: 1", "id: 2")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("[0, 10]", "[10, 0]")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("initial_weather: none", "initial_weather: fog")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("after: [none]", "after: [mist]")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("{base: 60, span: 60}", "{base: 0, span: 60}")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("{base: 6, span: 24}", "{base: 6, span: 0}")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("180: [3, 4]", "180: [3]")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("180: [3, 4]", "180: [3, 256]")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("180: [3, 4]", "170: [3, 4]")));
    CHECK_THROWS(WeatherDataset::decode(poolWith("          180: [3, 4]\n", "")));
}
