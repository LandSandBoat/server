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

#include "data/enums/action_category.h"
#include "data/enums/action_target.h"
#include "data/enums/automaton_frame.h"
#include "data/enums/automaton_head.h"
#include "data/enums/damage_type.h"
#include "data/enums/element.h"
#include "data/enums/immunity.h"
#include "data/enums/job.h"
#include "data/enums/mob_skill.h"
#include "data/enums/mob_skill_flag.h"
#include "data/enums/mob_spell_list.h"
#include "data/enums/msg_basic.h"
#include "data/enums/pet_id.h"
#include "data/enums/pet_skill.h"
#include "data/enums/pet_type.h"
#include "data/enums/skill_type.h"
#include "data/enums/skillchain_type.h"
#include "data/enums/species.h"
#include "data/enums/spell.h"
#include "data/enums/status_effect.h"
#include "data/enums/target_type.h"
#include "map/data/datasets/pets/dataset.h"
#include "map/data/shared_types/mob_attributes/dataset.h"
#include "map/data/yaml/merge.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iterator>
#include <string>
#include <variant>
#include <vector>

namespace
{

using PetsDataset = xi::data::datasets::pets::Dataset;

auto slurp(const std::string& path) -> std::string
{
    std::ifstream input(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
}

auto find(const xi::data::Pets& pets, const xi::PetId id) -> const xi::data::PetData&
{
    const auto it = std::ranges::find(pets.List, id, &xi::data::PetData::Id);
    REQUIRE(it != pets.List.end());
    return *it;
}

auto find(const xi::data::Pets& pets, const xi::PetSkill id) -> const xi::data::PetSkillData&
{
    const auto it = std::ranges::find(pets.Skills, id, &xi::data::PetSkillData::Id);
    REQUIRE(it != pets.Skills.end());
    return *it;
}

} // namespace

TEST_CASE("pets: read from data/pets.yaml", "[data][pets]")
{
    const auto pets = PetsDataset::decode(slurp("data/pets.yaml"));

    REQUIRE(std::ranges::is_sorted(pets.List, {}, &xi::data::PetData::Id));
    REQUIRE(std::ranges::is_sorted(pets.Skills, {}, &xi::data::PetSkillData::Id));

    const auto& carbuncle = find(pets, xi::PetId::Carbuncle);
    CHECK(carbuncle.Name == "Carbuncle");
    CHECK(carbuncle.Species == xi::Species::Carbuncle);
    CHECK(carbuncle.MinLevel == 1);
    CHECK(carbuncle.MaxLevel == 99);
    CHECK(carbuncle.Duration == std::chrono::seconds(0));
    CHECK(carbuncle.Element == xi::Element::Light);
    CHECK(carbuncle.DamageType == xi::DamageType::Slashing);

    const auto& sheep = find(pets, xi::PetId::SheepFamiliar);
    CHECK(sheep.MinLevel == 23);
    CHECK(sheep.MaxLevel == 35);
    CHECK(sheep.Duration == std::chrono::seconds(3600));
    CHECK(sheep.Element == xi::Element::None);
    CHECK(sheep.DamageType == xi::DamageType::Blunt);

    CHECK(find(pets, xi::PetId::CaitSith).Name == "Cait Sith");
    CHECK(find(pets, xi::PetId::Luopan).DamageType == xi::DamageType::None);
}

TEST_CASE("pets: type comes from the group", "[data][pets]")
{
    const auto pets = PetsDataset::decode(slurp("data/pets.yaml"));

    CHECK(find(pets, xi::PetId::FireSpirit).Type == xi::PetType::Avatar);
    CHECK(find(pets, xi::PetId::Siren).Type == xi::PetType::Avatar);
    CHECK(find(pets, xi::PetId::SheepFamiliar).Type == xi::PetType::JugPet);
    CHECK(find(pets, xi::PetId::EnergizedSefina).Type == xi::PetType::JugPet);
    CHECK(find(pets, xi::PetId::Wyvern).Type == xi::PetType::Wyvern);
    CHECK(find(pets, xi::PetId::StormwakerFrame).Type == xi::PetType::Automaton);
    CHECK(find(pets, xi::PetId::Luopan).Type == xi::PetType::Luopan);
}

TEST_CASE("pets: attributes come from the group, then the pet", "[data][pets]")
{
    const auto pets = PetsDataset::decode(slurp("data/pets.yaml"));

    const auto attributesOf = [&](const xi::PetId id)
    {
        const auto&                 pet = find(pets, id);
        xi::data::MobAttributesData attributes{};
        xi::data::applyOverrides(attributes, pet.GroupAttributes);
        xi::data::applyOverrides(attributes, pet.Attributes);
        return attributes;
    };

    const auto sheep = attributesOf(xi::PetId::SheepFamiliar);
    CHECK(find(pets, xi::PetId::SheepFamiliar).Species == xi::Species::Sheep);
    REQUIRE(sheep.Look.has_value());
    CHECK(sheep.Look->at(1) == 340);
    CHECK(sheep.MainJob == xi::Job::WAR);
    CHECK(sheep.CombatSkill == xi::SkillType::Scythe);
    CHECK(sheep.Delay == 320);
    CHECK(sheep.NamePrefix == 0);

    const auto nazuna = attributesOf(xi::PetId::NurseryNazuna);
    CHECK(nazuna.Look == sheep.Look);
    CHECK(nazuna.CombatSkill == xi::SkillType::Katana);
    CHECK(nazuna.Delay == 240);
    CHECK(nazuna.NamePrefix == 32);

    const auto& fireSpirit = find(pets, xi::PetId::FireSpirit);
    CHECK(fireSpirit.Species == xi::Species::FireElemental);
    CHECK(fireSpirit.SpellList == xi::MobSpellList::Firespirit);
}

TEST_CASE("pets: missing species and unused attributes are rejected", "[data][pets]")
{
    const auto core = slurp("data/pets.yaml");

    const auto noSpecies = std::array{ std::string{ "pets:\n  hare:\n    species: null\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, noSpecies)));

    const auto unused = std::array{ std::string{ "pets:\n  hare:\n    attributes: {charmable: true}\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, unused)));
}

TEST_CASE("pets: names belong to one kind of pet", "[data][pets]")
{
    const auto pets = PetsDataset::decode(slurp("data/pets.yaml"));

    const auto& wyvern = find(pets, xi::PetId::Wyvern);
    CHECK(wyvern.Names.at(1) == "Azure");
    CHECK_FALSE(wyvern.Names.contains(288));

    const auto& harlequin = find(pets, xi::PetId::HarlequinFrame);
    CHECK(harlequin.Names.at(288) == "Mk.IV");
    CHECK_FALSE(harlequin.Names.contains(1));
    CHECK(find(pets, xi::PetId::StormwakerFrame).Names == harlequin.Names);

    CHECK(find(pets, xi::PetId::Carbuncle).Names.empty());
}

TEST_CASE("pets: skills read from data/pets.yaml", "[data][pets]")
{
    const auto pets = PetsDataset::decode(slurp("data/pets.yaml"));

    const auto& healingRuby = find(pets, xi::PetSkill::HealingRuby);
    CHECK(healingRuby.Name == "healing_ruby");
    CHECK(healingRuby.MobSkill == xi::MobSkill::None);
    CHECK(healingRuby.Range == 20);
    CHECK(healingRuby.Target == (xi::TargetType::Self | xi::TargetType::PlayerParty));
    CHECK(healingRuby.Message == xi::MsgBasic::JaRecoversHp2);
    CHECK(healingRuby.Flags == xi::MobSkillFlag::BloodpactWard);
    CHECK(healingRuby.Category == xi::ActionCategory::PetSkillFinish);
    CHECK(healingRuby.PrepareTime == std::chrono::milliseconds(1000));
    CHECK_FALSE(healingRuby.Aoe.has_value());

    const auto& shiningRuby = find(pets, xi::PetSkill::ShiningRuby);
    REQUIRE(shiningRuby.Aoe.has_value());
    CHECK(shiningRuby.Aoe->Affects == (xi::ActionTarget::Self | xi::ActionTarget::Party));
    const auto* sphere = std::get_if<xi::data::AoeSphereData>(&shiningRuby.Aoe->Shape);
    REQUIRE(sphere != nullptr);
    CHECK(sphere->Origin == xi::SphereOrigin::Caster);
    CHECK(sphere->Radius == 14.0f);
    CHECK(shiningRuby.Flags == (xi::MobSkillFlag::NoTpCost | xi::MobSkillFlag::BloodpactWard));

    const auto& footKick = find(pets, xi::PetSkill::FootKick);
    CHECK(footKick.MobSkill == xi::MobSkill::FootKick3);
    CHECK(footKick.Category == xi::ActionCategory::MobSkillFinish);
    CHECK(footKick.Target == xi::TargetType::Enemy);
    CHECK(footKick.PrepareTime == std::chrono::milliseconds(200));
    CHECK(footKick.Skillchain == std::vector{ xi::SkillchainType::Reverberation });

    const auto& dustCloud = find(pets, xi::PetSkill::DustCloud);
    REQUIRE(dustCloud.Aoe.has_value());
    CHECK(dustCloud.Aoe->Affects == xi::ActionTarget::Hostile);
    const auto* cone = std::get_if<xi::data::AoeConeData>(&dustCloud.Aoe->Shape);
    REQUIRE(cone != nullptr);
    CHECK(cone->Distance == 10.0f);
    CHECK(dustCloud.Range == 3);

    CHECK(find(pets, xi::PetSkill::RegalGash).Category == xi::ActionCategory::MobSkillFinish);
    CHECK(find(pets, xi::PetSkill::RegalGash).MobSkill == xi::MobSkill::None);
    CHECK(find(pets, xi::PetSkill::ConcentricPulse).MobSkill == xi::MobSkill::ConcentricPulse);
    CHECK(find(pets, xi::PetSkill::Secretion).MasterRange == 8);
}

TEST_CASE("pets: every pet in a group has its own and shared skills", "[data][pets]")
{
    const auto pets = PetsDataset::decode(slurp("data/pets.yaml"));

    const auto& hareFamiliar = find(pets, xi::PetId::HareFamiliar);
    CHECK(hareFamiliar.Skills.size() == 4);
    CHECK(std::ranges::contains(hareFamiliar.Skills, xi::PetSkill::DustCloud));
    CHECK(find(pets, xi::PetId::KeenearedSteffi).Skills == hareFamiliar.Skills);

    const auto& luckyLulush = find(pets, xi::PetId::LuckyLulush);
    CHECK(luckyLulush.Skills.size() == 4);
    CHECK(std::ranges::contains(luckyLulush.Skills, xi::PetSkill::SnowCloud));
    CHECK(std::ranges::contains(luckyLulush.Skills, xi::PetSkill::FootKick));
    CHECK_FALSE(std::ranges::contains(luckyLulush.Skills, xi::PetSkill::DustCloud));

    CHECK(find(pets, xi::PetId::FireSpirit).Skills.empty());
}

TEST_CASE("pets: automaton weapon skills and spells", "[data][pets]")
{
    const auto pets = PetsDataset::decode(slurp("data/pets.yaml"));

    REQUIRE(std::ranges::is_sorted(pets.AutomatonWeaponSkills, {}, &xi::data::AutomatonWeaponSkillData::Id));
    REQUIRE(std::ranges::is_sorted(pets.AutomatonSpells, {}, &xi::data::AutomatonSpellData::Id));

    const auto slapstick = std::ranges::find(pets.AutomatonWeaponSkills, xi::MobSkill::SlapstickAutomaton, &xi::data::AutomatonWeaponSkillData::Id);
    REQUIRE(slapstick != pets.AutomatonWeaponSkills.end());
    CHECK(slapstick->SkillLevel == 0);
    CHECK(slapstick->Frames == std::vector{ xi::AutomatonFrame::Harlequin, xi::AutomatonFrame::Stormwaker });

    const auto cure = std::ranges::find(pets.AutomatonSpells, xi::Spell::Cure, &xi::data::AutomatonSpellData::Id);
    REQUIRE(cure != pets.AutomatonSpells.end());
    CHECK(cure->SkillLevel == 12);
    CHECK(cure->Heads.size() == 5);
    CHECK_FALSE(std::ranges::contains(cure->Heads, xi::AutomatonHead::Spiritreaver));
    CHECK(cure->Enfeeble == xi::StatusEffect::Ko);
    CHECK(cure->Removes == std::vector{ xi::StatusEffect::Lullaby, xi::StatusEffect::SleepIi, xi::StatusEffect::SleepI });

    const auto slow = std::ranges::find(pets.AutomatonSpells, xi::Spell::Slow, &xi::data::AutomatonSpellData::Id);
    REQUIRE(slow != pets.AutomatonSpells.end());
    CHECK(slow->Enfeeble == xi::StatusEffect::Slow);
    CHECK(slow->Immunity == xi::Immunity::Slow);
}

TEST_CASE("pets: bad automaton entries are rejected", "[data][pets]")
{
    const auto core = slurp("data/pets.yaml");

    const auto noHeads = std::array{ std::string{ "pets:\n  automaton:\n    spells:\n      cure: {heads: []}\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, noHeads)));

    const auto noFrames = std::array{ std::string{ "pets:\n  automaton:\n    weapon_skills:\n      daze_automaton: {frames: []}\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, noFrames)));

    const auto notAutomaton = std::array{ std::string{ "pets:\n  wyvern:\n    spells:\n      cure: {heads: [harlequin]}\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, notAutomaton)));
}

TEST_CASE("pets: bad shared skills are rejected", "[data][pets]")
{
    const auto core = slurp("data/pets.yaml");

    const auto twice = std::array{ std::string{ "pets:\n  snow_hare:\n    shared_skills: [snow_cloud]\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, twice)));

    const auto undefined = std::array{ std::string{ "pets:\n  hare:\n    skills:\n      foot_kick: null\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, undefined)));
}

TEST_CASE("pets: invalid areas are rejected", "[data][pets]")
{
    const auto core = slurp("data/pets.yaml");

    const auto rearCone = std::array{ std::string{ "pets:\n  hare:\n    skills:\n      dust_cloud:\n        aoe: {cone: {origin: rear}}\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, rearCone)));

    const auto both = std::array{ std::string{ "pets:\n  hare:\n    skills:\n      dust_cloud:\n        aoe: {sphere: {origin: caster, radius: 4}}\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, both)));

    const auto masterRangeWithArea = std::array{ std::string{ "pets:\n  hare:\n    skills:\n      dust_cloud: {master_range: 8}\n" } };
    CHECK_THROWS(PetsDataset::decode(xi::data::mergeYaml(core, masterRangeWithArea)));
}
