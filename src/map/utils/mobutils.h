/*
===========================================================================

  Copyright (c) 2010-2015 Darkstar Dev Teams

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
#include "data/shared_types/mob_attributes/dataset.h"

#include <common/types/hash_map.h>

#include "data/datasets/ecosystems/dataset.h"
#include "data/datasets/zones/mobs/dataset.h"
#include "data/enums/ecosystem.h"
#include "data/enums/family.h"
#include "data/enums/mob_spell_list.h"
#include "entities/mob_entity.h"
#include "modifier.h"

class CInstance;
class CMobSpellList;
struct DropList_t;

struct ModsList_t
{
    uint32                  id;
    std::vector<CModifier*> mods;
    std::vector<CModifier*> mobMods;

    ModsList_t()
    : id(0)
    {
    }
};

enum class WeaknessType
{
    BLUE   = 0,
    YELLOW = 1,
    RED    = 2,
    WHITE  = 3
};

using ModsMap_t = HashMap<uint32, ModsList_t*>;

namespace mobutils
{

constexpr uint16 kDefaultMobDelay            = 240;
constexpr uint16 kDefaultMobDamageMultiplier = 100;

// A species with the attributes of its family and ecosystem already folded in.
struct SpeciesInfo
{
    xi::Ecosystem               Ecosystem{};
    xi::Family                  Family{};
    xi::data::MobAttributesData MobAttributes{};
};

// A template from a zone's mobs.yaml, with its loot and its own spells built.
struct MobTemplate
{
    xi::data::MobTemplateData Data;
    const DropList_t*         Loot{ nullptr };
    CMobSpellList*            Spells{ nullptr };
};

template <class T>
void ApplyStatRanks(T& out, const xi::data::StatRanksData& stats)
{
    out.strRank = static_cast<uint8>(stats.Str);
    out.dexRank = static_cast<uint8>(stats.Dex);
    out.vitRank = static_cast<uint8>(stats.Vit);
    out.agiRank = static_cast<uint8>(stats.Agi);
    out.intRank = static_cast<uint8>(stats.Int);
    out.mndRank = static_cast<uint8>(stats.Mnd);
    out.chrRank = static_cast<uint8>(stats.Chr);
    out.defRank = static_cast<uint8>(stats.Def);
    out.evaRank = static_cast<uint8>(stats.Eva);
    out.attRank = static_cast<uint8>(stats.Att);
    out.accRank = static_cast<uint8>(stats.Acc);
}

void LoadSpeciesData();
auto FindSpeciesData(uint16 speciesId) -> const SpeciesInfo*;
auto GetSpeciesData(uint16 speciesId) -> const SpeciesInfo&;
void ApplySpecies(CMobEntity* PMob);
void ApplySpecies(CMobEntity* PMob, const xi::data::MobAttributesData& attributes);
void CalculateMobStats(CMobEntity* PMob, bool recover = true);
void SetupJob(CMobEntity* PMob);
void SetupRoaming(CMobEntity* PMob);
void SetupDynamisMob(CMobEntity* PMob);
void SetupBattlefieldMob(CMobEntity* PMob);
void SetupEventMob(CMobEntity* PMob);
void SetupDungeonInstanceMob(CMobEntity* PMob);
void SetupPetSkills(CMobEntity* PMob);

auto JobSkillRankToBaseEvaRank(xi::Job mjob, xi::Job sjob) -> uint8;

auto GetBaseWeaponDamage(CMobEntity* PMob, uint16 slot) -> uint16;
auto GetMagicEvasion(CMobEntity* PMob) -> uint16;
auto GetBaseDefEva(CMobEntity* PMob, uint8 rank) -> uint16;
auto GetBaseSkill(CMobEntity* PMob, uint8 rank) -> uint16;
auto GetBaseToRank(uint8 rank, uint16 level) -> uint16;
auto GetSubJobStats(uint8 rank, uint16 level, uint16 stat) -> uint16;
auto MonipulatorBaseHP(xi::Job mjob, xi::Job sjob, uint8 level) -> uint32;
void GetAvailableSpells(CMobEntity* PMob);
void InitializeMob(CMobEntity* PMob);
void LoadSqlModifiers();
void Cleanup();

// get modifiers for pool / spawn
auto GetMobPoolMods(uint32 poolId, bool create = false) -> ModsList_t*;
auto GetMobSpawnMods(uint32 mobId, bool create = false) -> ModsList_t*;

void AddSqlModifiers(CMobEntity* PMob);

void SetSpellList(CMobEntity*, xi::MobSpellList);
void SetSpellList(CMobEntity*, CMobSpellList*);
void LoadTemplates(xi::ZoneId zoneId, HashMap<std::string, xi::data::MobTemplateData> zoneTemplates);
auto GetTemplates(xi::ZoneId zoneId) -> const HashMap<std::string, MobTemplate>&;
auto GetTemplate(xi::ZoneId zoneId, const std::string& name) -> const MobTemplate*;                                                 // nullptr when the zone has no such template
void ApplyTemplate(CMobEntity* PMob, const MobTemplate& mobTemplate, const xi::data::MobAttributesOverrides& spawnAttributes = {}); // every mob is built here
void RunInitScripts(CMobEntity* PMob);                                                                                              // call once the mob is in its zone or instance
auto InstantiateAlly(xi::ZoneId zoneId, const std::string& name, CInstance* = nullptr) -> CMobEntity*;
auto InstantiateDynamicMob(uint32 groupid, xi::ZoneId groupZoneId, xi::ZoneId targetZoneId) -> CMobEntity*;
void WeaknessTrigger(CBaseEntity* PTarget, WeaknessType level);

}; // namespace mobutils
