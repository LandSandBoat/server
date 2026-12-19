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
#include "data/enums/mod.h"
#include "data/enums/species.h"
#include "data/enums/spell.h"
#include "data/enums/spell_group.h"
#include "map/data/datasets/spells/dataset.h"
#include "map/data/datasets/trusts/dataset.h"
#include "map/data/yaml/merge.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

namespace
{

using SpellsDataset = xi::data::datasets::spells::Dataset;
using TrustsDataset = xi::data::datasets::trusts::Dataset;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto find(const std::vector<xi::data::TrustData>& trusts, const xi::Spell id) -> const xi::data::TrustData&
{
    const auto trust = std::ranges::find(trusts, id, &xi::data::TrustData::Id);
    REQUIRE(trust != trusts.end());
    return *trust;
}

auto rejects(const std::string& entry) -> bool
{
    try
    {
        TrustsDataset::decode(xi::data::mergeYaml(slurp("data/trusts.yaml"), std::array{ "trusts:\n" + entry }));
    }
    catch (const std::exception&)
    {
        return true;
    }

    return false;
}

} // namespace

TEST_CASE("trusts: read from data/trusts.yaml", "[data][trusts]")
{
    const auto trusts = TrustsDataset::decode(slurp("data/trusts.yaml"));

    REQUIRE(std::ranges::is_sorted(trusts, {}, &xi::data::TrustData::Id));

    const auto& shantotto = find(trusts, xi::Spell::Shantotto);
    CHECK(shantotto.Name == "shantotto");
    CHECK(shantotto.DisplayName == "Shantotto");
    CHECK(shantotto.Species == xi::Species::Tarutaru);
    CHECK(shantotto.MessagePage == 0);
    CHECK(!shantotto.Passive);
    CHECK(shantotto.Attributes.DamageMultiplier == 40);
    CHECK(std::ranges::contains(shantotto.Spells, xi::data::MobSpellData{ .Spell = xi::Spell::Fire, .MinLevel = 13, .MaxLevel = 255 }));
    CHECK(shantotto.Skills.empty());

    const auto& naji = find(trusts, xi::Spell::Naji);
    CHECK(naji.MessagePage == 1);
    CHECK(naji.Spells.empty());
    CHECK(naji.Skills == std::vector{ xi::MobSkill::BurningBlade1, xi::MobSkill::RedLotusBlade1, xi::MobSkill::VorpalBlade1 });

    const auto& karahaBaruha = find(trusts, xi::Spell::KarahaBaruha);
    CHECK(karahaBaruha.Attributes.Mods.at(xi::Mod::HPP) == -10);
    CHECK(karahaBaruha.Attributes.Mods.at(xi::Mod::MPP) == 20);

    CHECK(find(trusts, xi::Spell::Sakura).Passive);
    CHECK(find(trusts, xi::Spell::ShantottoIi).MessagePage == 112);
}

TEST_CASE("trusts: no missing entries or scripts", "[data][trusts]")
{
    const auto trusts = TrustsDataset::decode(slurp("data/trusts.yaml"));
    const auto spells = SpellsDataset::decode(slurp("data/spells.yaml"));

    std::set<xi::Spell> trustSpells;
    for (const auto& spell : spells)
    {
        if (spell.Group == xi::SpellGroup::Trust)
        {
            trustSpells.insert(spell.Id);
        }
    }

    CHECK(trusts.size() == trustSpells.size());

    std::set<uint8> pages;
    for (const auto& trust : trusts)
    {
        INFO("trust " << trust.Name);
        CHECK(trustSpells.contains(trust.Id));
        CHECK(std::filesystem::exists("scripts/actions/spells/trust/" + trust.Name + ".lua"));
        CHECK(pages.insert(trust.MessagePage).second);
    }
}

TEST_CASE("trusts: rejects bad entries", "[data][trusts]")
{
    CHECK(rejects("  not_a_trust:\n    name: Nobody\n    species: humes\n    message_page: 0\n"));
    CHECK(rejects("  naji:\n    species: null\n"));
    CHECK(rejects("  naji:\n    message_page: null\n"));
    CHECK(rejects("  naji:\n    attributes: {stats: {hp: 100}}\n"));
    CHECK(rejects("  naji:\n    spell_list: trust_zeid\n"));
    CHECK(rejects("  naji:\n    skill_list: trust_lion_ii\n"));
    CHECK(rejects("  naji:\n    spells: []\n"));
    CHECK(rejects("  naji:\n    skills: [burning_blade_1, burning_blade_1]\n"));
}
