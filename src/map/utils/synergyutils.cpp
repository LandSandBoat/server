/*
===========================================================================

  Copyright (c) 2024 LandSandBoat Dev Teams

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
#include "synergyutils.h"

#include "data/datasets/synergy_recipes/dataset.h"
#include "utils/dataset_loader.h"

#include <algorithm>

namespace synergyutils
{

namespace
{

xi::data::SynergyRecipes synergyRecipes;

} // namespace

void LoadSynergyRecipes()
{
    synergyRecipes = xi::data::loadDataset<xi::data::datasets::synergy_recipes::Dataset>();
}

auto GetSynergyRecipeByID(const uint32 id) -> const xi::data::SynergyRecipeData*
{
    const auto it = std::ranges::find(synergyRecipes, id, &xi::data::SynergyRecipeData::Id);
    if (it == synergyRecipes.end())
    {
        return nullptr;
    }

    return &*it;
}

auto GetSynergyRecipeByIngredients(const xi::data::RecipeIngredients& ingredients) -> const xi::data::SynergyRecipeData*
{
    const auto it = std::ranges::find(synergyRecipes, ingredients, &xi::data::SynergyRecipeData::Ingredients);
    if (it == synergyRecipes.end())
    {
        return nullptr;
    }

    return &*it;
}

} // namespace synergyutils
