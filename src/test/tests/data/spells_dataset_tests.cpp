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
#include "data/enums/job.h"
#include "data/enums/msg_basic.h"
#include "data/enums/spell_aoe.h"
#include "data/enums/spell_family.h"
#include "data/enums/spell_group.h"
#include "data/enums/target_type.h"
#include "map/data/datasets/spells/dataset.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <string>

namespace
{

using SpellsDataset = xi::data::datasets::spells::Dataset;
using namespace std::chrono_literals;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto find(const xi::data::Spells& spells, const std::string& name) -> const xi::data::SpellData&
{
    const auto it = std::ranges::find(spells, name, &xi::data::SpellData::Name);
    REQUIRE(it != spells.end());
    return *it;
}

} // namespace

TEST_CASE("spells: fields read from data/spells.yaml", "[data][spell]")
{
    const auto spells = SpellsDataset::decode(slurp("data/spells.yaml"));

    const auto& cureII = find(spells, "cure_ii");
    CHECK(cureII.Id == 2);
    CHECK(cureII.Group == xi::SpellGroup::White);
    CHECK(cureII.Family == xi::SpellFamily::Cure);
    CHECK(cureII.JobLevels.at(xi::Job::WHM) == 11);
    CHECK(!cureII.JobLevels.contains(xi::Job::BLM));
    CHECK(cureII.CastTime == 2250ms);
    CHECK(cureII.RecastTime == 5500ms);
    CHECK(cureII.Range == 20);
    CHECK(cureII.Aoe == xi::SpellAoe::RadialAcce);

    CHECK(find(spells, "protectra").Aoe == xi::SpellAoe::Radial);
    CHECK(find(spells, "protectra").Radius == 10.0f);
    CHECK(find(spells, "valor_minuet").Aoe == xi::SpellAoe::Pianissimo);
    CHECK(find(spells, "foul_waters").Aoe == xi::SpellAoe::Conal);
    CHECK(find(spells, "foul_waters").Radius == 5.0f);
    CHECK(cureII.Content == xi::Content::None);
    CHECK(cureII.Message == xi::MsgBasic::MagicRecoversHp);
    CHECK(cureII.MagicBurstMessage == xi::MsgBasic::MagicRecoversHp);
    CHECK((cureII.Targets & xi::TargetType::Self) == xi::TargetType::Self);

    const auto& venomShell = find(spells, "venom_shell");
    CHECK(venomShell.Group == xi::SpellGroup::Blue);
    CHECK(venomShell.MpCost == 86);
    CHECK(venomShell.CastTime == 3000ms);
    CHECK(venomShell.Aoe == xi::SpellAoe::Radial);

    const auto& shantotto = find(spells, "shantotto");
    CHECK(shantotto.Group == xi::SpellGroup::Trust);
}
