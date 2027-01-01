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

struct Doors
{
    std::optional<std::vector<std::string>> open;
    std::optional<std::vector<std::string>> shut;
};

struct Instance
{
    yaml::EnumToken<xi::ZoneId>                               entrance;
    std::optional<std::vector<float>>                         exit;
    std::optional<yaml::EnumToken<xi::ZoneId>>                exit_zone;
    std::optional<yaml::EnumToken<xi::ZoneOverlay>>           overlay;
    uint8                                                     time_limit{};
    std::vector<float>                                        start;
    std::optional<bool>                                       keeps_buffs;
    std::optional<uint16>                                     music;
    Entities                                                  mobs;
    Entities                                                  npcs;
    std::optional<Doors>                                      doors;
    std::optional<std::map<std::string, std::vector<Entity>>> groups;
};

struct Document
{
    std::map<std::string, Instance> instances;
};

} // namespace xi::data::datasets::zones::instances::wire

template <>
struct glz::json_schema<xi::data::datasets::zones::instances::wire::Doors>
{
    glz::schema open{ .description = "Open when the run begins." };
    glz::schema shut{ .description = "Shut when the run begins." };
};

template <>
struct glz::json_schema<xi::data::datasets::zones::instances::wire::Instance>
{
    glz::schema entrance{ .description = "Zone that players enter from." };
    glz::schema overlay{ .description = "Entity list that replaces the zone's own, from the zone's overlays directory. Omitted means none." };
    glz::schema time_limit{ .description = "Minutes until the instance ends.", .minimum = 1L, .maximum = 255L };
    glz::schema start{ .description = "Where players arrive, as x, y, z and optionally a facing of 0-255." };
    glz::schema exit{ .description = "Where players arrive when they leave, as x, y, z and optionally a facing of 0-255. Only instances with an old script can leave it out." };
    glz::schema exit_zone{ .description = "Zone they leave to. Omitted means the one they entered from." };
    glz::schema keeps_buffs{ .description = "Players keep the buffs they come in with. Omitted means they lose them when they first enter." };
    glz::schema music{ .description = "Music that replaces all of the zone's, in battle too." };
    glz::schema mobs{ .description = "Mobs in this instance, by script name. A name takes every placed spawn in mobs.yaml with that name. List ids under the name to take only some." };
    glz::schema npcs{ .description = "NPCs in this instance, by script name. A name takes every NPC in npcs.yaml with that name. List ids under the name to take only some." };
    glz::schema doors{ .description = "Doors that only the script can open, by script name, as in npcs.yaml. Doors that players can open go in npcs instead." };
    glz::schema groups{ .description = "More mobs, by the name of a group. They spawn when a step or the script spawns the group. Groups can share mobs." };
};

template <>
struct glz::json_schema<xi::data::datasets::zones::instances::wire::Document>
{
    glz::schema instances{ .description = "Instances keyed by name, which is also the name of the script." };
};
