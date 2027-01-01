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

#include "data/enums/element.h"
#include "data/enums/item.h"
#include "map/data/datasets/gardening/dataset.h"
#include "map/utils/dataset_loader.h"
#include "map/utils/gardenutils.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <utility>

namespace
{

using GardeningDataset = xi::data::datasets::gardening::Dataset;
using Catch::Matchers::ContainsSubstring;

} // namespace

TEST_CASE("gardening: results load from data/gardening.yaml", "[data][gardening]")
{
    const auto gardening = xi::data::loadDataset<GardeningDataset>();
    CHECK(gardening.size() == 8);

    const auto& fruit = gardening.at(xi::Item::BagOfFruitSeeds);
    const auto& none  = fruit[std::to_underlying(xi::Element::None)];
    const auto& fire  = fruit[std::to_underlying(xi::Element::Fire)];

    CHECK(fire == xi::data::GardeningResults{
                      { xi::Item::IceCrystal, 6, 12, 30 },
                      { xi::Item::SarutaOrange, 6, 12, 30 },
                      { xi::Item::YagudoCherry, 8, 16, 20 },
                      { xi::Item::RedRock, 1, 2, 20 },
                  });

    CHECK(gardenutils::MixResults(fire, fire) == fire);
    CHECK(gardenutils::MixResults(none, fire) == xi::data::GardeningResults{
                                                     { xi::Item::ChunkOfRockSalt, 12, 24, 15 },
                                                     { xi::Item::IceCrystal, 6, 12, 15 },
                                                     { xi::Item::ReishiMushroom, 1, 2, 15 },
                                                     { xi::Item::SarutaOrange, 6, 12, 15 },
                                                     { xi::Item::BunchOfPamamas, 6, 12, 10 },
                                                     { xi::Item::YagudoCherry, 8, 16, 10 },
                                                     { xi::Item::BlueRock, 1, 2, 10 },
                                                     { xi::Item::RedRock, 1, 2, 10 },
                                                 });
}

TEST_CASE("gardening: bad entries are rejected", "[data][gardening]")
{
    CHECK_THROWS_WITH(GardeningDataset::decode("gardening: {bag_of_herb_seeds: {none: [{item: flute, qty: [2, 1], weight: 100}]}}"), ContainsSubstring("quantity range"));
    CHECK_THROWS_WITH(GardeningDataset::decode("gardening: {bag_of_herb_seeds: {none: [{item: flute, qty: [1, 2], weight: 99}]}}"), ContainsSubstring("add up to 99, not 100"));
}
