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

#include "data/datasets/ballista/dataset.h"

#include "data/datasets/ballista/yaml.h"
#include "data/yaml/read.h"

#include <fmt/format.h>

#include <stdexcept>
#include <utility>

namespace xi::data::datasets::ballista
{

auto Dataset::decode(const std::string_view text) -> Records
{
    auto source = yaml::read<YamlDocument>(text).ballista;

    auto records = Ballista{
        .levelCaps               = std::move(source.level_caps),
        .entryFees               = std::move(source.entry_fees),
        .openTempItemSlots       = source.temp_item_slots.open,
        .restrictedTempItemSlots = source.temp_item_slots.restricted,
    };

    for (const auto slots : { records.openTempItemSlots, records.restrictedTempItemSlots })
    {
        if (slots == 0 || slots > kMaxTempItemSlots)
        {
            throw std::runtime_error(fmt::format("temp_item_slots has {} slots, expected 1 to {}", slots, kMaxTempItemSlots));
        }
    }

    if (source.rotation.size() != kRotationSlots)
    {
        throw std::runtime_error(fmt::format("rotation has {} slots, expected {}", source.rotation.size(), kRotationSlots));
    }

    if (records.levelCaps.size() != kLevelCapBlocks)
    {
        throw std::runtime_error(fmt::format("level_caps has {} entries, expected {}", records.levelCaps.size(), kLevelCapBlocks));
    }

    for (const auto levelCap : records.levelCaps)
    {
        if (!records.entryFees.contains(levelCap))
        {
            throw std::runtime_error(fmt::format("entry_fees has no fee for level cap {}", levelCap));
        }
    }

    for (const auto& slot : source.rotation)
    {
        auto record = BallistaRotationSlot{
            .zoneId              = yaml::resolveEnum(slot.zone),
            .type                = yaml::resolveEnum(slot.type),
            .restrictNormalItems = slot.restrict_normal_items,
            .initialTempItems    = slot.initial_temp_items,
        };

        auto lastMonth = uint8{ 0 };
        for (const auto& pairing : slot.pairings)
        {
            if (pairing.through_month <= lastMonth)
            {
                throw std::runtime_error(fmt::format("rotation slot {} pairings are not in month order", records.rotation.size()));
            }

            lastMonth = pairing.through_month;

            const auto team1 = yaml::resolveEnum(pairing.team1);
            const auto team2 = yaml::resolveEnum(pairing.team2);
            if (team1 < xi::Allegiance::SanDoria || team2 > xi::Allegiance::Windurst || team1 >= team2)
            {
                throw std::runtime_error(fmt::format("rotation slot {} pairing through month {} needs two distinct nations, lower first", records.rotation.size(), pairing.through_month));
            }

            record.pairings.push_back(BallistaPairing{
                .throughMonth = pairing.through_month,
                .team1        = team1,
                .team2        = team2,
            });
        }

        if (lastMonth != 12)
        {
            throw std::runtime_error(fmt::format("rotation slot {} pairings do not run through month 12", records.rotation.size()));
        }

        records.rotation.push_back(std::move(record));
    }

    return records;
}

} // namespace xi::data::datasets::ballista
