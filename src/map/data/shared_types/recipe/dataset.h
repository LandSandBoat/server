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

#include <array>

namespace xi
{

enum class Item : uint16_t;

}

namespace xi::data
{

using RecipeIngredients = std::array<xi::Item, 8>; // ordered by item id, none in empty slots

struct RecipeResultData
{
    xi::Item Item{};
    uint8    Quantity{};

    auto operator==(const RecipeResultData&) const -> bool = default;
};

using RecipeResults = std::array<RecipeResultData, 4>; // normal quality, then high quality tiers 1 to 3

} // namespace xi::data
