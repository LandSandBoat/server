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
#include "data/yaml/enum_keyed_map.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace xi::data::datasets::weather::wire
{

struct Range
{
    uint16 base{};
    uint16 span{};
};

struct Weather
{
    Range                                                    duration;
    Range                                                    fade;
    std::optional<std::vector<yaml::EnumToken<xi::Weather>>> after;
    std::map<uint16, std::vector<uint8>>                     weights;
};

struct Pool
{
    uint16                                   id{};
    std::array<uint32, 2>                    rolls{};
    yaml::EnumToken<xi::Weather>             initial_weather;
    yaml::EnumKeyedMap<xi::Weather, Weather> weathers;
};

struct Document
{
    std::map<std::string, Pool> weather;

    using YamlRoot = yaml::DatasetRoot<&Document::weather>;
};

} // namespace xi::data::datasets::weather::wire

template <>
struct glz::json_schema<xi::data::datasets::weather::wire::Range>
{
    glz::schema base{ .description = "Shortest length.", .minimum = 1L };
    glz::schema span{ .description = "Number of possible lengths, counting up from base.", .minimum = 1L };
};

template <>
struct glz::json_schema<xi::data::datasets::weather::wire::Weather>
{
    glz::schema duration{ .description = "How long the weather lasts, in Vana'diel minutes." };
    glz::schema fade{ .description = "How long the client takes to change to the weather." };
    glz::schema after{ .description = "Weather that can come before this one. Leave out if any can.", .minItems = 1UL, .uniqueItems = true };
    glz::schema weights{ .description = "How likely the weather is, from 0 to 255. Each row is a day of the year. Each value in it is a time of day. Both are evenly spaced, and the server works out what falls in between." };
};

template <>
struct glz::json_schema<xi::data::datasets::weather::wire::Pool>
{
    glz::schema id{ .description = "Pool ID.", .minimum = 1L, .maximum = 65535L };
    glz::schema rolls{ .description = "First and last roll of a cycle, counted along the random numbers all pools share." };
    glz::schema initial_weather{ .description = "Weather at the start of a cycle." };
    glz::schema weathers{ .description = "The weather the pool can have." };
};

template <>
struct glz::json_schema<xi::data::datasets::weather::wire::Document>
{
    glz::schema weather{ .description = "Weather pools by name. Each zone names its pool in zone.yaml." };
};
