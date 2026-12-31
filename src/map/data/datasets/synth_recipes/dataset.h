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
#include "data/enums/content.h"
#include "data/enums/element.h"
#include "data/enums/key_item.h"
#include "data/shared_types/recipe/dataset.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace xi::data
{

struct SynthRecipeData
{
    std::string          Key{};
    bool                 Desynth{};
    std::array<uint8, 8> Skills{}; // level needed in each craft, woodworking to cooking
    xi::KeyItem          KeyItem{};
    xi::Content          Content{};
    xi::Element          Crystal{};
    RecipeIngredients    Ingredients{};
    RecipeResults        Results{};
};

using SynthRecipes = std::vector<SynthRecipeData>; // enabled recipes

} // namespace xi::data

namespace xi::data::datasets::synth_recipes::wire
{

struct Document;

}

namespace xi::data::datasets::synth_recipes
{

struct Dataset
{
    using Records      = SynthRecipes;
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "synth_recipes" };
    static constexpr std::string_view kTitle{ "Synthesis Recipes" };
    static constexpr std::string_view kDescription{ "Synthesis and desynthesis recipes, grouped by craft." };

    static auto decode(std::string_view text) -> Records;
};

} // namespace xi::data::datasets::synth_recipes
