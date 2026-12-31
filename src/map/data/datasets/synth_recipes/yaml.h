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
#include "data/enums/content.h"
#include "data/enums/element.h"
#include "data/enums/key_item.h"
#include "data/enums/skill_type.h"
#include "data/shared_types/recipe/yaml.h"
#include "data/yaml/enum_keyed_map.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>

namespace xi::data::datasets::synth_recipes::wire
{

struct Recipe
{
    std::optional<bool>                                     enabled;
    std::optional<bool>                                     desynth;
    uint8                                                   level{};
    std::optional<yaml::EnumKeyedMap<xi::SkillType, uint8>> subcrafts;
    std::optional<yaml::EnumToken<xi::KeyItem>>             key_item;
    std::optional<yaml::EnumToken<xi::Content>>             content;
    yaml::EnumToken<xi::Element>                            crystal;
    shared::Ingredients                                     ingredients;
    shared::RecipeTiers                                     results;
};

struct Document
{
    yaml::EnumKeyedMap<xi::SkillType, std::map<std::string, Recipe>> synth_recipes;

    using YamlRoot = yaml::DatasetRoot<&Document::synth_recipes>;
};

} // namespace xi::data::datasets::synth_recipes::wire

template <>
struct glz::json_schema<xi::data::datasets::synth_recipes::wire::Recipe>
{
    glz::schema enabled{ .description = "False keeps an unconfirmed or wrong recipe in the file but turns it off.", .defaultValue = true };
    glz::schema desynth{ .description = "A desynthesis recipe. Not listed in the recipe menu.", .defaultValue = false };
    glz::schema level{ .description = "Level needed in the craft it is listed under. 255 means nobody knows the level yet.", .minimum = 1L, .maximum = 255L };
    glz::schema subcrafts{ .description = "Levels needed in other crafts. None can be above level." };
    glz::schema key_item{ .description = "Key item needed to craft it." };
    glz::schema content{ .description = "Content setting that must be on." };
    glz::schema crystal{ .description = "Element of the crystal. High quality crystals of that element work too." };
    glz::schema ingredients{ .description = "How many of each ingredient, up to 8 in total." };
    glz::schema results{ .description = "What each quality tier makes." };
};

template <>
struct glz::json_schema<xi::data::datasets::synth_recipes::wire::Document>
{
    glz::schema synth_recipes{ .description = "Recipes by craft. List each under its highest craft. On a tie, use the first from woodworking to cooking. Keys must be unique across crafts. The craft audit log records them." };
};
