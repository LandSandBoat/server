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

#include "data/enums/mob_skill.h"
#include "data/enums/mob_skill_flag.h"
#include "data/enums/skillchain_type.h"
#include "data/enums/target_type.h"
#include "map/data/datasets/mob_skills/dataset.h"
#include "map/data/yaml/merge.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iterator>
#include <string>
#include <variant>
#include <vector>

namespace
{

using MobSkillsDataset = xi::data::datasets::mob_skills::Dataset;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto findSkill(const xi::data::MobSkills& mobSkills, const xi::MobSkill id) -> const xi::data::MobSkillData&
{
    const auto it = std::ranges::find(mobSkills.Skills, id, &xi::data::MobSkillData::Id);
    REQUIRE(it != mobSkills.Skills.end());
    return *it;
}

} // namespace

TEST_CASE("mob_skills: skills read from data/mob_skills.yaml with defaults", "[data][mobskill]")
{
    const auto mobSkills = MobSkillsDataset::decode(slurp("data/mob_skills.yaml"));

    const auto& combo = findSkill(mobSkills, xi::MobSkill::Combo1);
    CHECK(combo.Name == "combo");
    CHECK(combo.Animation == 16);
    CHECK_FALSE(combo.Aoe.has_value());
    CHECK(combo.Range == 7.0f);
    CHECK(combo.ReadyTime == std::chrono::milliseconds(0));
    CHECK(combo.Target == xi::TargetType::Enemy);
    CHECK(combo.Flags == xi::MobSkillFlag::None);
    CHECK(combo.Skillchain == std::vector{ xi::SkillchainType::Impaction });

    const auto& kickOut = findSkill(mobSkills, xi::MobSkill::KickOut);
    CHECK(kickOut.Name == "kick_out");
    REQUIRE(kickOut.Aoe.has_value());
    const auto* cone = std::get_if<xi::data::AoeConeData>(&kickOut.Aoe->Shape);
    REQUIRE(cone != nullptr);
    CHECK(cone->Origin == xi::ConeOrigin::Rear);
    CHECK(cone->Distance == 10.0f);
    CHECK(kickOut.Range == 10.0f);
    CHECK(kickOut.ReadyTime == std::chrono::milliseconds(1500));

    const auto& antidote = findSkill(mobSkills, xi::MobSkill::MixAntidote);
    REQUIRE(antidote.Aoe.has_value());
    const auto* sphere = std::get_if<xi::data::AoeSphereData>(&antidote.Aoe->Shape);
    REQUIRE(sphere != nullptr);
    CHECK(sphere->Origin == xi::SphereOrigin::Caster);
    CHECK(sphere->Radius == 14.0f);
    CHECK(antidote.Target == (xi::TargetType::Self | xi::TargetType::PlayerParty));

    CHECK(findSkill(mobSkills, xi::MobSkill::GrimHalo).Knockback == Knockback::Level2);
    CHECK(findSkill(mobSkills, xi::MobSkill::SpiritAbsorptionGorger).Param == 150);
}

TEST_CASE("mob_skills: a cone takes its range from the cone distance", "[data][mobskill]")
{
    const auto modules = std::array{ std::string{ "mob_skills:\n  kick_out:\n    range: 12\n" } };

    CHECK_THROWS(MobSkillsDataset::decode(xi::data::mergeYaml(slurp("data/mob_skills.yaml"), modules)));
}
