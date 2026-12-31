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

#include "data/enums/content.h"
#include "data/enums/element.h"
#include "data/enums/item.h"
#include "data/enums/key_item.h"
#include "map/data/datasets/synth_recipes/dataset.h"
#include "map/utils/dataset_loader.h"

#include <catch2/catch_test_macros.hpp>
#include <fmt/format.h>

#include <algorithm>
#include <array>
#include <string>
#include <string_view>

namespace
{

using SynthRecipesDataset = xi::data::datasets::synth_recipes::Dataset;

auto decode(const std::string_view fields) -> xi::data::SynthRecipes
{
    return SynthRecipesDataset::decode(fmt::format("synth_recipes: {{smithing: {{test: {{crystal: fire, {}}}}}}}", fields));
}

} // namespace

TEST_CASE("synth_recipes: recipes load from data/synth_recipes.yaml", "[data][recipe]")
{
    const auto recipes = xi::data::loadDataset<SynthRecipesDataset>();
    const auto lumber  = std::ranges::find(recipes, "arrowwood_lumber_lumberjack", &xi::data::SynthRecipeData::Key);

    REQUIRE(lumber != recipes.end());
    CHECK_FALSE(lumber->Desynth);
    CHECK(lumber->Skills == std::array<uint8, 8>{ 2 });
    CHECK(lumber->KeyItem == xi::KeyItem::Lumberjack);
    CHECK(lumber->Content == xi::Content::Cop);
    CHECK(lumber->Crystal == xi::Element::Wind);
    CHECK(lumber->Ingredients == xi::data::RecipeIngredients{ xi::Item::ArrowwoodLog, xi::Item::ArrowwoodLog, xi::Item::ArrowwoodLog, xi::Item::SpoolOfBundlingTwine });
    CHECK(lumber->Results[3] == xi::data::RecipeResultData{ xi::Item::PieceOfArrowwoodLumber, 12 });
}

TEST_CASE("synth_recipes: ingredients sort by item id and tiers inherit", "[data][recipe]")
{
    const auto recipe = decode("level: 9, subcrafts: {cooking: 9, bonecraft: 2}, ingredients: {bronze_ingot: 1, fire_crystal: 2}, results: {nq: {item: flute, qty: 3}, hq2: {item: flute_p1}}").at(0);

    CHECK(recipe.Skills == std::array<uint8, 8>{ 0, 9, 0, 0, 0, 2, 0, 9 });
    CHECK(std::ranges::is_sorted(recipe.Ingredients.begin(), recipe.Ingredients.begin() + 3));
    CHECK(recipe.Ingredients[3] == xi::Item::None);
    CHECK(recipe.Results == xi::data::RecipeResults{ { { xi::Item::Flute, 3 }, { xi::Item::Flute, 3 }, { xi::Item::FluteP1, 3 }, { xi::Item::FluteP1, 3 } } });
}

TEST_CASE("synth_recipes: disabled recipes are checked but not loaded", "[data][recipe]")
{
    CHECK(decode("enabled: false, level: 9, ingredients: {bronze_ingot: 1}, results: {nq: {item: flute}}").empty());
    CHECK_THROWS(decode("enabled: false, level: 9, ingredients: {not_an_item: 1}, results: {nq: {item: flute}}"));
}

TEST_CASE("synth_recipes: bad recipes are rejected", "[data][recipe]")
{
    CHECK_THROWS(decode("level: 0, ingredients: {bronze_ingot: 1}, results: {nq: {item: flute}}"));
    CHECK_THROWS(decode("level: 9, ingredients: {bronze_ingot: 9}, results: {nq: {item: flute}}"));
    CHECK_THROWS(decode("level: 9, ingredients: {bronze_ingot: 1}, results: {nq: {qty: 2}}"));
    CHECK_THROWS(decode("level: 9, subcrafts: {cooking: 10}, ingredients: {bronze_ingot: 1}, results: {nq: {item: flute}}"));
    CHECK_THROWS(decode("level: 9, subcrafts: {fishing: 1}, ingredients: {bronze_ingot: 1}, results: {nq: {item: flute}}"));
    CHECK_THROWS(SynthRecipesDataset::decode("synth_recipes: {smithing: {"
                                             "a: {level: 1, crystal: fire, ingredients: {bronze_ingot: 1}, results: {nq: {item: flute}}}, "
                                             "b: {level: 1, crystal: fire, ingredients: {bronze_ingot: 1}, results: {nq: {item: flute}}}}}"));
    CHECK_THROWS(SynthRecipesDataset::decode("synth_recipes: {smithing: {"
                                             "a: {level: 1, crystal: fire, ingredients: {bronze_ingot: 1}, results: {nq: {item: flute}}}}, "
                                             "cooking: {a: {level: 1, crystal: ice, ingredients: {bronze_ingot: 1}, results: {nq: {item: flute}}}}}"));
}
