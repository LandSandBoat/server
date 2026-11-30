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

#include "common/enum_traits.h"
#include "data/enums/detects.h"
#include "data/enums/zone.h"
#include "map/data/datasets/catalog.h"
#include "map/data/datasets/ecosystems/dataset.h"
#include "map/data/datasets/status_effects/dataset.h"
#include "map/data/datasets/zones/mobs/dataset.h"
#include "map/data/yaml/merge.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

using EcosystemsDataset   = xi::data::datasets::ecosystems::Dataset;
using MobsDataset         = xi::data::datasets::zones::mobs::Dataset;
using StatusEffectDataset = xi::data::datasets::status_effects::Dataset;

TEST_CASE("data binding: modules keep sparse-map and list-replacement semantics", "[data][binding]")
{
    const std::string              core = R"(
status_effects:
  sample:
    id: 42
    flags:
      - damage
      - death
    min_duration: 5
)";
    const std::vector<std::string> modules{ R"(
status_effects:
  sample:
    flags:
      - no_cancel
)" };

    const auto  decoded = StatusEffectDataset::decode(xi::data::mergeYaml(core, modules));
    const auto& sample  = decoded.at(42);
    CHECK(sample.MinDuration == 5);
    CHECK(sample.Flags == xi::StatusEffectFlag::NoCancel);

    const std::string              ecosystemsCore = R"(
ecosystems:
  module_ecosystem:
    id: 250
    attributes:
      element: fire
      detects:
        - sight
        - hearing
      speed: 40
)";
    const std::vector<std::string> ecosystemsModules{ R"(
ecosystems:
  module_ecosystem:
    attributes:
      detects:
        - hearing
      speed: 32
)" };

    const auto  ecosystems = EcosystemsDataset::decode(xi::data::mergeYaml(ecosystemsCore, ecosystemsModules));
    const auto& attributes = ecosystems.at(static_cast<xi::Ecosystem>(250)).MobAttributes;
    CHECK(attributes.Element == xi::Element::Fire);
    CHECK(attributes.Detects == xi::Detects::Hearing);
    CHECK(attributes.Speed == 32);
}

TEST_CASE("data binding: zone patches preserve numeric mapping keys", "[data][binding]")
{
    const std::vector<std::string> modules{
        "modules/era/data/abyssea/advanced_job_quest/zones/korroloka_tunnel/mobs.yaml"
    };
    const auto records = MobsDataset::decode(xi::data::loadMergedYaml("data/zones/korroloka_tunnel/mobs.yaml", modules));

    for (const auto id : { 17486187U, 17486188U, 17486189U })
    {
        const auto patched = std::ranges::find(records.Spawns, id, &xi::data::MobSpawnData::Id);
        REQUIRE(patched != records.Spawns.end());
        CHECK(patched->MinLevel == 32);
        CHECK(patched->MaxLevel == 32);
    }

    const auto& attributes = records.Templates.at("Korroloka_Leech").Attributes;
    REQUIRE(attributes.Stats.has_value());
    CHECK(attributes.Stats->HP == 900);
}

TEST_CASE("data binding: runtime decoding is strict", "[data][binding]")
{
    CHECK_THROWS(StatusEffectDataset::decode(R"(
status_effects:
  sample:
    id: 42
    surprise: true
)"));

    CHECK_THROWS(StatusEffectDataset::decode(R"(
status_effects:
  sample:
    name: missing_id
)"));

    CHECK_THROWS(StatusEffectDataset::decode(R"(
status_effects:
  sample:
    id: 42
    element: definitely_not_an_element
)"));

    CHECK_THROWS(StatusEffectDataset::decode(R"(
status_effects:
  ko:
    id: 1
)"));

    CHECK_THROWS(StatusEffectDataset::decode(R"(
status_effects:
  invalid-name:
    id: 42
)"));

    CHECK_THROWS(StatusEffectDataset::decode(R"(
status_effects:
  sample:
    id: 42
    flags:
      - damage
      - damage
)"));

    CHECK_THROWS(EcosystemsDataset::decode(R"(
ecosystems:
  module_ecosystem:
    id: 250
    families:
      module_family:
        id: 0
)"));

    CHECK_THROWS(EcosystemsDataset::decode(R"(
ecosystems:
  module_ecosystem:
    id: 250
    speed: 32
)"));

    CHECK_THROWS(EcosystemsDataset::decode(R"(
ecosystems:
  module_ecosystem:
    id: 250
    attributes:
      stats:
        intelligence: a
)"));
}

TEST_CASE("data binding: explicit null clears optional values", "[data][binding]")
{
    const auto base = StatusEffectDataset::decode(xi::data::mergeYaml(R"(
status_effects:
  sample:
    id: 42
    name: null
    min_duration: null
)",
                                                                      {}));
    CHECK(base.at(42).Name == "sample");
    CHECK(base.at(42).MinDuration == 0);

    const std::vector<std::string> modules{ R"(
status_effects:
  sample:
    min_duration: null
)" };
    const auto                     overlaid = StatusEffectDataset::decode(xi::data::mergeYaml(R"(
status_effects:
  sample:
    id: 42
    min_duration: 5
)",
                                                                                              modules));
    CHECK(overlaid.at(42).MinDuration == 0);

    const std::vector<std::string> ecosystemsModules{ R"(
ecosystems:
  module_ecosystem:
    attributes: null
)" };
    const auto                     ecosystems = EcosystemsDataset::decode(xi::data::mergeYaml(R"(
ecosystems:
  module_ecosystem:
    id: 250
    attributes:
      speed: 32
)",
                                                                                              ecosystemsModules));
    CHECK_FALSE(ecosystems.at(static_cast<xi::Ecosystem>(250)).MobAttributes.Speed.has_value());
}

TEST_CASE("data binding: numeric IDs are authoritative and unique", "[data][binding]")
{
    CHECK_THROWS(StatusEffectDataset::decode(R"(
status_effects:
  first:
    id: 42
  second:
    id: 42
)"));

    const auto ecosystems = EcosystemsDataset::decode(R"(
ecosystems:
  module_defined_name:
    id: 250
    attributes:
      speed: 0
      charmable: false
      element: none
    families:
      another_module_name:
        id: 65000
        species:
          final_module_name:
            id: 64999
            attributes:
              detects:
                - hearing
      second_module_name:
        id: 64998
)");

    const auto  ecosystemId = static_cast<xi::Ecosystem>(250);
    const auto  familyId    = static_cast<xi::Family>(65000);
    const auto  speciesId   = static_cast<xi::Species>(64999);
    const auto& ecosystem   = ecosystems.at(ecosystemId);
    REQUIRE(ecosystem.MobAttributes.Speed.has_value());
    CHECK(*ecosystem.MobAttributes.Speed == 0);
    REQUIRE(ecosystem.MobAttributes.Charmable.has_value());
    CHECK_FALSE(*ecosystem.MobAttributes.Charmable);
    REQUIRE(ecosystem.MobAttributes.Element.has_value());
    CHECK(*ecosystem.MobAttributes.Element == xi::Element::None);
    CHECK(ecosystem.Families.size() == 2);
    CHECK(ecosystem.Families.at(familyId).Species.at(speciesId).MobAttributes.Detects == xi::Detects::Hearing);

    CHECK_THROWS(EcosystemsDataset::decode(R"(
ecosystems:
  first:
    id: 1
  second:
    id: 1
)"));
}

TEST_CASE("data binding: every stat-rank field resolves by name", "[data][binding]")
{
    const auto ecosystems = EcosystemsDataset::decode(R"(
ecosystems:
  module_ecosystem:
    id: 250
    attributes:
      stats:
        str: a
        dex: b
        vit: c
        agi: d
        int: e
        mnd: f
        chr: g
        def: a
        eva: b
        att: c
        acc: d
)");

    const auto& overrides = ecosystems.at(static_cast<xi::Ecosystem>(250)).MobAttributes;
    REQUIRE(overrides.Stats.has_value());
    const auto& ranks = *overrides.Stats;
    CHECK(ranks.Str == xi::StatRank::A);
    CHECK(ranks.Dex == xi::StatRank::B);
    CHECK(ranks.Vit == xi::StatRank::C);
    CHECK(ranks.Agi == xi::StatRank::D);
    CHECK(ranks.Int == xi::StatRank::E);
    CHECK(ranks.Mnd == xi::StatRank::F);
    CHECK(ranks.Chr == xi::StatRank::G);
    CHECK(ranks.Def == xi::StatRank::A);
    CHECK(ranks.Eva == xi::StatRank::B);
    CHECK(ranks.Att == xi::StatRank::C);
    CHECK(ranks.Acc == xi::StatRank::D);
}

TEST_CASE("data binding: era zone patches load over core data", "[data][binding]")
{
    std::size_t files = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator("modules/era/data"))
    {
        const auto& path = entry.path();
        if (!entry.is_regular_file() || path.parent_path().parent_path().filename() != "zones")
        {
            continue;
        }

        INFO(path.generic_string());
        const auto zone     = path.parent_path().filename().string();
        const auto corePath = "data/zones/" + zone + "/" + path.filename().string();
        bool       known    = false;

        xi::data::datasets::ZoneCatalog::forEach(
            [&]<class Dataset>(std::type_identity<Dataset>)
            {
                if (path.stem().string() != Dataset::kDataPath)
                {
                    return;
                }

                known = true;
                const std::vector<std::string> modules{ path.generic_string() };
                const auto                     patched = Dataset::decode(xi::data::loadMergedYaml(corePath, modules));
                if constexpr (requires { Dataset::verifyZone(patched, xi::ZoneId{}); })
                {
                    Dataset::verifyZone(patched, xi::data::EnumTraits<xi::ZoneId>::fromName(zone));
                }
            });

        CHECK(known);
        ++files;
    }

    REQUIRE(files > 0);
}

TEST_CASE("data binding: older era drop lists keep newer removals", "[data][binding]")
{
    // init.txt order, newest first. Drops lists replace whole, so a later folder's list must keep what an earlier one removed.
    const std::vector<std::string> folders{ "tvr", "rov", "soa", "abyssea", "wotg" };

    std::set<std::string> zones;
    for (const auto& folder : folders)
    {
        for (const auto& entry : std::filesystem::directory_iterator("modules/era/data/" + folder + "/mob_droplist_removal/zones"))
        {
            zones.insert(entry.path().filename().string());
        }
    }

    const auto sameRoll = [](const xi::data::LootRollData& a, const xi::data::LootRollData& b)
    {
        return std::tie(a.Chance, a.Item, a.OneOf) == std::tie(b.Chance, b.Item, b.OneOf);
    };

    std::size_t shared = 0;
    for (const auto& zone : zones)
    {
        const auto corePath = "data/zones/" + zone + "/mobs.yaml";
        const auto core     = MobsDataset::decode(xi::data::loadMergedYaml(corePath, {}));

        const auto zoneFile = "/mob_droplist_removal/zones/" + zone + "/mobs.yaml";

        std::map<std::string, std::vector<std::vector<xi::data::LootRollData>>> lists;
        for (const auto& folder : folders)
        {
            const auto path = std::string("modules/era/data/").append(folder).append(zoneFile);
            if (!std::filesystem::exists(path))
            {
                continue;
            }

            const std::vector<std::string> modules{ path };
            const auto                     patched = MobsDataset::decode(xi::data::loadMergedYaml(corePath, modules));
            for (const auto& [name, tpl] : patched.Templates)
            {
                const auto& drops = tpl.Loot.Drops;
                if (!std::ranges::equal(drops, core.Templates.at(name).Loot.Drops, sameRoll))
                {
                    lists[name].push_back(drops);
                }
            }
        }

        for (const auto& [name, versions] : lists)
        {
            if (versions.size() < 2)
            {
                continue;
            }

            INFO(zone << " " << name);
            ++shared;
            for (std::size_t i = 1; i < versions.size(); ++i)
            {
                const auto& newer = versions[i - 1];
                const auto& older = versions[i];

                std::size_t next = 0;
                for (const auto& roll : newer)
                {
                    if (next < older.size() && sameRoll(roll, older[next]))
                    {
                        ++next;
                    }
                }

                CHECK(next == older.size());
            }
        }
    }

    REQUIRE(shared > 0);
}
