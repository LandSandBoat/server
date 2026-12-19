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
#include "data/enums/spell.h"
#include "data/shared_types/mob_attributes/dataset.h"
#include "data/shared_types/mob_spells/dataset.h"

#include <string>
#include <string_view>
#include <vector>

namespace xi::data
{

struct TrustData
{
    xi::Spell                 Id{};
    std::string               Name{}; // also names the script under scripts/actions/spells/trust
    std::string               DisplayName{};
    xi::Species               Species{};
    bool                      Passive{};
    uint8                     MessagePage{};
    std::vector<MobSpellData> Spells;
    std::vector<xi::MobSkill> Skills;
    MobAttributesOverrides    Attributes{}; // overrides the species
};

} // namespace xi::data

namespace xi::data::datasets::trusts::wire
{

struct Document;

}

namespace xi::data::datasets::trusts
{

struct Dataset
{
    using Records      = std::vector<TrustData>; // sorted by id
    using YamlDocument = wire::Document;

    static constexpr std::string_view kDataPath{ "trusts" };
    static constexpr std::string_view kTitle{ "Trusts" };
    static constexpr std::string_view kDescription{ "Trusts a player can call, with their species, attributes, spells and TP moves." };

    static auto decode(std::string_view text) -> Records;
};

} // namespace xi::data::datasets::trusts
