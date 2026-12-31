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

#include "data/enums/craft_rank.h"
#include "data/enums/item.h"
#include "map/data/datasets/synergy_recipes/dataset.h"
#include "map/utils/dataset_loader.h"

#include <catch2/catch_test_macros.hpp>

#include <array>

namespace
{

using SynergyRecipesDataset = xi::data::datasets::synergy_recipes::Dataset;

}

TEST_CASE("synergy_recipes: recipes load from data/synergy_recipes.yaml", "[data][recipe]")
{
    const auto recipes = xi::data::loadDataset<SynergyRecipesDataset>();
    REQUIRE(recipes.size() == 7);

    const auto& excalipoor = recipes[1];
    CHECK(excalipoor.Id == 2);
    CHECK(excalipoor.Rank == xi::CraftRank::Amateur);
    CHECK(excalipoor.Fewell == std::array<uint8, 8>{ 0, 0, 0, 0, 0, 0, 5, 5 });
    CHECK(excalipoor.Ingredients == xi::data::RecipeIngredients{ xi::Item::Excalipoor, xi::Item::Excalipoor });
    CHECK(excalipoor.Results[3] == xi::data::RecipeResultData{ xi::Item::ExcalipoorIi, 1 });
}

TEST_CASE("synergy_recipes: fewell needs an element", "[data][recipe]")
{
    CHECK_THROWS(SynergyRecipesDataset::decode("synergy_recipes: {a: {fewell: {none: 5}, ingredients: {excalipoor: 1}, results: {nq: {item: flute}}}}"));
}
