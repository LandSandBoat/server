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
#include "data/enums/action_category.h"
#include "data/enums/automaton_frame.h"
#include "data/enums/automaton_head.h"
#include "data/enums/damage_type.h"
#include "data/enums/element.h"
#include "data/enums/immunity.h"
#include "data/enums/mob_skill.h"
#include "data/enums/mob_skill_flag.h"
#include "data/enums/mob_spell_list.h"
#include "data/enums/msg_basic.h"
#include "data/enums/pet_skill.h"
#include "data/enums/pet_type.h"
#include "data/enums/skillchain_type.h"
#include "data/enums/species.h"
#include "data/enums/status_effect.h"
#include "data/enums/target_type.h"
#include "data/shared_types/action_area/yaml.h"
#include "data/shared_types/mob_attributes/yaml.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace xi::data::datasets::pets::wire
{

struct Pet
{
    uint8                                            id{};
    std::optional<std::string>                       name;
    std::optional<yaml::EnumToken<xi::Species>>      species;
    std::optional<uint8>                             min_level;
    std::optional<uint8>                             max_level;
    std::optional<uint32>                            duration;
    std::optional<yaml::EnumToken<xi::Element>>      element;
    std::optional<yaml::EnumToken<xi::DamageType>>   damage_type;
    std::optional<yaml::EnumToken<xi::MobSpellList>> spell_list;
    std::optional<shared::MobAttributes>             attributes;
};

struct PetSkill
{
    uint16                                                          id{};
    std::optional<yaml::EnumToken<xi::MobSkill>>                    mob_skill;
    uint16                                                          animation{};
    std::optional<uint8>                                            range;
    std::optional<std::vector<yaml::EnumToken<xi::TargetType>>>     target;
    std::optional<shared::Aoe>                                      aoe;
    std::optional<uint8>                                            master_range;
    std::optional<double>                                           prepare_time;
    std::optional<yaml::EnumToken<xi::MsgBasic>>                    message;
    std::optional<std::vector<yaml::EnumToken<xi::MobSkillFlag>>>   flags;
    std::optional<int16>                                            param;
    std::optional<yaml::EnumToken<xi::ActionCategory>>              category;
    std::optional<uint8>                                            knockback;
    std::optional<std::vector<yaml::EnumToken<xi::SkillchainType>>> skillchain;
};

struct AutomatonWeaponSkill
{
    std::optional<uint16>                            skill_level;
    std::vector<yaml::EnumToken<xi::AutomatonFrame>> frames;
};

struct AutomatonSpell
{
    std::optional<uint16>                                         skill_level;
    std::vector<yaml::EnumToken<xi::AutomatonHead>>               heads;
    std::optional<yaml::EnumToken<xi::StatusEffect>>              enfeeble;
    std::optional<yaml::EnumToken<xi::Immunity>>                  immunity;
    std::optional<std::vector<yaml::EnumToken<xi::StatusEffect>>> removes;
};

struct PetGroup
{
    yaml::EnumToken<xi::PetType>                               type;
    std::optional<yaml::EnumToken<xi::Species>>                species;
    std::optional<shared::MobAttributes>                       attributes;
    std::map<std::string, Pet>                                 pets;
    std::optional<std::map<uint16, std::string>>               names;
    std::optional<std::vector<yaml::EnumToken<xi::PetSkill>>>  shared_skills;
    std::optional<std::map<std::string, PetSkill>>             skills;
    std::optional<std::map<std::string, AutomatonWeaponSkill>> weapon_skills;
    std::optional<std::map<std::string, AutomatonSpell>>       spells;
};

struct Document
{
    std::map<std::string, PetGroup> pets;

    using YamlRoot = yaml::DatasetRoot<&Document::pets>;
};

} // namespace xi::data::datasets::pets::wire

template <>
struct glz::json_schema<xi::data::datasets::pets::wire::Pet>
{
    glz::schema id{ .description = "Pet id that scripts and packets use.", .minimum = 0L, .maximum = 255L };
    glz::schema name{ .description = "Name the pet shows. Automatons show the name the player gives them." };
    glz::schema species{ .description = "Species in data/ecosystems.yaml. Omit if the group names one." };
    glz::schema min_level{ .description = "Lowest level of the pet.", .defaultValue = 1, .minimum = 1L, .maximum = 255L };
    glz::schema max_level{ .description = "Highest level of the pet.", .defaultValue = 99, .minimum = 1L, .maximum = 255L };
    glz::schema duration{ .description = "Seconds until the pet leaves. Omit if it stays until dismissed.", .defaultValue = 0, .minimum = 0L };
    glz::schema element{ .description = "Element of the pet. Avatar perpetuation uses it." };
    glz::schema damage_type{ .description = "Damage type of the pet's melee attacks." };
    glz::schema spell_list{ .description = "Spell list from data/mob_spell_lists.yaml, for avatars and spirits." };
    glz::schema attributes{ .description = "Attributes of this pet alone. They override the group's." };
};

template <>
struct glz::json_schema<xi::data::datasets::pets::wire::PetSkill>
{
    glz::schema id{ .description = "Pet skill id. It matches the player ability that orders the skill.", .minimum = 0L, .maximum = 65535L };
    glz::schema mob_skill{ .description = "Mob skill the client shows for jug pet and luopan skills." };
    glz::schema animation{ .description = "Animation id in the action packet.", .minimum = 0L, .maximum = 65535L };
    glz::schema range{ .description = "Reach in yalms, added to both hitboxes.", .defaultValue = 3, .minimum = 0L, .maximum = 255L };
    glz::schema target{ .description = "Who the skill can target. Omit for an enemy.", .minItems = 1UL, .uniqueItems = true };
    glz::schema aoe{ .description = "Area the skill hits. Omit for a single target." };
    glz::schema master_range{ .description = "For a single-target skill that a jug pet uses on itself and can share with the party. The master must be within this many yalms to share it.", .minimum = 0L, .maximum = 255L };
    glz::schema prepare_time{ .description = "Seconds from readying the skill to using it.", .defaultValue = 1, .minimum = 0L };
    glz::schema message{ .description = "Battle message shown when the skill lands." };
    glz::schema flags{ .description = "Behaviour flags.", .uniqueItems = true };
    glz::schema param{ .description = "Value the skill script reads.", .defaultValue = 0, .minimum = -32768L, .maximum = 32767L };
    glz::schema category{ .description = "Action packet category. The default is mob_skill_finish if the skill has a mob_skill, otherwise pet_skill_finish." };
    glz::schema knockback{ .description = "Knockback level.", .defaultValue = 0, .minimum = 0L, .maximum = 7L };
    glz::schema skillchain{ .description = "Skillchain properties, highest priority first.", .maxItems = 3UL, .uniqueItems = true };
};

template <>
struct glz::json_schema<xi::data::datasets::pets::wire::AutomatonWeaponSkill>
{
    glz::schema skill_level{ .description = "Automaton melee skill it needs. The sharpshot frame uses ranged skill.", .defaultValue = 0, .minimum = 0L, .maximum = 65535L };
    glz::schema frames{ .description = "Frames that can use it.", .minItems = 1UL, .uniqueItems = true };
};

template <>
struct glz::json_schema<xi::data::datasets::pets::wire::AutomatonSpell>
{
    glz::schema skill_level{ .description = "Automaton magic skill it needs.", .defaultValue = 0, .minimum = 0L, .maximum = 65535L };
    glz::schema heads{ .description = "Heads that can cast it.", .minItems = 1UL, .uniqueItems = true };
    glz::schema enfeeble{ .description = "Effect the spell inflicts. The automaton skips targets that have it." };
    glz::schema immunity{ .description = "The automaton skips targets with this immunity." };
    glz::schema removes{ .description = "The automaton casts the spell to remove these effects.", .minItems = 1UL, .uniqueItems = true };
};

template <>
struct glz::json_schema<xi::data::datasets::pets::wire::PetGroup>
{
    glz::schema type{ .description = "Kind of pet. It decides the stats, commands and controller." };
    glz::schema species{ .description = "Species in data/ecosystems.yaml. The group's attributes override those of the species, its family and its ecosystem." };
    glz::schema attributes{ .description = "Attributes that override the species. Pets use only render, combat, jobs, stats, speed and resists." };
    glz::schema pets{ .description = "Pets in the group, keyed by canonical name." };
    glz::schema names{ .description = "Names a player can give these pets, keyed by client name id." };
    glz::schema shared_skills{ .description = "Skills that another group defines and these pets also have.", .minItems = 1UL, .uniqueItems = true };
    glz::schema skills{ .description = "Skills every pet in the group has, keyed by canonical name." };
    glz::schema weapon_skills{ .description = "Weapon skills an automaton picks from, keyed by the name in data/mob_skills.yaml." };
    glz::schema spells{ .description = "Spells an automaton picks from, keyed by the name in data/spells.yaml." };
};

template <>
struct glz::json_schema<xi::data::datasets::pets::wire::Document>
{
    glz::schema pets{ .description = "Groups of pets that share skills." };
};
