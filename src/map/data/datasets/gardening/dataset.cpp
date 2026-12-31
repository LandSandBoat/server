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

#include "data/datasets/gardening/dataset.h"

#include "data/datasets/gardening/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <stdexcept>
#include <utility>

namespace xi::data::datasets::gardening
{

auto Dataset::decode(const std::string_view text) -> Records
{
    const auto document = yaml::read<YamlDocument>(text);

    Records records;
    for (const auto& [seedName, crystals] : document.gardening)
    {
        auto& seedResults = records[EnumTraits<xi::Item>::fromName(seedName)];
        for (const auto& [elementName, sources] : crystals)
        {
            auto& results = seedResults[std::to_underlying(EnumTraits<xi::Element>::fromName(elementName))];
            for (const auto& source : sources)
            {
                const auto item       = yaml::resolveEnum(source.item);
                const auto [min, max] = source.qty;
                if (item == xi::Item::None || min == 0 || min > max || source.weight == 0)
                {
                    throw std::runtime_error(fmt::format("gardening: {} {}: a result needs an item, a quantity range and a weight", seedName, elementName));
                }

                results.emplace_back(item, min, max, static_cast<float>(source.weight));
            }
        }

        for (const auto& [elementName, element] : EnumTraits<xi::Element>::kEntries)
        {
            float total = 0;
            for (const auto& result : seedResults[std::to_underlying(element)])
            {
                total += result.Weight;
            }

            if (total != 100)
            {
                throw std::runtime_error(fmt::format("gardening: {} {}: weights add up to {}, not 100", seedName, elementName, total));
            }
        }
    }

    return records;
}

} // namespace xi::data::datasets::gardening
