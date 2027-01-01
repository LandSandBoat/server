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
#include "common/types/hash_map.h"

#include <array>
#include <string_view>
#include <vector>

namespace xi
{

enum class Item : uint16_t;

}

namespace xi::data
{

struct GardeningResultData
{
    xi::Item Item{};
    uint8    MinQuantity{};
    uint8    MaxQuantity{};
    float    Weight{};

    auto operator==(const GardeningResultData&) const -> bool = default;
};

using GardeningResults = std::vector<GardeningResultData>;

using Gardening = HashMap<xi::Item, std::array<GardeningResults, 9>>; // by seed, then by crystal element

} // namespace xi::data

namespace xi::data::datasets::gardening::wire
{

struct Document;

}

namespace xi::data::datasets::gardening
{

struct Dataset
{
    using Records      = Gardening;
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "gardening" };
    static constexpr std::string_view kTitle{ "Gardening" };
    static constexpr std::string_view kDescription{ "What each seed grows into, by the crystal it is fed." };

    static auto decode(std::string_view text) -> Records;
};

} // namespace xi::data::datasets::gardening
