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
#include "data/enums/ability_add_type.h"
#include "data/enums/action_category.h"
#include "data/enums/content.h"
#include "data/enums/merit.h"
#include "data/enums/msg_basic.h"
#include "data/shared_types/action_area/yaml.h"
#include "data/shared_types/enmity.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace xi::data::datasets::abilities::wire
{

struct ChargeTier
{
    uint8                                     level{};
    uint8                                     max{};
    uint32                                    time{};
    std::optional<yaml::EnumToken<xi::Merit>> merit;
};

struct Charges
{
    std::optional<uint16>   recast_id;
    std::vector<ChargeTier> tiers;
};

struct Ability
{
    uint16                                                          id{};
    std::optional<uint8>                                            level;
    std::optional<shared::ActionTargets>                            target;
    std::optional<float>                                            range;
    std::optional<shared::Aoe>                                      aoe;
    std::optional<yaml::EnumToken<xi::ActionCategory>>              category;
    uint16                                                          animation{};
    std::optional<double>                                           cast_time;
    std::optional<yaml::EnumToken<xi::MsgBasic>>                    message;
    std::optional<uint16>                                           recast;
    std::optional<uint16>                                           recast_id;
    std::optional<shared::Enmity>                                   enmity;
    std::optional<yaml::EnumToken<xi::Merit>>                       merit;
    std::optional<std::vector<yaml::EnumToken<xi::AbilityAddType>>> add_type;
    std::optional<yaml::EnumToken<xi::Content>>                     content;
    std::optional<Charges>                                          charges;
};

struct Document
{
    std::map<std::string, std::map<std::string, Ability>> abilities;

    using YamlRoot = yaml::DatasetRoot<&Document::abilities>;
};

} // namespace xi::data::datasets::abilities::wire

template <>
struct glz::json_schema<xi::data::datasets::abilities::wire::ChargeTier>
{
    glz::schema level{ .description = "Level this tier starts at.", .minimum = 1L, .maximum = 99L };
    glz::schema max{ .description = "Most charges held at once.", .minimum = 1L };
    glz::schema time{ .description = "Seconds to regain one charge.", .minimum = 1L };
    glz::schema merit{ .description = "Merit that cuts the charge time." };
};

template <>
struct glz::json_schema<xi::data::datasets::abilities::wire::Charges>
{
    glz::schema recast_id{ .description = "Recast timer the charges use. Omit to use the ability's own." };
    glz::schema tiers{ .description = "Charge tiers, lowest level first.", .minItems = 1UL };
};

template <>
struct glz::json_schema<xi::data::datasets::abilities::wire::Ability>
{
    glz::schema id{ .description = "Ability ID in the client.", .minimum = 0L, .maximum = 1023L };
    glz::schema level{ .description = "Level the job learns it.", .defaultValue = 0, .minimum = 0L, .maximum = 99L };
    glz::schema target{ .description = "Who it can target. Omit for self only.", .minItems = 1UL, .uniqueItems = true };
    glz::schema range{ .description = "Reach in yalms.", .defaultValue = 0, .minimum = 0L };
    glz::schema aoe{ .description = "Area it hits around the user. Omit for one target." };
    glz::schema category{ .description = "Action packet category.", .defaultValue = "ability_finish" };
    glz::schema animation{ .description = "Animation ID in the action packet.", .minimum = 0L, .maximum = 4095L };
    glz::schema cast_time{ .description = "Seconds before it goes off.", .defaultValue = 0, .minimum = 0L };
    glz::schema message{ .description = "Battle message shown on use." };
    glz::schema recast{ .description = "Recast in seconds.", .defaultValue = 0, .minimum = 0L };
    glz::schema recast_id{ .description = "Recast timer it uses.", .defaultValue = 0, .minimum = 0L };
    glz::schema enmity{ .description = "Enmity it adds." };
    glz::schema merit{ .description = "Merit that grants it or cuts its recast." };
    glz::schema add_type{ .description = "What else it needs, such as a merit or a pet.", .uniqueItems = true };
    glz::schema content{ .description = "Content that must be enabled." };
    glz::schema charges{ .description = "Uses held on one recast timer." };
};

template <>
struct glz::json_schema<xi::data::datasets::abilities::wire::Document>
{
    glz::schema abilities{ .description = "Abilities by job, then by name. Those no job learns go under none." };
};
