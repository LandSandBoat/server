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
#include "data/enums/spell.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace xi::data::datasets::mob_spell_lists::wire
{

struct Levels
{
    std::optional<uint8> min_level;
    std::optional<uint8> max_level;
};

using Spells = std::variant<std::vector<yaml::EnumToken<xi::Spell>>, std::map<std::string, Levels>>;

struct MobSpellList
{
    uint16 id{};
    Spells spells;
};

struct Document
{
    std::map<std::string, MobSpellList> mob_spell_lists;

    using YamlRoot = yaml::DatasetRoot<&Document::mob_spell_lists>;
};

} // namespace xi::data::datasets::mob_spell_lists::wire

template <>
struct glz::json_schema<xi::data::datasets::mob_spell_lists::wire::Levels>
{
    glz::schema min_level{ .description = "Lowest level that casts it.", .defaultValue = 0, .minimum = 0L, .maximum = 255L };
    glz::schema max_level{ .description = "Highest level that casts it.", .defaultValue = 255, .minimum = 0L, .maximum = 255L };
};

template <>
struct glz::json_schema<xi::data::datasets::mob_spell_lists::wire::MobSpellList>
{
    glz::schema id{ .description = "List ID.", .minimum = 1L, .maximum = 65535L };
    glz::schema spells{ .description = "Spells in the list. Use a plain list when no spell has level limits." };
};

template <>
struct glz::json_schema<xi::data::datasets::mob_spell_lists::wire::Document>
{
    glz::schema mob_spell_lists{ .description = "Mob spell lists by name." };
};
