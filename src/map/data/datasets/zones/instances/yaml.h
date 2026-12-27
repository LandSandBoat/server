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
#include "data/enums/zone.h"
#include "data/enums/zone_overlay.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace xi::data::datasets::zones::instances::wire
{

// Every entity with this name.
// - Excaliace
//
// Only some of them.
// - Periqia_Pugil: [17006604, 17006605]
using Entity   = std::variant<std::string, std::map<std::string, std::vector<uint32>>>;
using Entities = std::optional<std::vector<Entity>>;

struct Music
{
    std::optional<uint16> day;
    std::optional<uint16> night;
    std::optional<uint16> battle_solo;
    std::optional<uint16> battle_party;
};

struct Instance
{
    yaml::EnumToken<xi::ZoneId>                     entrance;
    std::optional<yaml::EnumToken<xi::ZoneOverlay>> overlay;
    uint8                                           time_limit{};
    std::vector<float>                              start;
    std::optional<bool>                             keeps_buffs;
    std::optional<Music>                            music;
    Entities                                        mobs;
    Entities                                        npcs;
};

struct Document
{
    std::map<std::string, Instance> instances;

    using YamlRoot = yaml::DatasetRoot<&Document::instances>;
};

} // namespace xi::data::datasets::zones::instances::wire

template <>
struct glz::json_schema<xi::data::datasets::zones::instances::wire::Music>
{
    glz::schema day{ .description = "Background music by day." };
    glz::schema night{ .description = "Background music by night." };
    glz::schema battle_solo{ .description = "Battle music when fighting alone." };
    glz::schema battle_party{ .description = "Battle music when fighting in a party." };
};

template <>
struct glz::json_schema<xi::data::datasets::zones::instances::wire::Instance>
{
    glz::schema entrance{ .description = "Zone players enter the instance from." };
    glz::schema overlay{ .description = "Entity list that replaces the zone's own, from the zone's overlays directory. Omitted means none." };
    glz::schema time_limit{ .description = "Minutes until the instance ends.", .minimum = 1L, .maximum = 255L };
    glz::schema start{ .description = "Where players arrive, as x, y, z and optionally a facing of 0-255." };
    glz::schema keeps_buffs{ .description = "Players keep the buffs they come in with. Omitted means they lose them when they first enter." };
    glz::schema music{ .description = "Music that replaces the zone's. Omitted slots keep the zone's music." };
    glz::schema mobs{ .description = "Mobs in this instance, by script name. A name takes every placed spawn in mobs.yaml with that name. List ids under the name to take only some." };
    glz::schema npcs{ .description = "NPCs in this instance, by script name. A name takes every NPC in npcs.yaml with that name. List ids under the name to take only some." };
};

template <>
struct glz::json_schema<xi::data::datasets::zones::instances::wire::Document>
{
    glz::schema instances{ .description = "Instances keyed by name, which is also the name of the script." };
};
