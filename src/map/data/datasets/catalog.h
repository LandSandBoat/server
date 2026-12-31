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

#include "data/datasets/abilities/dataset.h"
#include "data/datasets/abilities/yaml.h"
#include "data/datasets/animation_locks/dataset.h"
#include "data/datasets/animation_locks/yaml.h"
#include "data/datasets/ecosystems/dataset.h"
#include "data/datasets/ecosystems/yaml.h"
#include "data/datasets/experience/dataset.h"
#include "data/datasets/experience/yaml.h"
#include "data/datasets/gardening/dataset.h"
#include "data/datasets/gardening/yaml.h"
#include "data/datasets/grades/dataset.h"
#include "data/datasets/grades/yaml.h"
#include "data/datasets/items/dataset.h"
#include "data/datasets/items/yaml.h"
#include "data/datasets/job_points/dataset.h"
#include "data/datasets/job_points/yaml.h"
#include "data/datasets/merits/dataset.h"
#include "data/datasets/merits/yaml.h"
#include "data/datasets/mob_skill_lists/dataset.h"
#include "data/datasets/mob_skill_lists/yaml.h"
#include "data/datasets/mob_skills/dataset.h"
#include "data/datasets/mob_skills/yaml.h"
#include "data/datasets/mob_spell_lists/dataset.h"
#include "data/datasets/mob_spell_lists/yaml.h"
#include "data/datasets/monstrosity/dataset.h"
#include "data/datasets/monstrosity/yaml.h"
#include "data/datasets/pets/dataset.h"
#include "data/datasets/pets/yaml.h"
#include "data/datasets/skills/dataset.h"
#include "data/datasets/skills/yaml.h"
#include "data/datasets/spells/dataset.h"
#include "data/datasets/spells/yaml.h"
#include "data/datasets/stats/dataset.h"
#include "data/datasets/stats/yaml.h"
#include "data/datasets/status_effects/dataset.h"
#include "data/datasets/status_effects/yaml.h"
#include "data/datasets/synergy_recipes/dataset.h"
#include "data/datasets/synergy_recipes/yaml.h"
#include "data/datasets/synth_recipes/dataset.h"
#include "data/datasets/synth_recipes/yaml.h"
#include "data/datasets/traits/dataset.h"
#include "data/datasets/traits/yaml.h"
#include "data/datasets/trusts/dataset.h"
#include "data/datasets/trusts/yaml.h"
#include "data/datasets/weapon_skills/dataset.h"
#include "data/datasets/weapon_skills/yaml.h"
#include "data/datasets/weather/dataset.h"
#include "data/datasets/weather/yaml.h"
#include "data/datasets/zones/instances/dataset.h"
#include "data/datasets/zones/instances/yaml.h"
#include "data/datasets/zones/mobs/dataset.h"
#include "data/datasets/zones/mobs/yaml.h"
#include "data/datasets/zones/npcs/dataset.h"
#include "data/datasets/zones/npcs/yaml.h"
#include "data/datasets/zones/regions/dataset.h"
#include "data/datasets/zones/regions/yaml.h"
#include "data/datasets/zones/settings/dataset.h"
#include "data/datasets/zones/settings/yaml.h"

#include <concepts>
#include <string_view>
#include <type_traits>

namespace xi::data::datasets
{

template <class T>
concept DatasetDefinition = requires(std::string_view input) {
    typename T::Records;
    typename T::YamlDocument;
    { T::kDataPath } -> std::convertible_to<std::string_view>;
    { T::kTitle } -> std::convertible_to<std::string_view>;
    { T::kDescription } -> std::convertible_to<std::string_view>;
    { T::decode(input) } -> std::same_as<typename T::Records>;
};

template <DatasetDefinition... Entries>
struct DatasetCatalog
{
    template <class Function>
    static void forEach(Function&& function)
    {
        (function(std::type_identity<Entries>{}), ...);
    }
};

using Catalog     = DatasetCatalog<animation_locks::Dataset, status_effects::Dataset, ecosystems::Dataset, merits::Dataset, grades::Dataset, stats::Dataset, skills::Dataset, experience::Dataset, monstrosity::Dataset, weapon_skills::Dataset, traits::Dataset, job_points::Dataset, spells::Dataset, mob_skills::Dataset, mob_skill_lists::Dataset, mob_spell_lists::Dataset, abilities::Dataset, pets::Dataset, trusts::Dataset, weather::Dataset, items::Dataset, synth_recipes::Dataset, synergy_recipes::Dataset, gardening::Dataset>;
using ZoneCatalog = DatasetCatalog<zones::settings::Dataset, zones::npcs::Dataset, zones::mobs::Dataset, zones::regions::Dataset, zones::instances::Dataset>;

} // namespace xi::data::datasets
