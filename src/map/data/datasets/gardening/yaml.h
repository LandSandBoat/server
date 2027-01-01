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
#include "data/enums/element.h"
#include "data/enums/item.h"
#include "data/yaml/enum_keyed_map.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <array>
#include <vector>

namespace xi::data::datasets::gardening::wire
{

struct Result
{
    yaml::EnumToken<xi::Item> item;
    std::array<uint8, 2>      qty{};
    uint8                     weight{};
};

struct Document
{
    yaml::EnumKeyedMap<xi::Item, yaml::EnumKeyedMap<xi::Element, std::vector<Result>>> gardening;

    using YamlRoot = yaml::DatasetRoot<&Document::gardening>;
};

} // namespace xi::data::datasets::gardening::wire

template <>
struct glz::json_schema<xi::data::datasets::gardening::wire::Result>
{
    glz::schema item{ .description = "Item harvested." };
    glz::schema qty{ .description = "Fewest and most harvested." };
    glz::schema weight{ .description = "Points of harvest strength this result covers. Each list adds up to 100.", .minimum = 1L };
};

template <>
struct glz::json_schema<xi::data::datasets::gardening::wire::Document>
{
    glz::schema gardening{ .description = "Results by seed, then by crystal element. Use none for no crystal. Every seed needs all nine lists." };
};
