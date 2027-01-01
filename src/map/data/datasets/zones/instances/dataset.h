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

#pragma once

#include "common/cbasetypes.h"
#include "common/types/maybe.h"
#include "common/types/position.h"
#include "data/datasets/zones/mobs/dataset.h"
#include "data/datasets/zones/npcs/dataset.h"
#include "data/enums/zone.h"
#include "data/enums/zone_overlay.h"

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace xi::data
{

struct InstanceEntityData
{
    std::string         Name;
    std::vector<uint32> Ids; // empty takes every placed entity with this name
};

// Where players arrive when they leave.
struct InstanceExitData
{
    xi::ZoneId Zone{};
    position_t At{};
};

using InstanceGroups = std::map<std::string, std::vector<InstanceEntityData>>;

struct InstanceData
{
    std::string                     Name;
    xi::ZoneId                      Entrance{}; // where players come from
    Maybe<InstanceExitData>         Exit;
    xi::ZoneOverlay                 Overlay{};   // None uses the zone's own entities
    uint8                           TimeLimit{}; // minutes
    position_t                      Start{};
    bool                            KeepsBuffs{};
    Maybe<uint16>                   Music; // in every slot. Without it, the zone's music plays
    std::vector<InstanceEntityData> Mobs;
    std::vector<InstanceEntityData> Npcs;
    InstanceGroups                  Groups; // more mobs, by the name of their group
    std::map<std::string, bool>     Doors;  // whether each is open at the start
};

using Instances = std::vector<InstanceData>;

// The entities an instance lists. All of these throw when a name or an id matches nothing.
auto pickMobs(const InstanceData& instance, const Mobs& mobs) -> std::vector<MobSpawnData>; // including those in groups
auto pickGroups(const InstanceData& instance, const Mobs& mobs) -> std::map<std::string, std::vector<uint32>>;
auto pickNpcs(const InstanceData& instance, const Npcs& npcs) -> Npcs;

} // namespace xi::data

namespace xi::data::datasets::zones::instances::wire
{

struct Document;

}

namespace xi::data::datasets::zones::instances
{

struct Dataset
{
    using Records      = xi::data::Instances;
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "instances" };
    static constexpr std::string_view kTitle{ "Zone Instances" };
    static constexpr std::string_view kDescription{ "Instances of one zone: how they start and which mobs and NPCs they contain." };

    static auto decode(std::string_view text) -> Records;

    static void verifyZone(const Records& records, xi::ZoneId zoneId);
};

} // namespace xi::data::datasets::zones::instances
