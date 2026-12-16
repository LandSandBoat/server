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

#include "data/enums/allegiance.h"
#include "data/enums/spell.h"
#include "data/enums/zone.h"
#include "map/data/datasets/zones/mobs/dataset.h"
#include "map/data/loader.h"

#include <catch2/catch_test_macros.hpp>

#include <string>

namespace
{

using MobsDataset = xi::data::datasets::zones::mobs::Dataset;

} // namespace

TEST_CASE("allies: level", "[data][mob]")
{
    const auto mobs = xi::data::loadZoneFile<MobsDataset>(xi::ZoneId::NavukgoExecutionChamber);
    REQUIRE(mobs.has_value());

    const auto& karababa = mobs->Templates.at("Karababa");
    CHECK(karababa.MinLevel == 75);
    CHECK(karababa.MaxLevel == 75);
    CHECK(karababa.Allegiance == xi::Allegiance::Player);

    const auto& khimaira = mobs->Templates.at("Khimaira_13");
    CHECK(khimaira.MaxLevel == 0);
}

TEST_CASE("allies: inline spells", "[data][mob]")
{
    const auto mobs = MobsDataset::decode(R"(
templates:
  Helper:
    id: 1
    species: humes
    level: [75, 75]
    spells: [cure]
spawns: {}
)");

    const auto& helper = mobs.Templates.at("Helper");
    CHECK(helper.MaxLevel == 75);
    REQUIRE(helper.Spells.size() == 1);
    CHECK(helper.Spells.front().Spell == xi::Spell::Cure);
}

TEST_CASE("allies: rejects bad levels", "[data][mob]")
{
    CHECK_THROWS(MobsDataset::decode(R"(
templates:
  Helper:
    id: 1
    species: humes
    level: [76, 75]
spawns: {}
)"));

    CHECK_THROWS(MobsDataset::decode(R"(
templates:
  Helper:
    id: 1
    species: humes
    level: [0, 75]
spawns: {}
)"));
}
