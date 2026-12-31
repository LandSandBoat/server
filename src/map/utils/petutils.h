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
#include "common/mmo.h"
#include "data/enums/damage_type.h"
#include "data/enums/ecosystem.h"
#include "data/enums/mob_spell_list.h"
#include "data/enums/pet_id.h"
#include "data/enums/pet_skill.h"
#include "data/enums/pet_type.h"
#include "data/enums/skill_type.h"
#include "modifier.h"

#include <map>
#include <string>
#include <vector>

struct Pet_t
{
    xi::PetId     id;
    xi::PetType   type;
    look_t        look;
    std::string   name;
    xi::Ecosystem EcoSystem;

    uint8 minLevel;
    uint8 maxLevel;

    uint8           name_prefix;
    uint8           modelSize{ 0 };
    float           modelHitboxSize{ 0.0f };
    uint16          m_Species;
    timer::duration time; // Duration of pet's "life span" before despawning

    uint8 mJob;
    uint8 sJob;
    uint8 m_Element;
    float HPscale; // HP boost percentage
    float MPscale; // MP boost percentage

    xi::SkillType  cmbSkill;
    uint16         cmbDelay;
    xi::DamageType m_dmgType;
    uint8          speed;
    // stat ranks
    uint8 strRank;
    uint8 dexRank;
    uint8 vitRank;
    uint8 agiRank;
    uint8 intRank;
    uint8 mndRank;
    uint8 chrRank;
    uint8 attRank;
    uint8 defRank;
    uint8 evaRank;
    uint8 accRank;

    uint16                        m_MobSkillList;
    std::vector<xi::PetSkill>     skills;
    std::map<uint16, std::string> names; // names a player can give it, keyed by the client name id

    // magic stuff
    xi::MobSpellList spellList;

    // resists
    int16 slash_sdt;
    int16 pierce_sdt;
    int16 hth_sdt;
    int16 impact_sdt;

    int16 magical_sdt;

    int16 fire_sdt;
    int16 ice_sdt;
    int16 wind_sdt;
    int16 earth_sdt;
    int16 thunder_sdt;
    int16 water_sdt;
    int16 light_sdt;
    int16 dark_sdt;

    int8 fire_res_rank;
    int8 ice_res_rank;
    int8 wind_res_rank;
    int8 earth_res_rank;
    int8 thunder_res_rank;
    int8 water_res_rank;
    int8 light_res_rank;
    int8 dark_res_rank;

    int8 paralyze_res_rank;
    int8 bind_res_rank;
    int8 silence_res_rank;
    int8 slow_res_rank;
    int8 poison_res_rank;
    int8 light_sleep_res_rank;
    int8 dark_sleep_res_rank;
    int8 blind_res_rank;
    int8 stun_res_rank;
    int8 gravity_res_rank;

    Pet_t()
    : id(xi::PetId::FireSpirit)
    , type(xi::PetType::Avatar)
    , EcoSystem(xi::Ecosystem::Unclassified)
    , minLevel(-1)
    , maxLevel(99)
    , name_prefix(0)
    , m_Species(0)
    , time(0s)
    , mJob(0)
    , sJob(0)
    , m_Element(0)
    , HPscale(1.f)
    , MPscale(1.f)
    , cmbSkill(xi::SkillType::None)
    , cmbDelay(0)
    , m_dmgType(xi::DamageType::None)
    , speed(0)
    , strRank(0)
    , dexRank(0)
    , vitRank(0)
    , agiRank(0)
    , intRank(0)
    , mndRank(0)
    , chrRank(0)
    , attRank(0)
    , defRank(0)
    , evaRank(0)
    , accRank(0)
    , m_MobSkillList(0)
    , spellList(xi::MobSpellList::None)
    , slash_sdt(0)
    , pierce_sdt(0)
    , hth_sdt(0)
    , impact_sdt(0)
    , magical_sdt(0)
    , fire_sdt(0)
    , ice_sdt(0)
    , wind_sdt(0)
    , earth_sdt(0)
    , thunder_sdt(0)
    , water_sdt(0)
    , light_sdt(0)
    , dark_sdt(0)
    , fire_res_rank(0)
    , ice_res_rank(0)
    , wind_res_rank(0)
    , earth_res_rank(0)
    , thunder_res_rank(0)
    , water_res_rank(0)
    , light_res_rank(0)
    , dark_res_rank(0)
    , paralyze_res_rank(0)
    , bind_res_rank(0)
    , silence_res_rank(0)
    , slow_res_rank(0)
    , poison_res_rank(0)
    , light_sleep_res_rank(0)
    , dark_sleep_res_rank(0)
    , blind_res_rank(0)
    , stun_res_rank(0)
    , gravity_res_rank(0)
    {
    }
};

class CBattleEntity;
class CPetEntity;

namespace petutils
{

void LoadPetList();
void FreePetList();
auto GetPetName(xi::PetId petId, uint16 nameId) -> std::string;

void SpawnPet(CBattleEntity* PMaster, xi::PetId petId, bool spawningFromZone);
void SpawnMobPet(CBattleEntity* PMaster, xi::PetId petId, bool preserveName = false);
void DetachPet(CBattleEntity* PMaster);
void DespawnPet(CBattleEntity* PMaster);
void DespawnPetAboveLevelSync(CBattleEntity* PMaster, uint8 syncLevel);
void AttackTarget(CBattleEntity* PMaster, CBattleEntity* PTarget);
void RetreatToMaster(CBattleEntity* PMaster);
void ExtendCharm(CBattleEntity* PPet, uint16 minSeconds, uint16 maxSeconds);
void LoadPet(CBattleEntity* PMaster, xi::PetId petId, bool spawningFromZone);

void CalculateAvatarStats(CBattleEntity* PMaster, CPetEntity* PPet);
void CalculateWyvernStats(CBattleEntity* PMaster, CPetEntity* PPet);
void CalculateJugPetStats(CBattleEntity* PMaster, CPetEntity* PPet);
void CalculateAutomatonStats(CBattleEntity* PMaster, CBattleEntity* PPet);
void CalculateLuopanStats(CBattleEntity* PMaster, CPetEntity* PPet);
void FinalizePetStatistics(CBattleEntity* PMaster, CPetEntity* PPet);

void SetupPetWithMaster(CBattleEntity* PMaster, CPetEntity* PPet);

auto CheckPetModType(CBattleEntity* PPet, xi::PetModType petmod) -> bool;
auto IsTandemActive(CBattleEntity* PAttacker) -> bool;

auto GetPetInfo(xi::PetId petId) -> Pet_t*;

}; // namespace petutils
