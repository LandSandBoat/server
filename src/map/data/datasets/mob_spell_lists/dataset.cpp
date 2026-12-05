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

#include "data/datasets/mob_spell_lists/dataset.h"

#include "data/datasets/mob_spell_lists/yaml.h"
#include "data/yaml/enum_keyed_map.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <map>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <variant>

namespace xi::data::datasets::mob_spell_lists
{

namespace
{

auto convertSpells(const std::string& name, const wire::Spells& source) -> std::vector<MobSpellData>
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
        for (const auto& [spell, levels] : yaml::resolveKeys(std::optional{ yaml::EnumKeyedMap<xi::Spell, wire::Levels>{ std::get<std::map<std::string, wire::Levels>>(source) } }))
        {
            spells.push_back({ .Spell = spell, .MinLevel = levels.min_level.value_or(0), .MaxLevel = levels.max_level.value_or(255) });
        }
    }

    std::unordered_set<xi::Spell> seen;
    for (const auto& spell : spells)
    {
        if (!seen.insert(spell.Spell).second)
        {
            throw std::runtime_error(fmt::format("{} lists {} twice", name, EnumTraits<xi::Spell>::toName(spell.Spell)));
        }

        if (spell.MinLevel > spell.MaxLevel)
        {
            throw std::runtime_error(fmt::format("{} casts {} from level {} to {}", name, EnumTraits<xi::Spell>::toName(spell.Spell), spell.MinLevel, spell.MaxLevel));
        }
    }

    std::ranges::sort(spells, {}, [](const MobSpellData& spell)
                      {
                          return std::pair{ spell.MinLevel, spell.Spell };
                      });

    return spells;
}

} // namespace

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records                    records;
    std::unordered_set<uint16> ids;

    for (const auto& [name, source] : document.mob_spell_lists)
    {
        yaml::verifyNamedMapEntry<xi::MobSpellList>(name, source.id);

        if (source.id == 0)
        {
            throw std::runtime_error(fmt::format("{} uses id 0, which means no list", name));
        }

        if (!ids.insert(source.id).second)
        {
            throw std::runtime_error(fmt::format("two lists use id {}", source.id));
        }

        records.push_back({
            .Id     = static_cast<xi::MobSpellList>(source.id),
            .Name   = name,
            .Spells = convertSpells(name, source.spells),
        });
    }

    std::ranges::sort(records, {}, &MobSpellListData::Id);
    return records;
}

} // namespace xi::data::datasets::mob_spell_lists
