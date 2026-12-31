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
#include "data/shared_types/mob_spells/dataset.h"
#include "data/yaml/enum_keyed_map.h"
#include "data/yaml/enum_token.h"

#include <glaze/glaze.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace xi::data::shared
{

struct MobSpellLevels
{
    std::optional<uint8> min_level;
    std::optional<uint8> max_level;
};

// A plain list when no spell has level limits, otherwise a map of spell to levels.
using MobSpells = std::variant<std::vector<yaml::EnumToken<xi::Spell>>, yaml::EnumKeyedMap<xi::Spell, MobSpellLevels>>;

// Sorted by min level, then spell.
auto toMobSpells(const MobSpells& source, std::string_view owner) -> std::vector<MobSpellData>;

} // namespace xi::data::shared

template <>
struct glz::json_schema<xi::data::shared::MobSpellLevels>
{
    glz::schema min_level{ .description = "Lowest mob level that casts the spell.", .defaultValue = 0, .minimum = 0L, .maximum = 255L };
    glz::schema max_level{ .description = "Highest mob level that casts the spell.", .defaultValue = 255, .minimum = 0L, .maximum = 255L };
};
