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
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <vector>

namespace xi::data::datasets::ballista::wire
{

struct Pairing
{
    uint8                           through_month{};
    yaml::EnumToken<xi::Allegiance> team1{};
    yaml::EnumToken<xi::Allegiance> team2{};
};

struct RotationSlot
{
    yaml::EnumToken<xi::ZoneId>       zone{};
    yaml::EnumToken<xi::ConflictType> type{};
    bool                              restrict_normal_items{};
    bool                              initial_temp_items{};
    std::vector<Pairing>              pairings{};
};

struct TempItemSlots
{
    uint8 open{};
    uint8 restricted{};
};

struct Document
{
    struct Tables
    {
        std::vector<RotationSlot> rotation;
        std::vector<uint8>        level_caps;
        std::map<uint8, uint16>   entry_fees;
        TempItemSlots             temp_item_slots;
    };

    Tables ballista;

    using YamlRoot = yaml::DatasetRoot<&Document::ballista>;
};

} // namespace xi::data::datasets::ballista::wire

template <>
struct glz::json_schema<xi::data::datasets::ballista::wire::Pairing>
{
    glz::schema through_month{ .description = "Last month of the year this pairing runs, inclusive.", .minimum = 1L, .maximum = 12L };
    glz::schema team1{ .description = "The lower-numbered nation." };
    glz::schema team2{ .description = "The higher-numbered nation." };
};

template <>
struct glz::json_schema<xi::data::datasets::ballista::wire::RotationSlot>
{
    glz::schema zone{ .description = "Zone the match is held in." };
    glz::schema type{ .description = "Match format." };
    glz::schema restrict_normal_items{ .description = "Bars a player's own items, leaving only temporary ones." };
    glz::schema initial_temp_items{ .description = "Hands out temporary items when the match starts." };
    glz::schema pairings{ .description = "Nations pitted against each other, by month, in month order." };
};

template <>
struct glz::json_schema<xi::data::datasets::ballista::wire::TempItemSlots>
{
    glz::schema open{ .description = "Temporary item slots when a player's own items are allowed.", .minimum = 1L, .maximum = 80L };
    glz::schema restricted{ .description = "Temporary item slots when a player's own items are barred.", .minimum = 1L, .maximum = 80L };
};

template <>
struct glz::json_schema<xi::data::datasets::ballista::wire::Document::Tables>
{
    glz::schema rotation{ .description = "One slot per even day of a six-day block, in order." };
    glz::schema level_caps{ .description = "Level cap for each six-day block of the month. 0 is uncapped." };
    glz::schema entry_fees{ .description = "Entry fee in gil, keyed by level cap." };
    glz::schema temp_item_slots{ .description = "Size of the temporary item container during a match." };
};

template <>
struct glz::json_schema<xi::data::datasets::ballista::wire::Document>
{
    glz::schema ballista{ .description = "The Ballista match calendar." };
};
