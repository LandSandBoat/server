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
#include "data/enums/mob_skill.h"
#include "data/enums/mod.h"
#include "data/enums/msg_basic.h"
#include "data/enums/skill_type.h"
#include "data/enums/skillchain_type.h"
#include "data/enums/spell.h"
#include "data/enums/spell_aoe.h"
#include "data/enums/spell_family.h"
#include "data/enums/spell_group.h"
#include "data/enums/spell_requirement.h"
#include "data/enums/status_effect.h"
#include "data/enums/target_type.h"
#include "data/enums/trait.h"
#include "data/enums/zone_misc.h"
#include "enums/action/knockback.h"

#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace xi::data
{

struct BlueMagicData
{
    std::vector<xi::MobSkill>              LearnedFrom{};
    uint8                                  SetPoints{};
    xi::Trait                              Trait{};
    uint8                                  TraitPoints{};
    std::vector<xi::SkillchainType>        Skillchain{};
    ::Knockback                            Knockback{};
    std::vector<std::pair<xi::Mod, int16>> Mods{};
};

struct SpellData
{
    xi::Spell                       Id{};
    std::string                     Name{};
    xi::SpellGroup                  Group{};
    xi::SpellFamily                 Family{};
    xi::Element                     Element{};
    xi::SkillType                   Skill{};
    std::map<xi::Job, uint8>        JobLevels{};
    xi::SpellRequirement            Requirements{};
    xi::Content                     Content{};
    uint16                          MpCost{};
    std::chrono::milliseconds       CastTime{};
    std::chrono::milliseconds       MobCastTime{};
    std::chrono::milliseconds       RecastTime{};
    xi::TargetType                  Targets{};
    uint8                           Range{};
    xi::SpellAoe                    Aoe{};
    float                           Radius{};
    xi::ZoneMisc                    ZoneMisc{};
    xi::MsgBasic                    Message{};
    xi::MsgBasic                    MagicBurstMessage{};
    uint16                          Animation{};
    int32                           CumulativeEnmity{};
    int32                           VolatileEnmity{};
    std::optional<xi::StatusEffect> StatusEffect{};
    uint8                           StatusEffectTier{};
    std::optional<BlueMagicData>    BlueMagic{};
};

using Spells = std::vector<SpellData>; // ordered by id

} // namespace xi::data

namespace xi::data::datasets::spells::wire
{

struct Document;

}

namespace xi::data::datasets::spells
{

struct Dataset
{
    using Records      = Spells;
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "spells" };
    static constexpr std::string_view kTitle{ "Spells" };
    static constexpr std::string_view kDescription{ "Spells, who can cast them, their costs and timings, and blue magic data." };

    static auto decode(std::string_view text) -> Records;
};

} // namespace xi::data::datasets::spells
