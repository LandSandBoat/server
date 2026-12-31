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

#include "data/shared_types/recipe/dataset.h"

#include "data/shared_types/recipe/yaml.h"

#include <fmt/format.h>

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace xi::data::shared
{

auto toRecipeIngredients(const Ingredients& ingredients) -> RecipeIngredients
{
    RecipeIngredients items{};
    size_t            total = 0;

    for (const auto& [name, count] : ingredients)
    {
        const auto item = EnumTraits<xi::Item>::fromName(name);
        if (item == xi::Item::None || count == 0)
        {
            throw std::runtime_error(fmt::format("ingredient '{}' needs an item and a count", name));
        }

        if (total + count > items.size())
        {
            throw std::runtime_error(fmt::format("more than {} ingredients", items.size()));
        }

        std::fill_n(std::next(items.begin(), total), count, item);
        total += count;
    }

    if (total == 0)
    {
        throw std::runtime_error("no ingredients");
    }

    std::sort(items.begin(), std::next(items.begin(), total));
    return items;
}

auto toRecipeResults(const RecipeTiers& tiers) -> RecipeResults
{
    RecipeResults    results{};
    RecipeResultData current{ .Quantity = 1 };

    const std::array sources{ std::optional{ tiers.nq }, tiers.hq1, tiers.hq2, tiers.hq3 };
    for (size_t tier = 0; tier < sources.size(); ++tier)
    {
        if (const auto& source = sources[tier])
        {
            current.Item     = yaml::resolveEnum(source->item, current.Item);
            current.Quantity = source->qty.value_or(current.Quantity);
        }

        if (current.Item == xi::Item::None || current.Quantity == 0)
        {
            throw std::runtime_error("a result needs an item and a quantity");
        }

        results[tier] = current;
    }

    return results;
}

} // namespace xi::data::shared
