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

#include "mob_entity.h"

#include "ai/ai_container.h"
#include "ai/controllers/mob_controller.h"
#include "ai/helpers/pathfind.h"
#include "ai/helpers/targetfind.h"
#include "ai/states/attack_state.h"
#include "battlefield.h"
#include "common/timer.h"
#include "common/utils.h"
#include "common/xirand.h"
#include "conquest_system.h"
#include "data/enums/detects.h"
#include "data/enums/mob_mod.h"
#include "data/enums/msg_basic.h"
#include "data/enums/weather.h"
#include "enmity_container.h"
#include "entities/char_entity.h"
#include "entities/pet_entity.h"
#include "enums/loot_recast.h"
#include "items.h"
#include "lua/lua_base_entity.h"
#include "lua/luautils.h"
#include "mob_spell_container.h"
#include "mobskill.h"
#include "monstrosity.h"
#include "packets/pet_sync.h"
#include "packets/s2c/0x029_battle_message.h"
#include "recast_container.h"
#include "roam_region.h"
#include "roe.h"
#include "spawn_slot.h"
#include "status_effect_container.h"
#include "treasure_pool.h"
#include "utils/battleutils.h"
#include "utils/blueutils.h"
#include "utils/charutils.h"
#include "utils/itemutils.h"
#include "utils/mobutils.h"
#include "utils/petutils.h"
#include "utils/zoneutils.h"

#include <algorithm>

namespace
{

// clang-format off
    std::map<xi::Element, uint16> geodeMap = {
        { xi::Element::Fire,    FLAME_GEODE   },
        { xi::Element::Ice,     SNOW_GEODE    },
        { xi::Element::Wind,    BREEZE_GEODE  },
        { xi::Element::Earth,   SOIL_GEODE    },
        { xi::Element::Thunder, THUNDER_GEODE },
        { xi::Element::Water,   AQUA_GEODE    },
        { xi::Element::Light,   LIGHT_GEODE   },
        { xi::Element::Dark,    SHADOW_GEODE  }
    };

    std::map<xi::Element, uint16> avatariteMap = {
        { xi::Element::Fire,    IFRITITE  },
        { xi::Element::Ice,     SHIVITE   },
        { xi::Element::Wind,    GARUDITE  },
        { xi::Element::Earth,   TITANITE  },
        { xi::Element::Thunder, RAMUITE   },
        { xi::Element::Water,   LEVIATITE },
        { xi::Element::Light,   CARBITE   },
        { xi::Element::Dark,    FENRITE   }
    };
// clang-format on

constexpr timer::duration SPECIAL_DROP_COOLDOWN = 5min; // 5 minutes between special drops

} // namespace

CMobEntity::CMobEntity()
: m_AllowRespawn(false)
, m_CanSpawn(false)
, m_RespawnTime(5min)
, m_DropItemTime(0)
, m_minLevel(1)
, m_maxLevel(1)
, HPmodifier(0)
, MPmodifier(0)
, HPscale(1.0)
, MPscale(1.0)
, m_roamFlags(xi::RoamFlag::None)
, m_specialFlags(SPECIALFLAG_NONE)
, strRank(3)
, dexRank(3)
, vitRank(3)
, agiRank(3)
, intRank(3)
, mndRank(3)
, chrRank(3)
, attRank(3)
, defRank(3)
, accRank(3)
, evaRank(3)
, m_dmgMult(100)
, m_disableScent(false)
, m_maxRoamDistance(50.0f)
, m_Type(xi::MobType::Normal)
, m_Aggro(false)
, m_TrueDetection(false)
, m_Link(0)
, m_isAggroable(false)
, m_Behavior(xi::Behavior::None)
, m_SpawnType(xi::SpawnType::Normal)
, m_battlefieldID(0)
, m_bcnmID(0)
, m_giveExp(false)
, m_neutral(false)
, m_Element(0)
, m_HiPCLvl(0)
, m_HiPartySize(0)
, m_THLvl(0)
, m_GilfinderLevel(0)
, m_ItemStolen(false)
, m_ItemDespoiled(false)
, m_Species(0)
, m_Family(0)
, m_MobSkillList(0)
, m_Pool(0)
, m_SpellListContainer(nullptr)
, m_flags(xi::EntityFlags::None)
, m_name_prefix(0)
, m_CallForHelpBlocked(false)
, PEnmityContainer(new CEnmityContainer(this))
, SpellContainer(new CMobSpellContainer(this))
, m_IsPathingHome(false)
{
    TracyZoneScoped;

    objtype     = ENTITYTYPE::TYPE_MOB;
    allegiance  = xi::Allegiance::Mob;
    m_EcoSystem = xi::Ecosystem::Unclassified;

    m_Weapons[SLOT_MAIN]   = std::make_unique<CItemWeapon>(0).release();
    m_Weapons[SLOT_SUB]    = std::make_unique<CItemWeapon>(0).release();
    m_Weapons[SLOT_RANGED] = std::make_unique<CItemWeapon>(0).release();
    m_Weapons[SLOT_AMMO]   = std::make_unique<CItemWeapon>(0).release();

    PAI = std::make_unique<CAIContainer>(this, std::make_unique<CPathFind>(this), std::make_unique<CMobController>(this), std::make_unique<CTargetFind>(this));
}

CMobEntity::~CMobEntity()
{
    TracyZoneScoped;

    destroy(m_Weapons[SLOT_MAIN]);
    destroy(m_Weapons[SLOT_SUB]);
    destroy(m_Weapons[SLOT_RANGED]);
    destroy(m_Weapons[SLOT_AMMO]);
    destroy(PEnmityContainer);
    destroy(SpellContainer);

    if (spawnSlot)
    {
        spawnSlot->RemoveMob(this);
    }

    if (PParty)
    {
        if (PParty->HasOnlyOneMember())
        {
            destroy(PParty);
        }
        else
        {
            PParty->DelMember(this);
        }
    }
}

auto CMobEntity::getEntityFlags() const -> xi::EntityFlags
{
    return m_flags;
}

void CMobEntity::setEntityFlags(xi::EntityFlags EntityFlags)
{
    m_flags = EntityFlags;
}

/************************************************************************
 *                                                                       *
 *  Monster disappear time (in seconds)                                  *
 *                                                                       *
 ************************************************************************/

auto CMobEntity::GetDespawnTime() -> timer::time_point
{
    return m_DespawnTimer;
}

void CMobEntity::SetDespawnTime(timer::duration _duration)
{
    if (_duration > 0s)
    {
        m_DespawnTimer = timer::now() + _duration;
    }
    else
    {
        m_DespawnTimer = timer::time_point::min();
    }
}

void CMobEntity::SetSpawnSlot(SpawnSlot* sharedSpawn)
{
    this->spawnSlot = sharedSpawn;
}

auto CMobEntity::GetSpawnSlot() -> SpawnSlot*
{
    return this->spawnSlot;
}

auto CMobEntity::spawnWindow() const -> const Maybe<SpawnWindow>&
{
    return spawnWindow_;
}

void CMobEntity::setSpawnWindow(uint8 spawnHour, uint8 despawnHour)
{
    spawnWindow_ = SpawnWindow{ spawnHour, despawnHour };
}

auto CMobEntity::TrySpawn() -> bool
{
    if (m_AllowRespawn && !PAI->IsSpawned())
    {
        if (spawnSlot)
        {
            spawnSlot->TrySpawn();
            return false;
        }

        if (m_CanSpawn)
        {
            Spawn();
            return true;
        }
    }
    return false;
}

auto CMobEntity::GetRandomGil() -> uint32
{
    int16 min = getMobMod(xi::MobMod::GilMin);
    int16 max = getMobMod(xi::MobMod::GilMax);

    if (min && max)
    {
        // Assume we want this exact amount
        if (max <= min)
        {
            return min;
        }

        if (max - min < 2)
        {
            max = min + 2;
            ShowWarning("CMobEntity::GetRandomGil Max value is set too low, defaulting");
        }

        return xirand::GetRandomNumber(min, max);
    }

    float gil = (float)pow(GetMLevel(), 1.05f);

    gil = std::max(gil, 1.0f);

    uint16 highGil = (uint16)(gil / 3 + 4);

    if (max)
    {
        highGil = max;
    }

    highGil = std::max<uint16>(highGil, 2);

    // randomize it
    gil += xirand::GetRandomNumber(highGil);

    if (min && gil < min)
    {
        gil = min;
    }

    if (getMobMod(xi::MobMod::GilBonus) != 0)
    {
        gil *= (getMobMod(xi::MobMod::GilBonus) / 100.0f);
    }

    return (uint32)gil;
}

auto CMobEntity::CanDropGil() const -> bool
{
    // smaller than 0 means drop no gil
    if (getMobMod(xi::MobMod::GilMax) < 0)
    {
        return false;
    }

    if (getMobMod(xi::MobMod::GilMin) > 0 || getMobMod(xi::MobMod::GilMax))
    {
        return true;
    }

    return getMobMod(xi::MobMod::GilBonus) > 0;
}

auto CMobEntity::CanStealGil() const -> bool
{
    // TODO: Some mobs cannot be mugged
    return CanDropGil();
}

void CMobEntity::ResetGilPurse()
{
    uint32 purse = GetRandomGil() / ((xirand::GetRandomNumber(4, 7)));
    if (purse == 0)
    {
        purse = GetRandomGil();
    }
    setMobMod(xi::MobMod::MugGil, purse);
}

auto CMobEntity::CanRoamHome() -> bool
{
    if ((speed == 0 && !((m_roamFlags & xi::RoamFlag::Worm) != xi::RoamFlag::None)) || getMobMod(xi::MobMod::NoMove) > 0)
    {
        return false;
    }

    if (getMobMod(xi::MobMod::NoDespawn) != 0 || settings::get<bool>("map.MOB_NO_DESPAWN"))
    {
        return true;
    }

    // a mob that left its region does not walk back, it despawns and respawns somewhere inside
    if (roamRegion_)
    {
        return false;
    }

    return DistanceFromHome() < roam_home_distance;
}

auto CMobEntity::GetRoamAnchor() const -> position_t
{
    // inside a region it wanders on from where it stands, so it covers the whole thing instead of a disc around one spot
    if (roamRegion_)
    {
        return loc.p;
    }

    return m_SpawnPoint;
}

auto CMobEntity::roamRegion() const -> const RoamRegion*
{
    return roamRegion_;
}

void CMobEntity::setPatrolRoute(std::vector<position_t> route)
{
    patrolRoute_ = std::move(route);
    if (!patrolRoute_.empty())
    {
        // enter the loop at a random waypoint
        std::ranges::rotate(patrolRoute_, patrolRoute_.begin() + xirand::GetRandomNumber<size_t>(0, patrolRoute_.size()));
        m_SpawnPoint = patrolRoute_.front();
    }
}

void CMobEntity::setRoamRegions(std::vector<const RoamRegion*> regions)
{
    roamRegions_ = std::move(regions);

    // a region has no leeway: its edge is the limit, so nothing outside counts as home
    m_maxRoamDistance = 0.0f;
}

auto CMobEntity::DistanceFromHome() const -> float
{
    if (roamRegion_)
    {
        return roamRegion_->distanceOutside(loc.p);
    }

    return distance(loc.p, m_SpawnPoint);
}

auto CMobEntity::CanRoam() -> bool
{
    return !((m_roamFlags & xi::RoamFlag::Scripted) != xi::RoamFlag::None) && PMaster == nullptr && (speed > 0 || ((m_roamFlags & xi::RoamFlag::Worm) != xi::RoamFlag::None)) && getMobMod(xi::MobMod::NoMove) == 0;
}

void CMobEntity::TapDeaggroTime()
{
    CMobController* mobController = dynamic_cast<CMobController*>(PAI->GetController());

    if (mobController)
    {
        mobController->TapDeaggroTime();
    }
}

auto CMobEntity::CanLink(position_t* pos, int16 superLink) -> bool
{
    TracyZoneScoped;

    // handle super linking
    if (superLink && getMobMod(xi::MobMod::Superlink) == superLink)
    {
        return true;
    }

    // can't link right now
    if (m_neutral)
    {
        return false;
    }

    // Don't link I'm an underground worm
    if (((m_roamFlags & xi::RoamFlag::Worm) != xi::RoamFlag::None) && IsNameHidden())
    {
        return false;
    }

    // Don't link I'm an underground antlion
    if (((m_roamFlags & xi::RoamFlag::Ambush) != xi::RoamFlag::None) && IsNameHidden())
    {
        return false;
    }

    // If a mob detects by both sight and hearing it only needs to meet one check.
    const auto detects = static_cast<xi::Detects>(getMobMod(xi::MobMod::Detection));
    if (((detects & xi::Detects::Sight) != xi::Detects::None) && !((detects & xi::Detects::Hearing) != xi::Detects::None) && !facing(loc.p, *pos, 64))
    {
        return false;
    }

    if (distance(loc.p, *pos) > getMobMod(xi::MobMod::LinkRadius))
    {
        return false;
    }

    if (getMobMod(xi::MobMod::NoLink) > 0)
    {
        return false;
    }

    if (!CanSeeTarget(*pos))
    {
        return false;
    }
    return true;
}

auto CMobEntity::ShouldForceLink() -> bool
{
    // There are certain cases where mobs should always be able
    // to link with other mobs, even if their families or sublinks
    // do not align
    if ((loc.zone->GetTypeMask() & xi::ZoneType::Dynamis) != xi::ZoneType::Unknown)
    {
        return true;
    }

    if ((m_Type & xi::MobType::Battlefield) != xi::MobType::Normal)
    {
        return true;
    }

    if (getMobMod(xi::MobMod::Superlink))
    {
        return true;
    }

    return false;
}

auto CMobEntity::CanDeaggro() const -> bool
{
    return !((m_Type & xi::MobType::Notorious) != xi::MobType::Normal || (m_Type & xi::MobType::Battlefield) != xi::MobType::Normal);
}

auto CMobEntity::IsFarFromHome() const -> bool
{
    return DistanceFromHome() > m_maxRoamDistance;
}

auto CMobEntity::shouldUseTPMove(uint16 tpThreshold) -> bool
{
    const auto& MobSkillList = battleutils::GetMobSkillList(getMobMod(xi::MobMod::SkillList));

    if (health.tp < 1000 || MobSkillList.empty() || !static_cast<CMobController*>(PAI->GetController())->IsWeaponSkillEnabled())
    {
        return false;
    }

    if (health.tp == 3000 || (GetHPP() < 25 && health.tp >= 1000))
    {
        return true;
    }

    // mobs use three mob skills in a row under Meikyo Shisui
    if (StatusEffectContainer->HasStatusEffect(xi::StatusEffect::MeikyoShisui) && GetLocalVar("[MeikyoShisui]MobSkillCount") > 0)
    {
        return true;
    }

    return health.tp >= tpThreshold;
}

void CMobEntity::setMobMod(xi::MobMod type, int16 value)
{
    m_mobModStat[type] = value;
}

auto CMobEntity::getMobMod(xi::MobMod type) const -> int16
{
    const auto it = m_mobModStat.find(type);
    return it != m_mobModStat.end() ? it->second : 0;
}

void CMobEntity::addMobMod(xi::MobMod type, int16 value)
{
    m_mobModStat[type] += value;
}

void CMobEntity::defaultMobMod(xi::MobMod type, int16 value)
{
    if (m_mobModStat[type] == 0)
    {
        m_mobModStat[type] = value;
    }
}

void CMobEntity::resetMobMod(xi::MobMod type)
{
    m_mobModStat[type] = m_mobModStatSave[type];
}

void CMobEntity::saveMobModifiers()
{
    m_mobModStatSave = m_mobModStat;
}

void CMobEntity::restoreMobModifiers()
{
    m_mobModStat = m_mobModStatSave;
}

auto CMobEntity::getfTPModifierOverride(uint16 skillId) -> Maybe<std::array<float, 3>>
{
    if (const auto it = m_fTPModifierOverrides.find(skillId); it != m_fTPModifierOverrides.end())
    {
        return it->second;
    }

    return std::nullopt;
}

void CMobEntity::setfTPModifierOverride(uint16 skillId, float ftp1, float ftp2, float ftp3)
{
    m_fTPModifierOverrides[skillId] = { ftp1, ftp2, ftp3 };
}

void CMobEntity::HideHP(bool hide)
{
    if (hide)
    {
        m_flags |= xi::EntityFlags::HideHp;
    }
    else
    {
        m_flags &= ~xi::EntityFlags::HideHp;
    }
    updatemask |= UPDATE_HP;
}

auto CMobEntity::IsHPHidden() const -> bool
{
    return (m_flags & xi::EntityFlags::HideHp) != xi::EntityFlags::None;
}

void CMobEntity::SetCallForHelpFlag(bool call)
{
    if (call)
    {
        m_flags |= xi::EntityFlags::CallForHelp;
        m_OwnerID.clean();
    }
    else
    {
        m_flags &= ~xi::EntityFlags::CallForHelp;
    }
    updatemask |= UPDATE_COMBAT;
}

auto CMobEntity::GetCallForHelpFlag() const -> bool
{
    return (m_flags & xi::EntityFlags::CallForHelp) != xi::EntityFlags::None;
}

void CMobEntity::SetUntargetable(bool untargetable)
{
    if (untargetable)
    {
        m_flags |= xi::EntityFlags::Untargetable;
    }
    else
    {
        m_flags &= ~xi::EntityFlags::Untargetable;
    }
    updatemask |= UPDATE_HP;
}

auto CMobEntity::GetUntargetable() const -> bool
{
    return (m_flags & xi::EntityFlags::Untargetable) != xi::EntityFlags::None;
}

void CMobEntity::PostTick()
{
    TracyZoneScopedN("CMobEntity::PostTick");

    CBattleEntity::PostTick();

    if (loc.zone && updatemask)
    {
        const auto now = timer::now();
        if (now > m_nextUpdateTimer)
        {
            m_nextUpdateTimer = now + 250ms;
            loc.zone->UpdateEntityPacket(this, ENTITY_UPDATE, updatemask);

            // If this mob is charmed, it should sync with its master
            if (auto* PChar = dynamic_cast<CCharEntity*>(PMaster); PChar && PChar->PPet == this)
            {
                PChar->pushPacket<CPetSyncPacket>(PChar);
            }

            updatemask = 0;
        }
    }
}

auto CMobEntity::GetRoamDistance() const -> float
{
    return (float)getMobMod(xi::MobMod::RoamDistance);
}

auto CMobEntity::GetRangedAttackRange() -> float
{
    // Defaulted range is 14 as observed on all retail fomor.
    // In the case this changes for other ranger/ninja types use mobmod
    const int16 rangedAttackRange = getMobMod(xi::MobMod::RangedAttackRange);
    return rangedAttackRange > 0 ? static_cast<float>(rangedAttackRange) : 14.0f;
}

auto CMobEntity::ValidTarget(CBattleEntity* PInitiator, xi::TargetType targetFlags) -> bool
{
    TracyZoneScopedN("CMobEntity::ValidTarget");

    if (StatusEffectContainer->GetConfrontationEffect() != PInitiator->StatusEffectContainer->GetConfrontationEffect())
    {
        return false;
    }

    if (CBattleEntity::ValidTarget(PInitiator, targetFlags))
    {
        return true;
    }

    if ((targetFlags & xi::TargetType::PlayerDead) != xi::TargetType::None && ((m_Behavior & xi::Behavior::Raisable) != xi::Behavior::None) && isDead())
    {
        return true;
    }

    if ((targetFlags & xi::TargetType::Player) != xi::TargetType::None && allegiance == PInitiator->allegiance && !((m_Behavior & xi::Behavior::NoAssist) != xi::Behavior::None) && !isCharmed)
    {
        return true;
    }

    if ((targetFlags & xi::TargetType::Npc) != xi::TargetType::None)
    {
        if (allegiance == PInitiator->allegiance && !((m_Behavior & xi::Behavior::NoAssist) != xi::Behavior::None) && !isCharmed)
        {
            return true;
        }
    }

    return false;
}

void CMobEntity::Spawn()
{
    TracyZoneScopedN("CMobEntity::Spawn");

    // Reset stolen item always for battlefields or only if HP was 0 (mob died)
    if ((this->m_Type & xi::MobType::Battlefield) != xi::MobType::Normal || health.hp == 0)
    {
        m_ItemStolen    = false;
        m_ItemDespoiled = false;
    }

    CBattleEntity::Spawn();

    m_FishingRespawnDuration = timer::duration::zero();

    m_giveExp        = true;
    m_HiPCLvl        = 0;
    m_HiPartySize    = 0;
    m_THLvl          = 0;
    m_GilfinderLevel = 0;
    m_DropItemTime   = 1000ms;
    animationsub     = (uint8)getMobMod(xi::MobMod::SpawnAnimationsub);
    SetCallForHelpFlag(false);

    PEnmityContainer->Clear();

    // The underlying function in GetRandomNumber doesn't accept uint8 as <T> so use uint32
    // https://stackoverflow.com/questions/31460733/why-arent-stduniform-int-distributionuint8-t-and-stduniform-int-distri
    uint8 level = static_cast<uint8>(xirand::GetRandomNumber<uint32>(m_minLevel, m_maxLevel + 1));

    TraitList.clear(); // Clear traits just in case from random levels. Traits are recalculated in mobutils::CalculateMobStat().
                       // Note: Traits are NOT stored on DB load as of writing, so mobs won't gradually get stronger on respawn from restoreModifiers()
    SetMLevel(level);
    SetSLevel(level); // subjob calculated in function as appropriate

    mobutils::CalculateMobStats(this);
    mobutils::GetAvailableSpells(this);

    // region mobs pick one of their regions and a fresh point in it every life, and m_SpawnPoint keeps it for the point-based checks
    if (!roamRegions_.empty() && loc.zone)
    {
        roamRegion_ = xirand::GetRandomElement(roamRegions_);

        if (const auto point = roamRegion_->randomPoint(loc.zone->navMesh()))
        {
            m_SpawnPoint.x = point->x;
            m_SpawnPoint.y = point->y;
            m_SpawnPoint.z = point->z;
        }
        else
        {
            ShowWarningFmt("Mob {} ({}): roam region has no walkable point to spawn on", name, id);
        }
    }

    loc.p = m_SpawnPoint;

    if ((m_roamFlags & xi::RoamFlag::Stealth) != xi::RoamFlag::None)
    {
        HideName(true);
        SetUntargetable(true);
    }

    // add people to my posse
    if (getMobMod(xi::MobMod::Assist))
    {
        for (int32 i = 1; i < getMobMod(xi::MobMod::Assist) + 1; i++)
        {
            CMobEntity* PMob = static_cast<CMobEntity*>(GetEntity(targid + i, TYPE_MOB));

            if (PMob != nullptr)
            {
                PMob->setMobMod(xi::MobMod::Superlink, targid);
            }
        }
    }

    m_DespawnTimer = timer::time_point::min();
    luautils::OnMobSpawn(this);

    // Set the despawn time if the mob has a non-zero idle despawn time modifier.
    // This is used to despawn mobs that are not engaged in combat after a certain time.
    if (getMobMod(xi::MobMod::IdleDespawn) > 0)
    {
        SetDespawnTime(std::chrono::seconds(getMobMod(xi::MobMod::IdleDespawn)));
    }

    // A route replaces roaming: the mob walks its waypoints for as long as it is left alone.
    if (!patrolRoute_.empty())
    {
        std::vector<pathpoint_t> waypoints;
        waypoints.reserve(patrolRoute_.size());
        for (const auto& point : patrolRoute_)
        {
            waypoints.push_back({ point, timer::duration::zero(), false });
        }

        if (PAI->PathFind->PathThrough(std::move(waypoints), PATHFLAG_PATROL) && PAI->CanFollowPath())
        {
            PAI->PathFind->FollowPath(timer::now());
        }

        return;
    }

    // Roam immediately on spawn
    const auto minTurns = static_cast<uint8>(getMobMod(xi::MobMod::RoamTurnsMin));
    const auto maxTurns = static_cast<uint8>(getMobMod(xi::MobMod::RoamTurns));
    const bool isWorm   = (m_roamFlags & xi::RoamFlag::Worm) != xi::RoamFlag::None;
    if (!PAI->PathFind->IsFollowingPath() && CanRoam() && !isWorm && PAI->PathFind->RoamAround(GetRoamAnchor(), GetRoamDistance(), minTurns, maxTurns, m_roamFlags, roamRegion_) && PAI->CanFollowPath())
    {
        PAI->PathFind->FollowPath(timer::now());
    }
}

void CMobEntity::OnWeaponSkillFinished(CWeaponSkillState& state, action_t& action)
{
    TracyZoneScopedN("CMobEntity::OnWeaponSkillFinished");

    CBattleEntity::OnWeaponSkillFinished(state, action);

    TapDeaggroTime();
}

void CMobEntity::OnMobSkillFinished(CMobSkillState& state, action_t& action)
{
    TracyZoneScoped;

    CBattleEntity::OnMobSkillFinished(state, action);

    TapDeaggroTime();
}

void CMobEntity::DistributeRewards()
{
    TracyZoneScoped;

    CCharEntity* PChar = m_OwnerID.resolve<CCharEntity>();

    if (PChar != nullptr && PChar->id == m_OwnerID.UniqueNo)
    {
        StatusEffectContainer->KillAllStatusEffect();
        PChar->m_charHistory.enemiesDefeated++;

        // Add mob kill for Beastmen influence
        if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Signet) &&
            loc.zone->GetRegionID() <= xi::Region::TavnazianArchipelago)
        {
            conquest::AddMobKills(1, loc.zone->GetRegionID());
        }

        // NOTE: this is called for all alliance / party members!
        luautils::OnMobDeath(this, PChar);

        if (!GetCallForHelpFlag())
        {
            blueutils::TryLearningSpells(PChar, this);
            m_UsedSkillIds.clear();

            // RoE Mob kill event for all party members
            // clang-format off
            PChar->ForAlliance([this, PChar](CBattleEntity* PMember)
            {
                if (PMember->getZone() == PChar->getZone())
                {
                    RoeDatagramList datagrams;
                    datagrams.emplace_back("mob", this);
                    datagrams.emplace_back("atkType", static_cast<uint8>(this->BattleHistory.lastHitTaken_atkType));
                    roeutils::event(ROE_MOBKILL, static_cast<CCharEntity*>(PMember), datagrams);
                }
            });
            // clang-format on

            if (m_giveExp && !PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Battlefield))
            {
                charutils::DistributeExperiencePoints(PChar, this);
                charutils::DistributeCapacityPoints(PChar, this);
            }

            // JP wiki: a Monipulator never earns gil, and finds items only under Belligerency. Retail shows only crystals and seals.
            if (PChar->m_PMonstrosity)
            {
                if (PChar->m_PMonstrosity->Belligerency)
                {
                    DropItems(PChar);
                }

                return;
            }

            // check for gil (beastmen drop gil, some NMs drop gil)
            if ((settings::get<float>("map.MOB_GIL_MULTIPLIER") > 0.0f && CanDropGil()) ||
                (settings::get<float>("map.ALL_MOBS_GIL_BONUS") > 0 &&
                 getMobMod(xi::MobMod::GilMax) >= 0)) // Negative value of xi::MobMod::GilMax is used to prevent gil drops in Dynamis/Limbus.
            {
                charutils::DistributeGil(PChar, this); // TODO: REALISATION MUST BE IN TREASUREPOOL
            }

            DropItems(PChar);
        }
    }
    else
    {
        luautils::OnMobDeath(this, nullptr);
    }
}

// Return the list of seals that can drop based on the mob's level.
// Each tier is exclusive, a mob only rolls between the seals of its own tier.
// Rules:
// - Mob  < 50: Beastmen's Seal
// - Mob >= 50: Beastmen's Seal, Kindred's Seal
// - Mob >= 70: Kindred's Seal, Kindred's Crest
// - Mob >= 80: Kindred's Crest, High Kindred's Crest
// - Mob >= 100: Kindred's Crest, High Kindred's Crest, Sacred Kindred's Crest
auto CMobEntity::GetEligibleSeals() const -> std::vector<uint16>
{
    // Using Abyssea being enabled as a marker for """era""" servers to return the old bands.
    if (!luautils::IsContentEnabled("ABYSSEA"))
    {
        if (GetMLevel() >= 50)
        {
            return { BEASTMENS_SEAL, KINDREDS_SEAL };
        }

        return { BEASTMENS_SEAL };
    }

    if (GetMLevel() >= 100)
    {
        return { KINDREDS_CREST, HIGH_KINDREDS_CREST, SACRED_KINDREDS_CREST };
    }

    if (GetMLevel() >= 80)
    {
        return { KINDREDS_CREST, HIGH_KINDREDS_CREST };
    }

    if (GetMLevel() >= 70)
    {
        return { KINDREDS_SEAL, KINDREDS_CREST };
    }

    if (GetMLevel() >= 50)
    {
        return { BEASTMENS_SEAL, KINDREDS_SEAL };
    }

    return { BEASTMENS_SEAL };
}

// Return the list of Geode and Avatarites that can drop based on the mob's level.
// Rules:
// - Mob >= 50: Geodes of matching weather/day can drop. Weather takes priority.
// - Mob >= 80: Avatarites of matching weather/day can also drop. Weather takes priority.
auto CMobEntity::GetEligibleGeodes() const -> std::vector<uint16>
{
    if (!luautils::IsContentEnabled("ABYSSEA"))
    {
        return {};
    }

    xi::Element element = xi::Element::None;

    // Set element by weather
    if (const xi::Weather weather = loc.zone->weather().current(); weather >= xi::Weather::HotSpell && weather <= xi::Weather::Darkness)
    {
        /*
        element = zoneutils::GetWeatherElement(weather);
        Can't use this because of the TODO in zoneutils about broken element order >.<
        So we have this ugly switch until then.
        */
        switch (weather)
        {
            case xi::Weather::HotSpell:
            case xi::Weather::HeatWave:
                element = xi::Element::Fire;
                break;
            case xi::Weather::Rain:
            case xi::Weather::Squall:
                element = xi::Element::Water;
                break;
            case xi::Weather::DustStorm:
            case xi::Weather::SandStorm:
                element = xi::Element::Earth;
                break;
            case xi::Weather::Wind:
            case xi::Weather::Gales:
                element = xi::Element::Wind;
                break;
            case xi::Weather::Snow:
            case xi::Weather::Blizzards:
                element = xi::Element::Ice;
                break;
            case xi::Weather::Thunder:
            case xi::Weather::Thunderstorms:
                element = xi::Element::Thunder;
                break;
            case xi::Weather::Auroras:
            case xi::Weather::StellarGlare:
                element = xi::Element::Light;
                break;
            case xi::Weather::Gloom:
            case xi::Weather::Darkness:
                element = xi::Element::Dark;
                break;
            default:
                break;
        }
    }
    // Set element from day instead
    else
    {
        element = battleutils::GetDayElement();
    }

    if (GetMLevel() >= 80)
    {
        return { geodeMap[element], avatariteMap[element] };
    }

    if (GetMLevel() >= 50)
    {
        return { geodeMap[element] };
    }

    return {};
}

auto CMobEntity::dropList() const -> const DropList_t*
{
    // a mob without loot can still drop what its scripts add
    static const DropList_t kEmpty;

    if (m_DropList)
    {
        return m_DropList;
    }

    return &kEmpty;
}

void CMobEntity::DropItems(CCharEntity* PChar)
{
    TracyZoneScoped;

    // Adds an item to the treasure pool. Treasure pool will automatically kick out items if the pool is full (prioritizing non rare non ex items)
    auto AddItemToPool = [this, PChar](uint16 ItemID)
    {
        PChar->PTreasurePool->addItem(ItemID, this);
        PAI->EventHandler.triggerListener("TREASUREPOOL", CLuaBaseEntity(this), CLuaBaseEntity(PChar), ItemID);
    };

    // Checks if the party is eligible for adding global drops (seals, geodes, avatarites)
    auto CanAddSpecial = [PChar](LootRecastID id)
    {
        const auto PParty = PChar->PParty;

        if (!PParty || !PChar->PTreasurePool)
        {
            return !PChar->PRecastContainer->HasLootRecast(id);
        }

        for (const auto& member : PChar->PTreasurePool->getMembers())
        {
            if (member->PParty == PParty)
            {
                if (member->PRecastContainer->HasLootRecast(id))
                {
                    return false;
                }
            }
        }

        return true;
    };

    // Seals are limited to one every 5 minutes per party.
    // Geodes and avatarites are limited to one every 5 minutes per party.
    // Cooldown is applied to members (in zone) of the party that delivered the killing blow.
    // Note that the following has been verified to be retail accurate:
    // - Other alliance parties are NOT included in that cooldown.
    // - The cooldown does reset when zoning.
    auto AddSpecialRecast = [PChar](LootRecastID id)
    {
        const auto PParty = PChar->PParty;

        if (!PParty || !PChar->PTreasurePool)
        {
            PChar->PRecastContainer->AddLootRecast(id, SPECIAL_DROP_COOLDOWN);
            return;
        }

        for (const auto& member : PChar->PTreasurePool->getMembers())
        {
            if (member->PParty == PParty)
            {
                member->PRecastContainer->AddLootRecast(id, SPECIAL_DROP_COOLDOWN);
            }
        }
    };

    const DropList_t* drops = dropList();

    if (!getMobMod(xi::MobMod::NoDrops) && PChar->m_PMonstrosity == nullptr && (!drops->Items.empty() || !drops->Groups.empty() || PAI->EventHandler.hasListener("ITEM_DROPS")))
    {
        // THLvl determines the drop rate.
        auto thDropRateFunction = lua["xi"]["combat"]["treasureHunter"]["getDropRate"];

        LootContainer loot(drops);

        PAI->EventHandler.triggerListener("ITEM_DROPS", this, &loot);

        // clang-format off
        loot.ForEachGroup([&](const DropGroup_t& group)
        {
            uint16 total = 0;
            for (const DropItem_t& item : group.Items)
            {
                total += item.DropRate;
            }

            uint16 groupDropRate = group.GroupRate * 10;

            if (!group.hasFixedRate)
            {
                groupDropRate = thDropRateFunction(m_THLvl, groupDropRate);
            }

            // Determine if this group should drop an item.
            if (groupDropRate > 0 && (1 + xirand::GetRandomNumber(10000)) <= groupDropRate * settings::get<float>("map.DROP_RATE_MULTIPLIER"))
            {
                // Each item in the group is given its own weight range which is the previous value to the previous value + item.DropRate
                // Such as 2 items with drop rates of 200 and 800 would be 0-199 and 200-999 respectively
                uint16 previousRateValue = 0;
                uint16 itemRoll          = xirand::GetRandomNumber(total);
                for (const DropItem_t& item : group.Items)
                {
                    if (itemRoll < previousRateValue + item.DropRate)
                    {
                        AddItemToPool(item.ItemID);

                        break;
                    }
                    previousRateValue += item.DropRate;
                }
            }
        });

        // Ungrouped drops. This are affected by TH UNLESS they have an specified fixed rate.
        loot.ForEachItem([&](const DropItem_t& item)
        {
            uint16 itemDropRate = item.DropRate * 10;

            if (!item.hasFixedRate)
            {
                itemDropRate = thDropRateFunction(m_THLvl, itemDropRate);
            }

            if (itemDropRate > 0 && (1 + xirand::GetRandomNumber(10000)) <= itemDropRate * settings::get<float>("map.DROP_RATE_MULTIPLIER"))
            {
                AddItemToPool(item.ItemID);
            }
        });
        // clang-format on
    }

    xi::ZoneType zoneType  = zoneutils::GetZone(PChar->getZone())->GetTypeMask();
    bool         validZone = !((this->m_Type & xi::MobType::Battlefield) != xi::MobType::Normal) && !((zoneType & xi::ZoneType::Dynamis) != xi::ZoneType::Unknown) && loc.zone->GetRegionID() != xi::Region::Lumoria;

    // Check if mob can drop seals -- mobmod to disable drops, zone type isnt battlefield/dynamis, mob is stronger than Too Weak, or mobmod for EXP bonus is -100 or lower (-100% exp)
    if (!getMobMod(xi::MobMod::NoDrops) && validZone && charutils::CheckMob(m_HiPCLvl, this) > EMobDifficulty::TooWeak && getMobMod(xi::MobMod::ExpBonus) > -100)
    {
        // Seals, geodes and avatarites do not drop from notorious monsters. Crystals still do.
        const bool isNotorious = (m_Type & xi::MobType::Notorious) != xi::MobType::Normal;

        // Check for seal drops
        // Only one type of seal can drop per mob
        if (!isNotorious && xirand::GetRandomNumber(100) < 20 && CanAddSpecial(LootRecastID::Seal))
        {
            const auto seals = GetEligibleSeals();
            AddItemToPool(seals[xirand::GetRandomNumber(seals.size())]);
            AddSpecialRecast(LootRecastID::Seal);
        }

        // Check for geode/avatarites drops
        // Only one type of geode can drop per mob
        if (!isNotorious && PChar->m_PMonstrosity == nullptr && xirand::GetRandomNumber(100) < 20 && CanAddSpecial(LootRecastID::Geode))
        {
            if (const auto geodes = GetEligibleGeodes(); !geodes.empty())
            {
                AddItemToPool(geodes[xirand::GetRandomNumber(geodes.size())]);
                AddSpecialRecast(LootRecastID::Geode);
            }
        }

        // Begin Adding Crystals
        if (m_Element > 0)
        {
            xi::Region       regionID       = PChar->loc.zone->GetRegionID();
            xi::StatusEffect requiredEffect = xi::StatusEffect::None;

            switch (regionID)
            {
                // Sanction Regions
                case xi::Region::WestAhtUrhgan:
                case xi::Region::MamoolJaSavage:
                case xi::Region::Halvung:
                case xi::Region::Arrapago:
                case xi::Region::Alzadaal:
                    requiredEffect = xi::StatusEffect::Sanction;
                    break;

                // Sigil Regions
                case xi::Region::RonfaureFront:
                case xi::Region::NorvallenFront:
                case xi::Region::GustabergFront:
                case xi::Region::DerflandFront:
                case xi::Region::SarutabarutaFront:
                case xi::Region::AragoneuFront:
                case xi::Region::FauregandiFront:
                case xi::Region::ValdeauniaFront:
                    requiredEffect = xi::StatusEffect::Sigil;
                    break;

                // Ionis Regions
                case xi::Region::AdoulinIslands:
                case xi::Region::EastUlbuka:
                    requiredEffect = xi::StatusEffect::Ionis;
                    break;

                // Signet Regions
                default:
                    // The ferries belong to no region, so beastmen cannot hold them
                    if ((regionID < xi::Region::TavnazianArchipelago && conquest::GetRegionOwner(regionID) != xi::Nation::Beastmen) ||
                        (regionID == xi::Region::Unknown && zoneutils::IsSignetArea(PChar->getZone())))
                    {
                        requiredEffect = xi::StatusEffect::Signet;
                    }
                    break;
            }

            if (requiredEffect == xi::StatusEffect::None)
            {
                return;
            }

            // A Monipulator under Belligerency finds crystals without Signet. Monipulators never party.
            const auto belligerent = PChar->m_PMonstrosity != nullptr && PChar->m_PMonstrosity->Belligerency;

            uint8 playersNearby = 0;
            // clang-format off
            PChar->ForParty([this, &playersNearby, requiredEffect, belligerent](CBattleEntity* PMember)
            {
                if ((PMember->StatusEffectContainer->HasStatusEffect(requiredEffect) || belligerent) &&
                    PMember->getZone() == getZone() &&
                    distance(PMember->loc.p, loc.p) < 100)
                {
                    playersNearby++;
                }
            });
            // clang-format on

            if (playersNearby == 0)
            {
                return;
            }

            // Signet regions: 55% if solo, 45% if in a party
            // Sanction regions: 30%
            // Others leave at 20% - TODO: need more info on WOTG+
            uint8 crystalRate = 20;
            if (requiredEffect == xi::StatusEffect::Signet)
            {
                crystalRate = (playersNearby == 1) ? 55 : 45;
            }
            else if (requiredEffect == xi::StatusEffect::Sanction)
            {
                crystalRate = 30;
            }

            for (uint8 i = 0; i < playersNearby; i++)
            {
                if (xirand::GetRandomNumber(100) < crystalRate)
                {
                    AddItemToPool(4095 + m_Element);
                }
            }
        }
    }
}

auto CMobEntity::CanAttack(CBattleEntity* PTarget, std::unique_ptr<CBasicPacket>& errMsg) -> bool
{
    TracyZoneScopedN("CMobEntity::CanAttack");

    // prevent pets from attacking mobs that the PC master does not own
    if (this->PMaster)
    {
        auto* PChar = dynamic_cast<CCharEntity*>(this->PMaster);
        if (PChar && !PChar->IsMobOwner(PTarget))
        {
            errMsg = std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(this, PTarget, 0, 0, xi::MsgBasic::AlreadyClaimed);
            PAI->Disengage();
            return false;
        }
    }

    // Refuse the attack while the navmesh route is far longer than the straight line, until we have walked the detour.
    if (PAI->PathFind && PAI->PathFind->IsFollowingPath() && !PAI->PathFind->IsPathDirect())
    {
        return false;
    }

    const bool canAttackInRange = [&]() -> bool
    {
        auto skill_list_id{ getMobMod(xi::MobMod::AttackSkillList) };
        if (skill_list_id)
        {
            auto attack_range{ GetMeleeRange(PTarget) };
            auto skillList{ battleutils::GetMobSkillList(skill_list_id) };

            if (!skillList.empty())
            {
                auto* skill{ battleutils::GetMobSkill(skillList.front()) };
                if (skill)
                {
                    attack_range = modelHitboxSize + skill->getDistance() + PTarget->modelHitboxSize;
                }
            }

            bool  autoAttackEnabled  = PAI->GetController()->IsAutoAttackEnabled();
            float distanceFromTarget = distance(loc.p, PTarget->loc.p);
            bool  tooFar             = distanceFromTarget > attack_range;

            return !tooFar && autoAttackEnabled;
        }
        else
        {
            return CBattleEntity::CanAttack(PTarget, errMsg);
        }
    }();

    // Refuse to swing without line of sight, so a mob against thin geometry cannot attack through it.
    if (canAttackInRange && !CanSeeTarget(PTarget))
    {
        return false;
    }

    return canAttackInRange;
}

void CMobEntity::OnEngage(CAttackState& state)
{
    TracyZoneScopedN("CMobEntity::OnEngage");

    CBattleEntity::OnEngage(state);
    luautils::OnMobEngage(this, state.target().resolve());
    unsigned int range = this->getMobMod(xi::MobMod::AlliHate);
    if (range != 0)
    {
        CBaseEntity* PTarget = state.target().resolve();
        CBaseEntity* PPet    = nullptr;
        if (PTarget->objtype == TYPE_PET)
        {
            PPet    = state.target().resolve();
            PTarget = static_cast<CPetEntity*>(PTarget)->PMaster;
        }

        // TODO: Supertanking might be effected by this block when we don't want it to be.
        // Things like Ambuscade "don't have" supertanking, though.
        // This block apparently only effects rare things like NW apollyon, so might be ok for now.
        if (auto* PChar = dynamic_cast<CCharEntity*>(PTarget))
        {
            // clang-format off
            PChar->ForAlliance([this, PTarget, range](CBattleEntity* PMember)
            {
                auto currentDistance = distance(PMember->loc.p, PTarget->loc.p);
                if (currentDistance < range)
                {
                    this->PEnmityContainer->AddBaseEnmity(PMember);
                }
            });
            // clang-format on

            this->PEnmityContainer->UpdateEnmity((PPet ? static_cast<CBattleEntity*>(PPet) : static_cast<CBattleEntity*>(PTarget)), 0, 1); // Set VE so target doesn't change
        }
    }
    TapDeaggroTime();
}

void CMobEntity::FadeOut()
{
    TracyZoneScoped;

    CBaseEntity::FadeOut();
    PEnmityContainer->Clear();
}

void CMobEntity::OnDeathTimer()
{
    TracyZoneScoped;

    if (!((m_Behavior & xi::Behavior::Raisable) != xi::Behavior::None))
    {
        PAI->Despawn();
    }
}

void CMobEntity::StartFishingRespawnCooldown()
{
    if (m_FishingRespawnDuration > timer::duration::zero())
    {
        m_FishingRespawnAt       = timer::now() + m_FishingRespawnDuration;
        m_FishingRespawnDuration = timer::duration::zero();
    }
}

void CMobEntity::OnDespawn(CDespawnState& /*unused*/)
{
    TracyZoneScoped;

    FadeOut();

    // An idle pet leaves with its master. A fighting pet leaves once its fight ends, even if the master is back by then.
    if (auto* PMobPet = dynamic_cast<CMobEntity*>(PPet); PMobPet && PMobPet->PMaster == this && PMobPet->getMobMod(xi::MobMod::NoDespawn) == 0)
    {
        PMobPet->SetDespawnTime(1ms);
    }

    StartFishingRespawnCooldown();
    luautils::OnMobDespawn(this);
    PAI->EventHandler.triggerListener("DESPAWN", this);
}

void CMobEntity::Die()
{
    TracyZoneScopedN("CMobEntity::Die");

    StartFishingRespawnCooldown();

    if (PBattlefield != nullptr)
    {
        PBattlefield->handleDeath(this);
    }

    if (spawnSlot)
    {
        spawnSlot->OnKill(this);
    }

    PEnmityContainer->Clear();
    PAI->ClearStateStack();
    if (PPet != nullptr && PPet->isAlive() && GetMJob() == xi::Job::SMN)
    {
        PPet->Die();
    }
    PAI->Internal_Die(15s);
    CBattleEntity::Die();

    // clang-format off
    PAI->QueueAction(queueAction_t(m_DropItemTime, false, [this](CBaseEntity* PEntity)
    {
        if (static_cast<CMobEntity*>(PEntity)->isDead())
        {
            if (auto* PLastAttacker = lastAttackerId_.resolve())
            {
                loc.zone->PushPacket(this, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(PLastAttacker, this, 0, 0, xi::MsgBasic::DefeatsTarget));
            }
            else
            {
                loc.zone->PushPacket(this, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(this, this, 0, 0, xi::MsgBasic::FallToGround));
            }

            DistributeRewards();
            m_OwnerID.clean();

            m_THLvl          = 0;
            m_GilfinderLevel = 0;
        }
    }));
    // clang-format on

    if (PMaster && PMaster->PPet == this && dynamic_cast<const CCharEntity*>(PMaster) != nullptr)
    {
        petutils::DetachPet(PMaster);
    }
}

void CMobEntity::OnDisengage(CAttackState& state)
{
    TracyZoneScopedN("CMobEntity::OnDisengage");

    PAI->PathFind->Clear();
    PEnmityContainer->Clear();

    if (getMobMod(xi::MobMod::IdleDespawn))
    {
        SetDespawnTime(std::chrono::seconds(getMobMod(xi::MobMod::IdleDespawn)));
    }
    // this will let me decide to walk home or despawn
    m_neutral = true;

    m_OwnerID.clean();

    CBattleEntity::OnDisengage(state);

    luautils::OnMobDisengage(this);
}

void CMobEntity::OnCastFinished(CMagicState& state, action_t& action)
{
    TracyZoneScopedN("CMobEntity::OnCastFinished");

    CBattleEntity::OnCastFinished(state, action);

    CMobController* mobController = dynamic_cast<CMobController*>(PAI->GetController());
    if (mobController)
    {
        mobController->OnCastStopped(state, action);
    }

    TapDeaggroTime();
}

void CMobEntity::OnCastInterrupted(CMagicState& state, action_t& action, xi::MsgBasic msg, bool blockedCast)
{
    TracyZoneScopedN("CMobEntity::OnCastInterrupted");

    CBattleEntity::OnCastInterrupted(state, action, msg, blockedCast);

    CMobController* mobController = dynamic_cast<CMobController*>(PAI->GetController());
    if (mobController)
    {
        mobController->OnCastStopped(state, action);
    }
}

auto CMobEntity::OnAttack(CBattleEntity* PTarget, action_t& action) -> bool
{
    TracyZoneScopedN("CMobEntity::OnAttack");

    TapDeaggroTime();

    if (getMobMod(xi::MobMod::AttackSkillList))
    {
        return static_cast<CMobController*>(PAI->GetController())->MobSkill(getMobMod(xi::MobMod::AttackSkillList));
    }
    else
    {
        return CBattleEntity::OnAttack(PTarget, action);
    }
}

auto CMobEntity::isWideScannable() -> bool
{
    return CBaseEntity::isWideScannable() && !getMobMod(xi::MobMod::NoWidescan);
}
