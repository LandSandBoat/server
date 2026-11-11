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
#include "data/enums/allegiance.h"
#include "data/enums/conflict_type.h"
#include "data/enums/zone.h"

#include <cstddef>
#include <map>
#include <string_view>
#include <vector>

namespace xi::data
{

struct BallistaPairing
{
    uint8          throughMonth{}; // Last month of the year this pairing runs, inclusive
    xi::Allegiance team1{};
    xi::Allegiance team2{};
};

struct BallistaRotationSlot
{
    xi::ZoneId                   zoneId{};
    xi::ConflictType             type{};
    bool                         restrictNormalItems{};
    bool                         initialTempItems{};
    std::vector<BallistaPairing> pairings{}; // Sorted by throughMonth, the last ending in month 12
};

struct Ballista
{
    // Even days walk this in order, one slot per match day.
    std::vector<BallistaRotationSlot> rotation{};

    // The cap for each six-day block of the month. Zero is uncapped.
    std::vector<uint8> levelCaps{};

    std::map<uint8, uint16> entryFees{}; // Gil by level cap

    uint8 openTempItemSlots{};
    uint8 restrictedTempItemSlots{}; // When a player's own items are barred

    [[nodiscard]] auto size() const -> std::size_t
    {
        return rotation.size();
    }
};

} // namespace xi::data

namespace xi::data::datasets::ballista::wire
{

struct Document;

}

namespace xi::data::datasets::ballista
{

// One six-day block of the month per level cap.
inline constexpr std::size_t kLevelCapBlocks = 5;

// Even days in a six-day block.
inline constexpr std::size_t kRotationSlots = 3;

// The most temporary item slots a match may open, as the schema allows.
inline constexpr uint8 kMaxTempItemSlots = 80;

struct Dataset
{
    using Records      = Ballista;
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "ballista" };
    static constexpr std::string_view kTitle{ "Ballista" };
    static constexpr std::string_view kDescription{ "The Ballista calendar: zone rotation, nation pairings, level caps, fees and temporary item slots." };

    static auto decode(std::string_view text) -> Records;
};

} // namespace xi::data::datasets::ballista
