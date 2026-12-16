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

#include "data/datasets/trusts/dataset.h"

#include "data/datasets/trusts/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <algorithm>
#include <stdexcept>
#include <string>

namespace xi::data::datasets::trusts
{

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records records;
    for (const auto& [key, source] : document.trusts)
    {
        const auto& attributes = source.attributes;
        if (attributes && (attributes->behaviors || attributes->spawn || attributes->element || attributes->stats || attributes->detects || attributes->charmable))
        {
            throw std::runtime_error(fmt::format("{} sets attributes that trusts do not use", key));
        }

        if (source.name.empty())
        {
            throw std::runtime_error(fmt::format("{} has no name", key));
        }

        const auto spells = [&]
        {
            if (!source.spells)
            {
                return std::vector<MobSpellData>{};
            }

            auto converted = shared::toMobSpells(*source.spells, key);
            if (converted.empty())
            {
                throw std::runtime_error(fmt::format("{} has a spells list that names nothing", key));
            }

            return converted;
        }();

        if (source.skills && source.skills->empty())
        {
            throw std::runtime_error(fmt::format("{} has a skills list that names nothing", key));
        }

        std::vector<xi::MobSkill> skills;
        for (const auto& token : source.skills.value_or(std::vector<yaml::EnumToken<xi::MobSkill>>{}))
        {
            const auto skill = yaml::resolveEnum(token);
            if (std::ranges::contains(skills, skill))
            {
                throw std::runtime_error(fmt::format("{} lists mob skill {} twice", key, token.Value));
            }

            skills.emplace_back(skill);
        }

        TrustData record{
            .Id          = yaml::resolveEnum(yaml::EnumToken<xi::Spell>{ key }),
            .Name        = key,
            .DisplayName = source.name,
            .Species     = yaml::resolveEnum(source.species),
            .Passive     = source.passive.value_or(false),
            .MessagePage = source.message_page,
            .Spells      = spells,
            .Skills      = std::move(skills),
            .Attributes  = convertAttributes(attributes, key),
        };

        if (record.Species == xi::Species::None)
        {
            throw std::runtime_error(fmt::format("{} has no species", key));
        }

        records.emplace_back(std::move(record));
    }

    std::ranges::sort(records, {}, &TrustData::Id);
    return records;
}

} // namespace xi::data::datasets::trusts
