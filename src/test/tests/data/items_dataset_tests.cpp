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

#include "data/enums/item.h"
#include "data/enums/job.h"
#include "data/enums/pet_id.h"
#include "data/enums/spell.h"
#include "map/data/datasets/items/dataset.h"
#include "map/utils/dataset_loader.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <string>
#include <utility>

namespace
{

using ItemsDataset = xi::data::datasets::items::Dataset;

auto item(const xi::Item id) -> const xi::data::ItemData&
{
    static const auto loaded = xi::data::loadDataset<ItemsDataset>();
    return loaded.at(std::to_underlying(id));
}

} // namespace

TEST_CASE("items: usable blocks carry targets and timings", "[data][item]")
{
    const auto& potion = item(xi::Item::Potion);

    CHECK(potion.Type == xi::ItemType::Usable);
    REQUIRE(potion.Usable.has_value());
    CHECK(potion.Usable->ValidTargets == xi::TargetType::Self);
    CHECK(potion.Usable->CastTime == std::chrono::milliseconds(1000));
    CHECK(potion.Usable->Animation == 30);
    CHECK(potion.Stack == 1);
}

TEST_CASE("items: jobs all is WAR through RUN", "[data][item]")
{
    const auto& shirt = item(xi::Item::ChocoboShirt);

    REQUIRE(shirt.Equipment.has_value());
    CHECK(shirt.Equipment->Jobs == (1U << 22) - 1);
    CHECK((shirt.Equipment->Jobs & (1U << (std::to_underlying(xi::Job::MON) - 1))) == 0);
    CHECK(shirt.Equipment->Slots == xi::EquipSlotFlag::Body);

    REQUIRE(shirt.Equipment->Latents.size() == 3);
    CHECK(shirt.Equipment->Latents[0].Condition == xi::Latent::JobLevelBelow);
    CHECK(shirt.Equipment->Latents[0].Param == 31);
    CHECK(shirt.Equipment->Latents[0].Value == 50);
}

TEST_CASE("items: job lists become the equipment job mask", "[data][item]")
{
    const auto& cesti = item(xi::Item::Cesti);
    const auto  bit   = [](const xi::Job job)
    {
        return 1U << (std::to_underlying(job) - 1);
    };

    REQUIRE(cesti.Equipment.has_value());
    CHECK((cesti.Equipment->Jobs & bit(xi::Job::WAR)) != 0);
    CHECK((cesti.Equipment->Jobs & bit(xi::Job::DNC)) != 0);
    CHECK((cesti.Equipment->Jobs & bit(xi::Job::WHM)) == 0);
    CHECK(cesti.Equipment->Slots == xi::EquipSlotFlag::Main);
    CHECK(cesti.Equipment->Mods.at(xi::Mod::ACC) == 3);

    REQUIRE(cesti.Weapon.has_value());
    CHECK(cesti.Weapon->Skill == xi::SkillType::HandToHand);
    CHECK(cesti.Weapon->DamageType == xi::DamageType::HandToHand);
    CHECK(cesti.Weapon->Delay == 528);
    CHECK(cesti.Weapon->Damage == 1);
    CHECK(cesti.Weapon->Hits == 1);
}

TEST_CASE("items: pet mods group by pet", "[data][item]")
{
    const auto& earring = item(xi::Item::CharivariEarring);

    REQUIRE(earring.Equipment.has_value());
    const auto& automaton = earring.Equipment->PetMods.at(xi::PetModType::Automaton);
    CHECK(automaton.at(xi::Mod::ACC) == 3);
    CHECK(automaton.at(xi::Mod::MACC) == 3);
}

TEST_CASE("items: puppet elements pack one nibble per element", "[data][item]")
{
    const auto& head = item(xi::Item::HarlequinHead);

    REQUIRE(head.Puppet.has_value());
    CHECK(head.Puppet->Slot == xi::PuppetSlot::Head);
    CHECK(head.Puppet->ElementSlots == 0x222222);
}

TEST_CASE("items: furnishing blocks keep placement and footprint", "[data][item]")
{
    const auto& bedding = item(xi::Item::PileOfChocoboBedding);

    CHECK(bedding.SortName == "chocobo_bedding");
    REQUIRE(bedding.Furnishing.has_value());
    CHECK(bedding.Furnishing->Element == xi::Element::Dark);
    CHECK(bedding.Furnishing->Placement == xi::FurnishingPlacement::Floor);
    CHECK(bedding.Furnishing->SizeX == 5);
    CHECK(bedding.Furnishing->SizeY == 5);
    CHECK(bedding.Furnishing->Height == 160);
}

TEST_CASE("items: named latent params become ids", "[data][item]")
{
    const auto text = [](const std::string& latent)
    {
        return "items: {potion: {id: 4112, names: {jp: x}, type: equipment, equipment: {level: 1, latents: [{" + latent + ", mods: {acc: 3}}]}}}";
    };
    const auto param = [&](const std::string& latent)
    {
        return ItemsDataset::decode(text(latent)).at(4112).Equipment->Latents.at(0).Param;
    };

    CHECK(param("condition: weapon_drawn") == 0);
    CHECK(param("condition: hp_under_percent, param: 75") == 75);
    CHECK(param("condition: subjob, param: nin") == std::to_underlying(xi::Job::NIN));
    CHECK(param("condition: avatar_in_party, param: any") == 21);
    CHECK(param("condition: equipped_in_slot, param: main") == 0);
    CHECK(param("condition: equipped_in_slot, param: back") == 15);
    CHECK(param("condition: food_active, param: potion") == 4112);
    CHECK_THROWS(ItemsDataset::decode(text("condition: subjob, param: nobody")));
    CHECK_THROWS(ItemsDataset::decode(text("condition: hp_under_percent, param: nin")));
}

TEST_CASE("items: sub ids and jug pets are named", "[data][item]")
{
    CHECK(item(xi::Item::ScrollOfCure).SubId == 1);
    CHECK(item(xi::Item::TensionSpring).SubId == std::to_underlying(xi::Item::TensionSpringAttachment));
    CHECK(item(xi::Item::JugOfHerbalBroth).Weapon->SubSkill == std::to_underlying(xi::PetId::SheepFamiliar));
    CHECK(item(xi::Item::CipherOfOvjangsAlterEgo).SubId == (std::to_underlying(xi::Spell::Ovjang) | (2 << 12)));
    CHECK_THROWS(ItemsDataset::decode("items: {potion: {id: 4112, names: {jp: x}, type: usable, spell: cure, attachment: potion}}"));
    CHECK_THROWS(ItemsDataset::decode("items: {potion: {id: 4112, names: {jp: x}, type: usable, cipher_dialogue: 1}}"));
}
