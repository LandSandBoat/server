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
#include "data/enums/mob_skill.h"
#include "data/enums/species.h"
#include "data/shared_types/mob_attributes/yaml.h"
#include "data/shared_types/mob_spells/yaml.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace xi::data::datasets::trusts::wire
{

struct Trust
{
    std::string                                               name;
    yaml::EnumToken<xi::Species>                              species;
    std::optional<bool>                                       passive;
    uint8                                                     message_page{};
    std::optional<shared::MobSpells>                          spells;
    std::optional<std::vector<yaml::EnumToken<xi::MobSkill>>> skills;
    std::optional<shared::MobAttributes>                      attributes;
};

struct Document
{
    std::map<std::string, Trust> trusts;

    using YamlRoot = yaml::DatasetRoot<&Document::trusts>;
};

} // namespace xi::data::datasets::trusts::wire

template <>
struct glz::json_schema<xi::data::datasets::trusts::wire::Trust>
{
    glz::schema name{ .description = "Display name." };
    glz::schema species{ .description = "Species in data/ecosystems.yaml." };
    glz::schema passive{ .description = "Cannot be targeted.", .defaultValue = false };
    glz::schema message_page{ .description = "Page of 100 client messages that holds the trust's lines." };
    glz::schema spells{ .description = "Spells the trust casts." };
    glz::schema skills{ .description = "TP moves the trust uses. Skillchain opener last.", .uniqueItems = true };
    glz::schema attributes{ .description = "Attributes that override the species." };
};

template <>
struct glz::json_schema<xi::data::datasets::trusts::wire::Document>
{
    glz::schema trusts{ .description = "Trusts, keyed by spell name." };
};
