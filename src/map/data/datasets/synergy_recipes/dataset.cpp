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

#include "data/datasets/synergy_recipes/dataset.h"

#include "data/datasets/synergy_recipes/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <exception>
#include <stdexcept>
#include <utility>

namespace xi::data::datasets::synergy_recipes
{

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records records;
    for (const auto& [key, source] : document.synergy_recipes)
    {
        try
        {
            SynergyRecipeData recipe{
                .Id          = static_cast<uint32>(records.size() + 1),
                .Rank        = yaml::resolveEnum(source.rank),
                .Ingredients = shared::toRecipeIngredients(source.ingredients),
                .Results     = shared::toRecipeResults(source.results),
            };

            for (const auto& [name, cost] : source.fewell)
            {
                const auto element = EnumTraits<xi::Element>::fromName(name);
                if (element == xi::Element::None)
                {
                    throw std::runtime_error("fewell needs an element");
                }

                recipe.Fewell[std::to_underlying(element) - std::to_underlying(xi::Element::Fire)] = cost;
            }

            records.emplace_back(recipe);
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error(fmt::format("synergy recipe {}: {}", key, error.what()));
        }
    }

    return records;
}

} // namespace xi::data::datasets::synergy_recipes
