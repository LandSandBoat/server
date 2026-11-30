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
#include "data/enums/job.h"
#include "data/enums/msg_basic.h"
#include "data/enums/skill_type.h"
#include "data/enums/spell.h"
#include "data/enums/spell_aoe_ability.h"
#include "data/enums/spell_family.h"
#include "data/enums/spell_group.h"
#include "data/enums/spell_requirement.h"
#include "data/enums/status_effect.h"
#include "data/enums/target_type.h"
#include "data/enums/zone_misc.h"
#include "data/shared_types/action_area/yaml.h"
#include "data/yaml/enum_keyed_map.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace xi::data::datasets::spells::wire
{

struct Enmity
{
    std::optional<uint32> cumulative;
    std::optional<uint32> volatile_;
};

struct Spell
{
    uint16                                                            id{};
    yaml::EnumToken<xi::SpellGroup>                                   group;
    std::optional<yaml::EnumToken<xi::SpellFamily>>                   family;
    std::optional<yaml::EnumToken<xi::Element>>                       element;
    std::optional<yaml::EnumToken<xi::SkillType>>                     skill;
    std::optional<yaml::EnumKeyedMap<xi::Job, uint8>>                 jobs;
    std::optional<std::vector<yaml::EnumToken<xi::SpellRequirement>>> requirements;
    std::optional<yaml::EnumToken<xi::Content>>                       content;
    std::optional<uint16>                                             mp_cost;
    std::optional<double>                                             cast_time;
    std::optional<double>                                             recast_time;
    std::optional<std::vector<yaml::EnumToken<xi::TargetType>>>       targets;
    std::optional<uint8>                                              range;
    std::optional<shared::Aoe>                                        aoe;
    std::optional<yaml::EnumToken<xi::SpellAoeAbility>>               aoe_ability;
    std::optional<std::vector<yaml::EnumToken<xi::ZoneMisc>>>         zone_misc;
    std::optional<yaml::EnumToken<xi::MsgBasic>>                      message;
    std::optional<yaml::EnumToken<xi::MsgBasic>>                      magic_burst_message;
    uint16                                                            animation{};
    std::optional<Enmity>                                             enmity;
    std::optional<yaml::EnumToken<xi::StatusEffect>>                  status_effect;
    std::optional<uint8>                                              status_effect_tier;
};

struct Document
{
    std::map<std::string, Spell> spells;

    using YamlRoot = yaml::DatasetRoot<&Document::spells>;
};

} // namespace xi::data::datasets::spells::wire

template <>
struct glz::meta<xi::data::datasets::spells::wire::Enmity>
{
    using T                     = xi::data::datasets::spells::wire::Enmity;
    static constexpr auto value = glz::object("cumulative", &T::cumulative, "volatile", &T::volatile_);
};

template <>
struct glz::json_schema<xi::data::datasets::spells::wire::Spell>
{
    glz::schema id{ .description = "Spell ID the client uses.", .minimum = 1L, .maximum = 1023L };
    glz::schema group{ .description = "Magic type. Also the scripts/actions/spells folder its script is in." };
    glz::schema family{ .description = "Spell line, such as cure or protect." };
    glz::schema element{ .description = "Element." };
    glz::schema skill{ .description = "Magic skill." };
    glz::schema jobs{ .description = "Level each job learns it at." };
    glz::schema requirements{ .description = "Extra conditions to cast it.", .uniqueItems = true };
    glz::schema content{ .description = "Content tag that must be on. Omit if always available." };
    glz::schema mp_cost{ .description = "MP cost.", .defaultValue = 0, .minimum = 0L };
    glz::schema cast_time{ .description = "Cast time in seconds.", .defaultValue = 0, .minimum = 0L };
    glz::schema recast_time{ .description = "Recast time in seconds.", .defaultValue = 0, .minimum = 0L };
    glz::schema targets{ .description = "What it can be cast on.", .uniqueItems = true };
    glz::schema range{ .description = "Cast range in yalms.", .defaultValue = 0, .minimum = 0L, .maximum = 255L };
    glz::schema aoe{ .description = "Area of effect. Omit for a single target." };
    glz::schema aoe_ability{ .description = "Job ability that changes the area. Pianissimo makes it single target; accession, manifestation and diffusion spread a single-target spell." };
    glz::schema zone_misc{ .description = "Zone flags needed to cast it.", .uniqueItems = true };
    glz::schema message{ .description = "Battle message when it lands." };
    glz::schema magic_burst_message{ .description = "Battle message when it lands as a magic burst." };
    glz::schema animation{ .description = "Animation ID.", .minimum = 0L };
    glz::schema enmity{ .description = "Enmity it generates." };
    glz::schema status_effect{ .description = "Effect a mob checks on its target before casting this buff. Omit to always cast it." };
    glz::schema status_effect_tier{ .description = "Tier it gives that effect.", .defaultValue = 0, .minimum = 0L, .maximum = 255L };
};

template <>
struct glz::json_schema<xi::data::datasets::spells::wire::Document>
{
    glz::schema spells{ .description = "Spells keyed by name, in ID order. The name is the xi.magic.spell and xi::Spell member and the script file name." };
};
