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

#include "data/enums/ability_add_type.h"
#include "data/enums/action_category.h"
#include "data/enums/action_target.h"
#include "data/enums/content.h"
#include "data/enums/job.h"
#include "data/enums/job_ability.h"
#include "data/enums/merit.h"
#include "data/enums/msg_basic.h"
#include "map/data/datasets/abilities/dataset.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <string>
#include <variant>

namespace
{

using namespace std::chrono_literals;

using AbilitiesDataset = xi::data::datasets::abilities::Dataset;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto find(const xi::data::Abilities& abilities, const xi::JobAbility id) -> const xi::data::AbilityData&
{
    const auto it = std::ranges::find(abilities, id, &xi::data::AbilityData::Id);
    REQUIRE(it != abilities.end());
    return *it;
}

} // namespace

TEST_CASE("abilities: fields read from data/abilities.yaml", "[data][ability]")
{
    const auto abilities = AbilitiesDataset::decode(slurp("data/abilities.yaml"));

    const auto& provoke = find(abilities, xi::JobAbility::Provoke);
    CHECK(provoke.Job == xi::Job::WAR);
    CHECK(provoke.Level == 5);
    CHECK(provoke.Target == xi::ActionTarget::Hostile);
    CHECK(provoke.Range == 16.0f);
    CHECK(provoke.Category == xi::ActionCategory::AbilityFinish);
    CHECK(provoke.Recast == 30);
    CHECK(provoke.CE == 1);
    CHECK(provoke.VE == 1800);
    CHECK(provoke.Message == xi::MsgBasic::UseJaOn);
    CHECK_FALSE(provoke.Aoe.has_value());

    const auto& benediction = find(abilities, xi::JobAbility::Benediction);
    CHECK(benediction.Target == xi::ActionTarget::Self);
    REQUIRE(benediction.Aoe.has_value());
    CHECK(benediction.Aoe->Affects == (xi::ActionTarget::Self | xi::ActionTarget::Party));
    const auto* sphere = std::get_if<xi::data::AoeSphereData>(&benediction.Aoe->Shape);
    REQUIRE(sphere != nullptr);
    CHECK(sphere->Origin == xi::SphereOrigin::Caster);
    CHECK(sphere->Radius == 14.0f);

    CHECK(find(abilities, xi::JobAbility::CuttingCards).Target == (xi::ActionTarget::Self | xi::ActionTarget::Party));
    CHECK(find(abilities, xi::JobAbility::HealingBreath).Job == xi::Job::NONE);
    CHECK(find(abilities, xi::JobAbility::HealingBreath).CastTime == 1500ms);
    CHECK(find(abilities, xi::JobAbility::Trance).Content == xi::Content::Wotg);
    CHECK(find(abilities, xi::JobAbility::Sic).AddType == xi::AbilityAddType::CharmPet);
    CHECK(find(abilities, xi::JobAbility::CuringWaltz).Category == xi::ActionCategory::Dancer);
}

TEST_CASE("abilities: charges sit on the ability that opens them", "[data][ability]")
{
    const auto abilities = AbilitiesDataset::decode(slurp("data/abilities.yaml"));

    const auto& ready = find(abilities, xi::JobAbility::Ready);
    REQUIRE(ready.Charges.has_value());
    CHECK(ready.Charges->RecastId == 102);
    REQUIRE(ready.Charges->Tiers.size() == 1);
    CHECK(ready.Charges->Tiers[0].MaxCharges == 3);
    CHECK(ready.Charges->Tiers[0].ChargeTime == 30);
    CHECK(ready.Charges->Tiers[0].Merit == xi::Merit::SicRecast);

    const auto& stratagems = find(abilities, xi::JobAbility::Stratagems);
    REQUIRE(stratagems.Charges.has_value());
    CHECK(stratagems.Charges->RecastId == 231);
    CHECK(stratagems.Charges->Tiers.size() == 5);

    CHECK(find(abilities, xi::JobAbility::QuickDraw).Charges->RecastId == 195);
}

TEST_CASE("abilities: a recast can get charges only once", "[data][ability]")
{
    const std::string charges{ "      charges: {tiers: [{level: 25, max: 3, time: 30}]}\n" };
    const std::string ready{ "abilities:\n  bst:\n    ready:\n      id: 251\n      animation: 83\n      recast_id: 102\n" + charges };
    const std::string sic{ "    sic:\n      id: 72\n      animation: 83\n      recast_id: 102\n" };

    CHECK_NOTHROW(AbilitiesDataset::decode(ready + sic));
    CHECK_THROWS(AbilitiesDataset::decode(ready + sic + charges));
}

TEST_CASE("abilities: groups must be job names", "[data][ability]")
{
    CHECK_THROWS(AbilitiesDataset::decode("abilities:\n  warrior:\n    provoke: {id: 35, animation: 3}\n"));
}
