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
#include "data/enums/auction_category.h"
#include "data/enums/damage_type.h"
#include "data/enums/element.h"
#include "data/enums/equip_script_flag.h"
#include "data/enums/equip_slot_flag.h"
#include "data/enums/furnishing_placement.h"
#include "data/enums/item.h"
#include "data/enums/item_flag.h"
#include "data/enums/item_type.h"
#include "data/enums/job.h"
#include "data/enums/job_ability.h"
#include "data/enums/key_item.h"
#include "data/enums/latent.h"
#include "data/enums/mod.h"
#include "data/enums/pet_id.h"
#include "data/enums/pet_mod_type.h"
#include "data/enums/puppet_slot.h"
#include "data/enums/skill_type.h"
#include "data/enums/spell.h"
#include "data/enums/target_type.h"
#include "data/enums/weapon_sub_skill.h"
#include "data/yaml/enum_keyed_map.h"
#include "data/yaml/enum_token.h"
#include "data/yaml/schema_annotations.h"

#include <glaze/glaze.hpp>

#include <array>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace xi::data::datasets::items::wire
{

using ModValues = yaml::EnumKeyedMap<xi::Mod, int16>;

struct Usable
{
    std::optional<std::vector<yaml::EnumToken<xi::TargetType>>> targets;
    std::optional<float>                                        cast_time;
    std::optional<uint16>                                       animation;
    std::optional<uint32>                                       animation_time;
    std::optional<uint8>                                        charges;
    std::optional<uint32>                                       equip_delay;
    std::optional<uint32>                                       recast_time;
    std::optional<bool>                                         aoe;
};

struct Latent
{
    yaml::EnumToken<xi::Latent>                      condition;
    std::optional<std::variant<uint16, std::string>> param;
    ModValues                                        mods;
};

struct Equipment
{
    uint8                                                                           level{};
    std::optional<uint8>                                                            item_level;
    std::optional<uint8>                                                            superior_level;
    std::optional<std::variant<std::string, std::vector<yaml::EnumToken<xi::Job>>>> jobs;
    std::optional<std::vector<yaml::EnumToken<xi::EquipSlotFlag>>>                  slots;
    std::optional<std::vector<yaml::EnumToken<xi::EquipSlotFlag>>>                  remove_slots;
    std::optional<std::vector<yaml::EnumToken<xi::EquipSlotFlag>>>                  remove_slots_look;
    std::optional<uint16>                                                           model;
    std::optional<uint8>                                                            shield_size;
    std::optional<std::vector<yaml::EnumToken<xi::EquipScriptFlag>>>                script;
    std::optional<ModValues>                                                        mods;
    std::optional<yaml::EnumKeyedMap<xi::PetModType, ModValues>>                    pet_mods;
    std::optional<std::vector<Latent>>                                              latents;
};

struct ItemLevelSkills
{
    std::optional<uint16> weapon;
    std::optional<uint16> parrying;
    std::optional<uint16> magic_accuracy;
};

struct Weapon
{
    std::optional<yaml::EnumToken<xi::SkillType>>      skill;
    std::optional<yaml::EnumToken<xi::WeaponSubSkill>> sub_skill;
    std::optional<yaml::EnumToken<xi::PetId>>          jug_pet;
    std::optional<yaml::EnumToken<xi::DamageType>>     damage_type;
    std::optional<uint8>                               hits;
    std::optional<uint16>                              delay;
    std::optional<uint16>                              damage;
    std::optional<ItemLevelSkills>                     item_level_skills;
    std::optional<uint16>                              unlock_points;
};

struct Furnishing
{
    std::optional<uint8>                                    storage;
    std::optional<yaml::EnumToken<xi::KeyItem>>             moghancement;
    std::optional<yaml::EnumToken<xi::Element>>             element;
    std::optional<uint8>                                    aura;
    std::optional<yaml::EnumToken<xi::FurnishingPlacement>> placement;
    std::array<uint8, 2>                                    size{};
    std::optional<uint16>                                   height;
};

struct Puppet
{
    yaml::EnumToken<xi::PuppetSlot>                       slot;
    std::optional<yaml::EnumKeyedMap<xi::Element, uint8>> elements;
};

struct Names
{
    std::optional<std::string> en;
    std::optional<std::string> sort;
    std::string                jp;
};

struct Item
{
    uint16                                                    id{};
    Names                                                     names;
    yaml::EnumToken<xi::ItemType>                             type;
    std::optional<yaml::EnumToken<xi::Spell>>                 spell;
    std::optional<yaml::EnumToken<xi::JobAbility>>            job_ability;
    std::optional<yaml::EnumToken<xi::Item>>                  attachment;
    std::optional<uint8>                                      cipher_dialogue;
    std::optional<uint8>                                      stack;
    std::optional<std::vector<yaml::EnumToken<xi::ItemFlag>>> flags;
    std::optional<yaml::EnumToken<xi::AuctionCategory>>       auction;
    std::optional<uint32>                                     base_sell;
    std::optional<Usable>                                     usable;
    std::optional<Equipment>                                  equipment;
    std::optional<Weapon>                                     weapon;
    std::optional<Furnishing>                                 furnishing;
    std::optional<Puppet>                                     puppet;
};

struct Document
{
    std::map<std::string, Item> items;

    using YamlRoot = yaml::DatasetRoot<&Document::items>;
};

} // namespace xi::data::datasets::items::wire

template <>
struct glz::json_schema<xi::data::datasets::items::wire::Usable>
{
    glz::schema targets{ .description = "Who it can be used on.", .uniqueItems = true };
    glz::schema cast_time{ .description = "Seconds it takes to use.", .defaultValue = 0, .minimum = 0L };
    glz::schema animation{ .description = "Animation ID.", .defaultValue = 0 };
    glz::schema animation_time{ .description = "Seconds the animation locks the user.", .defaultValue = 0 };
    glz::schema charges{ .description = "Charges it holds.", .defaultValue = 0 };
    glz::schema equip_delay{ .description = "Seconds it must be worn before use.", .defaultValue = 0 };
    glz::schema recast_time{ .description = "Seconds between uses.", .defaultValue = 0 };
    glz::schema aoe{ .description = "Also affects party members near the target.", .defaultValue = false };
};

template <>
struct glz::json_schema<xi::data::datasets::items::wire::Latent>
{
    glz::schema condition{ .description = "When the mods apply. data/enums/latent.yaml lists the param each condition takes." };
    glz::schema param{ .description = "A number, or a name for conditions about a job, pet, status effect, zone, skill, food, slot, element, ecosystem, nation, region, moon phase or time of day." };
    glz::schema mods{ .description = "Modifiers it gives while active." };
};

template <>
struct glz::json_schema<xi::data::datasets::items::wire::Equipment>
{
    glz::schema level{ .description = "Level needed to equip it.", .minimum = 0L, .maximum = 99L };
    glz::schema item_level{ .description = "Item level, for gear above level 99." };
    glz::schema superior_level{ .description = "Superior level needed to equip it.", .defaultValue = 0 };
    glz::schema jobs{ .description = "Jobs that can equip it, or 'all'." };
    glz::schema slots{ .description = "Slots it can go in.", .uniqueItems = true };
    glz::schema remove_slots{ .description = "Other slots it empties while worn.", .uniqueItems = true };
    glz::schema remove_slots_look{ .description = "Other slots it hides while worn.", .uniqueItems = true };
    glz::schema model{ .description = "Model ID.", .defaultValue = 0 };
    glz::schema shield_size{ .description = "Shield size, from 1 to 6.", .minimum = 1L, .maximum = 6L };
    glz::schema script{ .description = "Events that call its script in scripts/items.", .uniqueItems = true };
    glz::schema mods{ .description = "Modifiers it gives to the wearer." };
    glz::schema pet_mods{ .description = "Modifiers it gives to the wearer's pet, by pet." };
    glz::schema latents{ .description = "Modifiers it gives only under a condition." };
};

template <>
struct glz::json_schema<xi::data::datasets::items::wire::ItemLevelSkills>
{
    glz::schema weapon{ .description = "Weapon skill it adds.", .defaultValue = 0 };
    glz::schema parrying{ .description = "Parrying skill it adds.", .defaultValue = 0 };
    glz::schema magic_accuracy{ .description = "Magic accuracy skill it adds.", .defaultValue = 0 };
};

template <>
struct glz::json_schema<xi::data::datasets::items::wire::Weapon>
{
    glz::schema skill{ .description = "Combat skill it uses." };
    glz::schema sub_skill{ .description = "Which ranged weapons and ammo go together. Omit for crossbows and shortbows." };
    glz::schema jug_pet{ .description = "Pet a beastmaster jug calls." };
    glz::schema damage_type{ .description = "Damage type." };
    glz::schema hits{ .description = "Most hits it can make in one swing.", .defaultValue = 1 };
    glz::schema delay{ .description = "Delay. Hand-to-hand weapons include the base 480.", .defaultValue = 0 };
    glz::schema damage{ .description = "Base damage.", .defaultValue = 0 };
    glz::schema item_level_skills{ .description = "Skills it adds at its item level." };
    glz::schema unlock_points{ .description = "Weapon skill points needed to break its latent.", .defaultValue = 0 };
};

template <>
struct glz::json_schema<xi::data::datasets::items::wire::Furnishing>
{
    glz::schema storage{ .description = "Storage it adds.", .defaultValue = 0 };
    glz::schema moghancement{ .description = "Moghancement key item it can give." };
    glz::schema element{ .description = "Element of its aura." };
    glz::schema aura{ .description = "Strength of its aura.", .defaultValue = 0 };
    glz::schema placement{ .description = "Where it goes. Omit for the floor." };
    glz::schema size{ .description = "Tiles it takes up, as [x, y]." };
    glz::schema height{ .description = "Height.", .defaultValue = 0 };
};

template <>
struct glz::json_schema<xi::data::datasets::items::wire::Puppet>
{
    glz::schema slot{ .description = "Where it goes on the automaton." };
    glz::schema elements{ .description = "Elemental capacity it costs, or adds for a head or frame. Up to 15 per element." };
};

template <>
struct glz::json_schema<xi::data::datasets::items::wire::Names>
{
    glz::schema en{ .description = "Full name, also the file name of its script in scripts/items. Defaults to the key." };
    glz::schema sort{ .description = "Short name the client shows and searches by. Defaults to the English name." };
    glz::schema jp{ .description = "Japanese name." };
};

template <>
struct glz::json_schema<xi::data::datasets::items::wire::Item>
{
    glz::schema id{ .description = "Item ID the client uses.", .minimum = 1L };
    glz::schema names{ .description = "English, sort and Japanese names." };
    glz::schema type{ .description = "Kind of item." };
    glz::schema spell{ .description = "Spell it teaches." };
    glz::schema job_ability{ .description = "Job ability it teaches." };
    glz::schema attachment{ .description = "Key of the automaton part it unlocks." };
    glz::schema cipher_dialogue{ .description = "What the trust NPC says when a cipher is traded: 0 for the default, 1 for someone unknown, 2 for a beast or monster, 3 for a special cipher, 4 for a close friend.", .defaultValue = 0, .minimum = 0L, .maximum = 4L };
    glz::schema stack{ .description = "Stack size.", .defaultValue = 1 };
    glz::schema flags{ .description = "Item flags.", .uniqueItems = true };
    glz::schema auction{ .description = "Auction house category. Omit if it cannot be listed." };
    glz::schema base_sell{ .description = "Base price shops pay for it.", .defaultValue = 0 };
    glz::schema usable{ .description = "How it is used." };
    glz::schema equipment{ .description = "How it is worn and what it gives." };
    glz::schema weapon{ .description = "Weapon and ammo stats." };
    glz::schema furnishing{ .description = "Mog House furniture." };
    glz::schema puppet{ .description = "Automaton part." };
};
