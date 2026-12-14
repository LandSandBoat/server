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
#include "data/enums/damage_type.h"
#include "data/enums/element.h"
#include "data/enums/mob_skill.h"
#include "data/enums/mob_skill_flag.h"
#include "data/enums/mob_spell_list.h"
#include "data/enums/msg_basic.h"
#include "data/enums/pet_id.h"
#include "data/enums/pet_skill.h"
#include "data/enums/pet_type.h"
#include "data/enums/skillchain_type.h"
#include "data/enums/species.h"
#include "data/enums/target_type.h"
#include "data/shared_types/action_area/dataset.h"
#include "data/shared_types/mob_attributes/dataset.h"
#include "enums/action/knockback.h"

#include <chrono>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace xi::data
{

struct PetSkillData
{
    xi::PetSkill                    Id{};
    std::string                     Name{}; // also names the script under scripts/actions/abilities/pets
    xi::MobSkill                    MobSkill{};
    uint16                          Animation{};
    uint8                           Range{};
    xi::TargetType                  Target{};
    std::optional<AoeData>          Aoe{};
    uint8                           MasterRange{};
    std::chrono::milliseconds       PrepareTime{};
    xi::MsgBasic                    Message{};
    xi::MobSkillFlag                Flags{};
    int16                           Param{};
    xi::ActionCategory              Category{};
    ::Knockback                     Knockback{};
    std::vector<xi::SkillchainType> Skillchain{};
};

struct PetData
{
    xi::PetId                     Id{};
    xi::PetType                   Type{};
    std::string                   Name{};
    xi::Species                   Species{};
    uint8                         MinLevel{};
    uint8                         MaxLevel{};
    std::chrono::seconds          Duration{}; // zero if the pet stays until dismissed
    xi::Element                   Element{};
    xi::DamageType                DamageType{};
    xi::MobSpellList              SpellList{};
    uint16                        SkillList{};
    MobAttributesOverrides        GroupAttributes{}; // override the species
    MobAttributesOverrides        Attributes{};      // override the group
    std::map<uint16, std::string> Names{};           // keyed by the client name id
    std::vector<xi::PetSkill>     Skills{};
};

struct Pets
{
    std::vector<PetData>      List;   // sorted by id
    std::vector<PetSkillData> Skills; // sorted by id

    auto size() const -> std::size_t
    {
        return List.size() + Skills.size();
    }
};

} // namespace xi::data

namespace xi::data::datasets::pets::wire
{

struct Document;

}

namespace xi::data::datasets::pets
{

struct Dataset
{
    using Records      = Pets;
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "pets" };
    static constexpr std::string_view kTitle{ "Pets" };
    static constexpr std::string_view kDescription{ "Pets a player can call, with their species, attributes, duration and skills." };

    static auto decode(std::string_view text) -> Records;
};

} // namespace xi::data::datasets::pets
