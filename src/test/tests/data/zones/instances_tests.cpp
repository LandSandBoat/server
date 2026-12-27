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

#include "data/enums/zone.h"
#include "data/enums/zone_overlay.h"
#include "map/data/datasets/zones/instances/dataset.h"
#include "map/data/loader.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <string_view>

namespace
{

using InstancesDataset = xi::data::datasets::zones::instances::Dataset;
using MobsDataset      = xi::data::datasets::zones::mobs::Dataset;
using NpcsDataset      = xi::data::datasets::zones::npcs::Dataset;

auto findInstance(const xi::data::Instances& instances, std::string_view name) -> const xi::data::InstanceData&
{
    const auto found = std::ranges::find(instances, name, &xi::data::InstanceData::Name);
    REQUIRE(found != instances.end());
    return *found;
}

} // namespace

TEST_CASE("instances: settings", "[data][instance]")
{
    const auto instances = xi::data::loadZoneFile<InstancesDataset>(xi::ZoneId::NyzulIsle);
    REQUIRE(instances.has_value());

    const auto& darkness = findInstance(*instances, "path_of_darkness");
    CHECK(darkness.Entrance == xi::ZoneId::AlzadaalUnderseaRuins);
    CHECK(darkness.TimeLimit == 30);
    CHECK(darkness.Start.x == 500.0f);
    CHECK(darkness.Start.rotation == 192);
    CHECK(darkness.Music.Day == 143);

    CHECK_FALSE(findInstance(*instances, "nyzul_isle_investigation").Music.Day.has_value());
}

TEST_CASE("instances: names take every placed entity, ids take some", "[data][instance]")
{
    const auto instances = xi::data::loadZoneFile<InstancesDataset>(xi::ZoneId::Periqia);
    const auto mobs      = xi::data::loadZoneFile<MobsDataset>(xi::ZoneId::Periqia);
    const auto npcs      = xi::data::loadZoneFile<NpcsDataset>(xi::ZoneId::Periqia);
    REQUIRE((instances && mobs && npcs));

    const auto& seagull = findInstance(*instances, "seagull_grounded");
    const auto  picked  = xi::data::pickMobs(seagull, *mobs);
    CHECK(picked.size() == 18);
    CHECK(std::ranges::count(picked, "Periqia_Pugil", &xi::data::MobSpawnData::Script) == 5);
    CHECK(xi::data::pickNpcs(seagull, *npcs).size() == 16);
    CHECK(xi::data::pickMobs(findInstance(*instances, "requiem"), *mobs).size() == 23);
}

TEST_CASE("instances: every listed entity exists", "[data][instance]")
{
    for (const auto& [key, zoneId] : xi::data::EnumTraits<xi::ZoneId>::kEntries)
    {
        const auto instances = xi::data::loadZoneFile<InstancesDataset>(zoneId);
        if (!instances)
        {
            continue;
        }

        for (const auto& instance : *instances)
        {
            const auto mobs = xi::data::loadZoneFile<MobsDataset>(zoneId, instance.Overlay);
            const auto npcs = xi::data::loadZoneFile<NpcsDataset>(zoneId, instance.Overlay);
            INFO(key << " " << instance.Name);
            CHECK_NOTHROW(xi::data::pickMobs(instance, mobs.value_or(xi::data::Mobs{})));
            CHECK_NOTHROW(xi::data::pickNpcs(instance, npcs.value_or(xi::data::Npcs{})));
        }
    }
}

TEST_CASE("instances: rejects bad entries", "[data][instance]")
{
    CHECK_THROWS(InstancesDataset::decode(R"(
instances:
  twice:
    entrance: caedarva_mire
    time_limit: 30
    start: [1, 2, 3]
    mobs: [Crab, Crab]
)"));

    CHECK_THROWS(InstancesDataset::decode(R"(
instances:
  no_ids:
    entrance: caedarva_mire
    time_limit: 30
    start: [1, 2, 3]
    mobs:
      - Crab: []
)"));

    const auto unknown = InstancesDataset::decode(R"(
instances:
  unknown_name:
    entrance: caedarva_mire
    time_limit: 30
    start: [1, 2, 3]
    mobs: [Crab]
)");
    CHECK_THROWS(xi::data::pickMobs(unknown.front(), {}));

    CHECK_THROWS(InstancesDataset::decode(R"(
instances:
  no_time_limit:
    entrance: caedarva_mire
    start: [1, 2, 3]
)"));

    CHECK_THROWS(InstancesDataset::decode(R"(
instances:
  zero_time_limit:
    entrance: caedarva_mire
    time_limit: 0
    start: [1, 2, 3]
)"));
}

TEST_CASE("overlays: every one has a zone", "[data][instance]")
{
    size_t overlays = 0;
    for (const auto& [key, zoneId] : xi::data::EnumTraits<xi::ZoneId>::kEntries)
    {
        for (const auto overlay : xi::data::zoneOverlays(zoneId))
        {
            INFO(key << " " << xi::data::EnumTraits<xi::ZoneOverlay>::toName(overlay));
            const auto npcs = xi::data::loadZoneFile<NpcsDataset>(zoneId, overlay);
            REQUIRE(npcs.has_value());
            REQUIRE_FALSE(npcs->empty());
            CHECK(npcs->front().Id >> 12 == (0x1000 | static_cast<uint32>(overlay)));
            ++overlays;
        }
    }

    CHECK(overlays == xi::data::EnumTraits<xi::ZoneOverlay>::kEntries.size() - 1);
}

TEST_CASE("overlays: an instance reads the entities of its overlay", "[data][instance]")
{
    const auto  instances = InstancesDataset::decode(R"(
instances:
  sanitization_alpha:
    entrance: rolanberry_fields
    overlay: sanitization_alpha
    time_limit: 30
    start: [1, 2, 3]
    mobs: [Bomb]
    npcs:
      - Lockbox
      - Triggered_Bomb: [20873364]
)");
    const auto& instance  = instances.front();
    CHECK(instance.Overlay == xi::ZoneOverlay::SanitizationAlpha);
    CHECK_NOTHROW(InstancesDataset::verifyZone(instances, xi::ZoneId::EverbloomHollow));

    const auto npcs = xi::data::loadZoneFile<NpcsDataset>(xi::ZoneId::EverbloomHollow, instance.Overlay);
    REQUIRE(npcs.has_value());
    CHECK(xi::data::pickNpcs(instance, *npcs).size() == 2);

    const auto mobs = MobsDataset::decode(R"(
templates:
  Bomb:
    id: 1
    species: bomb
spawns:
  20873217: { template: Bomb, at: [1, 2, 3], level: [75, 75] }
)");
    CHECK(xi::data::pickMobs(instance, mobs).size() == 1);
}
