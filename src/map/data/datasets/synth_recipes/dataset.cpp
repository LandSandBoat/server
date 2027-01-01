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

#include "data/datasets/synth_recipes/dataset.h"

#include "data/datasets/synth_recipes/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <exception>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

namespace xi::data::datasets::synth_recipes
{

namespace
{

auto craftIndex(const std::string_view craft) -> size_t
{
    const auto skill = EnumTraits<xi::SkillType>::fromName(craft);
    if (skill < xi::SkillType::Woodworking || skill > xi::SkillType::Cooking)
    {
        throw std::runtime_error(fmt::format("'{}' is not a craft with recipes", craft));
    }

    return std::to_underlying(skill) - std::to_underlying(xi::SkillType::Woodworking);
}

auto convertRecipe(const std::string& key, const size_t craft, const wire::Recipe& source) -> SynthRecipeData
{
    SynthRecipeData recipe{
        .Key         = key,
        .Desynth     = source.desynth.value_or(false),
        .KeyItem     = yaml::resolveEnum(source.key_item),
        .Content     = yaml::resolveEnum(source.content),
        .Crystal     = yaml::resolveEnum(source.crystal),
        .Ingredients = shared::toRecipeIngredients(source.ingredients),
        .Results     = shared::toRecipeResults(source.results),
    };

    if (source.level == 0 || recipe.Crystal == xi::Element::None)
    {
        throw std::runtime_error("needs a level and a crystal");
    }

    recipe.Skills[craft] = source.level;

    if (source.subcrafts)
    {
        for (const auto& [name, level] : *source.subcrafts)
        {
            const auto subcraft = craftIndex(name);
            if (subcraft == craft || level == 0 || level > source.level)
            {
                throw std::runtime_error(fmt::format("subcraft '{}' must be another craft, from level 1 to the recipe's level", name));
            }

            recipe.Skills[subcraft] = level;
        }
    }

    return recipe;
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records                                                          records;
    std::set<std::string>                                            keys;
    std::map<std::pair<xi::Element, RecipeIngredients>, std::string> offers;

    for (const auto& [craft, recipes] : document.synth_recipes)
    {
        for (const auto& [key, source] : recipes)
        {
            try
            {
                auto recipe = convertRecipe(key, craftIndex(craft), source);
                if (!keys.insert(key).second)
                {
                    throw std::runtime_error("duplicate key");
                }

                if (!source.enabled.value_or(true))
                {
                    continue;
                }

                if (const auto [offer, isNew] = offers.try_emplace({ recipe.Crystal, recipe.Ingredients }, key); !isNew)
                {
                    throw std::runtime_error(fmt::format("same crystal and ingredients as {}", offer->second));
                }

                records.emplace_back(std::move(recipe));
            }
            catch (const std::exception& error)
            {
                throw std::runtime_error(fmt::format("synth recipe {}: {}", key, error.what()));
            }
        }
    }

    return records;
}

} // namespace xi::data::datasets::synth_recipes
