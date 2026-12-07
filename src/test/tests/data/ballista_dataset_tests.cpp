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

#include "map/data/datasets/ballista/dataset.h"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>

namespace
{

using BallistaDataset = xi::data::datasets::ballista::Dataset;

// Kept here rather than read from data/ballista.yaml, so an edit there can't break the replacements below.
constexpr auto kValid = std::string_view{ R"(ballista:
  rotation:
    - zone: jugner_forest
      type: all_or_nothing
      restrict_normal_items: false
      initial_temp_items: false
      pairings:
        - {through_month: 4, team1: san_doria, team2: bastok}
        - {through_month: 8, team1: bastok, team2: windurst}
        - {through_month: 12, team1: san_doria, team2: windurst}
    - zone: pashhow_marshlands
      type: all_or_nothing
      restrict_normal_items: true
      initial_temp_items: true
      pairings:
        - {through_month: 12, team1: bastok, team2: windurst}
    - zone: meriphataud_mountains
      type: best_of_three
      restrict_normal_items: false
      initial_temp_items: false
      pairings:
        - {through_month: 12, team1: san_doria, team2: windurst}
  level_caps: [30, 40, 50, 60, 0]
  entry_fees:
    30: 500
    40: 1000
    50: 1500
    60: 2000
    0: 3000
  temp_item_slots:
    open: 10
    restricted: 15
)" };

auto withReplaced(const std::string_view from, const std::string_view to) -> std::string
{
    auto       text = std::string{ kValid };
    const auto pos  = text.find(from);
    REQUIRE(pos != std::string::npos);
    text.replace(pos, from.size(), to);

    return text;
}

} // namespace

TEST_CASE("ballista: a valid calendar decodes", "[data][ballista]")
{
    const auto ballista = BallistaDataset::decode(kValid);

    CHECK(ballista.rotation.size() == 3);
    CHECK(ballista.levelCaps.size() == 5);
    CHECK(ballista.openTempItemSlots == 10);
    CHECK(ballista.restrictedTempItemSlots == 15);
    CHECK(ballista.rotation[0].pairings.size() == 3);
}

TEST_CASE("ballista: decode refuses a malformed calendar", "[data][ballista]")
{
    SECTION("too few rotation slots")
    {
        const auto text = withReplaced("    - zone: meriphataud_mountains\n"
                                       "      type: best_of_three\n"
                                       "      restrict_normal_items: false\n"
                                       "      initial_temp_items: false\n"
                                       "      pairings:\n"
                                       "        - {through_month: 12, team1: san_doria, team2: windurst}\n",
                                       "");
        CHECK_THROWS(BallistaDataset::decode(text));
    }

    SECTION("too few level caps")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("[30, 40, 50, 60, 0]", "[30, 40, 50, 60]")));
    }

    SECTION("a level cap without a fee")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("    60: 2000\n", "")));
    }

    SECTION("pairings out of month order")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("{through_month: 8, team1: bastok", "{through_month: 3, team1: bastok")));
    }

    SECTION("a pairing with the higher nation first")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("team1: san_doria, team2: bastok", "team1: bastok, team2: san_doria")));
    }

    SECTION("a pairing of one nation with itself")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("team1: san_doria, team2: bastok", "team1: bastok, team2: bastok")));
    }

    SECTION("pairings that stop before month 12")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("{through_month: 12, team1: san_doria, team2: windurst}\n    - zone: pashhow",
                                                          "{through_month: 11, team1: san_doria, team2: windurst}\n    - zone: pashhow")));
    }

    SECTION("no open temporary item slots")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("open: 10", "open: 0")));
    }

    SECTION("too many open temporary item slots")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("open: 10", "open: 81")));
    }

    SECTION("no restricted temporary item slots")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("restricted: 15", "restricted: 0")));
    }

    SECTION("too many restricted temporary item slots")
    {
        CHECK_THROWS(BallistaDataset::decode(withReplaced("restricted: 15", "restricted: 81")));
    }
}
