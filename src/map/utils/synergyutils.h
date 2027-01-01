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
#pragma once

#include "common/cbasetypes.h"
#include "data/shared_types/recipe/dataset.h"

namespace xi::data
{

struct SynergyRecipeData;

}

namespace synergyutils
{

void LoadSynergyRecipes();

auto GetSynergyRecipeByID(uint32 id) -> const xi::data::SynergyRecipeData*;

// Ingredients ordered by item id, none in empty slots.
auto GetSynergyRecipeByIngredients(const xi::data::RecipeIngredients& ingredients) -> const xi::data::SynergyRecipeData*;

} // namespace synergyutils
