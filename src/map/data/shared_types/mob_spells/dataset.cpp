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

#include "data/shared_types/mob_spells/yaml.h"

#include "data/yaml/enum_keyed_map.h"

#include <fmt/format.h>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace xi::data::shared
{

auto toMobSpells(const MobSpells& source, const std::string_view owner) -> std::vector<MobSpellData>
{
    std::vector<MobSpellData> spells;

    if (const auto* plain = std::get_if<std::vector<yaml::EnumToken<xi::Spell>>>(&source))
    {
        for (const auto& token : *plain)
        {
            spells.push_back({ .Spell = yaml::resolveEnum(token), .MinLevel = 0, .MaxLevel = 255 });
        }
    }
    else
    {
        for (const auto& [spell, levels] : yaml::resolveKeys(std::optional{ yaml::EnumKeyedMap<xi::Spell, MobSpellLevels>{ std::get<std::map<std::string, MobSpellLevels>>(source) } }))
        {
            spells.push_back({ .Spell = spell, .MinLevel = levels.min_level.value_or(0), .MaxLevel = levels.max_level.value_or(255) });
        }
    }

    std::unordered_set<xi::Spell> seen;
    for (const auto& spell : spells)
    {
        if (!seen.insert(spell.Spell).second)
        {
            throw std::runtime_error(fmt::format("{} lists {} twice", owner, EnumTraits<xi::Spell>::toName(spell.Spell)));
        }

        if (spell.MinLevel > spell.MaxLevel)
        {
            throw std::runtime_error(fmt::format("{} gives {} a min_level of {}, above its max_level of {}", owner, EnumTraits<xi::Spell>::toName(spell.Spell), spell.MinLevel, spell.MaxLevel));
        }
    }

    std::ranges::sort(spells, {}, [](const MobSpellData& spell)
                      {
                          return std::pair{ spell.MinLevel, spell.Spell };
                      });

    return spells;
}

} // namespace xi::data::shared
