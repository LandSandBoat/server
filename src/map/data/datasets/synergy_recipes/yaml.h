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
#include "data/enums/craft_rank.h"
#include "data/enums/element.h"
#include "data/shared_types/recipe/yaml.h"
#include "data/yaml/enum_keyed_map.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>

namespace xi::data::datasets::synergy_recipes::wire
{

struct Recipe
{
    std::optional<yaml::EnumToken<xi::CraftRank>> rank;
    yaml::EnumKeyedMap<xi::Element, uint8>        fewell;
    shared::Ingredients                           ingredients;
    shared::RecipeTiers                           results;
};

struct Document
{
    std::map<std::string, Recipe> synergy_recipes;

    using YamlRoot = yaml::DatasetRoot<&Document::synergy_recipes>;
};

} // namespace xi::data::datasets::synergy_recipes::wire

template <>
struct glz::json_schema<xi::data::datasets::synergy_recipes::wire::Recipe>
{
    glz::schema rank{ .description = "Synergy rank shown for the recipe. Defaults to amateur." };
    glz::schema fewell{ .description = "Fewell of each element the furnace burns." };
    glz::schema ingredients{ .description = "How many of each ingredient, up to 8 in total." };
    glz::schema results{ .description = "What each quality tier makes." };
};

template <>
struct glz::json_schema<xi::data::datasets::synergy_recipes::wire::Document>
{
    glz::schema synergy_recipes{ .description = "Synergy recipes by name." };
};
