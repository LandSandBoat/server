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

#include "battle_entity.h"

#include <algorithm>
#include <set>

#include "enums/four_cc.h"

#include "common/database.h"
#include "common/logging.h"
#include "common/utils.h"

#include "action/action.h"
#include "action/interrupts.h"
#include "ai/ai_container.h"
#include "ai/helpers/targetfind.h"
#include "ai/states/ability_state.h"
#include "ai/states/attack_state.h"
#include "ai/states/death_state.h"
#include "ai/states/despawn_state.h"
#include "ai/states/inactive_state.h"
#include "ai/states/magic_state.h"
#include "ai/states/mobskill_state.h"
#include "ai/states/range_state.h"
#include "ai/states/weaponskill_state.h"
#include "attack.h"
#include "attackround.h"
#include "data/enums/mob_mod.h"
#include "enmity_container.h"
#include "entities/automaton_entity.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/pet_entity.h"
#include "items/item_weapon.h"
#include "job_points.h"
#include "lua/luautils.h"
#include "monstrosity.h"
#include "notoriety_container.h"
#include "packets/s2c/0x029_battle_message.h"
#include "recast_container.h"
#include "roe.h"
#include "status_effect_container.h"
#include "trust_entity.h"
#include "utils/battleutils.h"
#include "utils/charutils.h"
#include "utils/fishingutils.h"
#include "utils/messageutils.h"
#include "utils/mobutils.h"
#include "utils/mountutils.h"
#include "utils/petutils.h"
#include "utils/puppetutils.h"
#include "utils/zoneutils.h"
#include "weapon_skill.h"

CBattleEntity::CBattleEntity()
{
    TracyZoneScoped;

    m_OwnerID.clean();

    m_Weapons[SLOT_MAIN]   = nullptr;
    m_Weapons[SLOT_SUB]    = nullptr;
    m_Weapons[SLOT_RANGED] = nullptr;
    m_Weapons[SLOT_AMMO]   = nullptr;

    std::memset(&health, 0, sizeof(health));
    health.maxhp = 1;

    StatusEffectContainer = std::make_unique<CStatusEffectContainer>(this);
    PRecastContainer      = std::make_unique<CRecastContainer>(this);
    PNotorietyContainer   = std::make_unique<CNotorietyContainer>(this);

    m_modStat[xi::Mod::SLASH_SDT]  = 0;
    m_modStat[xi::Mod::PIERCE_SDT] = 0;
    m_modStat[xi::Mod::HTH_SDT]    = 0;
    m_modStat[xi::Mod::IMPACT_SDT] = 0;

    BattleHistory.lastHitTaken_atkType = xi::AttackType::None;
}

CBattleEntity::~CBattleEntity()
{
    TracyZoneScoped;
}

auto CBattleEntity::IsDualWielding() -> bool
{
    if (objtype == TYPE_MOB)
    {
        return static_cast<CMobEntity*>(this)->getMobMod(xi::MobMod::DualWield) != 0;
    }

    return m_dualWield;
}

auto CBattleEntity::isDead() const -> bool
{
    return (health.hp <= 0 || status == xi::Status::Disappear || PAI->IsCurrentState<CDeathState>() || PAI->IsCurrentState<CDespawnState>());
}

auto CBattleEntity::isAlive() const -> bool
{
    return !isDead();
}

auto CBattleEntity::isFullyHealed() const -> bool
{
    if (isAlive())
    {
        if (health.hp >= health.maxhp && health.mp >= health.maxmp)
        {
            return true;
        }
    }
    return false;
}

auto CBattleEntity::isInDynamis() -> bool
{
    auto* PZone = loc.zone == nullptr ? zoneutils::GetZone(loc.destination) : loc.zone;
    if (PZone)
    {
        return (PZone->GetTypeMask() & xi::ZoneType::Dynamis) != xi::ZoneType::Unknown;
    }
    return false;
}

auto CBattleEntity::isInAssault() -> bool
{
    if (loc.zone != nullptr)
    {
        return (loc.zone->GetTypeMask() & xi::ZoneType::Instanced) != xi::ZoneType::Unknown &&
               (loc.zone->GetRegionID() >= xi::Region::WestAhtUrhgan && loc.zone->GetRegionID() <= xi::Region::Alzadaal);
    }
    return false;
}

auto CBattleEntity::isInAdoulin() -> bool
{
    if (loc.zone != nullptr)
    {
        xi::ZoneId zoneid = loc.zone->GetID();
        switch (zoneid)
        {
            case xi::ZoneId::WesternAdoulin:
            case xi::ZoneId::EasternAdoulin:
            case xi::ZoneId::MogGarden:
            case xi::ZoneId::SilverKnife:
            case xi::ZoneId::CelenniaMemorialLibrary:
                return true;
            default:
                break;
        }
    }
    return false;
}

auto CBattleEntity::isInGarrison() -> bool
{
    return luautils::callGlobal<bool>("xi.garrison.isInGarrison", this);
}

auto CBattleEntity::inMogHouse() -> bool
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(this))
    {
        return PChar->inMogHouse();
    }

    return false;
}

// return true if the mob has immunity
auto CBattleEntity::hasImmunity(xi::Immunity imID) -> bool
{
    if (objtype == TYPE_MOB || objtype == TYPE_PET)
    {
        return (m_Immunity & imID) != xi::Immunity::None;
    }
    return false;
}

auto CBattleEntity::isAsleep() -> bool
{
    return PAI->IsCurrentState<CInactiveState>();
}

auto CBattleEntity::isMounted() const -> bool
{
    return (animation == xi::Animation::Chocobo || animation == xi::Animation::Mount);
}

auto CBattleEntity::isSitting() -> bool
{
    return (animation == xi::Animation::Healing || animation == xi::Animation::Sit || (animation >= xi::Animation::Sitchair0 && animation <= xi::Animation::Sitchair10));
}

/************************************************************************
 *                                                                       *
 *  Recalculate hp and mp maximum values, taking into account modifiers  *
 *                                                                       *
 ************************************************************************/

void CBattleEntity::UpdateHealth()
{
    TracyZoneScoped;

    float weaknessPower = (100.0f + getMod(xi::Mod::WEAKNESS_PCT)) / 100.0f;
    float cursePower    = (100.0f + getMod(xi::Mod::CURSE_PCT)) / 100.0f;
    float HPPPower      = (100.0f + getMod(xi::Mod::HPP)) / 100.0f;
    float MPPPower      = (100.0f + getMod(xi::Mod::MPP)) / 100.0f;

    // Calculate "base" hp/mp with weakness, curse, HP mods. Raw HP/MP mods from food are post-curse.
    // Note: Afflictor was noted to use exactly 75/256 for curse power
    int32 baseHPBonus = std::floor((std::floor((health.maxhp + getMod(xi::Mod::BASE_HP)) * weaknessPower) + getMod(xi::Mod::HP)) * cursePower);
    int32 baseMPBonus = std::floor((std::floor((health.maxmp + getMod(xi::Mod::BASE_MP)) * weaknessPower) + getMod(xi::Mod::MP)) * cursePower);

    // Store base HP/MP Bonus for HP/MP% latents here
    health.latenthp = baseHPBonus;
    health.latentmp = baseMPBonus;

    // add in food
    baseHPBonus += getMod(xi::Mod::FOOD_HP);
    baseMPBonus += getMod(xi::Mod::FOOD_MP);

    // Resolve HP/MP conversion
    int32 HPMPConvertDiff = getMod(xi::Mod::CONVMPTOHP) - getMod(xi::Mod::CONVHPTOMP);
    int32 convertHP       = 0;
    int32 convertMP       = 0;

    // positive = convert HP to MP wins out
    if (HPMPConvertDiff > 0)
    {
        convertHP = std::min(baseMPBonus, HPMPConvertDiff);
        convertMP = -convertHP;
    }
    else if (HPMPConvertDiff < 0) // negative = convert MP to HP wins out
    {
        // -1 so we don't end up with zero HP...
        convertMP = std::min(baseHPBonus - 1, -HPMPConvertDiff);
        convertHP = -convertMP;
    }

    // add in convert HP/MP..
    baseHPBonus = std::floor((baseHPBonus + convertHP) * HPPPower);
    baseMPBonus = std::floor((baseMPBonus + convertMP) * MPPPower);

    // Food is additive at the end
    float foodHPBonus = std::min<int16>(baseHPBonus * getMod(xi::Mod::FOOD_HPP) / 100, getMod(xi::Mod::FOOD_HP_CAP));
    float foodMPBonus = std::min<int16>(baseMPBonus * getMod(xi::Mod::FOOD_MPP) / 100, getMod(xi::Mod::FOOD_MP_CAP));

    health.modhp = baseHPBonus + foodHPBonus;
    health.modmp = baseMPBonus + foodMPBonus;

    if (dynamic_cast<const CCharEntity*>(this) != nullptr)
    {
        health.modhp = std::clamp(health.modhp, 1, 9999);
        health.modmp = std::clamp(health.modmp, 0, 9999);
    }

    health.hp = std::clamp(health.hp, 0, health.modhp);
    health.mp = std::clamp(health.mp, 0, health.modmp);

    updatemask |= UPDATE_HP;
}

/************************************************************************
 *                                                                       *
 *  Get current number of hit points                                     *
 *                                                                       *
 ************************************************************************/

auto CBattleEntity::GetHPP() const -> uint8
{
    if (health.hp == 0)
    {
        return 0;
    }

    return static_cast<uint8>(std::max<uint8>(1, std::floor((static_cast<float>(health.hp) / static_cast<float>(GetMaxHP())) * 100.0f)));
}

auto CBattleEntity::GetMaxHP() const -> int32
{
    return health.modhp;
}

/************************************************************************
 *                                                                       *
 *  Get current number of mana points                                    *
 *                                                                       *
 ************************************************************************/

auto CBattleEntity::GetMPP() const -> uint8
{
    if (health.mp == 0)
    {
        return 0;
    }

    return static_cast<uint8>(std::max<uint8>(1, std::floor((static_cast<float>(health.mp) / static_cast<float>(GetMaxMP())) * 100.0f)));
}

auto CBattleEntity::GetMaxMP() const -> int32
{
    return health.modmp;
}

/************************************************************************
 *                                                                       *
 *  Movement speed, taking into account modifiers                        *
 *  Note: retail speeds show as a float in the client,                   *
 *        yet in the packet it seems to be just one byte 0-255..         *
 *                                                                       *
 ************************************************************************/

auto CBattleEntity::UpdateSpeed(bool run) -> uint8
{
    int16 outputSpeed = 0;

    // Mount speed. Independent from regular speed and unaffected by most things.
    if (isMounted())
    {
        outputSpeed = settings::get<uint8>("map.MOUNT_SPEED") / 2;

        if (const auto* PChar = dynamic_cast<const CCharEntity*>(this); PChar && mountutils::isPersonalChocobo(PChar))
        {
            outputSpeed = mountutils::personalChocoboSpeed(PChar) / 2;
        }

        outputSpeed *= 1.0f + static_cast<float>(getMod(xi::Mod::MOUNT_MOVE)) / 100.0f;
    }
    else if (baseSpeed == 0 || getMod(xi::Mod::MOVE_SPEED_OVERRIDE) < 0)
    {
        outputSpeed = 0;
    }
    else if (getMod(xi::Mod::MOVE_SPEED_OVERRIDE) > 0)
    {
        // GM speed bypass.
        // Speed cap can be bypassed. Ex. Feast of swords. GM speed.
        // TODO: Find exceptions. Add them here.
        outputSpeed = getMod(xi::Mod::MOVE_SPEED_OVERRIDE);
    }
    else
    {
        // Gear penalties.
        int8 additiveMods = static_cast<int8>(getMod(xi::Mod::MOVE_SPEED_STACKABLE));

        // Gravity and Curse. They seem additive to each other and the sum seems to be multiplicative.
        float weightFactor = std::clamp<float>(1.0f - static_cast<float>(getMod(xi::Mod::MOVE_SPEED_WEIGHT_PENALTY)) / 100.0f, 0.1f, 1.0f);

        // Flee.
        float fleeFactor = std::clamp<float>(1.0f + static_cast<float>(getMod(xi::Mod::MOVE_SPEED_FLEE)) / 10000.0f, 1.0f, 2.0f);

        // Cheer KI's
        float cheerFactor = (99.0f + static_cast<float>(getMod(xi::Mod::MOVE_SPEED_CHEER))) / 99.0f;

        // Bolter's Roll. Additive
        uint8 boltersRollEffect = static_cast<uint8>(getMod(xi::Mod::MOVE_SPEED_BOLTERS_ROLL));

        // Positive movement speed from gear and from Atmas. Only highest applies. Multiplicative to base speed.
        float gearFactor = 1.0f;

        if (dynamic_cast<const CCharEntity*>(this) != nullptr)
        {
            gearFactor = std::clamp<float>(1.0f + static_cast<float>(getMaxGearMod(xi::Mod::MOVE_SPEED_GEAR_BONUS)) / 100.0f, 1.0f, 1.25f);
        }

        // Quickening and Mazurka. They share a cap. Additive.
        uint8 mazurkaQuickeningEffect = std::clamp<uint8>(getMod(xi::Mod::MOVE_SPEED_QUICKENING) + getMod(xi::Mod::MOVE_SPEED_MAZURKA), 0, 10);

        // We have all the modifiers needed. Calculate final speed.
        // This MUST BE DONE IN THIS ORDER. Using int8 data type, we use that to floor.
        outputSpeed = baseSpeed + additiveMods;
        outputSpeed = outputSpeed * weightFactor;
        outputSpeed = outputSpeed * fleeFactor;
        outputSpeed = outputSpeed * cheerFactor;
        outputSpeed = outputSpeed + boltersRollEffect;
        outputSpeed = outputSpeed * gearFactor;
        if (outputSpeed > 0)
        {
            outputSpeed = outputSpeed + mazurkaQuickeningEffect;
        }

        // Set cap if a PC (Default 80).
        if (dynamic_cast<const CCharEntity*>(this) != nullptr)
        {
            outputSpeed = std::clamp<int16>(outputSpeed, 0, settings::get<uint8>("map.SPEED_LIMIT"));
        }

        if (run && outputSpeed > 0)
        {
            float multiplier = settings::get<float>("map.MOB_RUN_SPEED_MULTIPLIER");
            if (multiplier > 1.0f)
            {
                if (auto* mobEntity = dynamic_cast<CMobEntity*>(this))
                {
                    // mob has a custom multiplier
                    if (mobEntity->getMobMod(xi::MobMod::RunSpeedMult) > 0)
                    {
                        multiplier = mobEntity->getMobMod(xi::MobMod::RunSpeedMult) / 100.0f;
                    }

                    // if some weight penalty (like gravity) then cut the multiplier
                    // (for mobs with default boost of 2.5 then boost becomes 1.20)
                    if (mobEntity->getMod(xi::Mod::MOVE_SPEED_WEIGHT_PENALTY) > 0)
                    {
                        multiplier *= 0.48f;
                    }

                    // Ensure the multiplier is at least 1.0 so that multiplier never decreases speed
                    multiplier = std::max<float>(multiplier, 1.0f);

                    outputSpeed *= multiplier;
                }
            }
        }
    }

    speed = static_cast<uint8>(std::clamp<int16>(outputSpeed, std::numeric_limits<uint8>::min(), std::numeric_limits<uint8>::max()));

    return speed;
}

auto CBattleEntity::CanRest() const -> bool
{
    return !getMod(xi::Mod::REGEN_DOWN) && !StatusEffectContainer->HasStatusEffectByFlag(xi::StatusEffectFlag::NoRest);
}

auto CBattleEntity::Rest(float rate) -> bool
{
    bool didRest = false;

    if (health.hp != health.maxhp || health.mp != health.maxmp)
    {
        // recover some HP and MP
        uint32 recoverHP = (uint32)(health.maxhp * rate);
        uint32 recoverMP = (uint32)(health.maxmp * rate);
        addHP(recoverHP);
        addMP(recoverMP);
        didRest = true;
    }

    if (health.tp > 0)
    {
        // lower TP
        addTP((int16)(rate * -500));
        didRest = true;
    }

    return didRest;
}

auto CBattleEntity::GetWeaponDelay(bool tp) -> uint32
{
    TracyZoneScoped;

    uint32 finalDelay = 8000; // 480 (base) * 1000 / 60 (millisecond conversion)

    if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]))
    {
        bool isJugPet = objtype == TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::JugPet;

        const auto* PMonipulator = monstrosity::AsMonipulator(this);

        const auto baseDelay = [&]() -> uint16
        {
            if (PMonipulator != nullptr)
            {
                return monstrosity::GetWeaponDelay(PMonipulator);
            }

            return weapon->getDelay();
        }();

        auto weaponDelay = static_cast<uint16>(baseDelay + getMod(xi::Mod::DELAY));

        // Flat bonuses/Penalties (Bonuses would be negative in value)
        int16 martialArts = 0;

        // Multipliers
        float dualWieldMultiplier = 1.0f;
        float hasteMultiplier     = 1.0f;
        float delayModMultiplier  = 1.0f + getMod(xi::Mod::DELAYP) / 100.0f;

        // H2H (Mobs, Jugpets and Monipulators do not benefit from Martial Arts)
        // TODO: Do Trusts benefit from Martial Arts?
        if (weapon->isHandToHand() && objtype != TYPE_MOB && !isJugPet && PMonipulator == nullptr)
        {
            martialArts = getMod(xi::Mod::MARTIAL_ARTS) * 1000 / 60; // TODO: Job points?
        }

        // Sub-weapon
        // TODO: Capture if mobs get a delay reduction from DUAL_WIELD. This may be a similar scenario to MARTIAL_ARTS where they use a defined delay and but no benefit from traits.
        else if (auto* subweapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_SUB]);
                 subweapon && subweapon->getDmgType() > xi::DamageType::None && subweapon->getDmgType() < xi::DamageType::HandToHand)
        {
            weaponDelay         = weaponDelay + subweapon->getDelay();
            dualWieldMultiplier = 1.0f - getMod(xi::Mod::DUAL_WIELD) / 100.0f;
        }

        // Handle Hundred Fists directly.
        if (!tp && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::HundredFists))
        {
            finalDelay = std::clamp<uint16>(weaponDelay - martialArts, 1600, 8000);
            finalDelay = finalDelay * 0.25f;

            return finalDelay;
        }

        // Haste and delay reductions that don't affect tp.
        if (!tp)
        {
            // Haste
            bool specialAttackList = false;
            if (auto* mobEntity = dynamic_cast<CMobEntity*>(this))
            {
                if (mobEntity->getMobMod(xi::MobMod::AttackSkillList) != 0)
                {
                    specialAttackList = true;
                }
            }

            if (!specialAttackList)
            {
                float hasteMagic   = getMod(xi::Mod::HASTE_MAGIC) / 10000.0f;
                float hasteAbility = getMod(xi::Mod::HASTE_ABILITY) / 10000.0f;
                float hasteGear    = getMod(xi::Mod::HASTE_GEAR) / 10000.0f;

                if (weapon->isTwoHanded())
                {
                    hasteAbility = hasteAbility + getMod(xi::Mod::TWOHAND_HASTE_ABILITY) / 10000.0f;
                }

                hasteMagic   = std::clamp<float>(hasteMagic, -1.0f, 0.4375f);
                hasteAbility = std::clamp<float>(hasteAbility, -0.25f, 0.25f);
                hasteGear    = std::min(hasteGear, 0.25f);

                float hasteCap  = 1.0f - settings::get<float>("main.DELAY_REDUCTION_CAP");
                hasteMultiplier = std::clamp<float>(1.0f - hasteMagic - hasteAbility - hasteGear, hasteCap, 2.0f);
            }
        }

        // Store upper and lower values.
        uint16 minDelay = weaponDelay * 0.2;
        uint32 maxDelay = weaponDelay * 2;

        // Apply delay modifications.
        finalDelay = weaponDelay - martialArts;
        finalDelay = finalDelay * dualWieldMultiplier;
        finalDelay = finalDelay * hasteMultiplier;
        finalDelay = finalDelay * delayModMultiplier;

        // Clamp
        finalDelay = std::clamp<uint32>(finalDelay, minDelay, maxDelay);
    }

    return finalDelay;
}

auto CBattleEntity::GetMeleeRange(const CBattleEntity* target) const -> float
{
    return modelHitboxSize + 2.0f + target->modelHitboxSize;
}

auto CBattleEntity::GetRangedAttackRange() -> float
{
    return 25.0f;
}

auto CBattleEntity::GetRangedWeaponDelay(bool forTPCalc) -> int16
{
    CItemWeapon* PRange = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_RANGED]);
    CItemWeapon* PAmmo  = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_AMMO]);

    // base delay
    int16 delay = 0;

    if (PRange && PRange->getDamage() != 0)
    {
        delay = PRange->getBaseDelay();

        if (PAmmo && forTPCalc)
        {
            delay += PAmmo->getBaseDelay();
        }
    }
    else if (PAmmo && PAmmo->getDamage() != 0)
    {
        delay = PAmmo->getBaseDelay();
    }

    // multiple the base delays by 1000 so final delays are in ms
    // divide by 120 to convert the delays to actual times
    delay = (delay - getMod(xi::Mod::RANGED_DELAY)) * 1000 / 120;

    // apply haste and delay reductions that don't affect tp
    if (!forTPCalc)
    {
        delay = delay * ((100.0f + getMod(xi::Mod::RANGED_DELAYP)) / 100.0f);
    }
    return delay;
}

auto CBattleEntity::GetAmmoDelay() -> int16
{
    CItemWeapon* PAmmo = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_AMMO]);

    int delay = 0;
    if (PAmmo != nullptr && PAmmo->getDamage() != 0)
    {
        delay = PAmmo->getDelay() / 2;
    }

    return delay;
}

auto CBattleEntity::GetMainWeaponDmg() -> uint16
{
    TracyZoneScoped;

    if (objtype == TYPE_MOB)
    {
        auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]);

        int32 weaponDamage       = weapon->getDamage();
        int32 baseDamageModifier = 0;
        int32 damageModifier     = getMod(xi::Mod::MAIN_DMG_RATING);
        float damageMultiplier   = 1.0f;
        int32 weaponDamageOffset = 0;

        if (auto* PMob = dynamic_cast<CMobEntity*>(this))
        {
            weaponDamageOffset = PMob->getMobMod(xi::MobMod::DamageOffset);
            damageMultiplier   = PMob->m_dmgMult / 100.0f;

            // Add this mod to increase a mobs damage by a base amount
            if (PMob->getMobMod(xi::MobMod::BaseDamageModifier) != 0)
            {
                baseDamageModifier = PMob->getMobMod(xi::MobMod::BaseDamageModifier);
            }

            if (PMob->getMobMod(xi::MobMod::BaseDamageMultiplier) != 0)
            {
                damageMultiplier = PMob->getMobMod(xi::MobMod::BaseDamageMultiplier) / 100.0f;
            }
        }

        int32 damage = static_cast<int32>(std::floor((weaponDamage + baseDamageModifier) * damageMultiplier));

        damage += damageModifier + weaponDamageOffset;
        damage = std::clamp(damage, 1, 65535);

        return static_cast<uint16>(damage);
    }
    else if (objtype == TYPE_PET)
    {
        auto* PPetEntity = static_cast<CPetEntity*>(this);

        if (PPetEntity->getPetType() == xi::PetType::Automaton)
        {
            return std::floor((GetSkill(xi::SkillType::AutomatonMelee) / 8.7f) * 2.0f + 3.0f) + getMod(xi::Mod::MAIN_DMG_RATING);
        }
        else
        {
            // Avatars, Jug Pets, Wyverns
            // Base damage and damage offset defined in petutils.
            auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]);

            int32 weaponDamage       = weapon->getDamage();
            int32 baseDamageModifier = 0;
            int32 damageModifier     = getMod(xi::Mod::MAIN_DMG_RATING);
            float damageMultiplier   = 1.0f;
            int32 weaponDamageOffset = 0;

            weaponDamageOffset = PPetEntity->getMobMod(xi::MobMod::DamageOffset);
            damageMultiplier   = PPetEntity->m_dmgMult / 100.0f;

            // Add this mod to increase a mobs damage by a base amount
            if (PPetEntity->getMobMod(xi::MobMod::BaseDamageModifier) != 0)
            {
                baseDamageModifier = PPetEntity->getMobMod(xi::MobMod::BaseDamageModifier);
            }
            if (PPetEntity->getMobMod(xi::MobMod::BaseDamageMultiplier) != 0)
            {
                damageMultiplier = PPetEntity->getMobMod(xi::MobMod::BaseDamageMultiplier) / 100.0f;
            }

            int32 damage = static_cast<int32>(std::floor((weaponDamage + baseDamageModifier) * damageMultiplier));

            damage += damageModifier + weaponDamageOffset;
            damage = std::clamp(damage, 1, 65535);

            return static_cast<uint16>(damage);
        }
    }

    if (const auto* PMonipulator = monstrosity::AsMonipulator(this))
    {
        return monstrosity::GetBaseDamage(PMonipulator, xi::Mod::MAIN_DMG_RATING);
    }

    if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]))
    {
        if ((weapon->getReqLvl() > GetMLevel()) && dynamic_cast<const CCharEntity*>(this) != nullptr)
        {
            // TODO: Determine the difference between augments and latents w.r.t. equipment scaling.
            // MAIN_DMG_RATING already has equipment scaling applied elsewhere.
            uint16 dmg = weapon->getDamage();
            dmg *= GetMLevel() * 3;
            dmg /= 4;
            dmg /= weapon->getReqLvl();
            return dmg + weapon->getModifier(xi::Mod::DMG_RATING) + getMod(xi::Mod::MAIN_DMG_RATING);
        }
        else
        {
            return weapon->getDamage() + weapon->getModifier(xi::Mod::DMG_RATING) + getMod(xi::Mod::MAIN_DMG_RATING);
        }
    }
    return 0;
}

auto CBattleEntity::GetSubWeaponDmg() -> uint16
{
    TracyZoneScoped;

    if (objtype == TYPE_MOB ||
        (objtype == TYPE_PET &&
         static_cast<CPetEntity*>(this)->getPetType() != xi::PetType::Automaton))
    {
        auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_SUB]);

        int32 weaponDamage       = weapon->getDamage();
        int32 baseDamageModifier = 0;
        int32 damageModifier     = getMod(xi::Mod::SUB_DMG_RATING);
        float damageMultiplier   = 1.0f;
        int32 weaponDamageOffset = 0;

        if (auto* PMob = dynamic_cast<CMobEntity*>(this))
        {
            weaponDamageOffset = PMob->getMobMod(xi::MobMod::DamageOffset);
            damageMultiplier   = PMob->m_dmgMult / 100.0f;

            // Add this mod to increase a mobs damage by a base amount
            if (PMob->getMobMod(xi::MobMod::BaseDamageModifier) != 0)
            {
                baseDamageModifier = PMob->getMobMod(xi::MobMod::BaseDamageModifier);
            }

            if (PMob->getMobMod(xi::MobMod::BaseDamageMultiplier) != 0)
            {
                damageMultiplier = PMob->getMobMod(xi::MobMod::BaseDamageMultiplier) / 100.0f;
            }
        }

        int32 damage = static_cast<int32>(std::floor((weaponDamage + baseDamageModifier) * damageMultiplier));

        damage += damageModifier + weaponDamageOffset;
        damage = std::clamp(damage, 1, 65535);

        return static_cast<uint16>(damage);
    }

    if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_SUB]))
    {
        if ((weapon->getReqLvl() > GetMLevel()) && dynamic_cast<const CCharEntity*>(this) != nullptr)
        {
            uint16 dmg = weapon->getDamage();
            dmg *= GetMLevel() * 3;
            dmg /= 4;
            dmg /= weapon->getReqLvl();
            return dmg + weapon->getModifier(xi::Mod::DMG_RATING) + getMod(xi::Mod::SUB_DMG_RATING);
        }
        else
        {
            return weapon->getDamage() + weapon->getModifier(xi::Mod::DMG_RATING) + getMod(xi::Mod::SUB_DMG_RATING);
        }
    }
    return 0;
}

auto CBattleEntity::GetRangedWeaponDmg() -> uint16
{
    TracyZoneScoped;

    // Ranged monster moves such as Sharp Sting hit as hard as the Monipulator's melee.
    if (const auto* PMonipulator = monstrosity::AsMonipulator(this))
    {
        return monstrosity::GetBaseDamage(PMonipulator, xi::Mod::RANGED_DMG_RATING);
    }

    uint16 dmg = 0;

    if (objtype == TYPE_MOB)
    {
        auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_RANGED]);

        int32 weaponDamage       = weapon->getDamage();
        int32 baseDamageModifier = 0;
        int32 damageModifier     = getMod(xi::Mod::RANGED_DMG_RATING);
        float damageMultiplier   = 1.0f;
        int32 weaponDamageOffset = 0;

        if (auto* PMob = dynamic_cast<CMobEntity*>(this))
        {
            weaponDamageOffset = PMob->getMobMod(xi::MobMod::RangedDamageOffset);
            damageMultiplier   = PMob->m_dmgMult / 100.0f;

            // Add this mod to increase a mobs damage by a base amount
            if (PMob->getMobMod(xi::MobMod::BaseDamageModifier) != 0)
            {
                baseDamageModifier = PMob->getMobMod(xi::MobMod::BaseDamageModifier);
            }

            if (PMob->getMobMod(xi::MobMod::BaseDamageMultiplier) != 0)
            {
                damageMultiplier = PMob->getMobMod(xi::MobMod::BaseDamageMultiplier) / 100.0f;
            }
        }

        int32 damage = static_cast<int32>(std::floor((weaponDamage + baseDamageModifier) * damageMultiplier));

        damage += damageModifier + weaponDamageOffset;
        damage = std::clamp(damage, 1, 65535);

        return static_cast<uint16>(damage);
    }
    else if (objtype == TYPE_PET)
    {
        auto* PPetEntity = static_cast<CPetEntity*>(this);

        if (PPetEntity->getPetType() == xi::PetType::Automaton)
        {
            return std::floor((GetSkill(xi::SkillType::AutomatonRanged) / 8.7f) * 2.0f + 3.0f) + getMod(xi::Mod::RANGED_DMG_RATING);
        }
        else
        {
            // Avatars, Jug Pets, Wyverns
            // Base damage and damage offset defined in petutils.
            auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_RANGED]);

            int32 weaponDamage       = weapon->getDamage();
            int32 baseDamageModifier = 0;
            int32 damageModifier     = getMod(xi::Mod::RANGED_DMG_RATING);
            float damageMultiplier   = 1.0f;
            int32 weaponDamageOffset = 0;

            weaponDamageOffset = PPetEntity->getMobMod(xi::MobMod::RangedDamageOffset);
            damageMultiplier   = PPetEntity->m_dmgMult / 100.0f;

            // Add this mod to increase a mobs damage by a base amount
            if (PPetEntity->getMobMod(xi::MobMod::BaseDamageModifier) != 0)
            {
                baseDamageModifier = PPetEntity->getMobMod(xi::MobMod::BaseDamageModifier);
            }
            if (PPetEntity->getMobMod(xi::MobMod::BaseDamageMultiplier) != 0)
            {
                damageMultiplier = PPetEntity->getMobMod(xi::MobMod::BaseDamageMultiplier) / 100.0f;
            }

            int32 damage = static_cast<int32>(std::floor((weaponDamage + baseDamageModifier) * damageMultiplier));

            damage += damageModifier + weaponDamageOffset;
            damage = std::clamp(damage, 1, 65535);

            return static_cast<uint16>(damage);
        }
    }

    if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_RANGED]))
    {
        if ((weapon->getReqLvl() > GetMLevel()) && dynamic_cast<const CCharEntity*>(this) != nullptr)
        {
            uint16 scaleddmg = weapon->getDamage();
            scaleddmg *= GetMLevel() * 3;
            scaleddmg /= 4;
            scaleddmg /= weapon->getReqLvl();
            dmg += scaleddmg + weapon->getModifier(xi::Mod::DMG_RATING);
        }
        else
        {
            dmg += weapon->getDamage() + weapon->getModifier(xi::Mod::DMG_RATING);
        }
    }
    if (auto* ammo = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_AMMO]))
    {
        if ((ammo->getReqLvl() > GetMLevel()) && dynamic_cast<const CCharEntity*>(this) != nullptr)
        {
            uint16 scaleddmg = ammo->getDamage();
            scaleddmg *= GetMLevel() * 3;
            scaleddmg /= 4;
            scaleddmg /= ammo->getReqLvl();
            dmg += scaleddmg + ammo->getModifier(xi::Mod::DMG_RATING);
        }
        else
        {
            dmg += ammo->getDamage() + ammo->getModifier(xi::Mod::DMG_RATING);
        }
    }
    return dmg + getMod(xi::Mod::RANGED_DMG_RATING);
}

// https://www.bg-wiki.com/ffxi/Weapon_Rank
auto CBattleEntity::GetMainWeaponRank() -> uint16
{
    uint16 wDamage = GetMainWeaponDmg();

    if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]))
    {
        wDamage += weapon->getModifier(xi::Mod::MAIN_DMG_RANK); // Special case for latents like Destroyers. They always have the unlocked base damage for wrank purposes.
        wDamage -= weapon->getModifier(xi::Mod::DMG_RATING);    // Company sword, Maneater, etc don't boost weapon rank
        // apply the H2H formula adjustment only to players
        // as mobs use H2H for dual wield and thus further research is needed
        if (dynamic_cast<const CCharEntity*>(this) != nullptr && weapon->getSkillType() == xi::SkillType::HandToHand)
        {
            wDamage += 3;
        }
    }
    return wDamage / 9;
}

auto CBattleEntity::GetSubWeaponRank() -> uint16
{
    uint16 wDamage = GetSubWeaponDmg();

    if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_SUB]))
    {
        wDamage += weapon->getModifier(xi::Mod::MAIN_DMG_RANK); // Special case for latents like Destroyers. They always have the unlocked base damage for wrank purposes.
        wDamage -= weapon->getModifier(xi::Mod::DMG_RATING);    // Company sword, Maneater, etc don't boost weapon rank
    }

    return wDamage / 9;
}

auto CBattleEntity::GetRangedWeaponRank() -> uint16
{
    // Weapon rank uses only the ranged weapon's damage (or ammo for throwing),
    // not the combined ranged + ammo total that GetRangedWeaponDmg() returns.
    uint16 wDamage = 0;

    // Check ranged slot first, otherwise use ammo if it's null (throwing weapons)
    CItemEquipment* item = m_Weapons[SLOT_RANGED] ? m_Weapons[SLOT_RANGED] : m_Weapons[SLOT_AMMO];

    if (auto* weapon = dynamic_cast<CItemWeapon*>(item))
    {
        if ((weapon->getReqLvl() > GetMLevel()) && dynamic_cast<const CCharEntity*>(this) != nullptr)
        {
            uint16 scaleddmg = weapon->getDamage();
            scaleddmg *= GetMLevel() * 3;
            scaleddmg /= 4;
            scaleddmg /= weapon->getReqLvl();
            wDamage = scaleddmg;
        }
        else
        {
            wDamage = weapon->getDamage();
        }

        wDamage += weapon->getModifier(xi::Mod::RANGED_DMG_RANK);
    }

    return wDamage / 9;
}

/************************************************************************
 *                                                                       *
 *  Change the amount of TP of an entity                                 *
 *                                                                       *
 ************************************************************************/

auto CBattleEntity::addTP(int16 tp) -> int16
{
    // When adding TP, we must adjust for Inhibit TP effect, which reduces TP gain.
    if (tp > 0)
    {
        float tpReducePercent = this->getMod(xi::Mod::INHIBIT_TP) / 100.0f;
        tp                    = (int16)(tp - (tp * tpReducePercent));

        float TPMulti = 1.0;

        if (dynamic_cast<const CCharEntity*>(this) != nullptr)
        {
            TPMulti = settings::get<float>("map.PLAYER_TP_MULTIPLIER");
        }
        else if (objtype == TYPE_PET || (objtype == TYPE_MOB && this->PMaster)) // normal pet or charmed pet
        {
            TPMulti = settings::get<float>("map.PET_TP_MULTIPLIER");
        }
        else if (objtype == TYPE_MOB)
        {
            TPMulti = settings::get<float>("map.MOB_TP_MULTIPLIER");
        }
        else if (objtype == TYPE_TRUST)
        {
            TPMulti = settings::get<float>("map.TRUST_TP_MULTIPLIER");
        }
        else if (objtype == TYPE_FELLOW)
        {
            TPMulti = settings::get<float>("map.FELLOW_TP_MULTIPLIER");
        }

        tp = (int16)(tp * TPMulti);
    }
    if (tp != 0)
    {
        updatemask |= UPDATE_HP;
    }
    int16 cap = std::clamp(health.tp + tp, 0, 3000);
    tp        = health.tp - cap;
    health.tp = cap;
    return abs(tp);
}

auto CBattleEntity::addHP(int32 hp) -> int32
{
    if (health.hp == 0 && hp < 0)
    {
        return 0; // if the entity is already dead, skip the rest to prevent killing it again
    }

    int32 cap = std::clamp(health.hp + hp, 0, GetMaxHP());
    hp        = health.hp - cap;
    health.hp = cap;

    if (hp > 0)
    {
        battleutils::MakeEntityStandUp(this);
    }

    if (hp != 0)
    {
        updatemask |= UPDATE_HP;
    }

    if (health.hp == 0 && m_unkillable)
    {
        health.hp = 1;
    }

    return abs(hp);
}

auto CBattleEntity::addMP(int32 mp) -> int32
{
    int32 cap = std::clamp(health.mp + mp, 0, GetMaxMP());
    mp        = health.mp - cap;
    health.mp = cap;
    if (mp != 0)
    {
        updatemask |= UPDATE_HP;
    }
    return abs(mp);
}

auto CBattleEntity::takeDamage(int32 amount, CBattleEntity* attacker /* = nullptr*/, xi::AttackType attackType /* = ATTACK_NONE*/, xi::DamageType damageType /* = DAMAGE_NONE*/, bool isSkillchainDamage /* = false */) -> int32
{
    TracyZoneScoped;

    if (attacker)
    {
        lastAttackerId_ = EntityId(attacker);
    }
    else
    {
        lastAttackerId_.clean();
    }
    this->BattleHistory.lastHitTaken_atkType = attackType;

    PAI->EventHandler.triggerListener("TAKE_DAMAGE", this, amount, attacker, (uint16)attackType, (uint16)damageType);

    // RoE Damage Taken Trigger
    if (auto* PChar = dynamic_cast<CCharEntity*>(this))
    {
        if (amount > 0)
        {
            roeutils::event(ROE_EVENT::ROE_DMGTAKEN, PChar, RoeDatagram("dmg", amount));

            // Taking 1~8 damage force fails the current synthesis.
            // Threshold varies with unknown parameters.
            if (PChar->isCrafting())
            {
                charutils::forceSynthCritFail("CBattleEntity::takeDamage", PChar);
            }
        }
    }
    else if (auto* PChar = dynamic_cast<CCharEntity*>(attacker))
    {
        if (amount > 0)
        {
            roeutils::event(ROE_EVENT::ROE_DMGDEALT, PChar, RoeDatagram("dmg", amount));
        }

        // Took dmg from non ws source, so remove ws data var.  Skillchain damage
        // occurs prior to listeners being fired, so retain this data for this case.
        if (!isSkillchainDamage)
        {
            this->SetLocalVar("weaponskillHit", 0);
        }
    }

    if (getMod(xi::Mod::ABSORB_DMG_TO_MP) > 0)
    {
        int16 absorbedMP = (int16)(amount * getMod(xi::Mod::ABSORB_DMG_TO_MP) / 100);
        if (absorbedMP > 0)
        {
            addMP(absorbedMP);
        }
    }

    return addHP(-amount);
}

auto CBattleEntity::STR() -> uint16
{
    auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]);

    // Hasso gives STR only if main weapon is two handed
    if (weapon && weapon->isTwoHanded())
    {
        return std::clamp(stats.STR + getMod(xi::Mod::STR) + getMod(xi::Mod::TWOHAND_STR), 0, 999);
    }
    return std::clamp(stats.STR + getMod(xi::Mod::STR), 0, 999);
}

auto CBattleEntity::DEX() const -> uint16
{
    return std::clamp(stats.DEX + getMod(xi::Mod::DEX), 0, 999);
}

auto CBattleEntity::VIT() const -> uint16
{
    return std::clamp(stats.VIT + getMod(xi::Mod::VIT), 0, 999);
}

auto CBattleEntity::AGI() const -> uint16
{
    return std::clamp(stats.AGI + getMod(xi::Mod::AGI), 0, 999);
}

auto CBattleEntity::INT() const -> uint16
{
    return std::clamp(stats.INT + getMod(xi::Mod::INT), 0, 999);
}

auto CBattleEntity::MND() const -> uint16
{
    return std::clamp(stats.MND + getMod(xi::Mod::MND), 0, 999);
}

auto CBattleEntity::CHR() const -> uint16
{
    return std::clamp(stats.CHR + getMod(xi::Mod::CHR), 0, 999);
}

auto CBattleEntity::ATT(SLOTTYPE slot) -> uint16
{
    TracyZoneScoped;

    int32 ATT           = 8 + getMod(xi::Mod::ATT);
    auto  ATTP          = getMod(xi::Mod::ATTP);
    auto* weapon        = dynamic_cast<CItemWeapon*>(m_Weapons[slot]);
    float strMultiplier = 0.5;

    const auto* PMonipulator = monstrosity::AsMonipulator(this);

    // https://www.bg-wiki.com/ffxi/Strength
    if (dynamic_cast<const CCharEntity*>(this) == nullptr)
    {
        strMultiplier = 0.5;
    }
    else if (PMonipulator != nullptr)
    {
        // Monipulators use the fist multiplier whatever their species.
        strMultiplier = 0.75f;
    }
    else if (weapon && weapon->isTwoHanded()) // 2-handed weapon
    {
        strMultiplier = settings::get<float>("main.TWO_HANDED_STR_ATTACK_MULTIPLIER");
    }
    else if (weapon && weapon->isHandToHand()) // H2H Weapon
    {
        strMultiplier = settings::get<float>("main.HAND_TO_HAND_STR_ATTACK_MULTIPLIER");
    }
    else if (slot == SLOT_MAIN)
    {
        strMultiplier = settings::get<float>("main.ONE_HAND_MAIN_HAND_STR_ATTACK_MULTIPLIER");
    }
    else if (slot == SLOT_SUB)
    {
        strMultiplier = settings::get<float>("main.ONE_HAND_OFF_HAND_STR_ATTACK_MULTIPLIER");
    }
    else if (slot == SLOT_RANGED || slot == SLOT_AMMO) // 1-handed weapon in main slot, Ranged or ammo weapon.
    {
        strMultiplier = settings::get<float>("main.RANGED_STR_ATTACK_MULTIPLIER");
    }

    ATT += STR() * strMultiplier;

    if (this->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Endark))
    {
        ATT += this->getMod(xi::Mod::ENSPELL_DMG);
    }

    if (PMonipulator != nullptr)
    {
        ATT += monstrosity::GetCombatSkill(PMonipulator);
    }
    else if (dynamic_cast<const CCharEntity*>(this) != nullptr)
    {
        if (weapon)
        {
            ATT += GetSkill(weapon->getSkillType()) + weapon->getILvlSkill();

            // Smite applies (bonus ATTP) when using 2H or H2H weapons
            if (weapon->isTwoHanded() || weapon->isHandToHand())
            {
                ATTP += static_cast<int32>(this->getMod(xi::Mod::SMITE) / 256.0f * 100); // Divide Smite value by 256
            }
        }
    }
    else if (this->objtype == TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::Automaton)
    {
        ATT += this->GetSkill(xi::SkillType::AutomatonMelee);
    }
    else if (this->objtype == TYPE_PET)
    {
        auto getEcoStrBonusFunc = lua["utils"]["getEcosystemStrengthBonus"];

        if (getEcoStrBonusFunc.valid())
        {
            CBattleEntity* thisTarget = nullptr;
            if (this->PAI->IsEngaged())
            {
                thisTarget = this->GetBattleTarget();
            }

            if (thisTarget != nullptr && (int8)getEcoStrBonusFunc(this->m_EcoSystem, thisTarget->m_EcoSystem) > 0)
            {
                ATTP += this->getMod(xi::Mod::ENHANCES_MONSTER_CORRELATION);
            }
        }
    }
    // use max to prevent underflow
    return std::max(1, ATT + (ATT * ATTP / 100) + std::min<int16>((ATT * getMod(xi::Mod::FOOD_ATTP) / 100), getMod(xi::Mod::FOOD_ATT_CAP)));
}

auto CBattleEntity::RATT(uint16 bonusAtt) -> uint16
{
    auto* PWeakness = StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Weakness);
    if (PWeakness && PWeakness->GetPower() >= 2)
    {
        return 0;
    }

    uint16 skillLevel    = 0;
    double strMultiplier = 0.5;

    if (dynamic_cast<const CCharEntity*>(this) != nullptr)
    {
        strMultiplier = settings::get<float>("main.RANGED_STR_ATTACK_MULTIPLIER");
        auto* weapon  = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_RANGED]);

        // Return 0 if ranged weapon but no ammo
        if (weapon && weapon->getSkillType() != xi::SkillType::Throwing && dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_AMMO]) == nullptr)
        {
            return 0;
        }

        // try ammo
        if (weapon == nullptr)
        {
            weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_AMMO]);
        }

        if (weapon)
        {
            // non-damaging weapon
            if (weapon->getDmgType() == xi::DamageType::None || weapon->getSkillType() == xi::SkillType::None)
            {
                return 0;
            }

            if (weapon->getSkillType() != xi::SkillType::Fishing)
            {
                skillLevel = GetSkill(weapon->getSkillType());
                skillLevel += weapon->getILvlSkill();
            }
        }

        if (!weapon)
        {
            return 0;
        }
    }
    else if (objtype & TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::Automaton)
    {
        skillLevel = this->GetSkill(xi::SkillType::AutomatonRanged);
    }
    else if (objtype & TYPE_TRUST)
    {
        strMultiplier = 0.75; // TODO: verify

        auto archery_acc      = this->GetSkill(xi::SkillType::Archery);
        auto marksmanship_acc = this->GetSkill(xi::SkillType::Marksmanship);
        auto throwing_acc     = this->GetSkill(xi::SkillType::Throwing);

        skillLevel = std::max({ archery_acc, marksmanship_acc, throwing_acc });
    }
    // mobs and pets don't have "skill level" -- it's baked into m_modStat[Mod::RATT]

    int32 RATT = 8 + skillLevel + bonusAtt + getMod(xi::Mod::RATT) + battleutils::GetRangedAttackBonuses(this) + std::floor(STR() * strMultiplier);
    // use max to prevent any underflow
    return std::max<int16>(1, RATT + (RATT * getMod(xi::Mod::RATTP) / 100.f) + std::min<int16>((RATT * getMod(xi::Mod::FOOD_RATTP) / 100.f), getMod(xi::Mod::FOOD_RATT_CAP)));
}

namespace
{

inline auto GetAccFromSkill(uint32 skill) -> uint32
{
    uint32 accuracy = skill;

    if (skill > 600)
    {
        accuracy = std::floor<uint32_t>(static_cast<float>(skill - 600.f) * 0.9f) + 540;
    }
    else if (skill > 400)
    {
        accuracy = std::floor(static_cast<float>(skill - 400.f) * 0.8f) + 380;
    }
    else if (skill > 200)
    {
        accuracy = std::floor(static_cast<float>(skill - 200.f) * 0.9f) + 200;
    }

    return accuracy;
}

} // namespace

auto CBattleEntity::RACC(uint16 bonusAcc) -> uint16
{
    TracyZoneScoped;

    auto* PWeakness = StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Weakness);
    if (PWeakness && PWeakness->GetPower() >= 2)
    {
        return 1;
    }

    int32 RACC = 0;

    if (dynamic_cast<const CCharEntity*>(this) != nullptr)
    {
        auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_RANGED]);

        // Return 0 if ranged weapon but no ammo
        if (weapon && weapon->getSkillType() != xi::SkillType::Throwing && dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_AMMO]) == nullptr)
        {
            return 0;
        }

        // try ammo
        if (weapon == nullptr)
        {
            weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_AMMO]);
        }

        uint16 skillLevel = 0;

        if (weapon)
        {
            // non-damaging weapon
            if (weapon->getDmgType() == xi::DamageType::None || weapon->getSkillType() == xi::SkillType::None)
            {
                return 0;
            }

            if (weapon->getSkillType() != xi::SkillType::Fishing)
            {
                skillLevel = GetSkill(weapon->getSkillType());
                skillLevel += weapon->getILvlSkill();
            }
        }

        if (!weapon)
        {
            return 0;
        }

        RACC = GetAccFromSkill(skillLevel);

        RACC += getMod(xi::Mod::RACC);
        RACC += bonusAcc;
        RACC += battleutils::GetRangedAccuracyBonuses(this);
        RACC += std::floor(AGI() * settings::get<float>("main.RANGED_AGI_ACCURACY_MULTIPLIER"));
    }
    else if (objtype & TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::Automaton)
    {
        uint16 skillLevel = this->GetSkill(xi::SkillType::AutomatonRanged);

        RACC = GetAccFromSkill(skillLevel);
        RACC += std::floor(AGI() * 0.5);
        RACC += getMod(xi::Mod::RACC) + bonusAcc;

        // Tandem Strike is listed here in ACC call but no clue if it works for automatons or RACC in general
    }
    else if (objtype & TYPE_TRUST)
    {
        auto archery_acc      = this->GetSkill(xi::SkillType::Archery);
        auto marksmanship_acc = this->GetSkill(xi::SkillType::Marksmanship);
        auto throwing_acc     = this->GetSkill(xi::SkillType::Throwing);

        RACC = GetAccFromSkill(std::max({ archery_acc, marksmanship_acc, throwing_acc }));
        RACC += std::floor(AGI() * 0.75); // 0.75 needs verification
        RACC += getMod(xi::Mod::RACC) + bonusAcc;
    }
    else // pets, mobs
    {
        RACC = getMod(xi::Mod::RACC) + bonusAcc;

        // TODO: does this work for ranged accuracy?
        if (petutils::IsTandemActive(this))
        {
            if (this->PMaster && dynamic_cast<const CCharEntity*>(this->PMaster) != nullptr)
            {
                RACC += this->PMaster->getMod(xi::Mod::TANDEM_STRIKE_POWER);
            }
        }

        // TODO: does this work for ranged accuracy?
        if (this->objtype == TYPE_PET)
        {
            auto getEcoStrBonusFunc = lua["utils"]["getEcosystemStrengthBonus"];

            if (getEcoStrBonusFunc.valid())
            {
                CBattleEntity* thisTarget = nullptr;
                if (this->PAI->IsEngaged())
                {
                    thisTarget = this->GetBattleTarget();
                }

                if (thisTarget != nullptr && (int8)getEcoStrBonusFunc(this->m_EcoSystem, thisTarget->m_EcoSystem) > 0)
                {
                    RACC += this->getMod(xi::Mod::ENHANCES_MONSTER_CORRELATION);
                }
            }
        }

        RACC = RACC + std::floor(AGI() / 2);
    }
    // use max to prevent underflow
    return std::max(1, RACC + std::min<int16>(((100 + getMod(xi::Mod::FOOD_RACCP) * RACC) / 100), getMod(xi::Mod::FOOD_RACC_CAP)));
}

auto CBattleEntity::ACC(uint8 attackNumber, uint16 offsetAccuracy) -> uint16
{
    TracyZoneScoped;

    int32 ACC = 0;

    if (dynamic_cast<const CCharEntity*>(this) != nullptr)
    {
        float         dexMultiplier = 0.5f;
        xi::SkillType skill         = xi::SkillType::None;
        uint16        iLvlSkill     = 0;
        auto*         PMainWeapon   = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]);

        if (attackNumber == 0)
        {
            dexMultiplier = settings::get<float>("main.ONE_HAND_MAIN_HAND_DEX_ACCURACY_MULTIPLIER");

            if (PMainWeapon)
            {
                skill     = PMainWeapon->getSkillType();
                iLvlSkill = PMainWeapon->getILvlSkill();
                if ((skill == xi::SkillType::None && GetSkill(xi::SkillType::HandToHand) > 0) || PMainWeapon->isHandToHand())
                {
                    skill         = xi::SkillType::HandToHand;
                    dexMultiplier = settings::get<float>("main.HAND_TO_HAND_DEX_ACCURACY_MULTIPLIER");
                }
            }
        }
        else if (attackNumber == 1)
        {
            if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_SUB]))
            {
                dexMultiplier = settings::get<float>("main.ONE_HAND_OFF_HAND_DEX_ACCURACY_MULTIPLIER");
                skill         = weapon->getSkillType();
                iLvlSkill     = weapon->getILvlSkill();

                if (skill == xi::SkillType::None && GetSkill(xi::SkillType::HandToHand) > 0)
                {
                    auto* main_weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]);
                    if (main_weapon && (main_weapon->getSkillType() == xi::SkillType::None || main_weapon->getSkillType() == xi::SkillType::HandToHand))
                    {
                        skill         = xi::SkillType::HandToHand;
                        dexMultiplier = settings::get<float>("main.HAND_TO_HAND_DEX_ACCURACY_MULTIPLIER");
                    }
                }
            }
            else if (PMainWeapon && PMainWeapon->isHandToHand())
            {
                iLvlSkill     = PMainWeapon->getILvlSkill();
                skill         = xi::SkillType::HandToHand;
                dexMultiplier = settings::get<float>("main.HAND_TO_HAND_DEX_ACCURACY_MULTIPLIER");
            }
        }
        else if (attackNumber == 2)
        {
            if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]))
            {
                iLvlSkill = weapon->getILvlSkill();
            }
            skill         = xi::SkillType::HandToHand;
            dexMultiplier = settings::get<float>("main.HAND_TO_HAND_DEX_ACCURACY_MULTIPLIER");
        }

        if (const auto* PMonipulator = monstrosity::AsMonipulator(this))
        {
            // Fitted to retail Monipulator accuracy.
            dexMultiplier = 0.75f;
            ACC           = GetAccFromSkill(monstrosity::GetCombatSkill(PMonipulator));
        }
        else
        {
            ACC = GetAccFromSkill(GetSkill(skill) + iLvlSkill);
        }

        if (auto* weapon = dynamic_cast<CItemWeapon*>(m_Weapons[SLOT_MAIN]); weapon && weapon->isTwoHanded())
        {
            dexMultiplier = settings::get<float>("main.TWO_HANDED_DEX_ACCURACY_MULTIPLIER");

            ACC += std::floor(DEX() * dexMultiplier);
            ACC += getMod(xi::Mod::TWOHAND_ACC);
        }
        else
        {
            ACC += std::floor(DEX() * dexMultiplier);
        }
        ACC = (ACC + getMod(xi::Mod::ACC) + offsetAccuracy);

        if (this->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Enlight))
        {
            ACC += this->getMod(xi::Mod::ENSPELL_DMG);
        }

        if (petutils::IsTandemActive(this))
        {
            ACC += this->getMod(xi::Mod::TANDEM_STRIKE_POWER);
        }

        auto* PChar = dynamic_cast<CCharEntity*>(this);
        if (PChar)
        {
            ACC += PChar->PMeritPoints->GetMeritValue(xi::Merit::Accuracy, PChar);
        }

        ACC = ACC + std::min<int16>((ACC * getMod(xi::Mod::FOOD_ACCP) / 100.f), getMod(xi::Mod::FOOD_ACC_CAP));
        return std::max<int16>(0, ACC);
    }
    else if (this->objtype == TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::Automaton)
    {
        int32 skillLevel = this->GetSkill(xi::SkillType::AutomatonMelee);

        ACC = GetAccFromSkill(skillLevel);
        ACC += std::floor(DEX() * 0.5);
        ACC += getMod(xi::Mod::ACC) + offsetAccuracy;

        if (this->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Enlight))
        {
            ACC += this->getMod(xi::Mod::ENSPELL_DMG);
        }

        if (petutils::IsTandemActive(this))
        {
            if (this->PMaster && dynamic_cast<const CCharEntity*>(this->PMaster) != nullptr)
            {
                ACC += this->PMaster->getMod(xi::Mod::TANDEM_STRIKE_POWER);
            }
        }
    }
    else
    {
        ACC = getMod(xi::Mod::ACC) + offsetAccuracy;

        if (this->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Enlight))
        {
            ACC += this->getMod(xi::Mod::ENSPELL_DMG);
        }

        if (petutils::IsTandemActive(this))
        {
            if (this->PMaster && dynamic_cast<const CCharEntity*>(this->PMaster) != nullptr)
            {
                ACC += this->PMaster->getMod(xi::Mod::TANDEM_STRIKE_POWER);
            }
        }
        if (this->objtype == TYPE_PET)
        {
            auto getEcoStrBonusFunc = lua["utils"]["getEcosystemStrengthBonus"];

            if (getEcoStrBonusFunc.valid())
            {
                CBattleEntity* thisTarget = nullptr;
                if (this->PAI->IsEngaged())
                {
                    thisTarget = this->GetBattleTarget();
                }

                if (thisTarget != nullptr && (int8)getEcoStrBonusFunc(this->m_EcoSystem, thisTarget->m_EcoSystem) > 0)
                {
                    ACC += this->getMod(xi::Mod::ENHANCES_MONSTER_CORRELATION);
                }
            }
        }
        ACC = ACC + std::floor(DEX() / 2);
    }

    return std::max(1, ACC + std::min<int16>(((100 + getMod(xi::Mod::FOOD_ACCP) * ACC) / 100), getMod(xi::Mod::FOOD_ACC_CAP)));
}

auto CBattleEntity::DEF() -> uint16
{
    // VIT * 1.5 for PCs / Alter egos / Fellows / Familiars / Wyverns / Avatars / Automatons / Luopans
    // VIT * 0.5 for Enemy NPCs and pets controlled by Charm
    // https://wiki.ffo.jp/html/313.html
    // https://wiki.ffo.jp/html/35712.html
    // https://forum.square-enix.com/ffxi/threads/51154-Aug.-3-2016-%28JST%29-Version-Update?p=583669&viewfull=1#post583669
    int32 DEF       = 8;
    float vitFactor = settings::get<float>("main.PLAYER_ALLIES_VIT_DEF_MULTIPLIER");

    if (this->objtype == TYPE_MOB)
    {
        vitFactor = 0.5f;
    }

    DEF = DEF + std::floor(VIT() * vitFactor);

    auto level = GetMLevel();

    // Level DEF factor
    // https://www.bg-wiki.com/ffxi/Defense
    // TODO: era setting? Was this always like this?
    // mobs & pets have this pre-calculated elsewhere (mobutils/petutils) and stored in m_modStat[Mod::DEF]
    if (dynamic_cast<const CCharEntity*>(this) != nullptr)
    {
        if (level < 51)
        {
            DEF += level;
        }
        else if (level < 61)
        {
            DEF += 2 * level - 42;
        }
        else if (level < 91)
        {
            DEF += level + 18;
        }
        else
        {
            DEF += level + 18 + std::floor((level - 89) / 2);
        }
    }

    // Retail Monipulator defence fits an A+ skill on top.
    if (const auto* PMonipulator = monstrosity::AsMonipulator(this))
    {
        DEF += monstrosity::GetCombatSkill(PMonipulator);
    }

    DEF += getMod(xi::Mod::DEF);

    if (this->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Counterstance, 0))
    {
        // https://ffxiclopedia.fandom.com/wiki/Talk:Counterstance: DEF = 1 + VIT/2; gear/Protect ignored; % mods apply
        if (settings::get<bool>("main.USE_OLD_COUNTERSTANCE"))
        {
            DEF = 1 + VIT() / 2;

            if (CStatusEffect* PMinne = this->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Minne))
            {
                DEF += PMinne->GetPower();
            }

            return std::max(1, DEF + (DEF * getMod(xi::Mod::DEFP) / 100) + std::min<int16>((DEF * getMod(xi::Mod::FOOD_DEFP) / 100), getMod(xi::Mod::FOOD_DEF_CAP)));
        }

        return DEF / 2;
    }

    // use max to prevent underflow
    return std::max(1, DEF + (DEF * getMod(xi::Mod::DEFP) / 100) + std::min<int16>((DEF * getMod(xi::Mod::FOOD_DEFP) / 100), getMod(xi::Mod::FOOD_DEF_CAP)));
}

auto CBattleEntity::EVA() -> uint16
{
    const bool isAutomaton = this->objtype == TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::Automaton;

    int32 evasion = 1;

    if (this->objtype == TYPE_MOB || (this->objtype == TYPE_PET && !isAutomaton))
    {
        // Mobs and non automaton pets use EVA mod as their base evasion
        evasion = getMod(xi::Mod::EVA);
    }
    else
    {
        // Players and automatons use Evasion skill
        evasion = [&]() -> int32
        {
            if (const auto* PMonipulator = monstrosity::AsMonipulator(this))
            {
                return monstrosity::GetEvasionSkill(PMonipulator);
            }

            return GetSkill(xi::SkillType::Evasion);
        }();

        if (evasion > 200)
        {
            evasion = 200 + (evasion - 200) * 0.9;
        }

        // EVA mod is additional evasion for players and automatons
        evasion += getMod(xi::Mod::EVA);
    }

    evasion += AGI() / 2;

    evasion += static_cast<int32>(std::floor(static_cast<float>(evasion) * static_cast<float>(getMod(xi::Mod::EVA_PERCENT)) / 100.0f));

    return static_cast<uint16>(std::clamp<int32>(evasion, 1, UINT16_MAX));
}

auto CBattleEntity::GetMJob() const -> xi::Job
{
    return m_mjob;
}

void CBattleEntity::changeAllegiance(const xi::Allegiance newAllegiance)
{
    if (allegiance == newAllegiance)
    {
        return;
    }

    allegiance = newAllegiance;

    // Allegiance drives the name colour other players see, so the name has to be resent.
    updatemask |= UPDATE_HP | UPDATE_NAME;

    // Mobs holding enmity can no longer target this entity. Copied, since Clear edits the list.
    if (PNotorietyContainer != nullptr)
    {
        const auto enmityHolders = std::vector<CBattleEntity*>(PNotorietyContainer->begin(), PNotorietyContainer->end());

        for (auto* PEnmityHolder : enmityHolders)
        {
            // Notoriety can hold anything that took enmity, but only mobs carry a container.
            if (auto* PMob = dynamic_cast<CMobEntity*>(PEnmityHolder); PMob != nullptr && PMob->PEnmityContainer != nullptr)
            {
                PMob->PEnmityContainer->Clear(id);
            }
        }
    }

    if (PPet != nullptr)
    {
        PPet->changeAllegiance(newAllegiance);
    }
}

auto CBattleEntity::GetMLevel() const -> uint8
{
    return m_mlvl;
}

auto CBattleEntity::GetSJob(bool ignoreRestriction) const -> xi::Job
{
    if (!ignoreRestriction && StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Obliviscence, xi::StatusEffect::SjRestriction }))
    {
        return xi::Job::NONE;
    }

    return m_sjob;
}

auto CBattleEntity::GetSLevel() const -> uint8
{
    if (StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Obliviscence, xi::StatusEffect::SjRestriction }))
    {
        return 0;
    }

    return m_slvl;
}

void CBattleEntity::SetMJob(uint8 mjob)
{
    if (mjob == 0 || mjob >= MAX_JOBTYPE)
    {
        ShowWarning("Invalid Job Type passed to function (%d).", mjob);
        return;
    }

    m_mjob = static_cast<xi::Job>(mjob);
}

void CBattleEntity::SetSJob(uint8 sjob)
{
    if (sjob >= MAX_JOBTYPE)
    {
        ShowWarning("sjob (%d) exceeds MAX_JOBTYPE", sjob);
        return;
    }

    m_sjob = static_cast<xi::Job>(sjob);
}

void CBattleEntity::SetMLevel(uint8 mlvl)
{
    TracyZoneScoped;

    m_mlvl = (mlvl == 0 ? 1 : mlvl);

    if (dynamic_cast<const CCharEntity*>(this) != nullptr)
    {
        db::preparedStmt("UPDATE char_stats SET mlvl = ? WHERE charid = ? LIMIT 1", m_mlvl, this->id);
    }
}

void CBattleEntity::SetSLevel(uint8 slvl)
{
    TracyZoneScoped;

    // All mobs have a 1:1 ratio of MainJob/Subjob. A Monipulator's sub job is MON at its main level.
    const bool mobWithoutSubJob = !settings::get<bool>("map.INCLUDE_MOB_SJ") && this->objtype == TYPE_MOB && this->objtype != TYPE_PET;
    const bool isMonipulator    = monstrosity::AsMonipulator(this) != nullptr;
    if (mobWithoutSubJob || isMonipulator)
    {
        m_slvl = m_mlvl;
    }
    else if (this->objtype == TYPE_PET)
    {
        // Player pets have varying sub job ratios depending on pet type
        // Sub level will be what is defined in petutils.cpp for the corresponding pet
        m_slvl = std::min(slvl, m_mlvl);
    }
    else
    {
        auto ratio = settings::get<uint8>("map.SUBJOB_RATIO");
        switch (ratio)
        {
            case 0: // no SJ
                m_slvl = 0;
                break;
            case 1: // 1/2 (75/37, 99/49)
                m_slvl = (slvl > (m_mlvl >> 1) ? (m_mlvl == 1 ? 1 : (m_mlvl >> 1)) : slvl);
                break;
            case 2: // 2/3 (75/50, 99/66)
                m_slvl = (slvl > (m_mlvl * 2) / 3 ? (m_mlvl == 1 ? 1 : (m_mlvl * 2) / 3) : slvl);
                break;
            case 3: // equal (75/75, 99/99)
                m_slvl = (slvl > m_mlvl ? (m_mlvl == 1 ? 1 : m_mlvl) : slvl);
                break;
            default: // Error
                ShowError("Error setting subjob level: Invalid ratio '%s' check your settings file!", ratio);
                break;
        }
    }

    if (dynamic_cast<const CCharEntity*>(this) != nullptr)
    {
        db::preparedStmt("UPDATE char_stats SET slvl = ? WHERE charid = ? LIMIT 1", m_slvl, this->id);
    }
}

void CBattleEntity::SetDeathType(uint8 type)
{
    m_DeathType = static_cast<DEATH_TYPE>(type);
}

auto CBattleEntity::GetDeathType() const -> uint8
{
    return static_cast<uint8>(m_DeathType);
}

/************************************************************************
 *                                                                      *
 *  Adding modifier(s)                                                  *
 *                                                                      *
 ************************************************************************/

void CBattleEntity::addModifier(xi::Mod type, int16 amount)
{
    if (type != xi::Mod::NONE)
    {
        m_modStat[type] += amount;
    }
}

void CBattleEntity::addModifiers(std::vector<CModifier>* modList)
{
    TracyZoneScoped;

    for (auto modifier : *modList)
    {
        if (modifier.getModID() != xi::Mod::NONE)
        {
            m_modStat[modifier.getModID()] += modifier.getModAmount();
        }
    }
}

void CBattleEntity::addEquipModifiers(CItemEquipment* PItem)
{
    TracyZoneScoped;

    std::set<xi::Mod> appliedMods;
    for (const auto& modifier : PItem->modList)
    {
        if (appliedMods.insert(modifier.getModID()).second)
        {
            m_modStat[modifier.getModID()] += battleutils::GetScaledItemModifier(this, PItem, modifier.getModID());
        }
    }
}

/************************************************************************
 *                                                                      *
 *  Setting modifier(s)                                                 *
 *                                                                      *
 ************************************************************************/

void CBattleEntity::setModifier(xi::Mod type, int16 amount)
{
    if (type != xi::Mod::NONE)
    {
        m_modStat[type] = amount;
    }
}

void CBattleEntity::setModifiers(std::vector<CModifier>* modList)
{
    TracyZoneScoped;

    for (auto& i : *modList)
    {
        if (i.getModID() != xi::Mod::NONE)
        {
            m_modStat[i.getModID()] = i.getModAmount();
        }
    }
}

/************************************************************************
 *                                                                      *
 *  Removing modifier(s)                                                *
 *                                                                      *
 ************************************************************************/

void CBattleEntity::delModifier(xi::Mod type, int16 amount)
{
    if (type != xi::Mod::NONE)
    {
        m_modStat[type] -= amount;
    }
}

void CBattleEntity::saveModifiers()
{
    m_modStatSave = m_modStat;
}

void CBattleEntity::restoreModifiers()
{
    m_modStat = m_modStatSave;
}

void CBattleEntity::savePetModifiers()
{
    // these mods are set dynamically based on pet type
    const std::vector<xi::Mod> petModsToUpdate = {
        // Physical SDT
        xi::Mod::SLASH_SDT,
        xi::Mod::PIERCE_SDT,
        xi::Mod::HTH_SDT,
        xi::Mod::IMPACT_SDT,
        // Uncapped Magic
        xi::Mod::UDMGMAGIC,
        // Element SDT
        xi::Mod::FIRE_SDT,
        xi::Mod::ICE_SDT,
        xi::Mod::WIND_SDT,
        xi::Mod::EARTH_SDT,
        xi::Mod::THUNDER_SDT,
        xi::Mod::WATER_SDT,
        xi::Mod::LIGHT_SDT,
        xi::Mod::DARK_SDT,
        // Element RES_RANK
        xi::Mod::FIRE_RES_RANK,
        xi::Mod::ICE_RES_RANK,
        xi::Mod::WIND_RES_RANK,
        xi::Mod::EARTH_RES_RANK,
        xi::Mod::THUNDER_RES_RANK,
        xi::Mod::WATER_RES_RANK,
        xi::Mod::LIGHT_RES_RANK,
        xi::Mod::DARK_RES_RANK,
        // Status RES_RANK
        xi::Mod::PARALYZE_RES_RANK,
        xi::Mod::BIND_RES_RANK,
        xi::Mod::SILENCE_RES_RANK,
        xi::Mod::SLOW_RES_RANK,
        xi::Mod::POISON_RES_RANK,
        xi::Mod::LIGHT_SLEEP_RES_RANK,
        xi::Mod::DARK_SLEEP_RES_RANK,
        xi::Mod::BLIND_RES_RANK,
        xi::Mod::STUN_RES_RANK,
        xi::Mod::GRAVITY_RES_RANK,
    };

    // update the template mods so the dynamic mods are not overwritten
    for (auto mod : petModsToUpdate)
    {
        // Only update the saved map if it exists and is different
        int16 currentVal = getMod(mod);
        auto  it         = m_modStatSave.find(mod);
        if (it == m_modStatSave.end() || it->second != currentVal)
        {
            m_modStatSave[mod] = currentVal;
        }
    }
}

void CBattleEntity::delModifiers(std::vector<CModifier>* modList)
{
    TracyZoneScoped;

    for (auto& i : *modList)
    {
        m_modStat[i.getModID()] -= i.getModAmount();
    }
}

void CBattleEntity::delEquipModifiers(CItemEquipment* PItem, bool isDelevel /* = false */)
{
    TracyZoneScoped;

    std::set<xi::Mod> removedMods;
    for (const auto& modifier : PItem->modList)
    {
        if (removedMods.insert(modifier.getModID()).second)
        {
            m_modStat[modifier.getModID()] -= battleutils::GetScaledItemModifier(this, PItem, modifier.getModID(), isDelevel);
        }
    }
}

/************************************************************************
 *                                                                      *
 *  Get the current value of the specified modifier                     *
 *                                                                      *
 ************************************************************************/

auto CBattleEntity::getMod(xi::Mod modID) const -> int16
{
    if (modID == xi::Mod::NONE)
    {
        return 0;
    }

    const auto it = m_modStat.find(modID);
    if (it != m_modStat.end())
    {
        return it->second;
    }

    return 0;
}

/************************************************************************
 *                                                                      *
 *  Get the highest value of the specified modifier across all gear     *
 *                                                                      *
 ************************************************************************/
auto CBattleEntity::getMaxGearMod(xi::Mod modID) -> int16
{
    TracyZoneScoped;

    if (modID == xi::Mod::NONE)
    {
        return 0;
    }

    CCharEntity* PChar       = dynamic_cast<CCharEntity*>(this);
    uint16       maxModValue = 0;

    if (!PChar)
    {
        return this->getMod(modID);
    }

    for (uint8 i = 0; i < SLOT_BACK; ++i)
    {
        auto* PItem = PChar->getEquip((SLOTTYPE)i);
        if (PItem && (PItem->isType(ITEM_EQUIPMENT) || PItem->isType(ITEM_WEAPON)))
        {
            // TODO: support gear scaling
            if (PItem->getReqLvl() > PChar->GetMLevel())
            {
                continue;
            }

            uint16 modValue = PItem->getModifier(modID);

            if (modValue > maxModValue)
            {
                maxModValue = modValue;
            }
        }
    }

    return maxModValue;
}

void CBattleEntity::addPetModifier(xi::Mod type, PetModType petmod, int16 amount)
{
    TracyZoneScoped;

    m_petMod[petmod][type] += amount;

    if (PPet && petutils::CheckPetModType(PPet, petmod))
    {
        PPet->addModifier(type, amount);
        PPet->UpdateHealth();
    }
}

void CBattleEntity::setPetModifier(xi::Mod type, PetModType petmod, int16 amount)
{
    TracyZoneScoped;

    m_petMod[petmod][type] = amount;

    if (PPet && petutils::CheckPetModType(PPet, petmod))
    {
        PPet->setModifier(type, amount);
        PPet->UpdateHealth();
    }
}

void CBattleEntity::delPetModifier(xi::Mod type, PetModType petmod, int16 amount)
{
    TracyZoneScoped;

    m_petMod[petmod][type] -= amount;

    if (PPet && petutils::CheckPetModType(PPet, petmod))
    {
        PPet->delModifier(type, amount);
        PPet->UpdateHealth();
    }
}

void CBattleEntity::addPetModifiers(std::vector<CPetModifier>* modList)
{
    for (auto modifier : *modList)
    {
        addPetModifier(modifier.getModID(), modifier.getPetModType(), modifier.getModAmount());
    }
}

void CBattleEntity::delPetModifiers(std::vector<CPetModifier>* modList)
{
    for (auto modifier : *modList)
    {
        delPetModifier(modifier.getModID(), modifier.getPetModType(), modifier.getModAmount());
    }
}

void CBattleEntity::applyPetModifiers(CPetEntity* PPet)
{
    TracyZoneScoped;

    for (const auto& modtype : m_petMod)
    {
        if (petutils::CheckPetModType(PPet, modtype.first))
        {
            for (auto mod : modtype.second)
            {
                PPet->addModifier(mod.first, mod.second);
                PPet->UpdateHealth();
            }
        }
    }
}

void CBattleEntity::removePetModifiers(CPetEntity* PPet)
{
    TracyZoneScoped;

    for (const auto& modtype : m_petMod)
    {
        if (petutils::CheckPetModType(PPet, modtype.first))
        {
            for (auto mod : modtype.second)
            {
                PPet->delModifier(mod.first, mod.second);
                PPet->UpdateHealth();
            }
        }
    }
}

/************************************************************************
 *                                                                      *
 *  Obtain the current value of the skill                               *
 *  (not the maximum, but limited by the level)                         *
 *                                                                      *
 ************************************************************************/

auto CBattleEntity::GetSkill(xi::SkillType SkillID) -> uint16
{
    if (static_cast<uint8>(SkillID) < MAX_SKILLTYPE)
    {
        return WorkingSkills.skill[static_cast<uint8>(SkillID)] & 0x7FFF;
    }
    return 0;
}

void CBattleEntity::addTrait(CTrait* PTrait)
{
    TracyZoneScoped;

    TraitList.emplace_back(PTrait);
    addModifier(PTrait->getMod(), PTrait->getValue());
}

void CBattleEntity::delTrait(CTrait* PTrait)
{
    TracyZoneScoped;

    delModifier(PTrait->getMod(), PTrait->getValue());
    std::erase(TraitList, PTrait);
}

auto CBattleEntity::hasTrait(const xi::Trait trait) -> bool
{
    return std::ranges::contains(TraitList, trait, &CTrait::getID);
}

auto CBattleEntity::ValidTarget(CBattleEntity* PInitiator, xi::TargetType targetFlags) -> bool
{
    if ((targetFlags & xi::TargetType::Enemy) != xi::TargetType::None)
    {
        if (!isDead())
        {
            // Teams PVP
            if (allegiance >= xi::Allegiance::Wyverns && PInitiator->allegiance >= xi::Allegiance::Wyverns)
            {
                return allegiance != PInitiator->allegiance;
            }

            // Nation PVP
            if ((allegiance >= xi::Allegiance::SanDoria && allegiance <= xi::Allegiance::Windurst) &&
                (PInitiator->allegiance >= xi::Allegiance::SanDoria && PInitiator->allegiance <= xi::Allegiance::Windurst))
            {
                return allegiance != PInitiator->allegiance;
            }

            // PVE
            if (allegiance <= xi::Allegiance::Player && PInitiator->allegiance <= xi::Allegiance::Player)
            {
                bool haveDiffAllegiances = allegiance != PInitiator->allegiance;

                if (haveDiffAllegiances)
                {
                    return true;
                }
                // if seems like an invalid target due to allegiances then check for special mob mod
                // this is needed for mobs that heal themselves with TARGET_ENEMY spells
                // like fire-absorbing mobs casting Fire IV on themselves
                else if (auto* PMobInitiator = dynamic_cast<CMobEntity*>(PInitiator))
                {
                    return PMobInitiator->getMobMod(xi::MobMod::SkipAllegianceCheck) == 1;
                }
            }

            return false;
        }
    }

    return ((targetFlags & xi::TargetType::Self) != xi::TargetType::None) &&
           (this == PInitiator ||
            (PInitiator->objtype == TYPE_PET && static_cast<CPetEntity*>(PInitiator)->getPetType() == xi::PetType::Automaton && this == PInitiator->PMaster));
}

auto CBattleEntity::CanUseSpell(CSpell* PSpell) -> bool
{
    TracyZoneScopedN("CBattleEntity::CanUseSpell");

    return spell::CanUseSpell(this, PSpell) && !PRecastContainer->Has(xi::RecastType::Magic, static_cast<xi::Recast>(PSpell->getID()));
}

void CBattleEntity::Spawn()
{
    TracyZoneScopedN("CBattleEntity::Spawn");

    animation = xi::Animation::None;
    HideName(false);
    CBaseEntity::Spawn();
    m_OwnerID.clean();
    setBattleID(0);
}

void CBattleEntity::Die()
{
    TracyZoneScopedN("CBattleEntity::Die");

    if (CBaseEntity* PKiller = m_OwnerID.resolve())
    {
        static_cast<CBattleEntity*>(PKiller)->ForAlliance(
            [this](CBattleEntity* PMember)
            {
                CCharEntity* member = static_cast<CCharEntity*>(PMember);
                if (member->PClaimedMob == this)
                {
                    member->PClaimedMob = nullptr;
                }
            });

        PAI->EventHandler.triggerListener("DEATH", this, PKiller);
    }
    else
    {
        PAI->EventHandler.triggerListener("DEATH", this);
    }
    setBattleTarget(std::nullopt);
}

void CBattleEntity::processActionEffectFlags(const action_t& action) const
{
    bool emittedHostile = false;
    bool isMainTarget   = true;
    for (auto& target : action.targets)
    {
        auto* PTarget = dynamic_cast<CBattleEntity*>(zoneutils::GetEntity(target.actorId));
        if (!PTarget && loc.zone)
        {
            PTarget = loc.zone->GetCharByID(target.actorId);
        }

        // Event action can cancel a skippable event on PC targets
        if (auto* PChar = dynamic_cast<CCharEntity*>(PTarget); PChar && PChar->isInEvent())
        {
            // Checks for if an event is skippable is handled in skipEvent
            PChar->skipEvent();
        }

        if (PTarget && this->allegiance != PTarget->allegiance)
        {
            emittedHostile = true;
            if (isMainTarget)
            {
                // Main hostile target loses DETECTABLE
                PTarget->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Detectable);
            }

            // Every hostile target loses ON_ATTACK
            PTarget->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::OnAttack);

            // Hostile action cancels fishing on PC targets
            if (auto* PChar = dynamic_cast<CCharEntity*>(PTarget); PChar && PChar->isFishing())
            {
                fishingutils::InterruptFishing(PChar);
            }
        }

        isMainTarget = false;
    }

    if (emittedHostile)
    {
        // Hostile emit drops actor's ON_ATTACK
        this->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::OnAttack);

        // ATTACK drops on physical hostile actions: melee/WS confirmed; mobskill/petskill unverified
        if (action.actiontype == xi::ActionCategory::BasicAttack ||
            action.actiontype == xi::ActionCategory::SkillFinish ||
            action.actiontype == xi::ActionCategory::MobSkillFinish ||
            action.actiontype == xi::ActionCategory::PetSkillFinish)
        {
            this->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Attack);
        }
    }
}

void CBattleEntity::OnDeathTimer()
{
    TracyZoneScoped;
}

void CBattleEntity::OnCastFinished(CMagicState& state, action_t& action)
{
    TracyZoneScopedN("CBattleEntity::OnCastFinished");

    auto*          PSpell          = state.GetSpell();
    auto*          PActionTarget   = state.target().resolve<CBattleEntity>();
    CBattleEntity* POriginalTarget = PActionTarget;
    bool           IsMagicCovered  = false;

    luautils::OnSpellPrecast(this, PSpell);

    state.SpendCost();

    // remove effects based on spell cast first
    auto effectFlags = xi::StatusEffectFlag::Invisible | xi::StatusEffectFlag::MagicBegin;

    if (PSpell->canTargetEnemy())
    {
        effectFlags |= xi::StatusEffectFlag::Detectable;
    }

    StatusEffectContainer->DelStatusEffectsByFlag(effectFlags);
    StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Illusion);

    PAI->TargetFind->reset();

    // setup special targeting flags
    // can this spell target the dead?

    uint8 flags = FINDFLAGS_NONE;
    if ((PSpell->getValidTarget() & xi::TargetType::PlayerDead) != xi::TargetType::None)
    {
        flags |= FINDFLAGS_DEAD;
    }

    const auto   result    = luautils::callGlobal<sol::table>("xi.combat.magicAoE.calculateTypeAndRadius", this, PSpell);
    xi::SpellAoe aoeType   = result.get_or(1, xi::SpellAoe::None);
    float        aoeRadius = result.get_or(2, 0.0f);

    // Convergence reduces AoEs to a single target
    // TODO: there isn't a good way to pick out which spells are supposed to be compatible with convergence
    // So you could accidentally use Battle Dance with Convergence and lose AoE for no bonus
    if (PSpell->getSpellGroup() == xi::SpellGroup::Blue && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Convergence))
    {
        aoeType   = xi::SpellAoe::None;
        aoeRadius = 0.0f;
    }

    switch (aoeType)
    {
        case xi::SpellAoe::Radial:
            PAI->TargetFind->findWithinArea(PActionTarget, AOE_RADIUS::TARGET, aoeRadius, flags, PSpell->getValidTarget());
            break;
        case xi::SpellAoe::Conal:
            PAI->TargetFind->findWithinCone(PActionTarget, aoeRadius, 45, flags, PSpell->getValidTarget());
            break;
        default:
        {
            if (this->objtype == TYPE_MOB && dynamic_cast<const CCharEntity*>(PActionTarget) != nullptr)
            {
                CBattleEntity* PCoverAbilityUser = battleutils::GetCoverAbilityUser(PActionTarget, this);
                IsMagicCovered                   = battleutils::IsMagicCovered(static_cast<CCharEntity*>(PCoverAbilityUser));

                if (IsMagicCovered)
                {
                    PActionTarget = PCoverAbilityUser;
                }
            }
            // only add target
            PAI->TargetFind->findSingleTarget(PActionTarget, flags, PSpell->getValidTarget());
        }
    }

    const auto totalTargets = static_cast<uint16>(PAI->TargetFind->m_targets.size());

    PSpell->setTotalTargets(totalTargets);
    PSpell->setPrimaryTargetID(PActionTarget->id);

    action.actorId    = id;
    action.actiontype = xi::ActionCategory::MagicFinish;
    action.actionid   = static_cast<uint16>(PSpell->getID());
    action.recast     = state.GetRecast();
    action.spellgroup = PSpell->getSpellGroup();

    xi::MsgBasic msg                 = xi::MsgBasic::None;
    xi::MsgBasic initialSpellMessage = PSpell->getMessage();

    for (auto* PTarget : PAI->TargetFind->m_targets)
    {
        PSpell->setMessage(initialSpellMessage);

        action_target_t& actionTarget = action.addTarget(PTarget->id);
        action_result_t& actionResult = actionTarget.addResult();

        actionResult.resolution = ActionResolution::Hit;
        actionResult.animation  = PSpell->getAnimationID();
        actionResult.param      = 0;

        auto ce = PSpell->getCE();
        auto ve = PSpell->getVE();

        int32 damage = 0;

        // Take all shadows
        if (PSpell->canTargetEnemy() && (aoeType > xi::SpellAoe::None || (PSpell->getFlag() & SPELLFLAG_WIPE_SHADOWS)))
        {
            PTarget->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Blink);
            PTarget->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::CopyImage);
        }

        // TODO: this is really hacky and should eventually be moved into lua, and spellFlags should probably be in the spells table..
        // Also need to have IsAbsorbByShadow last in conditional because that has side effects including removing a shadow
        if (PSpell->getSpellGroup() != xi::SpellGroup::Blue && PSpell->canHitShadow() && aoeType == xi::SpellAoe::None && !(PSpell->getFlag() & SPELLFLAG_IGNORE_SHADOWS) && battleutils::IsAbsorbByShadow(PTarget, this))
        {
            // take shadow
            msg                = xi::MsgBasic::ShadowAbsorb;
            actionResult.param = 1;
            ve                 = 0;
            ce                 = 0;
        }
        else
        {
            damage = luautils::OnSpellCast(this, PTarget, PSpell, &action);

            // Remove Saboteur
            if (PSpell->getSkillType() == xi::SkillType::EnfeeblingMagic)
            {
                StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Saboteur);
            }

            if (msg == xi::MsgBasic::None)
            {
                msg = PSpell->getMessage();
            }
            else
            {
                msg = messageutils::GetAoEVariant(PSpell->getMessage());
            }

            actionResult.modifier = PSpell->getModifier();
            PSpell->setModifier(ActionModifier::None); // Reset modifier on use

            // BLU physical spells do set certain bits in the action packet
            if (PSpell->getSpellGroup() == xi::SpellGroup::Blue && PSpell->getElement() == xi::Element::None && msg == xi::MsgBasic::MagicDmg)
            {
                actionResult.recordDamage(attack_outcome_t{
                    .atkType    = xi::AttackType::Physical,
                    .damage     = damage,
                    .target     = PTarget,
                    .isCritical = PSpell->isCritical(),
                });
                PSpell->setCritical(false);
            }
            else
            {
                actionResult.param = damage;
            }

            // spell failed to apply
            if (!PSpell->tookEffect())
            {
                actionResult.resolution = ActionResolution::Miss;
                actionResult.param      = 0;
                actionResult.knockback  = Knockback::None;
            }
            else if (PSpell->getSpellGroup() == xi::SpellGroup::Blue)
            {
                actionResult.knockback = luautils::callGlobal<Knockback>("xi.combat.knockback.calculate", PTarget, this, PSpell, &action);
            }
        }

        if (actionResult.animation == ActionAnimation::Teleport)
        { // Teleport spells don't target unqualified members
            if (PSpell->getMessage() == xi::MsgBasic::None)
            {
                actionResult.animation = ActionAnimation::None; // stop target from going invisible
                if (PTarget != PActionTarget)
                {
                    action.targets.pop_back();
                }
                else
                { // set this message in anticipation of nobody having the gate crystal
                    actionResult.messageID = xi::MsgBasic::MagicNoEffect;
                }
                continue;
            }
            if (msg == xi::MsgBasic::MagicTeleport && PTarget != PActionTarget)
            { // reset the no effect message above if somebody has gate crystal
                action.targets[0].results[0].messageID = xi::MsgBasic::None;
            }
        }

        actionResult.messageID = msg;

        if (IsMagicCovered)
        {
            state.ApplyMagicCoverEnmity(POriginalTarget, PActionTarget, static_cast<CMobEntity*>(this));
        }
        else
        {
            state.ApplyEnmity(PTarget, ce, ve);
        }

        if (PTarget->objtype == TYPE_MOB &&
            msg != xi::MsgBasic::ShadowAbsorb) // If message isn't the shadow loss message, because I had to move this outside of the above check for it.
        {
            luautils::OnMagicHit(this, PTarget, PSpell);
        }

        // The entity under consideration for RoE objective credit
        // Trusts credit their master
        auto* PEminenceTarget = this;
        if (const auto* PTrust = dynamic_cast<CTrustEntity*>(this))
        {
            if (PTrust->PMaster)
            {
                PEminenceTarget = static_cast<CBattleEntity*>(PTrust->PMaster);
            }
        }

        if (PEminenceTarget == PTarget || // Casting on self or ally
            (PEminenceTarget->PParty && PTarget->PParty &&
             ((PEminenceTarget->PParty == PTarget->PParty) || (PEminenceTarget->PParty->m_PAlliance && PEminenceTarget->PParty->m_PAlliance == PTarget->PParty->m_PAlliance))))
        {
            if (auto* PCharEminence = dynamic_cast<CCharEntity*>(PEminenceTarget))
            {
                if (PSpell->isHeal())
                {
                    roeutils::event(ROE_HEALALLY, PCharEminence, RoeDatagram("heal", actionResult.param));

                    if (auto* PCharTarget = dynamic_cast<CCharEntity*>(PTarget);
                        PCharTarget && PEminenceTarget != PTarget && PCharEminence->profile.unity_leader == PCharTarget->profile.unity_leader)
                    {
                        roeutils::event(ROE_HEAL_UNITYALLY, PCharEminence, RoeDatagram("heal", actionResult.param));
                    }
                }
                else if (PEminenceTarget != PTarget && PSpell->isBuff() && actionResult.param)
                {
                    roeutils::event(ROE_BUFFALLY, PCharEminence, RoeDatagramList{});
                }
            }
        }

        if (PActionTarget->id == PTarget->id)
        {
            // TODO: only run this on offensive spells.
            battleutils::handleKillshotEnmity(this, PActionTarget);
        }
        else
        {
            battleutils::handleSecondaryTargetEnmity(this, PActionTarget);
        }
    }

    if ((!(PSpell->isHeal()) || PSpell->tookEffect()) && PActionTarget->isAlive())
    {
        // Current logic for magic claiming:
        // Spell is not a heal.
        // spell took effect (i.e. it wasn't fully resisted).
        // The target is alive after the spell damage/effects are applied.
        // Target must be a MOB.
        // Allegiance must be different from the caster.
        // Must NOT be Summoning Magic (Atomos and Odin are cast on a mob).
        // If the caster is a PET, it must NOT be an AUTOMATON.
        // No mobs should claim with magic not even charmed mobs.

        bool isTargetValidMob = (PActionTarget->objtype == TYPE_MOB && PActionTarget->allegiance != this->allegiance);
        bool isNotSummoning   = (PSpell->getSkillType() != xi::SkillType::SummoningMagic);
        bool isAutomaton      = (this->objtype == TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::Automaton);
        bool isMob            = (this->objtype == TYPE_MOB);

        if (isTargetValidMob && !isMob && isNotSummoning && !isAutomaton)
        {
            battleutils::ClaimMob(PActionTarget, this);
        }
    }

    this->processActionEffectFlags(action);

    StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::MagicEnd);

    // Remove Divine Emblem effect.
    if (PSpell->getSkillType() == xi::SkillType::DivineMagic && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::DivineEmblem))
    {
        StatusEffectContainer->DelStatusEffect(xi::StatusEffect::DivineEmblem);
    }

    // Remove Stymie effect.
    if (PSpell->getSkillType() == xi::SkillType::EnfeeblingMagic && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Stymie))
    {
        StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Stymie);
    }

    // Remove Cascade effect and consume TP.
    if (PSpell->getSkillType() == xi::SkillType::ElementalMagic && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Cascade))
    {
        StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Cascade);
        this->health.tp = 0;
    }

    // Remove Marcato effect.
    if (PSpell->getSkillType() == xi::SkillType::Singing && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Marcato))
    {
        StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Marcato);
    }

    // Remove Ebullience effect.
    if (PSpell->getSpellGroup() == xi::SpellGroup::Black && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Ebullience))
    {
        StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Ebullience);
    }

    PRecastContainer->Add(xi::RecastType::Magic, static_cast<xi::Recast>(PSpell->getID()), action.recast);
}

void CBattleEntity::OnCastInterrupted(CMagicState& state, action_t& action, xi::MsgBasic msg, bool blockedCast)
{
    TracyZoneScopedN("CBattleEntity::OnCastInterrupted");

    if (CSpell* PSpell = state.GetSpell())
    {
        ActionInterrupts::MagicInterrupt(this, PSpell);

        if (!blockedCast)
        {
            // For some reason, despite the system supporting interrupted message in the action packet (like auto attacks, JA), an 0x029 message is sent for spells.
            auto* PMsgTarget = state.target().resolve();
            loc.zone->PushPacket(this, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(this, PMsgTarget ? PMsgTarget : this, 0, 0, msg));
        }

        luautils::OnSpellInterrupted(this, PSpell);
    }
}

void CBattleEntity::OnAbility(CAbilityState& state, action_t& action)
{
    auto* PAbility = state.GetAbility();
    auto* PTarget  = state.target().resolve<CBattleEntity>();
    if (!PTarget)
    {
        return;
    }

    std::unique_ptr<CBasicPacket> errMsg;
    if (IsValidTarget(PTarget->targid, PAbility->getValidTarget(), errMsg))
    {
        if (this != PTarget && distance(this->loc.p, PTarget->loc.p) > PAbility->getRange() + modelHitboxSize + PTarget->modelHitboxSize)
        {
            return;
        }

        if (battleutils::IsParalyzed(this))
        {
            ActionInterrupts::AbilityParalyzed(this, PTarget);
            return;
        }

        action.actorId    = this->id;
        action.actiontype = PAbility->getActionType();
        action.actionid   = std::to_underlying(PAbility->getID());
        action.recast     = PAbility->getRecastTime();

        if (PAbility->isAoE())
        {
            PAI->TargetFind->reset();
            PAI->TargetFind->findWithinArea(this, AOE_RADIUS::ATTACKER, PAbility->getRadius(), FINDFLAGS_NONE, PAbility->getValidTarget());

            auto prevMsg = xi::MsgBasic::None;
            for (auto&& PTargetFound : PAI->TargetFind->m_targets)
            {
                action_target_t& actionTarget = action.addTarget(PTargetFound->id);
                action_result_t& actionResult = actionTarget.addResult();
                actionResult.resolution       = ActionResolution::Hit;
                actionResult.animation        = PAbility->getAnimationID();
                actionResult.messageID        = PAbility->getMessage();
                actionResult.param            = 0;

                int32 value = luautils::OnUseAbility(this, PTargetFound, PAbility, &action);

                if (prevMsg == xi::MsgBasic::None)
                {
                    actionResult.messageID = PAbility->getMessage();
                }
                else
                {
                    actionResult.messageID = messageutils::GetAoEVariant(PAbility->getMessage());
                }

                actionResult.param = value;

                if (value < 0)
                {
                    actionResult.messageID = messageutils::GetAbsorbVariant(actionResult.messageID);
                    actionResult.param     = -actionResult.param;
                }

                prevMsg = actionResult.messageID;

                state.ApplyEnmity();
            }
        }
        else
        {
            action_target_t& actionTarget = action.addTarget(PTarget->id);
            action_result_t& actionResult = actionTarget.addResult();
            actionResult.resolution       = ActionResolution::Hit;
            actionResult.animation        = PAbility->getAnimationID();
            auto prevMsg                  = actionResult.messageID;

            int32 value = luautils::OnUseAbility(this, PTarget, PAbility, &action);
            if (prevMsg == actionResult.messageID)
            {
                actionResult.messageID = PAbility->getMessage();
            }

            if (actionResult.messageID == xi::MsgBasic::None)
            {
                actionResult.messageID = xi::MsgBasic::UsesJa;
            }

            actionResult.param = value;

            if (value < 0)
            {
                actionResult.messageID = messageutils::GetAbsorbVariant(actionResult.messageID);
                actionResult.param     = -value;
            }
        }

        state.ApplyEnmity();

        PRecastContainer->Add(xi::RecastType::Ability, static_cast<xi::Recast>(action.actionid), action.recast);
    }
    this->processActionEffectFlags(action);
}

void CBattleEntity::OnWeaponSkillFinished(CWeaponSkillState& state, action_t& action)
{
    TracyZoneScopedN("CBattleEntity::OnWeaponSkillFinished");

    auto* PWeaponskill = state.GetSkill();

    action.actorId    = id;
    action.actiontype = xi::ActionCategory::SkillFinish;
    action.actionid   = PWeaponskill->getID();
}

void CBattleEntity::OnMobSkillFinished(CMobSkillState& state, action_t& action)
{
    auto* PSkill  = state.GetSkill();
    auto* PTarget = state.target().resolve<CBattleEntity>();

    if (PTarget == nullptr)
    {
        ShowWarning("CMobEntity::OnMobSkillFinished: PTarget is null");
        return;
    }

    // Forced interrupt via status effect
    if (StatusEffectContainer->HasPreventActionEffect(false))
    {
        ActionInterrupts::AbilityInterrupt(this);
        return;
    }

    if (auto* PMob = dynamic_cast<CMobEntity*>(this))
    {
        // store the skill used
        PMob->m_UsedSkillIds[PSkill->getID()] = GetMLevel();
    }

    PAI->TargetFind->reset();

    float distance  = PSkill->getDistance();
    uint8 findFlags = 0;

    // Mob buff abilities also hit monster's pets
    if (PSkill->getValidTargets() == xi::TargetType::Self)
    {
        findFlags |= FINDFLAGS_PET;
    }

    if ((PSkill->getValidTargets() & xi::TargetType::IgnoreBattleid) == xi::TargetType::IgnoreBattleid)
    {
        findFlags |= FINDFLAGS_IGNORE_BATTLEID;
    }

    action.actorId = id;
    if (objtype == TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::Avatar)
    {
        action.actiontype = xi::ActionCategory::PetSkillFinish;
    }
    else if (std::to_underlying(PSkill->getID()) < 256)
    {
        action.actiontype = xi::ActionCategory::SkillFinish;
    }
    else
    {
        action.actiontype = xi::ActionCategory::MobSkillFinish;
    }
    action.actionid = std::to_underlying(PSkill->getID());

    // Self-centered AoEs (sphere around the caster) don't have a "primary target" concept
    // They should find targets around the mob regardless of where any specific entity is
    const bool isSelfCenteredAoE = PSkill->getAoe() == static_cast<uint8>(AOE_RADIUS::ATTACKER);

    // For non-self-centered skills, check if the primary target is within range
    if (!isSelfCenteredAoE && !PAI->TargetFind->isWithinRange(&PTarget->loc.p, distance))
    {
        ActionInterrupts::MobSkillOutOfRange(this, PTarget);
        return;
    }

    // Find targets based on skill type
    if (PSkill->isAoE())
    {
        // For self-centered AoE damaging moves (TARGET_ENEMY), use battle target for allegiance
        // For self-centered AoE buffs (TARGET_SELF), use self/state target
        CBattleEntity* PFindTarget = PTarget;
        if (isSelfCenteredAoE && (PSkill->getValidTargets() & xi::TargetType::Enemy) != xi::TargetType::None)
        {
            PFindTarget = GetBattleTarget();
            if (!PFindTarget)
            {
                PFindTarget = PTarget;
            }
        }
        PAI->TargetFind->findWithinArea(PFindTarget, static_cast<AOE_RADIUS>(PSkill->getAoe()), PSkill->getRadius(), findFlags, PSkill->getValidTargets());
    }
    else if (PSkill->isConal())
    {
        float angle = 45.0f;
        PAI->TargetFind->findWithinCone(PTarget, distance, angle, findFlags, PSkill->getValidTargets(), PSkill->getAoe());
    }
    else
    {
        if (this->objtype == TYPE_MOB && dynamic_cast<const CCharEntity*>(PTarget) != nullptr)
        {
            CBattleEntity* PCoverAbilityUser = battleutils::GetCoverAbilityUser(PTarget, this);
            if (PCoverAbilityUser != nullptr)
            {
                PTarget = PCoverAbilityUser;
            }
        }

        PAI->TargetFind->findSingleTarget(PTarget, findFlags, PSkill->getValidTargets());
    }

    uint16 targets = static_cast<uint16>(PAI->TargetFind->m_targets.size());

    // No targets, perhaps something like Super Jump or otherwise untargetable
    if (targets == 0)
    {
        if (PSkill->hasFlag(xi::MobSkillFlag::AlwaysAnimate))
        {
            // Animation completes even if no targets in range
            action_target_t& actionTarget = action.addTarget(id);
            action_result_t& actionResult = actionTarget.addResult();
            actionResult.messageID        = xi::MsgBasic::None;
            actionResult.animation        = PSkill->getAnimationID();
            actionResult.resolution       = ActionResolution::Miss;
            actionResult.info             = ActionInfo::UnknownAoE;

            // TODO: This is supposed to emit an extra 'spte'!
        }
        else
        {
            ActionInterrupts::MobSkillNoTargetInRange(this);
        }

        return;
    }

    PSkill->setTargets(PAI->TargetFind->m_targets);
    PSkill->setTotalTargets(targets);
    PSkill->setPrimaryTargetID(PTarget->id);
    PSkill->setTP(state.GetSpentTP());
    PSkill->setHP(health.hp);
    PSkill->setHPP(GetHPP());

    auto msg            = xi::MsgBasic::None;
    auto defaultMessage = PSkill->getMsg();

    bool first{ true };

    // Process self first if present in target list (for self-buff abilities)
    // This ensures the caster appears as the first target in the packet
    CBattleEntity* selfTarget = nullptr;
    for (auto&& PTargetFound : PAI->TargetFind->m_targets)
    {
        if (PTargetFound == this)
        {
            selfTarget = PTargetFound;
            break;
        }
    }

    // Lambda to process a target
    auto processTarget = [&](CBattleEntity* PTargetFound)
    {
        action_target_t& target = action.addTarget(PTargetFound->id);
        action_result_t& result = target.addResult();

        target.actorId    = PTargetFound->id;
        result.resolution = ActionResolution::Hit;
        result.animation  = PSkill->getAnimationID();
        result.messageID  = PSkill->getMsg();
        result.knockback  = luautils::callGlobal<Knockback>("xi.combat.knockback.calculate", PTargetFound, this, PSkill, &action);

        // reset the skill's message back to default
        PSkill->setMsg(defaultMessage);
        int32 damage = 0;
        if (objtype == TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() != xi::PetType::JugPet)
        {
            xi::PetType petType = static_cast<CPetEntity*>(this)->getPetType();

            if (petType == xi::PetType::Automaton)
            {
                damage = luautils::OnAutomatonAbility(PTargetFound, this, PSkill, PMaster, &action);
            }
            else
            {
                damage = luautils::OnPetAbility(PTargetFound, this, PSkill, PMaster, &action);
            }
        }
        else
        {
            damage = luautils::OnMobWeaponSkill(this, PTargetFound, PSkill, &action);
        }

        // Call USE and TAKE listeners, no matter what.
        this->PAI->EventHandler.triggerListener("WEAPONSKILL_USE", this, PTargetFound, PSkill, state.GetSpentTP(), &action, damage);
        PTargetFound->PAI->EventHandler.triggerListener("WEAPONSKILL_TAKE", this, PTargetFound, PSkill, state.GetSpentTP(), &action);

        if (msg == xi::MsgBasic::None)
        {
            msg = PSkill->getMsg();
        }
        else
        {
            msg = messageutils::GetAoEVariant(PSkill->getMsg());
        }

        if (damage < 0)
        {
            msg          = xi::MsgBasic::SkillRecoversHp; // TODO: verify this message does/does not vary depending on mob/avatar/automaton use
            result.param = std::clamp(-damage, 0, PTargetFound->GetMaxHP() - PTargetFound->health.hp);
        }
        else
        {
            // We use the skill to carry the critical flag and the attack type
            // This should be deprecated in favor of onMobWeaponSkill returning a table...
            result.recordDamage(attack_outcome_t{
                .atkType    = PSkill->getAttackType(),
                .damage     = damage,
                .target     = PTargetFound,
                .isCritical = PSkill->isCritical(),
            });

            // Reset the flag
            PSkill->setCritical(false);
        }

        result.messageID = msg;

        if (PSkill->getMsg() == xi::MsgBasic::ShadowAbsorb) // Setting of shadow message is handled in mobskills.lua
        {
            result.resolution = ActionResolution::Miss;
            result.param      = damage;          // damage is the number of shadows consumed to display in chat log
            result.knockback  = Knockback::None; // Shadows negate knockback for most skills
        }
        else if (PSkill->hasMissMsg())
        {
            result.resolution = ActionResolution::Miss;
            result.param      = 0;
            if (msg == messageutils::GetAoEVariant(PSkill->getMsg()))
            {
                msg = xi::MsgBasic::TargetEvades;
            }

            // Evading negates knockback
            result.knockback = Knockback::None;
        }

        if (first)
        {
            bool isNegated = result.resolution == ActionResolution::Miss || result.resolution == ActionResolution::Parry;
            if (!isNegated)
            {
                if (PTargetFound->health.hp > 0 && PSkill->getPrimarySkillchain() != 0)
                {
                    const auto effect = battleutils::GetSkillChainEffect(PTargetFound, PSkill->getPrimarySkillchain(), PSkill->getSecondarySkillchain(), PSkill->getTertiarySkillchain());
                    if (effect != ActionProcSkillChain::None)
                    {
                        result.recordSkillchain(effect, battleutils::TakeSkillchainDamage(this, PTargetFound, result.param, nullptr));
                    }
                }
            }

            first = false;
        }

        if (PTargetFound->isDead())
        {
            battleutils::ClaimMob(PTargetFound, this);
        }
        battleutils::DirtyExp(PTargetFound, this);

        if (PTargetFound->id == PTarget->id)
        {
            // TODO: only run this on offensive mobskills
            battleutils::handleKillshotEnmity(this, PTargetFound);
        }
        else
        {
            battleutils::handleSecondaryTargetEnmity(this, PTargetFound);
        }
    };

    // Process self first if present in targets
    if (selfTarget)
    {
        processTarget(selfTarget);
    }

    // Process remaining targets (skip self since it was already processed)
    for (auto&& PTargetFound : PAI->TargetFind->m_targets)
    {
        if (PTargetFound != this)
        {
            processTarget(PTargetFound);
        }
    }

    PTarget = state.target().resolve<CBattleEntity>(); // TODO: why is this recast here? can state change between now and the original cast?

    if (PTarget)
    {
        if (PTarget->objtype == TYPE_MOB && this->allegiance == xi::Allegiance::Player)
        {
            bool isAvatar   = (this->objtype == TYPE_PET && static_cast<CPetEntity*>(this)->getPetType() == xi::PetType::Avatar); // this is here to prevent other pet types from calling ClaimMob.
            bool isKillShot = PTarget->isDead();

            if (isAvatar || isKillShot)
            {
                battleutils::ClaimMob(PTarget, this);
            }
        }
        battleutils::DirtyExp(PTarget, this);
    }

    this->processActionEffectFlags(action);
}

auto CBattleEntity::CanAttack(CBattleEntity* PTarget, std::unique_ptr<CBasicPacket>& errMsg) -> bool
{
    TracyZoneScopedN("CBattleEntity::CanAttack");

    if (PTarget->PAI->IsUntargetable())
    {
        return false;
    }

    bool  autoAttackEnabled  = PAI->GetController()->IsAutoAttackEnabled();
    float distanceFromTarget = distance(loc.p, PTarget->loc.p);
    bool  tooFar             = distanceFromTarget > GetMeleeRange(PTarget);

    return !tooFar && autoAttackEnabled;
}

void CBattleEntity::OnRangedAttack(CRangeState& state, action_t& action)
{
    TracyZoneScoped;

    auto* PTarget = state.target().resolve<CBattleEntity>();
    if (!PTarget)
    {
        return;
    }

    auto* PChar   = dynamic_cast<CCharEntity*>(this);
    bool  isChar  = PChar != nullptr;
    bool  isTrust = objtype == TYPE_TRUST;

    if (battleutils::IsParalyzed(this))
    {
        ActionInterrupts::RangedParalyzed(this);
        return;
    }

    int32 damage      = 0;
    int32 totalDamage = 0;

    action.actorId                = id;
    action.actiontype             = xi::ActionCategory::RangedFinish;
    action.actionid               = static_cast<uint32_t>(FourCC::RangedFinish);
    action_target_t& actionTarget = action.addTarget(PTarget->id);
    action_result_t& actionResult = actionTarget.addResult();
    actionResult.messageID        = xi::MsgBasic::RangedAttackHit;

    CItemWeapon* PItem = nullptr;
    CItemWeapon* PAmmo = nullptr;

    bool  ammoThrowing   = false;
    bool  rangedThrowing = false;
    uint8 slot           = SLOT_RANGED;

    // Only characters have ammo
    if (isChar)
    {
        PItem = static_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));
        PAmmo = static_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));

        ammoThrowing   = PAmmo ? PAmmo->isThrowing() : false;
        rangedThrowing = PItem ? PItem->isThrowing() : false;

        if (ammoThrowing)
        {
            slot  = SLOT_AMMO;
            PItem = nullptr;
        }
        if (rangedThrowing)
        {
            PAmmo = nullptr;
        }
    }

    uint8 shadowsTaken = 0;
    uint8 hitCount     = 1; // 1 hit by default
    uint8 realHits     = 0; // Used to store the real number of hits for tp multiplier
    auto  ammoConsumed = 0;
    bool  hitOccured   = false; // Track if there was a successful hit
    bool  wasCritical  = false; // Track if the hit was critical
    bool  isBarrage    = StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Barrage, 0);
    bool  isSange      = isChar && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Sange) && getMod(xi::Mod::SANGE_MULTI_HIT) > 0; // Pre-SoA Sange logic check, applied in SoA module
    bool  anticipated  = false;

    // Player Barrage check. Mobs and trusts have barrage.
    if ((isChar && !ammoThrowing && !rangedThrowing && isBarrage) || (!isChar && isBarrage))
    {
        hitCount += battleutils::getBarrageShotCount(this);
    }
    else if (isChar && ammoThrowing && isSange)
    {
        int32 shadows = std::clamp<int32>(getMod(xi::Mod::UTSUSEMI), 0, 7);
        StatusEffectContainer->DelStatusEffect(xi::StatusEffect::CopyImage);

        hitCount += static_cast<uint8>(shadows);

        if (PAmmo && PAmmo->getQuantity() < hitCount)
        {
            hitCount = PAmmo->getQuantity();
        }
    }
    else if ((isChar || isTrust) && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::TripleShot) && xirand::GetRandomNumber(100) < getMod(xi::Mod::TRIPLE_SHOT_RATE))
    {
        hitCount = 3;
    }
    else if ((isChar || isTrust) && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::DoubleShot) && xirand::GetRandomNumber(100) < getMod(xi::Mod::DOUBLE_SHOT_RATE))
    {
        hitCount = 2;
    }

    // Third Eye can anticipate ranged attacks. Mob ranged skills check this in mobskills.lua,
    // but entities using this auto ranged attack (players, trusts, Fomors, etc.) need it checked here.
    auto checkThirdEye = [&]() -> bool
    {
        if (!PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::ThirdEye))
        {
            return false;
        }

        auto checkAnticipated = lua["xi"]["combat"]["physicalHitRate"]["checkAnticipated"];
        auto result           = checkAnticipated(this, PTarget);
        if (!result.valid())
        {
            sol::error err = result;
            ShowError("battleentity::OnRangedAttack: %s", err.what());
            return false;
        }

        return result.get_type() == sol::type::boolean && result.get<bool>(0);
    };

    // Loop for barrage hits. Once there is a miss the loop ends
    for (uint8 i = 1; i <= hitCount; ++i)
    {
        // TODO: add Barrage mod racc bonus
        if (xirand::GetRandomNumber(100) < battleutils::GetRangedHitRate(this, PTarget, isBarrage, 0) && !state.IsOutOfRange())
        {
            // Absorbed by shadow
            if (battleutils::IsAbsorbByShadow(PTarget, this))
            {
                shadowsTaken++;
            }
            // Anticipated by Third Eye. Blocks the remainder of the attack (Barrage, multi-shot, etc.)
            else if (checkThirdEye())
            {
                anticipated = true;
                hitCount    = i;
            }
            else
            {
                // TODO: add Barrage ratt bonus from job points
                bool  isCritical = xirand::GetRandomNumber(100) < battleutils::GetRangedCritHitRate(this, PTarget);
                float pdif       = battleutils::GetRangedDamageRatio(this, PTarget, isCritical, 0);

                if (isCritical)
                {
                    wasCritical            = true;
                    actionResult.messageID = xi::MsgBasic::RangedAttackCrit;
                }

                // We hit the target
                hitOccured = true;
                realHits++;
                damage = static_cast<int32>((GetRangedWeaponDmg() + battleutils::GetFSTR(this, PTarget, slot)) * pdif);

                // Check for char skill ups
                if (isChar)
                {
                    if (slot == SLOT_RANGED && PItem != nullptr)
                    {
                        charutils::TrySkillUP(PChar, PItem->getSkillType(), PTarget->GetMLevel());
                    }
                    else if (slot == SLOT_AMMO && PAmmo != nullptr)
                    {
                        charutils::TrySkillUP(PChar, PAmmo->getSkillType(), PTarget->GetMLevel());
                    }
                }
                totalDamage += damage;
            }
        }
        else // Miss
        {
            actionResult.resolution = ActionResolution::Miss;
            actionResult.messageID  = xi::MsgBasic::RangedAttackMiss;
            hitCount                = i;
        }

        if (isChar)
        {
            uint16 recycleChance = getMod(xi::Mod::RECYCLE);
            if (charutils::hasTrait(PChar, xi::Trait::Recycle))
            {
                recycleChance += PChar->PMeritPoints->GetMeritValue(xi::Merit::Recycle, PChar);
            }

            recycleChance += PChar->PJobPoints->GetJobPointValue(xi::JobPoint::AmmoConsumption);

            if (StatusEffectContainer->HasStatusEffect(xi::StatusEffect::UnlimitedShot))
            {
                recycleChance = 100;
                if (hitOccured || getMod(xi::Mod::RETAIN_UNLIMITED_SHOT) <= 0)
                {
                    StatusEffectContainer->DelStatusEffect(xi::StatusEffect::UnlimitedShot);
                }
            }

            if (PAmmo != nullptr)
            {
                const bool recycleProc = xirand::GetRandomNumber(100) < recycleChance;

                if (!recycleProc)
                {
                    ++ammoConsumed;
                    charutils::TrackArrowUsageForScavenge(PChar, PAmmo);
                    if (PAmmo->getQuantity() == i)
                    {
                        hitCount = i;
                    }
                }
            }
        }
    }

    // We hit the target at least once
    if (hitOccured)
    {
        // TODO: Check if mobs and trusts have penalties and messages
        if (isChar && actionResult.messageID != xi::MsgBasic::RangedAttackCrit)
        {
            auto rangedPenaltyFunction = lua["xi"]["combat"]["ranged"]["attackDistancePenalty"];
            auto distancePenaltyResult = rangedPenaltyFunction(this, PTarget);
            int  distancePenalty       = 0;

            if (!distancePenaltyResult.valid())
            {
                sol::error err = distancePenaltyResult;
                ShowError("battleentity::OnRangedAttack: %s", err.what());
            }
            else
            {
                distancePenalty = distancePenaltyResult.get_type() == sol::type::number ? distancePenaltyResult.get<int16>(0) : 0;
            }

            if (distancePenalty == 0)
            {
                actionResult.messageID = xi::MsgBasic::RangedAttackPummels;
            }
            else if (distancePenalty <= 15)
            {
                actionResult.messageID = xi::MsgBasic::RangedAttackSquarely;
            }
            else
            {
                actionResult.messageID = xi::MsgBasic::RangedAttackHit;
            }
        }

        // any misses with barrage/sange cause remaining shots to miss, meaning we must check Action.reaction
        if (actionResult.resolution != ActionResolution::Hit && (isBarrage || isSange))
        {
            actionResult.resolution = ActionResolution::Hit;
        }

        if (isChar && slot == SLOT_RANGED)
        {
            auto attackType = state.IsRapidShot() ? PHYSICAL_ATTACK_TYPE::RAPID_SHOT : PHYSICAL_ATTACK_TYPE::RANGED;
            totalDamage     = attackutils::CheckForDamageMultiplier(PChar, PItem, totalDamage, attackType, slot, true);
        }
        actionResult.recordDamage(attack_outcome_t{
            .atkType    = xi::AttackType::Physical,
            .damage     = battleutils::TakePhysicalDamage(this, PTarget, PHYSICAL_ATTACK_TYPE::RANGED, totalDamage, false, slot, realHits, nullptr, true, true),
            .target     = PTarget,
            .isCritical = wasCritical,
        });

        // Critical hit.
        if (wasCritical && PTarget->objtype == TYPE_MOB)
        {
            // Listener (hook)
            PTarget->PAI->EventHandler.triggerListener("CRITICAL_TAKE", PTarget, this);

            // Binding
            luautils::OnCriticalHit(PTarget, this);
        }

        // Absorb message
        if (actionResult.param < 0)
        {
            actionResult.param     = -(actionResult.param);
            actionResult.messageID = xi::MsgBasic::RangedAttackAbsorbs;
        }

        if (isChar)
        {
            // add additional effects
            // this should go AFTER damage taken
            // or else sleep effect won't work
            // battleutils::HandleRangedAdditionalEffect(this,PTarget,&Action);
            // TODO: move all hard coded additional effect ammo to scripts

            // returns true if handled
            auto checkAddEffect = [&](CItemWeapon* weapon) -> bool
            {
                // don't proc on dead stuff
                if (PTarget->GetHPP() == 0)
                {
                    return true;
                }

                bool hasGlobalAdditionalEffect     = battleutils::GetScaledItemModifier(this, weapon, xi::Mod::ITEM_ADDEFFECT_TYPE) > 0;     // additional_effect.lua
                bool hasItemScriptAdditionalEffect = battleutils::GetScaledItemModifier(this, weapon, xi::Mod::ITEM_ADDEFFECT_SCRIPTED) > 0; // scripts/items/{}.lua

                if (hasGlobalAdditionalEffect && hasItemScriptAdditionalEffect)
                {
                    ShowErrorFmt("Item '{}' has misconfigured additional effect data with both item script and add effect global configured", weapon->getName());
                }

                if (hasGlobalAdditionalEffect && luautils::additionalEffectAttack(this, PTarget, weapon, &actionResult, totalDamage) == 0 && actionResult.hasAdditionalEffect())
                {
                    return true;
                }

                if (hasItemScriptAdditionalEffect && luautils::OnItemAdditionalEffect(this, PTarget, weapon, &actionResult, totalDamage) == 0 && actionResult.hasAdditionalEffect())
                {
                    return true;
                }

                return false;
            };

            // No Ranged weapons that have ammo contain an add effect on the weapon (but this is edge case 11)
            if (PAmmo)
            {
                checkAddEffect(PAmmo);
            }
            else if (PItem) // ranged item with no ammo (boomerang/chakram)
            {
                checkAddEffect(PItem);
            }

            if (actionResult.addEffectMessage == xi::MsgBasic::AddEffectDamage && actionResult.addEffectParam < 0)
            {
                actionResult.addEffectParam   = -actionResult.addEffectParam;
                actionResult.addEffectMessage = xi::MsgBasic::AddEffectRecoversHp;
            }
        }
    }
    else if (anticipated)
    {
        // Third Eye anticipated the attack
        actionResult.messageID  = xi::MsgBasic::TargetAnticipates;
        actionResult.resolution = ActionResolution::Miss;
        actionResult.param      = 0;
    }
    else if (shadowsTaken > 0)
    {
        // shadows took damage
        actionResult.messageID  = xi::MsgBasic::ShadowAbsorb;
        actionResult.resolution = ActionResolution::Miss;
        actionResult.param      = shadowsTaken;
    }

    // Barrage/Sange: override message to display as ability
    // On a full miss, leave the existing RangedAttackMiss message in place
    if (isBarrage || isSange)
    {
        if (hitOccured)
        {
            actionResult.messageID = isSange ? xi::MsgBasic::UsesSangeTakesDamage : xi::MsgBasic::UsesBarrageTakesDamage;
        }
    }

    // Remove barrage/sange effects after firing
    if (isBarrage)
    {
        StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Barrage);
    }

    if (isSange)
    {
        StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Sange);
    }

    if (isChar || isTrust)
    {
        battleutils::ClaimMob(PTarget, this);
    }

    if (isChar)
    {
        StatusEffectContainer->DelStatusEffect(xi::StatusEffect::FlashyShot);
        StatusEffectContainer->DelStatusEffect(xi::StatusEffect::StealthShot);

        battleutils::RemoveAmmo(PChar, ammoConsumed);

        if (getMod(xi::Mod::RETAIN_CAMOUFLAGE) > 0)
        {
            int16 retainChance     = 40;
            uint8 rotAllowance     = 25;
            float distanceToTarget = distance(loc.p, PTarget->loc.p);
            float meleeRange       = PTarget->GetMeleeRange(PTarget);

            if (isBarrage)
            {
                retainChance = 0;
            }
            else if (behind(loc.p, PTarget->loc.p, rotAllowance))
            {
                if (distanceToTarget > meleeRange + .6)
                {
                    retainChance = 100;
                }
                else if (distanceToTarget > meleeRange + .1)
                {
                    retainChance += 1.6 * distanceToTarget;
                }
                else
                {
                    retainChance = 0;
                }
            }
            else if (beside(loc.p, PTarget->loc.p, rotAllowance))
            {
                if (distanceToTarget > meleeRange + 5)
                {
                    retainChance = 100;
                }
                else if (distanceToTarget > meleeRange + 3.3)
                {
                    retainChance += 1.6 * distanceToTarget;
                }
                else
                {
                    retainChance = 0;
                }
            }
            else
            {
                if (distanceToTarget > meleeRange + 8.1)
                {
                    retainChance = 100;
                }
                else if (distanceToTarget > meleeRange + 7.1)
                {
                    retainChance += 1.6 * distanceToTarget;
                }
                else
                {
                    retainChance = 0;
                }
            }

            if (xirand::GetRandomNumber(100) > retainChance)
            {
                StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Detectable);
            }
            else
            {
                StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Sneak);
                StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Deodorize);
                StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Illusion);
            }
        }
        else
        {
            // Camouflage not up, so remove all detectable status effects
            StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Detectable);
        }
    }
    else
    {
        // Mob or trust
        StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Detectable);
        PTarget->LastAttacked = timer::now();
    }
    this->processActionEffectFlags(action);
}

void CBattleEntity::OnDisengage(CAttackState& s)
{
    TracyZoneScopedN("CBattleEntity::OnDisengage");

    setBattleTarget(std::nullopt);
    if (animation == xi::Animation::Attack)
    {
        animation = xi::Animation::None;
    }
    updatemask |= UPDATE_HP;
    PAI->EventHandler.triggerListener("DISENGAGE", this);
}

void CBattleEntity::OnChangeTarget(CBattleEntity* PTarget)
{
}

auto CBattleEntity::battleTarget() const -> EntityId
{
    return battleTarget_;
}

void CBattleEntity::setBattleTarget(const Maybe<EntityId>& target)
{
    battleTarget_ = target.value_or(EntityId{});
}

auto CBattleEntity::GetBattleTarget() const -> CBattleEntity*
{
    return battleTarget_.resolve<CBattleEntity>();
}

auto CBattleEntity::OnAttack(CBattleEntity* PTarget, action_t& action) -> bool
{
    TracyZoneScopedN("CBattleEntity::OnAttack");

    battleutils::ClaimMob(PTarget, this); // Mobs get claimed whether or not your attack actually is intimidated/paralyzed
    PTarget->LastAttacked = timer::now();

    if (battleutils::IsParalyzed(this))
    {
        ActionInterrupts::AttackParalyzed(this, PTarget);
        return true;
    }

    if (battleutils::IsIntimidated(this, PTarget))
    {
        ActionInterrupts::AttackIntimidated(this, PTarget);
        return true;
    }

    // Create a new attack round.
    CAttackRound attackRound(this, PTarget);

    action.actiontype                = xi::ActionCategory::BasicAttack;
    action.actorId                   = this->id;
    action_target_t& list            = action.addTarget(PTarget->id);
    CBattleEntity*   POriginalTarget = PTarget;

    /////////////////////////////////////////////////////////////////////////
    //  Start of the attack loop.
    //  Make sure our target is alive on each iteration to not overkill;
    //  And make sure we aren't dead in case we died to a counter.
    /////////////////////////////////////////////////////////////////////////
    while (attackRound.GetAttackSwingCount() && PTarget->isAlive() && this->isAlive())
    {
        action_result_t& actionResult = list.addResult();
        // Reference to the current swing.
        CAttack& attack = attackRound.GetCurrentAttack();

        // Set the swing animation.
        actionResult.animation = static_cast<ActionAnimation>(attack.GetAnimationID());

        if (attack.CheckCover())
        {
            PTarget      = attackRound.GetCoverAbilityUserEntity();
            list.actorId = PTarget->id;
        }

        if (PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::PerfectDodge, 0))
        {
            actionResult.messageID  = xi::MsgBasic::TargetDodges;
            actionResult.resolution = ActionResolution::Miss;
        }
        else if (attack.IsDeflected())
        {
            actionResult.messageID  = xi::MsgBasic::HitDmg;
            actionResult.resolution = ActionResolution::Parry;
        }
        else if ((xirand::GetRandomNumber(100) < attack.GetHitRate() || attackRound.GetSATAOccured()) &&
                 !PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::AllMiss))
        {
            // Check parry.
            if (attack.CheckParried())
            {
                actionResult.messageID  = xi::MsgBasic::TargetParries;
                actionResult.resolution = ActionResolution::Parry;
                battleutils::HandleTacticalParry(PTarget);
                battleutils::HandleIssekiganEnmityBonus(PTarget, this);
            }
            // attack hit, try to be absorbed by shadow unless it is a SATA attack round
            else if (!(attackRound.GetSATAOccured()) && battleutils::IsAbsorbByShadow(PTarget, this))
            {
                actionResult.messageID  = xi::MsgBasic::ShadowAbsorb;
                actionResult.param      = 1;
                actionResult.resolution = ActionResolution::Miss;
                attack.SetEvaded(true);
            }
            else if (attack.CheckAnticipated() || attack.CheckCounter())
            {
                if (attack.IsAnticipated())
                {
                    actionResult.messageID  = xi::MsgBasic::TargetAnticipates;
                    actionResult.resolution = ActionResolution::Miss;
                }

                if (attack.IsCountered())
                {
                    actionResult.resolution   = ActionResolution::Miss;
                    actionResult.spikesEffect = ActionReactKind::Counter;
                    if (battleutils::IsAbsorbByShadow(this, PTarget))
                    {
                        actionResult.spikesParam   = 1;
                        actionResult.spikesMessage = xi::MsgBasic::CounterAbsByShadow;
                        actionResult.messageID     = xi::MsgBasic::None;
                        actionResult.param         = 0;
                    }
                    else
                    {
                        int32         naturalh2hDMG = 0;
                        auto*         targ_weapon   = dynamic_cast<CItemWeapon*>(PTarget->m_Weapons[SLOT_MAIN]);
                        xi::SkillType skilltype     = xi::SkillType::None;

                        if (dynamic_cast<const CCharEntity*>(PTarget) != nullptr)
                        {
                            if (targ_weapon)
                            {
                                skilltype = targ_weapon->getSkillType();
                            }
                            else
                            {
                                skilltype = xi::SkillType::HandToHand;
                            }
                        }

                        float mobH2HPenalty = 1.0f;

                        if (dynamic_cast<const CCharEntity*>(PTarget) != nullptr && skilltype == xi::SkillType::HandToHand)
                        {
                            naturalh2hDMG = std::floor<int32>((PTarget->GetSkill(xi::SkillType::HandToHand) * 0.11f) + 3);
                        }
                        else if (PTarget->objtype == TYPE_MOB && targ_weapon && targ_weapon->getSkillType() == xi::SkillType::HandToHand) // This is how Attack Round checks for h2h penalty
                        {
                            xi::Region regionID = PTarget->loc.zone->GetRegionID();
                            if (static_cast<CMobEntity*>(PTarget)->getMobMod(xi::MobMod::NoH2hPenalty) == 0)
                            {
                                if (regionID <= xi::Region::Limbus) // Pre TOAU zones
                                {
                                    mobH2HPenalty = 0.425f; // Vanilla - COP
                                }
                                else
                                {
                                    mobH2HPenalty = 0.650f; // TOAU onward
                                }
                            }
                        }

                        // Calculate attack bonus for Counterstance Effect Job Points
                        // Needs verification, as there appears to be conflicting information regarding an attack bonus based on DEX
                        // vs a base damage increase.
                        float attBonus = 1.0f;
                        if (auto* PChar = dynamic_cast<CCharEntity*>(PTarget); PChar && PTarget->GetMJob() == xi::Job::MNK && PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Counterstance))
                        {
                            float csJpModifier = static_cast<float>(PChar->PJobPoints->GetJobPointValue(xi::JobPoint::CounterstanceEffect) * 2);
                            float targetDex    = static_cast<float>(PTarget->DEX());

                            attBonus += std::max((targetDex / 100.f) * csJpModifier, 0.f);
                        }

                        float DamageRatio     = battleutils::GetDamageRatio(PTarget, this, attack.IsCritical(), attBonus, skilltype, SLOT_MAIN, false);
                        int32 extraCounterDMG = PTarget->getMod(xi::Mod::COUNTER_DAMAGE);
                        int32 damage          = std::max(PTarget->GetMainWeaponDmg() + naturalh2hDMG + extraCounterDMG + battleutils::GetFSTR(PTarget, this, SLOT_MAIN), 0);
                        damage                = std::floor(damage * mobH2HPenalty * DamageRatio);

                        actionResult.spikesParam =
                            battleutils::TakePhysicalDamage(PTarget, this, attack.GetAttackType(), damage, false, SLOT_MAIN, 1, nullptr, true, false, true);
                        actionResult.spikesMessage = xi::MsgBasic::AttackCounteredDamage;
                        if (auto* PChar = dynamic_cast<CCharEntity*>(PTarget))
                        {
                            charutils::TrySkillUP(PChar, skilltype, GetMLevel());
                        } // In case the Automaton can counter
                        else if (PTarget->objtype == TYPE_PET && PTarget->PMaster && dynamic_cast<const CCharEntity*>(PTarget->PMaster) != nullptr &&
                                 static_cast<CPetEntity*>(PTarget)->getPetType() == xi::PetType::Automaton)
                        {
                            puppetutils::TrySkillUP(static_cast<CAutomatonEntity*>(PTarget), xi::SkillType::AutomatonMelee, GetMLevel());
                        }
                    }
                }

                this->PAI->EventHandler.triggerListener("MELEE_SWING_MISS", this, PTarget, &attack);
            }
            else
            {
                SLOTTYPE weaponSlot = static_cast<SLOTTYPE>(attack.GetWeaponSlot());
                // Set this attack's critical flag.
                attack.SetCritical(xirand::GetRandomNumber(100) < battleutils::GetCritHitRate(this, PTarget, !attack.IsFirstSwing(), weaponSlot));

                this->PAI->EventHandler.triggerListener("MELEE_SWING_HIT", this, PTarget, &attack);

                actionResult.resolution = ActionResolution::Hit;

                // Critical hit.
                if (attack.IsCritical())
                {
                    // TODO: Use withPhysicalDamage
                    actionResult.info |= ActionInfo::CriticalHit;
                    actionResult.messageID = attack.GetAttackType() == PHYSICAL_ATTACK_TYPE::DAKEN ? xi::MsgBasic::RangedAttackCrit : xi::MsgBasic::AttackCrit;

                    if (PTarget->objtype == TYPE_MOB)
                    {
                        // Listener (hook)
                        PTarget->PAI->EventHandler.triggerListener("CRITICAL_TAKE", PTarget, this);

                        // Binding
                        luautils::OnCriticalHit(PTarget, this);
                    }
                }
                // Not critical hit.
                else
                {
                    actionResult.messageID = attack.GetAttackType() == PHYSICAL_ATTACK_TYPE::DAKEN ? xi::MsgBasic::RangedAttackHit : xi::MsgBasic::HitDmg;
                }

                // Guarded. TODO: Stuff guards that shouldn't.
                if (attack.CheckGuarded())
                {
                    actionResult.resolution = ActionResolution::Guard;
                    battleutils::HandleTacticalGuard(PTarget);
                }

                // Apply Feint
                if (CStatusEffect* PFeintEffect = StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Feint))
                {
                    if (PTarget->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::EvasionDown, static_cast<uint16>(xi::StatusEffect::EvasionDown), PFeintEffect->GetPower(), 3s, 30s))
                    {
                        auto PEffect = PTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::EvasionDown);

                        // When Feint's evasion down effect is on, the target can get "debuffed" with TREASURE_HUNTER_PROC +25% * level above first on Feint
                        PEffect->addMod(xi::Mod::TREASURE_HUNTER_PROC, PFeintEffect->GetSubPower());
                    }
                    StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Feint);
                }

                // Process damage.
                attack.ProcessDamage();

                // Try shield block
                if (attack.IsBlocked())
                {
                    actionResult.resolution = ActionResolution::Block;
                }

                const auto damage = battleutils::TakePhysicalDamage(this, PTarget, attack.GetAttackType(), attack.GetDamage(), attack.IsBlocked(), attack.GetWeaponSlot(), 1, attackRound.GetTAEntity(), true, true, attack.IsCountered(), attack.IsCovered(), POriginalTarget);
                if (damage < 0)
                {
                    actionResult.param     = -damage;
                    actionResult.messageID = xi::MsgBasic::SpikesEffectRecover;
                }
                else
                {
                    // This will set the physical hit distortion accordingly
                    actionResult.recordDamage(attack_outcome_t{
                        .atkType    = xi::AttackType::Physical,
                        .damage     = damage,
                        .target     = PTarget,
                        .isCritical = attack.IsCritical(),
                    });
                }
            }

            if (auto* PChar = dynamic_cast<CCharEntity*>(PTarget))
            {
                if (!attack.IsCountered() && !attack.IsParried())
                {
                    charutils::TrySkillUP(PChar, xi::SkillType::Evasion, GetMLevel());
                }
            }
        }
        else
        {
            // misses the target
            actionResult.resolution = ActionResolution::Miss;
            actionResult.messageID  = xi::MsgBasic::AttackMisses;
            attack.SetEvaded(true);

            // Check & Handle Afflatus Misery Accuracy Bonus
            battleutils::HandleAfflatusMiseryAccuracyBonus(this);

            // player should still be able to skill up evasion on an evaded attack
            if (auto* PChar = dynamic_cast<CCharEntity*>(PTarget))
            {
                charutils::TrySkillUP(PChar, xi::SkillType::Evasion, GetMLevel());
            }

            this->PAI->EventHandler.triggerListener("MELEE_SWING_MISS", this, PTarget, &attack);
        }

        // If we didn't hit at all, set param to 0 if we didn't blink any shadows.
        if (actionResult.resolution == ActionResolution::Miss && actionResult.messageID != xi::MsgBasic::ShadowAbsorb)
        {
            actionResult.param = 0;
        }

        // Run enspell/spike routines for hit, guard, or block as long as this isn't a Daken swing
        if (actionResult.resolution != ActionResolution::Miss && actionResult.resolution != ActionResolution::Parry && attack.GetAttackType() != PHYSICAL_ATTACK_TYPE::DAKEN)
        {
            // Handle addtl effects/enspells only if the target is not already dead
            if (PTarget->GetHPP() > 0)
            {
                battleutils::HandleEnspell(this, PTarget, &actionResult, attack.IsFirstSwing(), static_cast<CItemWeapon*>(this->m_Weapons[attack.GetWeaponSlot()]), attack.GetDamage(), attack);
            }
            battleutils::HandleSpikesDamage(this, PTarget, &actionResult, attack.GetDamage());
        }

        // if we parried, run battuta check if applicable
        if (actionResult.resolution == ActionResolution::Parry && PTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Battuta))
        {
            battleutils::HandleParrySpikesDamage(this, PTarget, &actionResult, attack.GetDamage());
        }

        // AddAttackSwing can reallocate the swing list and leave attack dangling.
        const auto currentAttackType = attack.GetAttackType();
        const auto isFirstSwing      = attack.IsFirstSwing();

        // try zanshin only on single swing attack rounds - it is last priority in the multi-hit order
        if (isFirstSwing && attackRound.GetAttackSwingCount() == 1)
        {
            uint16 zanshinChance = this->getMod(xi::Mod::ZANSHIN) + battleutils::GetMeritValue(this, xi::Merit::ZanshinAttackRate);
            zanshinChance        = std::clamp<uint16>(zanshinChance, 0, 100);

            // zanshin may only proc on a missed/guarded/countered swing or as SAM main with hasso up (at 25% of the base zanshin rate)
            const bool missedOrCountered = actionResult.resolution != ActionResolution::Hit || actionResult.spikesEffect == ActionReactKind::Counter;
            const bool normalZanshinProc = missedOrCountered && xirand::GetRandomNumber(100) < zanshinChance;

            const bool isSamWithHasso   = this->getMod(xi::Mod::HASSO_ZANSHIN_BONUS) > 0 && this->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Hasso);
            const bool hassoZanshinProc = isSamWithHasso && xirand::GetRandomNumber(100) < battleutils::GetCappedZanshinRate(this);

            if (normalZanshinProc || hassoZanshinProc)
            {
                attackRound.AddAttackSwing(PHYSICAL_ATTACK_TYPE::ZANSHIN, PHYSICAL_ATTACK_DIRECTION::RIGHTATTACK, 1);
            }
        }

        // Remove shuriken if Daken proc and Sange is up
        if (currentAttackType == PHYSICAL_ATTACK_TYPE::DAKEN)
        {
            if (StatusEffectContainer && StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Sange))
            {
                auto* PChar = dynamic_cast<CCharEntity*>(this);
                if (PChar)
                {
                    const auto* PAmmo = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));
                    if (PAmmo && PAmmo->isShuriken())
                    {
                        // Removing ammo here is safe because you can only create one Daken attack per attack round
                        battleutils::RemoveAmmo(PChar, 1);
                    }
                }
            }
        }

        if (isFirstSwing)
        {
            StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::SneakAttack);
            StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::TrickAttack);
        }

        attackRound.DeleteAttackSwing();

        if (list.results.size() == 8)
        {
            break;
        }
    }

    PAI->EventHandler.triggerListener("ATTACK", this, PTarget, &action);
    PTarget->PAI->EventHandler.triggerListener("ATTACKED", PTarget, this, &action);
    /////////////////////////////////////////////////////////////////////////////////////////////
    // End of attack loop
    /////////////////////////////////////////////////////////////////////////////////////////////

    // Boost lasts the entire attack around
    this->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Boost);
    this->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Detectable);
    this->processActionEffectFlags(action);

    return true;
}

auto CBattleEntity::IsValidTarget(uint16 targid, xi::TargetType validTargetFlags, std::unique_ptr<CBasicPacket>& errMsg) -> CBattleEntity*
{
    TracyZoneScopedN("CBattleEntity::IsValidTarget");

    auto* PTarget = PAI->TargetFind->getValidTarget(targid, validTargetFlags);
    return PTarget;
}

auto CBattleEntity::IsValidTarget(EntityId target, xi::TargetType validTargetFlags, std::unique_ptr<CBasicPacket>& errMsg) -> CBattleEntity*
{
    TracyZoneScopedN("CBattleEntity::IsValidTarget");

    return PAI->TargetFind->getValidTarget(target.resolve<CBattleEntity>(), validTargetFlags);
}

void CBattleEntity::OnEngage(CAttackState& state)
{
    TracyZoneScopedN("CBattleEntity::OnEngage");

    animation = xi::Animation::Attack;
    updatemask |= UPDATE_HP;
    PAI->EventHandler.triggerListener("ENGAGE", this, state.target().resolve());
}

void CBattleEntity::TryHitInterrupt(CBattleEntity* PAttacker)
{
    if (PAI->GetCurrentState())
    {
        PAI->GetCurrentState()->TryInterrupt(PAttacker);
    }
}

void CBattleEntity::OnDespawn(CDespawnState& /*unused*/)
{
    TracyZoneScoped;

    FadeOut();
    // #event despawn
    PAI->EventHandler.triggerListener("DESPAWN", this);
}

void CBattleEntity::SetBattleStartTime(timer::time_point time)
{
    m_battleStartTime = time;
}

auto CBattleEntity::GetBattleTime() -> timer::duration
{
    return timer::now() - m_battleStartTime;
}

void CBattleEntity::setBattleID(uint16 battleID)
{
    m_battleID = battleID;
}

auto CBattleEntity::getBattleID() const -> uint16
{
    return m_battleID;
}

auto CBattleEntity::Tick(timer::time_point /*unused*/) -> Task<void>
{
    co_return;
}

void CBattleEntity::PostTick()
{
    if (health.hp <= 0 && PAI->IsSpawned() && !PAI->IsCurrentState<CDeathState>() && !PAI->IsCurrentState<CDespawnState>())
    {
        Die();
    }
}

auto CBattleEntity::hasEnmityEXPENSIVE() const -> bool
{
    // TODO: This check seems to always fail for pets?
    if (PNotorietyContainer->hasEnmity())
    {
        return true;
    }

    bool isTargeted = false;

    // TODO: this is bad but because of how super tanking is implemented there's not much we can do without a larger refactor
    if (loc.zone)
    {
        loc.zone->ForEachMob([&](CMobEntity* PMob)
                             {
                                 if (!PMob->isAlive())
                                 {
                                     return;
                                 }
                                 // Account for charmed mobs attacking normal mobs, etc
                                 if (PMob->battleTarget().ActIndex == targid && PMob->allegiance != allegiance)
                                 {
                                     isTargeted = true;
                                     return;
                                 }
                             });
    }

    return isTargeted;
}
