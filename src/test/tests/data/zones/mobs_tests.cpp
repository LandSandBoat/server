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

// Invariants LoadMOBList relies on, checked against West Ronfaure.

#include "data/enums/item.h"
#include "data/enums/mob_skill.h"
#include "data/enums/mob_skill_list.h"
#include "data/enums/mob_spell_list.h"
#include "data/enums/spell.h"
#include "map/data/datasets/zones/mobs/dataset.h"
#include "map/data/loader.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace
{

using MobsDataset = xi::data::datasets::zones::mobs::Dataset;

auto westRonfaure() -> const xi::data::Mobs&
{
    static const auto loaded = xi::data::loadZoneFile<MobsDataset>(xi::ZoneId::WestRonfaure);
    REQUIRE(loaded.has_value());
    return *loaded;
}

auto valkurmDunes() -> const xi::data::Mobs&
{
    static const auto loaded = xi::data::loadZoneFile<MobsDataset>(xi::ZoneId::ValkurmDunes);
    REQUIRE(loaded.has_value());
    return *loaded;
}

auto spawnAt(const uint32 id) -> const xi::data::MobSpawnData&
{
    const auto& spawns = westRonfaure().Spawns;
    const auto  entry  = std::ranges::find(spawns, id, &xi::data::MobSpawnData::Id);
    REQUIRE(entry != spawns.end());
    return *entry;
}

auto templateNamed(const std::string_view name) -> const xi::data::MobTemplateData&
{
    const auto entry = westRonfaure().Templates.find(std::string{ name });
    REQUIRE(entry != westRonfaure().Templates.end());
    return entry->second;
}

} // namespace

// keyed by id in the file, so a repeat means two collapsed
TEST_CASE("mobs: every spawn in a zone has its own id", "[data][mob]")
{
    std::vector<uint32> ids;
    for (const auto& spawn : westRonfaure().Spawns)
    {
        ids.push_back(spawn.Id);
    }

    std::ranges::sort(ids);
    REQUIRE(std::ranges::adjacent_find(ids) == ids.end());
}

TEST_CASE("mobs: spawns with no template still reserve their id", "[data][mob]")
{
    const auto& spawn = spawnAt(17187301);

    REQUIRE(spawn.TemplateName.empty());
    REQUIRE(spawn.Script == "Wayward_Worm");
    REQUIRE_FALSE(spawn.Placed);
}

TEST_CASE("mobs: a spawn id carries its zone and act index", "[data][mob]")
{
    const auto& spawn = spawnAt(17186822);

    REQUIRE(((spawn.Id >> 12) & 0xFFF) == static_cast<uint32>(xi::ZoneId::WestRonfaure));
    REQUIRE(spawn.ActIndex == (17186822 & 0xFFF));
    REQUIRE(spawn.TemplateName == "Wild_Rabbit");
    REQUIRE(spawn.Placed);
}

TEST_CASE("mobs: every template a spawn names exists", "[data][mob]")
{
    const auto& mobs = westRonfaure();

    for (const auto& spawn : mobs.Spawns)
    {
        if (!spawn.TemplateName.empty())
        {
            REQUIRE(mobs.Templates.contains(spawn.TemplateName));
        }
    }
}

TEST_CASE("mobs: a template keeps its pool id and respawn", "[data][mob]")
{
    const auto& rabbit = templateNamed("Wild_Rabbit");

    REQUIRE(rabbit.Id == 4343);
    REQUIRE(rabbit.Attributes.Respawn.value_or(0) == 60);
}

TEST_CASE("mobs: loot is named inline on the template", "[data][mob]")
{
    const auto& rabbit = templateNamed("Wild_Rabbit");

    REQUIRE(rabbit.Loot.Drops.size() == 2);
    REQUIRE(rabbit.Loot.Drops[0].Item == xi::Item::SliceOfHareMeat);
    REQUIRE(rabbit.Loot.Drops[0].Chance == 150);
    REQUIRE(rabbit.Loot.Steal.size() == 1);
    REQUIRE(rabbit.Loot.Steal[0] == xi::Item::SanDorianCarrot);
    REQUIRE(rabbit.Loot.Despoil.size() == 2);
    REQUIRE(rabbit.Loot.Despoil[0].first == xi::Item::RabbitHide);
}

TEST_CASE("mobs: a roll names one item or a set, never both", "[data][mob]")
{
    const auto& mobs = westRonfaure();

    const auto weighted = std::ranges::find_if(mobs.Templates,
                                               [](const auto& entry)
                                               {
                                                   return std::ranges::any_of(entry.second.Loot.Drops,
                                                                              [](const auto& roll)
                                                                              {
                                                                                  return !roll.OneOf.empty();
                                                                              });
                                               });

    REQUIRE(weighted != mobs.Templates.end());

    for (const auto& roll : weighted->second.Loot.Drops)
    {
        if (!roll.OneOf.empty())
        {
            REQUIRE(roll.Item == xi::Item::None);
            REQUIRE(roll.OneOf.size() > 1);
        }
    }
}

TEST_CASE("mobs: slot members resolve to declared spawns", "[data][mob]")
{
    const auto& mobs = westRonfaure();

    size_t members = 0;
    for (const auto& slot : mobs.Slots)
    {
        REQUIRE_FALSE(slot.Members.empty());
        members += slot.Members.size();

        for (const auto& member : slot.Members)
        {
            REQUIRE(std::ranges::any_of(mobs.Spawns,
                                        [&member](const xi::data::MobSpawnData& spawn)
                                        {
                                            return spawn.ActIndex == member.ActIndex;
                                        }));
        }
    }

    REQUIRE(members == 165);
}

TEST_CASE("mobs: a template keeps its resist ranks", "[data][mob]")
{
    const auto& valkurm = valkurmDunes();

    const auto& fly = valkurm.Templates.at("Valkurm_Emperor");

    REQUIRE(fly.Id == 4124);
    REQUIRE(fly.Attributes.Resists.empty());

    const auto& doman = valkurm.Templates.at("Doman");

    REQUIRE(doman.Attributes.Resists.at(xi::Mod::ICE_RES_RANK) == 4);
    REQUIRE(doman.Attributes.Resists.at(xi::Mod::PARALYZE_RES_RANK) == 4);
}

TEST_CASE("mobs: a template keeps its mods and mob mods", "[data][mob]")
{
    const auto& digger = templateNamed("Goblin_Digger_near");

    REQUIRE(digger.Attributes.Mods.at(xi::Mod::VERMIN_KILLER) == 5);
    REQUIRE(digger.Attributes.MobMods.at(xi::MobMod::NoDespawn) == 1);
    REQUIRE(digger.Attributes.Links.value_or(false));
}

TEST_CASE("mobs: a template names its own spells", "[data][mob]")
{
    constexpr auto named = R"(
templates:
  Forest_Hare:
    id:      1
    species: rabbit
    spells:  [stone, stone_ii, dia]
spawns:
  17186822: { template: Forest_Hare }
)";

    const auto  records = MobsDataset::decode(named);
    const auto& hare    = records.Templates.at("Forest_Hare");

    REQUIRE(hare.Spells == std::vector<xi::data::MobSpellData>{
                               { .Spell = xi::Spell::Dia, .MinLevel = 0, .MaxLevel = 255 },
                               { .Spell = xi::Spell::Stone, .MinLevel = 0, .MaxLevel = 255 },
                               { .Spell = xi::Spell::StoneIi, .MinLevel = 0, .MaxLevel = 255 },
                           });
    REQUIRE(hare.SpellList == xi::MobSpellList::None);
}

TEST_CASE("mobs: a template's own spells can have level ranges", "[data][mob]")
{
    constexpr auto ranged = R"(
templates:
  Forest_Hare:
    id:      1
    species: rabbit
    spells:
      cure:  {min_level: 3, max_level: 13}
      dia:   {max_level: 30}
      stone: {}
spawns:
  17186822: { template: Forest_Hare }
)";

    const auto records = MobsDataset::decode(ranged);

    REQUIRE(records.Templates.at("Forest_Hare").Spells == std::vector<xi::data::MobSpellData>{
                                                              { .Spell = xi::Spell::Dia, .MinLevel = 0, .MaxLevel = 30 },
                                                              { .Spell = xi::Spell::Stone, .MinLevel = 0, .MaxLevel = 255 },
                                                              { .Spell = xi::Spell::Cure, .MinLevel = 3, .MaxLevel = 13 },
                                                          });
}

TEST_CASE("mobs: a template names a spell list", "[data][mob]")
{
    constexpr auto listed = R"(
templates:
  Forest_Hare:
    id:         1
    species:    rabbit
    spell_list: beastmen_rdm
spawns:
  17186822: { template: Forest_Hare }
)";

    const auto records = MobsDataset::decode(listed);

    REQUIRE(records.Templates.at("Forest_Hare").SpellList == xi::MobSpellList::BeastmenRdm);
}

TEST_CASE("mobs: a template names spells or a spell list, never both", "[data][mob]")
{
    constexpr auto both = R"(
templates:
  Forest_Hare:
    id:         1
    species:    rabbit
    spells:     [stone]
    spell_list: beastmen_rdm
spawns:
  17186822: { template: Forest_Hare }
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(both), std::runtime_error);
}

TEST_CASE("mobs: a spells list naming nothing is rejected", "[data][mob]")
{
    constexpr auto empty = R"(
templates:
  Forest_Hare:
    id:      1
    species: rabbit
    spells:  []
spawns:
  17186822: { template: Forest_Hare }
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(empty), std::runtime_error);
}

TEST_CASE("mobs: a template names its own skills in order", "[data][mob]")
{
    constexpr auto named = R"(
templates:
  Forest_Hare:
    id:      1
    species: rabbit
    skills:  [whirl_claws_1, foot_kick_1, dust_cloud_1]
spawns:
  17186822: { template: Forest_Hare }
)";

    const auto  records = MobsDataset::decode(named);
    const auto& hare    = records.Templates.at("Forest_Hare");

    REQUIRE(hare.Skills == std::vector{ xi::MobSkill::WhirlClaws1, xi::MobSkill::FootKick1, xi::MobSkill::DustCloud1 });
    REQUIRE(hare.SkillList == 0);
}

TEST_CASE("mobs: a template names skills or a skill list, never both", "[data][mob]")
{
    constexpr auto both = R"(
templates:
  Forest_Hare:
    id:         1
    species:    rabbit
    skills:     [foot_kick_1]
    skill_list: rabbit
spawns:
  17186822: { template: Forest_Hare }
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(both), std::runtime_error);
}

TEST_CASE("mobs: a template names its skill list", "[data][mob]")
{
    constexpr auto named = R"(
templates:
  Forest_Hare:
    id:         1
    species:    rabbit
    skill_list: rabbit
spawns:
  17186822: { template: Forest_Hare }
)";

    constexpr auto unknown = R"(
templates:
  Forest_Hare:
    id:         1
    species:    rabbit
    skill_list: not_a_skill_list
spawns:
  17186822: { template: Forest_Hare }
)";

    REQUIRE(MobsDataset::decode(named).Templates.at("Forest_Hare").SkillList == std::to_underlying(xi::MobSkillList::Rabbit));
    REQUIRE_THROWS(MobsDataset::decode(unknown));
}

TEST_CASE("mobs: a skills list naming nothing or a skill twice is rejected", "[data][mob]")
{
    constexpr auto empty = R"(
templates:
  Forest_Hare:
    id:      1
    species: rabbit
    skills:  []
spawns:
  17186822: { template: Forest_Hare }
)";

    constexpr auto twice = R"(
templates:
  Forest_Hare:
    id:      1
    species: rabbit
    skills:  [foot_kick_1, foot_kick_1]
spawns:
  17186822: { template: Forest_Hare }
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(empty), std::runtime_error);
    REQUIRE_THROWS_AS(MobsDataset::decode(twice), std::runtime_error);
}

TEST_CASE("mobs: a template names the title its kill grants", "[data][mob]")
{
    constexpr auto titled = R"(
templates:
  Warchief_Vatgit:
    id:      1
    species: orc
    title:   warchief_wrecker
  Forest_Hare:
    id:      2
    species: rabbit
spawns:
  17186822: { template: Warchief_Vatgit }
  17186823: { template: Forest_Hare }
)";

    const auto records = MobsDataset::decode(titled);

    REQUIRE(records.Templates.at("Warchief_Vatgit").Title == xi::Title::WarchiefWrecker);
    REQUIRE(records.Templates.at("Forest_Hare").Title == xi::Title::None);
}

TEST_CASE("mobs: an unknown title is rejected", "[data][mob]")
{
    constexpr auto unknownTitle = R"(
templates:
  Warchief_Vatgit:
    id:      1
    species: orc
    title:   warchief_wreckers
spawns:
  17186822: { template: Warchief_Vatgit }
)";

    REQUIRE_THROWS(MobsDataset::decode(unknownTitle));
}

TEST_CASE("mobs: a spawn naming an unknown template is rejected", "[data][mob]")
{
    constexpr auto unknownTemplate = R"(
templates: {}
spawns:
  17186822: { template: Missing_Template, script: Test }
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(unknownTemplate), std::runtime_error);
}

TEST_CASE("mobs: a slot naming an undeclared spawn is rejected", "[data][mob]")
{
    constexpr auto danglingSlot = R"(
templates: {}
spawns:
  17186822: { script: Test }
slots:
  - members:
      17186999: {}
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(danglingSlot), std::runtime_error);
}

TEST_CASE("mobs: a loot chance is a named rate or its own percentage", "[data][mob]")
{
    constexpr auto rates = R"(
templates:
  Forest_Hare:
    id: 1
    species: rabbit
    loot:
      drops:
        - chance: very_rare
          item: slice_of_hare_meat
        - chance: 2.5
          item: rabbit_hide
        - chance: 100
          item: giant_femur
spawns: {}
)";

    const auto  records = MobsDataset::decode(rates);
    const auto& drops   = records.Templates.at("Forest_Hare").Loot.Drops;
    REQUIRE(drops[0].Chance == 10);
    REQUIRE(drops[1].Chance == 25);
    REQUIRE(drops[2].Chance == 1000);

    constexpr auto tooLikely = R"(
templates:
  Forest_Hare:
    id: 1
    species: rabbit
    loot:
      drops:
        - chance: 150
          item: slice_of_hare_meat
spawns: {}
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(tooLikely), std::runtime_error);
}

TEST_CASE("mobs: a one_of shares the roll evenly or by percentage", "[data][mob]")
{
    constexpr auto both = R"(
templates:
  Forest_Hare:
    id: 1
    species: rabbit
    loot:
      drops:
        - chance: rare
          one_of: [slice_of_hare_meat, rabbit_hide, none]
        - chance: rare
          one_of:
            giant_femur:        62.5
            slice_of_hare_meat: 37.5
spawns: {}
)";

    const auto  records = MobsDataset::decode(both);
    const auto& drops   = records.Templates.at("Forest_Hare").Loot.Drops;

    // an even split carries no weights
    REQUIRE(drops[0].OneOf == std::vector<std::pair<xi::Item, uint16>>{ { xi::Item::SliceOfHareMeat, 1 }, { xi::Item::RabbitHide, 1 }, { xi::Item::None, 1 } });

    // percentages become basis points, 10000 to the roll
    REQUIRE(drops[1].OneOf == std::vector<std::pair<xi::Item, uint16>>{ { xi::Item::GiantFemur, 6250 }, { xi::Item::SliceOfHareMeat, 3750 } });

    constexpr auto shortOfWhole = R"(
templates:
  Forest_Hare:
    id: 1
    species: rabbit
    loot:
      drops:
        - chance: rare
          one_of:
            giant_femur:        60
            slice_of_hare_meat: 30
spawns: {}
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(shortOfWhole), std::runtime_error);
}

TEST_CASE("mobs: a slot cannot allocate more than the whole roll", "[data][mob]")
{
    constexpr auto overAllocated = R"(
templates: {}
spawns:
  17186822: { script: Placeholder }
  17186823: { script: Notorious }
slots:
  - members:
      17186822: {chance: 60}
      17186823: {chance: 60}
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(overAllocated), std::runtime_error);
}

TEST_CASE("mobs: a weighted member keeps its chance and cooldown", "[data][mob]")
{
    constexpr auto lottery = R"(
templates: {}
spawns:
  17186822: { script: Damselfly }
  17186823: { script: Valkurm_Emperor }
slots:
  - members:
      17186822: {}
      17186823: {chance: 10, cooldown: 28800}
)";

    const auto records = MobsDataset::decode(lottery);
    REQUIRE(records.Slots.size() == 1);

    const auto& members = records.Slots.front().Members;
    REQUIRE(members.size() == 2);

    const auto notorious = std::ranges::find(members, 10, &xi::data::MobSlotMemberData::Chance);
    REQUIRE(notorious != members.end());
    REQUIRE(notorious->Cooldown == 28800);
}

TEST_CASE("mobs: a spawn overrides its template's attributes", "[data][mob]")
{
    constexpr auto perSpawn = R"(
templates:
  Orcish_Fodder:
    id: 1
    species: rabbit
    attributes:
      render:
        look: { type: standard, model: 1 }
      spawn: {respawn: 300}
spawns:
  17186822:
    template: Orcish_Fodder
    at: [1.0, 2.0, 3.0]
  17186823:
    template: Orcish_Fodder
    at: [1.0, 2.0, 3.0]
    attributes:
      spawn:
        respawn: 900
        window: {start: 20, end: 6}
)";

    const auto records = MobsDataset::decode(perSpawn);
    REQUIRE(records.Spawns.size() == 2);

    // first inherits the respawn, second replaces it and adds a window
    const auto inherited  = std::ranges::find(records.Spawns, 17186822u, &xi::data::MobSpawnData::Id);
    const auto overridden = std::ranges::find(records.Spawns, 17186823u, &xi::data::MobSpawnData::Id);
    REQUIRE(inherited != records.Spawns.end());
    REQUIRE(overridden != records.Spawns.end());

    REQUIRE_FALSE(inherited->Attributes.Respawn.has_value());
    REQUIRE(overridden->Attributes.Respawn.value_or(0) == 900);
    REQUIRE(overridden->Attributes.SpawnWindow.has_value());
    REQUIRE(overridden->Attributes.SpawnWindow->first == 20);
}

TEST_CASE("mobs: a spawn names one region or several", "[data][mob]")
{
    constexpr auto regions = R"(
templates:
  Wild_Rabbit:
    id: 1
    species: rabbit
    attributes:
      render:
        look: { type: standard, model: 1 }
spawns:
  17186862:
    template: Wild_Rabbit
    region: e_46
  17186863:
    template: Wild_Rabbit
    region: [e_46, e_47]
)";

    const auto records = MobsDataset::decode(regions);
    REQUIRE(records.Spawns.size() == 2);

    const auto one  = std::ranges::find(records.Spawns, 17186862u, &xi::data::MobSpawnData::Id);
    const auto many = std::ranges::find(records.Spawns, 17186863u, &xi::data::MobSpawnData::Id);
    REQUIRE(one != records.Spawns.end());
    REQUIRE(many != records.Spawns.end());

    REQUIRE(one->Placed);
    REQUIRE(one->Regions == std::vector<std::string>{ "e_46" });
    REQUIRE(many->Regions == std::vector<std::string>{ "e_46", "e_47" });
}

TEST_CASE("mobs: a spawn listing no regions is rejected", "[data][mob]")
{
    constexpr auto empty = R"(
templates:
  Wild_Rabbit:
    id:      1
    species: rabbit
spawns:
  17186862: { template: Wild_Rabbit, region: [] }
)";

    REQUIRE_THROWS_AS(MobsDataset::decode(empty), std::runtime_error);
}
