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
#include "data/enums/job.h"
#include "data/enums/msg_basic.h"
#include "data/enums/spell.h"
#include "data/enums/spell_aoe.h"
#include "data/enums/spell_family.h"
#include "data/enums/spell_group.h"
#include "data/enums/target_type.h"
#include "data/enums/trait.h"
#include "map/data/datasets/spells/dataset.h"
#include "map/data/datasets/traits/dataset.h"
#include "map/data/yaml/merge.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{

using SpellsDataset = xi::data::datasets::spells::Dataset;
using namespace std::chrono_literals;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto find(const xi::data::Spells& spells, const xi::Spell id) -> const xi::data::SpellData&
{
    const auto it = std::ranges::find(spells, id, &xi::data::SpellData::Id);
    REQUIRE(it != spells.end());
    return *it;
}

} // namespace

TEST_CASE("spells: fields read from data/spells.yaml", "[data][spell]")
{
    const auto spells = SpellsDataset::decode(slurp("data/spells.yaml"));

    const auto& cureII = find(spells, xi::Spell::CureIi);
    CHECK(cureII.Name == "cure_ii");
    CHECK(cureII.Group == xi::SpellGroup::White);
    CHECK(cureII.Family == xi::SpellFamily::Cure);
    CHECK(cureII.JobLevels.at(xi::Job::WHM) == 11);
    CHECK(!cureII.JobLevels.contains(xi::Job::BLM));
    CHECK(cureII.CastTime == 2250ms);
    CHECK(cureII.MobCastTime == 2250ms);
    CHECK(cureII.RecastTime == 5500ms);
    CHECK(cureII.Range == 20);
    CHECK(cureII.Aoe == xi::SpellAoe::RadialAcce);

    const auto& fire = find(spells, xi::Spell::Fire);
    CHECK(fire.CastTime == 500ms);
    CHECK(fire.MobCastTime == 2250ms);

    CHECK(find(spells, xi::Spell::Protectra).Aoe == xi::SpellAoe::Radial);
    CHECK(find(spells, xi::Spell::Protectra).Radius == 10.0f);
    CHECK(find(spells, xi::Spell::ValorMinuet).Aoe == xi::SpellAoe::Pianissimo);
    CHECK(find(spells, xi::Spell::FoulWaters).Aoe == xi::SpellAoe::Conal);
    CHECK(find(spells, xi::Spell::FoulWaters).Radius == 5.0f);
    CHECK(cureII.Content == xi::Content::None);
    CHECK(cureII.Message == xi::MsgBasic::MagicRecoversHp);
    CHECK(cureII.MagicBurstMessage == xi::MsgBasic::MagicRecoversHp);
    CHECK((cureII.Targets & xi::TargetType::Self) == xi::TargetType::Self);

    const auto& venomShell = find(spells, xi::Spell::VenomShell);
    CHECK(venomShell.Group == xi::SpellGroup::Blue);
    CHECK(venomShell.MpCost == 86);
    CHECK(venomShell.CastTime == 3000ms);
    CHECK(venomShell.Element == xi::Element::Water);
    CHECK(venomShell.Aoe == xi::SpellAoe::Radial);

    const auto& shantotto = find(spells, xi::Spell::Shantotto);
    CHECK(shantotto.Group == xi::SpellGroup::Trust);

    CHECK(find(spells, xi::Spell::RecallJugner).Name == "recall_jugner");
    CHECK(find(spells, xi::Spell::ThousandNeedles).Name == "thousand_needles");
    CHECK(find(spells, xi::Spell::HonorMarch).Name == "honor_march");
}

TEST_CASE("spells: reads blue magic data", "[data][spell]")
{
    const auto spells = SpellsDataset::decode(slurp("data/spells.yaml"));

    const auto& goblinRush = find(spells, xi::Spell::GoblinRush).BlueMagic;
    REQUIRE(goblinRush);
    CHECK(goblinRush->LearnedFrom == std::vector{ xi::MobSkill::GoblinRush });
    CHECK(goblinRush->SetPoints == 3);
    CHECK(goblinRush->Trait == xi::Trait::SkillchainBonus);
    CHECK(goblinRush->TraitPoints == 6);
    CHECK(goblinRush->Skillchain == std::vector{ xi::SkillchainType::Fusion, xi::SkillchainType::Impaction });
    CHECK(goblinRush->Mods.size() == 3);

    const auto& heavyStrike = find(spells, xi::Spell::HeavyStrike).BlueMagic;
    REQUIRE(heavyStrike);
    CHECK(heavyStrike->TraitPoints == 4);
    CHECK(heavyStrike->Knockback == Knockback::Level4);

    CHECK_FALSE(find(spells, xi::Spell::CureIi).BlueMagic);
}

TEST_CASE("spells: every blue spell that can be set has a cost", "[data][spell]")
{
    const auto spells = SpellsDataset::decode(slurp("data/spells.yaml"));

    for (const auto& spell : spells)
    {
        if (spell.Group == xi::SpellGroup::Blue && spell.Requirements != xi::SpellRequirement::UnbridledLearning)
        {
            INFO(spell.Name);
            REQUIRE(spell.BlueMagic);
            CHECK(spell.BlueMagic->SetPoints > 0);
        }
    }

    CHECK(find(spells, xi::Spell::GlutinousDart).BlueMagic->SetPoints == 2);
    CHECK(find(spells, xi::Spell::TenebralCrush).BlueMagic->SetPoints == 8);
}

TEST_CASE("spells: blue magic only counts toward traits that blue magic gives", "[data][spell]")
{
    const auto spells = SpellsDataset::decode(slurp("data/spells.yaml"));
    const auto traits = xi::data::datasets::traits::Dataset::decode(slurp("data/traits.yaml"));

    for (const auto& spell : spells)
    {
        if (spell.BlueMagic && spell.BlueMagic->Trait != xi::Trait::None)
        {
            INFO(spell.Name);
            CHECK(std::ranges::contains(traits.Blue, spell.BlueMagic->Trait, &xi::data::BlueTraitData::Category));
        }
    }
}

TEST_CASE("spells: bad blue magic data is rejected", "[data][spell]")
{
    const auto patch = GENERATE(
        "spells: {cure_ii: {blue_magic: {set_points: 1}}}",
        "spells: {venom_shell: {blue_magic: {learned_from: [goblin_rush]}}}",
        "spells: {venom_shell: {blue_magic: {trait: null, trait_points: 6}}}",
        "spells: {venom_shell: {blue_magic: {knockback: 8}}}");
    const auto modules = std::array{ std::string{ patch } };

    INFO(patch);
    CHECK_THROWS(SpellsDataset::decode(xi::data::mergeYaml(slurp("data/spells.yaml"), modules)));
}
