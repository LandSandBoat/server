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

#include "battleutils.h"

#include "common/logging.h"
#include "common/settings.h"
#include "common/timer.h"
#include "common/utils.h"

#include <common/types/hash_map.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <variant>

#include "packets/char_status.h"
#include "packets/s2c/0x01d_item_same.h"

#include "lua/luautils.h"

#include "action/action.h"
#include "ai/ai_container.h"
#include "ai/controllers/pet_controller.h"
#include "ai/controllers/player_charm_controller.h"
#include "ai/states/magic_state.h"
#include "attack.h"
#include "attackutils.h"
#include "charutils.h"
#include "data/datasets/animation_locks/dataset.h"
#include "data/datasets/mob_skill_lists/dataset.h"
#include "data/datasets/mob_skills/dataset.h"
#include "data/datasets/skills/dataset.h"
#include "data/datasets/weapon_skills/dataset.h"
#include "data/enums/claim_type.h"
#include "data/enums/mob_mod.h"
#include "data/enums/msg_basic.h"
#include "data/enums/weather.h"
#include "enmity_container.h"
#include "entities/battle_entity.h"
#include "entities/mob_entity.h"
#include "entities/pet_entity.h"
#include "entities/trust_entity.h"
#include "enums/msg_std.h"
#include "item_container.h"
#include "items.h"
#include "items/item_weapon.h"
#include "items/transactions/item_claim.h"
#include "job_points.h"
#include "mobskill.h"
#include "modifier.h"
#include "monstrosity.h"
#include "notoriety_container.h"
#include "packets/pet_sync.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x058_assist.h"
#include "packets/s2c/0x05b_wpos.h"
#include "packets/s2c/0x0ac_command_data.h"
#include "packets/s2c/0x119_abil_recast.h"
#include "party.h"
#include "petskill.h"
#include "recast_container.h"
#include "spell.h"
#include "status_effect_container.h"
#include "trait.h"
#include "utils/dataset_loader.h"
#include "utils/petutils.h"
#include "weapon_skill.h"
#include "ximesh/ximesh.h"
#include "zoneutils.h"

/************************************************************************
 *                                                                       *
 *  Lists used in battleutils                                            *
 *                                                                       *
 ************************************************************************/

static_assert(xi::data::kSkillTypes == MAX_SKILLTYPE);

namespace
{

std::array<CWeaponSkill*, MAX_WEAPONSKILL_ID> g_PWeaponSkillList; // Holds all Weapon skills
std::array<CMobSkill*, MAX_MOBSKILL_ID>       g_PMobSkillList;    // List of mob skills
HashMap<uint32, CPetSkill*>                   g_PPetSkillList;    // List of pet skills

std::array<std::list<CWeaponSkill*>, MAX_SKILLTYPE> g_PWeaponSkillsList;
HashMap<uint16, xi::data::MobSkillListData>         g_MobSkillLists;        // Mob skill lists from data/mob_skill_lists.yaml, then templates with their own skills
uint16                                              g_NextMobSkillListId{}; // ID for the next template list, above every list in the file
xi::data::AnimationLocks                            g_AnimationLocks;       // Caster lock per animation, for mob skills resolved when they finish

auto findMobSkillList(const uint16 listId) -> const xi::data::MobSkillListData&
{
    static const xi::data::MobSkillListData empty{};

    const auto it = g_MobSkillLists.find(listId);
    if (it == g_MobSkillLists.end())
    {
        return empty;
    }

    return it->second;
}

} // namespace

namespace battleutils
{

const float worldAngleMinDistance = 0.5f;
const uint8 worldAngleMaxDeviance = 8;

namespace
{

auto skills() -> const xi::data::Skills&
{
    static const auto data = xi::data::loadDataset<xi::data::datasets::skills::Dataset>();
    return data;
}

} // namespace

void LoadSkillTable()
{
    skills();
}

/************************************************************************
 *                                                                       *
 *  Load Skills List                                                     *
 *                                                                       *
 ************************************************************************/

void LoadWeaponSkillsList()
{
    const auto animationLocks = xi::data::loadDataset<xi::data::datasets::animation_locks::Dataset>();
    auto       weaponSkills   = xi::data::loadDataset<xi::data::datasets::weapon_skills::Dataset>();

    // weapon skills of one type are listed by skill level
    std::ranges::stable_sort(weaponSkills, {}, [](const auto& entry)
                             {
                                 return std::pair{ entry.Skill, entry.Level };
                             });

    for (const auto& entry : weaponSkills)
    {
        auto* PWeaponSkill = new CWeaponSkill(std::to_underlying(entry.Id));

        PWeaponSkill->setName(entry.Name);

        std::array<uint8, MAX_JOBTYPE> jobs{};
        for (const auto job : entry.Jobs)
        {
            jobs[std::to_underlying(job)] = 1;
        }

        PWeaponSkill->setJob(jobs);

        PWeaponSkill->setType(std::to_underlying(entry.Skill));
        PWeaponSkill->setSkillLevel(entry.Level);
        PWeaponSkill->setElement(std::to_underlying(entry.Element));
        PWeaponSkill->setAnimationId(entry.Animation);
        PWeaponSkill->setAnimationTime(animationLocks.find(xi::ActionCategory::SkillFinish, entry.Animation).value_or(std::chrono::milliseconds(2000)));
        PWeaponSkill->setRange(entry.Range);

        // TargetFind only knows target-centred spheres for weapon skills, so a cone reaches as far as one
        if (const auto& aoe = entry.Aoe)
        {
            PWeaponSkill->setAoe(2);
            if (const auto* sphere = std::get_if<xi::data::AoeSphereData>(&aoe->Shape))
            {
                PWeaponSkill->setRadius(sphere->Radius);
            }
            else
            {
                PWeaponSkill->setRadius(std::get<xi::data::AoeConeData>(aoe->Shape).Distance);
            }
        }
        else
        {
            PWeaponSkill->setAoe(1);
        }

        std::array<uint8, 3> skillchains{};
        for (std::size_t index = 0; index < entry.Skillchain.size(); ++index)
        {
            skillchains[index] = std::to_underlying(entry.Skillchain[index]);
        }

        PWeaponSkill->setPrimarySkillchain(skillchains[0]);
        PWeaponSkill->setSecondarySkillchain(skillchains[1]);
        PWeaponSkill->setTertiarySkillchain(skillchains[2]);
        PWeaponSkill->setMainOnly(entry.MainJobOnly);
        PWeaponSkill->setUnlockId(std::to_underlying(entry.Unlock));

        g_PWeaponSkillList[PWeaponSkill->getID()] = PWeaponSkill;
        g_PWeaponSkillsList[PWeaponSkill->getType()].emplace_back(PWeaponSkill);

        auto filename = fmt::format("./scripts/actions/weaponskills/{}.lua", PWeaponSkill->getName());
        luautils::LoadLuaObjectFromFile(filename);
    }
}

void LoadMobSkillsList()
{
    g_AnimationLocks     = xi::data::loadDataset<xi::data::datasets::animation_locks::Dataset>();
    const auto mobSkills = xi::data::loadDataset<xi::data::datasets::mob_skills::Dataset>();

    for (const auto& entry : mobSkills.Skills)
    {
        const auto mobSkillId = std::to_underlying(entry.Id);
        if (mobSkillId >= MAX_MOBSKILL_ID)
        {
            ShowErrorFmt("mob_skill_id {} is out of range, MAX_MOBSKILL_ID is {}. Skipping.", mobSkillId, MAX_MOBSKILL_ID);
            continue;
        }

        auto* PMobSkill = new CMobSkill(entry.Id);

        PMobSkill->setAnimationID(entry.Animation);
        PMobSkill->setName(entry.Name);
        PMobSkill->setDistance(entry.Range);
        if (const auto& aoe = entry.Aoe)
        {
            if (const auto* sphere = std::get_if<xi::data::AoeSphereData>(&aoe->Shape))
            {
                auto origin = AOE_RADIUS::TARGET;
                if (sphere->Origin == xi::SphereOrigin::Caster)
                {
                    origin = AOE_RADIUS::ATTACKER;
                }

                PMobSkill->setAoe(static_cast<uint8>(origin));
                PMobSkill->setAoeRadius(sphere->Radius);
            }
            else
            {
                const auto& cone = std::get<xi::data::AoeConeData>(aoe->Shape);
                if (cone.Origin == xi::ConeOrigin::Front)
                {
                    PMobSkill->setAoe(CONE);
                }
                else
                {
                    PMobSkill->setAoe(REAR_CONE);
                }

                PMobSkill->setAoeRadius(cone.Distance);
            }
        }

        PMobSkill->setActivationTime(entry.ReadyTime);
        if ((entry.Target & xi::TargetType::Self) != xi::TargetType::None && (entry.Target & xi::TargetType::Enemy) != xi::TargetType::None)
        {
            ShowWarningFmt("Mob skill {} ({}) has both TARGET_SELF and TARGET_ENEMY set", PMobSkill->getName(), mobSkillId);
        }
        PMobSkill->setValidTargets(entry.Target);
        PMobSkill->setFlag(entry.Flags);
        PMobSkill->setParam(entry.Param);
        PMobSkill->setKnockback(entry.Knockback);

        std::array<uint8, 3> skillchains{};
        for (std::size_t index = 0; index < entry.Skillchain.size(); ++index)
        {
            skillchains[index] = std::to_underlying(entry.Skillchain[index]);
        }

        PMobSkill->setPrimarySkillchain(skillchains[0]);
        PMobSkill->setSecondarySkillchain(skillchains[1]);
        PMobSkill->setTertiarySkillchain(skillchains[2]);
        PMobSkill->setMsg(xi::MsgBasic::Damage); // standard damage message. Scripters will change this.
        g_PMobSkillList[mobSkillId] = PMobSkill;

        auto filename = fmt::format("./scripts/actions/mobskills/{}.lua", PMobSkill->getName());
        luautils::LoadLuaObjectFromFile(filename);
    }

    for (auto& list : xi::data::loadDataset<xi::data::datasets::mob_skill_lists::Dataset>().Lists)
    {
        const auto listId = std::to_underlying(list.Id);
        g_MobSkillLists.emplace(listId, std::move(list));
        g_NextMobSkillListId = std::max<uint16>(g_NextMobSkillListId, listId + 1);
    }
}

void LoadPetSkillsList()
{
    // Load all pet skills
    const auto rset = db::preparedStmt("SELECT pet_skill_id, pet_anim_id, pet_skill_name, "
                                       "pet_skill_aoe, pet_skill_radius, pet_skill_distance, pet_anim_time, pet_prepare_time, "
                                       "pet_valid_targets, pet_message, pet_skill_flag, pet_skill_param, pet_skill_finish_category, knockback, primary_sc, secondary_sc, tertiary_sc, mob_skill_id "
                                       "FROM pet_skills");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        auto* PPetSkill = new CPetSkill(rset->get<uint16>("pet_skill_id"));

        PPetSkill->setAnimationID(rset->get<uint16>("pet_anim_id"));
        PPetSkill->setName(rset->get<std::string>("pet_skill_name"));
        PPetSkill->setAoe(rset->get<uint8>("pet_skill_aoe"));
        PPetSkill->setRadius(rset->get<uint8>("pet_skill_radius"));
        PPetSkill->setDistance(rset->get<float>("pet_skill_distance"));
        PPetSkill->setAnimationTime(std::chrono::milliseconds(rset->get<uint32>("pet_anim_time")));
        PPetSkill->setActivationTime(std::chrono::milliseconds(rset->get<uint32>("pet_prepare_time")));
        PPetSkill->setValidTargets(rset->get<xi::TargetType>("pet_valid_targets"));
        PPetSkill->setMsg(rset->get<xi::MsgBasic>("pet_message"));
        PPetSkill->setFlag(rset->get<uint8>("pet_skill_flag"));
        PPetSkill->setParam(rset->get<int16>("pet_skill_param"));
        PPetSkill->setSkillFinishCategory(rset->get<uint8>("pet_skill_finish_category"));
        PPetSkill->setKnockback(rset->get<uint8>("knockback"));
        PPetSkill->setPrimarySkillchain(rset->get<uint8>("primary_sc"));
        PPetSkill->setSecondarySkillchain(rset->get<uint8>("secondary_sc"));
        PPetSkill->setTertiarySkillchain(rset->get<uint8>("tertiary_sc"));
        PPetSkill->setMobSkillID(rset->get<uint16>("mob_skill_id"));
        g_PPetSkillList[PPetSkill->getID()] = PPetSkill;

        auto filename = fmt::format("./scripts/actions/abilities/pets/{}.lua", PPetSkill->getName());
        luautils::LoadLuaObjectFromFile(filename);
    }
}

/************************************************************************
 *                                                                       *
 *  Clear Up (Free) Skills List                                          *
 *                                                                       *
 ************************************************************************/

void FreeWeaponSkillsList()
{
    for (int32 SkillId = 0; SkillId < MAX_WEAPONSKILL_ID; ++SkillId)
    {
        destroy(g_PWeaponSkillList[SkillId]);
    }
}

void FreeMobSkillList()
{
    for (auto& mobskill : g_PMobSkillList)
    {
        destroy(mobskill);
    }
}

void FreePetSkillList()
{
    for (auto& petskill : g_PPetSkillList)
    {
        destroy(petskill.second);
    }
    g_PPetSkillList.clear();
}

/************************************************************************
 *                                                                       *
 *  Get Skill Rank By SkillId and JobId                                  *
 *                                                                       *
 ************************************************************************/

auto GetSkillRank(xi::SkillType SkillID, xi::Job JobID) -> uint8
{
    return skills().Ranks[static_cast<uint8>(SkillID)][static_cast<uint8>(JobID)];
}

/************************************************************************
 *                                                                       *
 *  Return Max Skill by SkillType, JobType, and Level                    *
 *                                                                       *
 ************************************************************************/

auto GetMaxSkill(xi::SkillType SkillID, xi::Job JobID, uint8 level) -> uint16
{
    // TODO: Research on mobs level 99+ is still on-going. This line can be removed once the correct formula/skilltype have been established.
    return skills().Caps[std::min<uint8>(level, 99)][GetSkillRank(SkillID, JobID)];
}

auto GetMaxSkill(uint8 rank, uint8 level) -> uint16
{
    const auto& caps = skills().Caps;
    if (level >= caps.size() || rank >= xi::data::kSkillRanks)
    {
        ShowDebugFmt("battleutils::GetMaxSkill() received rank {} at level {}, clamping", rank, level);
    }

    return caps[std::min<std::size_t>(level, caps.size() - 1)][std::min<std::size_t>(rank, xi::data::kSkillRanks - 1)];
}

auto isValidSelfTargetWeaponskill(int wsid) -> bool
{
    switch (wsid)
    {
        case 163: // starlight
        case 164: // moonlight
        case 173: // dagan
        case 190: // myrkr
            return true;
    }
    return false;
}

auto CanUseWeaponskill(CCharEntity* PChar, CWeaponSkill* PSkill) -> bool
{
    return ((PSkill->getSkillLevel() > 0 && PChar->GetSkill(static_cast<xi::SkillType>(PSkill->getType())) >= PSkill->getSkillLevel() &&
             (PSkill->getUnlockId() == 0 || charutils::hasLearnedWeaponskill(PChar, PSkill->getUnlockId()))) ||
            (PSkill->getSkillLevel() == 0 && (PSkill->getUnlockId() == 0 ||
                                              (charutils::hasLearnedWeaponskill(PChar, PSkill->getUnlockId()) && PChar->GetMLevel() >= 75)))) &&
           (PSkill->getJob(PChar->GetMJob()) > 0 || (PSkill->getJob(PChar->GetSJob()) > 0 && !PSkill->mainOnly()));
}

/************************************************************************
 *                                                                       *
 *  Get Enmity Modifier                                                  *
 *                                                                       *
 ************************************************************************/

auto GetEnmityModDamage(int16 level) -> int32
{
    return level * 31 / 50 + 6;
}

auto GetEnmityModCure(int16 level) -> int32
{
    if (level <= 10)
    {
        return level + 10;
    }
    else if (level <= 50)
    {
        return 20 + (level - 10) / 2;
    }

    return (int16)(40 + (level - 50) * 0.6);
}

/************************************************************************
 *                                                                       *
 *  Get Weapon Skill by ID                                               *
 *                                                                       *
 ************************************************************************/

auto GetWeaponSkill(uint16 WSkillID) -> CWeaponSkill*
{
    if (WSkillID >= MAX_WEAPONSKILL_ID)
    {
        ShowError("WSkillID (%d) exceeds MAX_WEAPONSKILL_ID.", WSkillID);
        return nullptr;
    }

    // False positive: this is CWeaponSkill*, so it's OK
    // cppcheck-suppress CastIntegerToAddressAtReturn
    return g_PWeaponSkillList[WSkillID];
}

/************************************************************************
 *                                                                       *
 * Get List of Weapon Skills from skill type                             *
 *                                                                       *
 ************************************************************************/

auto GetWeaponSkills(uint8 skill) -> const std::list<CWeaponSkill*>&
{
    if (skill >= MAX_SKILLTYPE)
    {
        ShowWarning("Skill (%d) exceeds MAX_SKILLTYPE", skill);
        return g_PWeaponSkillsList[static_cast<uint8>(xi::SkillType::None)];
    }

    return g_PWeaponSkillsList[skill];
}

/************************************************************************
 *                                                                       *
 *  Get Mob Skill by Id                                                  *
 *                                                                       *
 ************************************************************************/

auto GetMobSkill(const xi::MobSkill skillId) -> CMobSkill*
{
    if (const auto index = std::to_underlying(skillId); index < g_PMobSkillList.size())
    {
        // False positive: this is CMobSkill*, so it's OK
        // cppcheck-suppress CastIntegerToAddressAtReturn
        return g_PMobSkillList[index];
    }
    else
    {
        return nullptr;
    }
}

/************************************************************************
 *                                                                       *
 *  Get Pet Skill by Id                                                  *
 *                                                                       *
 ************************************************************************/

auto GetPetSkill(uint16 SkillID) -> CPetSkill*
{
    if (g_PPetSkillList.contains(SkillID))
    {
        return g_PPetSkillList[SkillID];
    }
    else
    {
        return nullptr;
    }
}

/************************************************************************
 *                                                                       *
 *  Get Mob Skills by List Id                                            *
 *                                                                       *
 ************************************************************************/

auto GetMobSkillList(const uint16 listId) -> const std::vector<xi::MobSkill>&
{
    return findMobSkillList(listId).Skills;
}

// Temporary: shim for jug pet Ready abilities. Move to pet data when pets are migrated to YAML.
auto GetMobSkillListAbilities(const uint16 listId) -> const std::vector<uint16>&
{
    return findMobSkillList(listId).Abilities;
}

// Gives a template's own skills a list ID, so the SKILL_LIST mob mod can point at them.
// Only the main thread may call this: the main thread also reads the lists.
auto AddMobSkillList(std::vector<xi::MobSkill> skills) -> uint16
{
    if (g_NextMobSkillListId == std::numeric_limits<uint16>::max())
    {
        ShowCritical("AddMobSkillList: no mob skill list IDs are left");
        std::exit(-1);
    }

    const auto listId = g_NextMobSkillListId++;
    g_MobSkillLists.emplace(listId, xi::data::MobSkillListData{
                                        .Id     = static_cast<xi::MobSkillList>(listId),
                                        .Skills = std::move(skills),
                                    });
    return listId;
}

auto GetAnimationLock(const xi::ActionCategory category, const uint16 animation) -> Maybe<timer::duration>
{
    return g_AnimationLocks.find(category, animation);
}

namespace
{

// TODO: Apply fire in generous quantities. Replace with existing lua functions.
auto CalculateEnspellDamage(CBattleEntity* PAttacker, CBattleEntity* PDefender, uint8 Tier, xi::Element element, CItemWeapon* pWeaponHit) -> int32
{
    int32 damage = 0;

    auto* PChar    = dynamic_cast<CCharEntity*>(PAttacker);
    int32 totalMod = PAttacker->getMod(xi::Mod::ENSPELL_DMG_BONUS);
    int32 exclude  = 0;
    if (PChar)
    {
        constexpr SLOTTYPE slots[] = { SLOT_MAIN, SLOT_SUB };
        for (SLOTTYPE slot : slots)
        {
            if (auto* eq = PChar->getEquip(slot); eq && eq != pWeaponHit)
            {
                exclude += eq->getModifier(xi::Mod::ENSPELL_DMG_BONUS);
            }
        }
    }
    int32 bonus = totalMod - exclude;

    // Tier 1 enspells have their damaged pre-calculated AT CAST TIME and is stored in Mod::ENSPELL_DMG
    if (Tier == 1)
    {
        damage      = PAttacker->getMod(xi::Mod::ENSPELL_DMG) + bonus;
        auto* PChar = dynamic_cast<CCharEntity*>(PAttacker);
        if (PChar)
        {
            damage += PChar->PMeritPoints->GetMeritValue(xi::Merit::EnspellDamage, PChar);
        }
    }
    else if (Tier == 2)
    {
        // Tier 2 enspells calculate the damage on each hit and increment the potency in Mod::ENSPELL_DMG per hit
        uint16 skill = PAttacker->GetSkill(xi::SkillType::EnhancingMagic);
        uint16 cap   = 3 + 6 * skill / 100;
        if (skill > 200)
        {
            cap = 5 + 5 * skill / 100;
        }
        cap *= 2;

        if (PAttacker->getMod(xi::Mod::ENSPELL_DMG) > cap)
        {
            PAttacker->setModifier(xi::Mod::ENSPELL_DMG, cap);
            damage = cap;
        }
        else if (PAttacker->getMod(xi::Mod::ENSPELL_DMG) == cap)
        {
            damage = cap;
        }
        else if (PAttacker->getMod(xi::Mod::ENSPELL_DMG) < cap)
        {
            PAttacker->addModifier(xi::Mod::ENSPELL_DMG, 1);
            damage = PAttacker->getMod(xi::Mod::ENSPELL_DMG) - 1;
        }
        damage += bonus;

        auto* PChar = dynamic_cast<CCharEntity*>(PAttacker);
        if (PChar)
        {
            damage += PChar->PMeritPoints->GetMeritValue(xi::Merit::EnspellDamage, PChar) * 2;
        }
    }
    else if (Tier == 3) // enlight or endark
    {
        damage = PAttacker->getMod(xi::Mod::ENSPELL_DMG);

        if (damage > 1)
        {
            PAttacker->delModifier(xi::Mod::ENSPELL_DMG, 1);
        }
        else
        {
            if (element == xi::Element::Dark)
            {
                PAttacker->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Endark);
            }
            else
            {
                PAttacker->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Enlight);
            }
        }

        damage += bonus;
    }
    else if (Tier == 4) // Rune Enhancement
    {
        // see https://www.ffxiah.com/forum/topic/56613/rune-enhancement-damage-formula-testing/ for data and comments
        double       runeDPS = 0.0;
        CItemWeapon* PWeapon = nullptr;

        // Prefer player equip if attacker is a player
        if (auto* PChar = dynamic_cast<CCharEntity*>(PAttacker))
        {
            if (auto* equip = PChar->getEquip(SLOT_MAIN))
            {
                PWeapon = dynamic_cast<CItemWeapon*>(equip);
            }
        }

        // If no player equip, try the entity's internal weapon slot (used by mobs/trusts)
        if (PWeapon == nullptr)
        {
            PWeapon = dynamic_cast<CItemWeapon*>(PAttacker->m_Weapons[SLOT_MAIN]);
        }

        if (PWeapon == nullptr) // h2h or no weapon; base DPS is small
        {
            runeDPS = 3.0 / 240.0;
        }
        else
        {
            runeDPS = PWeapon->getDPS();
        }

        if (PAttacker->IsDualWielding())
        {
            runeDPS /= 2; // DPS is divided evenly between hands derived from mainhand only
        }

        runeDPS = std::fmin(21, runeDPS); // max DPS currently known is 21.

        double min = 0.0;
        double max = 0.0;

        xi::StatusEffect highestRuneEffect = PAttacker->StatusEffectContainer->GetHighestRuneEffect();
        int              runeBonus         = PAttacker->StatusEffectContainer->GetEffectsCount(highestRuneEffect);

        if (runeBonus == 1)
        {
            min = std::floor(runeDPS * 0.97);
            max = std::floor(runeDPS * 1.30);
        }
        else if (runeBonus == 2)
        {
            min = std::floor(runeDPS * 1.40);
            max = std::floor(runeDPS * 1.70);
        }
        else if (runeBonus == 3)
        {
            min = std::floor(runeDPS * 1.90);
            max = std::floor(runeDPS * 2.20);
        }

        if (max == 0.0)
        {
            damage = 0.0;
        }
        else
        {
            // see https://bugs.llvm.org/show_bug.cgi?id=18767#c1 ; essentially, [min, max] range on this RNG call excludes the max
            // so we must add +1 to our max to achieve the range we want
            // TODO: verify gaussian vs linear distribution for RNG from retail
            damage = (int32)xirand::GetRandomNumber<double>(min, max + 1);
        }
    }

    // --------------------------
    // Enspell % multiplier bucket
    // --------------------------

    // Total % mod on the attacker (armor + both weapons)
    int32 totalPctMod = PAttacker->getMod(xi::Mod::ENSPELL_DMG_PCT);

    // Exclude the other weapon's % contribution, same pattern as flat +n above
    int32 excludePct = 0;
    int32 weaponPct  = 0;

    if (PChar)
    {
        // pWeaponHit is the weapon that procced this add-effect (hand-specific)
        if (pWeaponHit)
        {
            weaponPct = pWeaponHit->getModifier(xi::Mod::ENSPELL_DMG_PCT);
        }

        constexpr SLOTTYPE slots[] = { SLOT_MAIN, SLOT_SUB };
        for (SLOTTYPE slot : slots)
        {
            if (auto* eq = PChar->getEquip(slot); eq && eq != pWeaponHit)
            {
                excludePct += eq->getModifier(xi::Mod::ENSPELL_DMG_PCT);
            }
        }
    }

    // pctApplicable includes: non-weapon % + this-hand weapon %
    int32 pctApplicable = totalPctMod - excludePct;

    // Split into non-weapon vs weapon
    int32 nonWeaponPct = pctApplicable - weaponPct;
    nonWeaponPct       = std::max(nonWeaponPct, 0); // safety clamp, shouldn't happen unless data is weird

    float mult = 1.0f;

    // 1) all NON-weapon enspell dmg % (armor/etc)
    mult += (float)nonWeaponPct / 100.0f;

    // 2) Composure bonus: only RDM main, only Tier I/II elemental (Fire..Water)
    if (PChar &&
        PChar->GetMJob() == xi::Job::RDM &&
        PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Composure) &&
        (Tier == 1 || Tier == 2) &&
        (element >= xi::Element::Fire && element <= xi::Element::Water))
    {
        mult += 2.0f; // +200% => triple
    }

    // 3) This hand's weapon-only enspell dmg % (Crocea Mors Path C etc)
    mult += (float)weaponPct / 100.0f;

    // 4) Apply multiplier exactly once
    damage = (int32)std::floor(damage * mult);

    // matching day 10% bonus, matching weather 10% or 25% for double weather
    float  dBonus  = 1.0;
    float  resist  = 1.0;
    uint32 WeekDay = static_cast<uint8>(vanadiel_time::get_weekday());
    auto   weather = GetWeather(PAttacker, false);

    DAYTYPE     strongDay[8]           = { FIRESDAY, ICEDAY, WINDSDAY, EARTHSDAY, LIGHTNINGDAY, WATERSDAY, LIGHTSDAY, DARKSDAY };
    DAYTYPE     weakDay[8]             = { WATERSDAY, FIRESDAY, ICEDAY, WINDSDAY, EARTHSDAY, LIGHTNINGDAY, DARKSDAY, LIGHTSDAY };
    xi::Weather strongWeatherSingle[8] = { xi::Weather::HotSpell, xi::Weather::Snow, xi::Weather::Wind, xi::Weather::DustStorm, xi::Weather::Thunder, xi::Weather::Rain, xi::Weather::Auroras, xi::Weather::Gloom };
    xi::Weather strongWeatherDouble[8] = { xi::Weather::HeatWave, xi::Weather::Blizzards, xi::Weather::Gales, xi::Weather::SandStorm, xi::Weather::Thunderstorms, xi::Weather::Squall, xi::Weather::StellarGlare, xi::Weather::Darkness };
    xi::Weather weakWeatherSingle[8]   = { xi::Weather::Rain, xi::Weather::HotSpell, xi::Weather::Snow, xi::Weather::Wind, xi::Weather::DustStorm, xi::Weather::Thunder, xi::Weather::Gloom, xi::Weather::Auroras };
    xi::Weather weakWeatherDouble[8]   = { xi::Weather::Squall, xi::Weather::HeatWave, xi::Weather::Blizzards, xi::Weather::Gales, xi::Weather::SandStorm, xi::Weather::Thunderstorms, xi::Weather::Darkness, xi::Weather::StellarGlare };
    uint32      obi[8]                 = { 15435, 15436, 15437, 15438, 15439, 15440, 15441, 15442 };
    xi::Mod     resistarray[8]         = { xi::Mod::FIRE_MEVA, xi::Mod::ICE_MEVA, xi::Mod::WIND_MEVA, xi::Mod::EARTH_MEVA, xi::Mod::THUNDER_MEVA, xi::Mod::WATER_MEVA, xi::Mod::LIGHT_MEVA, xi::Mod::DARK_MEVA };
    bool        obiBonus               = false;

    double half      = (double)(PDefender->getMod(resistarray[std::to_underlying(element) - 1])) / 100;
    double quart     = pow(half, 2);
    double eighth    = pow(half, 3);
    double sixteenth = pow(half, 4);
    double resvar    = xirand::GetRandomNumber(1.);

    // Determine resist based on which thresholds have been crossed.
    if (resvar <= sixteenth)
    {
        resist = 0.0625f;
    }
    else if (resvar <= eighth)
    {
        resist = 0.125f;
    }
    else if (resvar <= quart)
    {
        resist = 0.25f;
    }
    else if (resvar <= half)
    {
        resist = 0.5f;
    }

    if (auto* PChar = dynamic_cast<CCharEntity*>(PAttacker))
    {
        CItemEquipment* waist = PChar->getEquip(SLOT_WAIST);
        if (waist && waist->getID() == obi[std::to_underlying(element) - 1])
        {
            obiBonus = true;
        }
    }
    else
    {
        // mobs random multiplier
        dBonus += xirand::GetRandomNumber(100) / 1000.0f;
    }
    if (WeekDay == strongDay[std::to_underlying(element) - 1] && (obiBonus || xirand::GetRandomNumber(100) < 33))
    {
        dBonus += 0.1f;
    }
    else if (WeekDay == weakDay[std::to_underlying(element) - 1] && (obiBonus || xirand::GetRandomNumber(100) < 33))
    {
        dBonus -= 0.1f;
    }
    if (weather == strongWeatherSingle[std::to_underlying(element) - 1] && (obiBonus || xirand::GetRandomNumber(100) < 33))
    {
        dBonus += 0.1f;
    }
    else if (weather == strongWeatherDouble[std::to_underlying(element) - 1] && (obiBonus || xirand::GetRandomNumber(100) < 33))
    {
        dBonus += 0.25f;
    }
    else if (weather == weakWeatherSingle[std::to_underlying(element) - 1] && (obiBonus || xirand::GetRandomNumber(100) < 33))
    {
        dBonus -= 0.1f;
    }
    else if (weather == weakWeatherDouble[std::to_underlying(element) - 1] && (obiBonus || xirand::GetRandomNumber(100) < 33))
    {
        dBonus -= 0.25f;
    }

    damage = (int32)(damage * resist);
    damage = (int32)(damage * dBonus);
    damage = MagicDmgTaken(PDefender, damage, element);

    if (damage > 0)
    {
        damage = std::max(damage - PDefender->getMod(xi::Mod::PHALANX), 0);
        damage = HandleOneForAll(PDefender, damage);
        damage = HandleStoneskin(PDefender, damage);
    }

    damage = std::clamp(damage, -99999, 99999);

    return damage;
}

} // namespace

/************************************************************************
 *                                                                       *
 *  Calculate Spike Damage                                               *
 *                                                                       *
 ************************************************************************/

auto CalculateSpikeDamage(CBattleEntity* PAttacker, CBattleEntity* PDefender, action_result_t* Action, uint16 damageTaken) -> int32
{
    auto  spikeElement = static_cast<xi::Element>(static_cast<uint8>(GetSpikesDamageType(Action->spikesEffect)) - std::to_underlying(xi::DamageType::Elemental));
    int32 damage       = Action->spikesParam;

    if (PDefender->getMod(xi::Mod::SPIKES_DMG_BONUS) > 0)
    {
        damage *= 1 + (PDefender->getMod(xi::Mod::SPIKES_DMG_BONUS) / 100.0f);
    }

    if (static_cast<SPIKES>(Action->spikesEffect) == SPIKES::SPIKE_DREAD)
    {
        // drain same as damage taken
        damage = damageTaken;
    }

    if (static_cast<uint8>(Action->spikesEffect) > static_cast<uint8>(xi::Element::Dark))
    {
        ShowWarningFmt("CalculateSpikeDamage: Spike Element from PDefender ({}, id {}) out of range, got {}. Setting to Fire.", PDefender->getName(), PDefender->id, static_cast<int32>(spikeElement));
        spikeElement = xi::Element::Fire;
    }

    damage = MagicDmgTaken(PAttacker, damage, spikeElement); // apply MDT/MDT2/DT, liement to whoever is taking damage

    if (damage < 0) // apply heal message
    {
        Action->spikesMessage = xi::MsgBasic::SpikesEffectHeal;
    }

    return damage;
}

auto HandleSpikesDamage(CBattleEntity* PAttacker, CBattleEntity* PDefender, action_result_t* Action, const int32 damage) -> bool
{
    Action->spikesEffect  = static_cast<ActionReactKind>(PDefender->getMod(xi::Mod::SPIKES));
    Action->spikesMessage = xi::MsgBasic::SpikesEffectDmg;
    Action->spikesParam   = std::max<int16>(PDefender->getMod(xi::Mod::SPIKES_DMG), 0);

    // Handle Retaliation
    if (!PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::PerfectDodge) &&
        PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Retaliation) &&
        PDefender->PAI->IsEngaged() &&
        battleutils::GetHitRate(PDefender, PAttacker) / 2 > xirand::GetRandomNumber(100) && facing(PDefender->loc.p, PAttacker->loc.p, 64))
    {
        // Retaliation rate is based on player acc vs mob evasion. Missed retaliations do not even display in log.
        // Other theories exist but were not proven or reliably tested (I have to assume too many things to even consider JP translations about weapon
        // delay), this at least has data to back it up.
        // https://web.archive.org/web/20141228105335/http://www.bluegartr.com/threads/120193-Retaliation-Testing?s=7a6221e10ffdfaa6a7f5e8f0387f787d&p=4620727&viewfull=1#post4620727
        Action->resolution   = ActionResolution::Hit;
        Action->spikesEffect = ActionReactKind::Counter;

        if (battleutils::IsAbsorbByShadow(PAttacker, PDefender)) // Struck a shadow
        {
            Action->spikesMessage = xi::MsgBasic::RetaliateShadowAbsorbs;
        }
        else // Struck the target
        {
            xi::SkillType skilltype = xi::SkillType::None;

            if (auto* PChar = dynamic_cast<CCharEntity*>(PDefender))
            {
                if (auto* weapon = dynamic_cast<CItemWeapon*>(PDefender->m_Weapons[SLOT_MAIN]))
                {
                    skilltype = weapon->getSkillType();
                }
                else
                {
                    skilltype = xi::SkillType::HandToHand;
                }

                // Check for skillup
                charutils::TrySkillUP(PChar, skilltype, PAttacker->GetMLevel());
            }

            // Check if crit
            const bool crit = battleutils::GetCritHitRate(PDefender, PAttacker, true) > xirand::GetRandomNumber(100);

            // Dmg math.
            const float DamageRatio = GetDamageRatio(PDefender, PAttacker, crit, 1.0f, skilltype, SLOT_MAIN, false);
            uint16      dmg         = static_cast<uint32>((PDefender->GetMainWeaponDmg() + battleutils::GetFSTR(PDefender, PAttacker, SLOT_MAIN)) * DamageRatio);
            dmg                     = attackutils::CheckForDamageMultiplier(static_cast<CCharEntity*>(PDefender), dynamic_cast<CItemWeapon*>(PDefender->m_Weapons[SLOT_MAIN]), dmg, PHYSICAL_ATTACK_TYPE::NORMAL, SLOT_MAIN);
            const uint16 bonus      = std::floor<uint16>(static_cast<float>(dmg) * (static_cast<float>(PDefender->getMod(xi::Mod::RETALIATION)) / 100.f));
            dmg                     = dmg + bonus;

            // TP and stoneskin are handled inside TakePhysicalDamage
            Action->spikesMessage = xi::MsgBasic::RetaliateDamage;
            Action->spikesParam =
                battleutils::TakePhysicalDamage(PDefender, PAttacker, PHYSICAL_ATTACK_TYPE::NORMAL, dmg, false, SLOT_MAIN, 1, nullptr, true, true, true);
        }
    }

    // Handle spikes from spells or auto-spikes (scripted) effects
    else if (Action->spikesEffect != ActionReactKind::None)
    {
        // check if spikes are handled in mobs script
        if (PDefender->objtype == TYPE_MOB && static_cast<CMobEntity*>(PDefender)->getMobMod(xi::MobMod::AutoSpikes) > 0)
        {
            luautils::OnSpikesDamage(PDefender, PAttacker, Action, Action->spikesParam);
        }

        // calculate damage
        int32 spikesDamage = CalculateSpikeDamage(PAttacker, PDefender, Action, static_cast<uint16>(abs(damage)));
        if (spikesDamage > 0)
        {
            spikesDamage = std::max(spikesDamage - PAttacker->getMod(xi::Mod::PHALANX), 0);
            spikesDamage = HandleOneForAll(PAttacker, spikesDamage);
            spikesDamage = HandleStoneskin(PAttacker, spikesDamage);
        }

        if (spikesDamage < 0) // because spikes damage in action packet is uint16, we have to change the healed amount to a positive number and cast to uint16
        {
            Action->spikesParam = static_cast<uint16>(std::clamp(spikesDamage * -1, 0, PAttacker->GetMaxHP() - PAttacker->health.hp));
        }
        else
        {
            Action->spikesParam = static_cast<uint16>(spikesDamage);
        }

        if (PDefender->objtype != TYPE_MOB || static_cast<CMobEntity*>(PDefender)->getMobMod(xi::MobMod::AutoSpikes) == 0)
        {
            switch (static_cast<SPIKES>(Action->spikesEffect))
            {
                case SPIKE_BLAZE:
                case SPIKE_ICE:
                case SPIKE_SHOCK:
                    PAttacker->takeDamage(spikesDamage, PDefender, xi::AttackType::Magical, GetSpikesDamageType(Action->spikesEffect));
                    break;

                case SPIKE_DREAD:
                    if (PAttacker->m_EcoSystem == xi::Ecosystem::Undead)
                    {
                        // is undead no effect
                        Action->spikesEffect = ActionReactKind::None;
                        return false;
                    }
                    else
                    {
                        if (PDefender->isAlive())
                        {
                            if (auto* PEffect = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::DreadSpikes))
                            {
                                // see https://www.bg-wiki.com/ffxi/Dread_Spikes

                                // Subpower is the remaining damage that can be drained. When it reaches 0 the effect ends
                                const int remainingDrain = PEffect->GetSubPower();
                                if (remainingDrain - abs(damage) <= 0) // power absorbed from Dread Spikes takes pre-MDT etc values
                                {
                                    spikesDamage        = std::min(spikesDamage, remainingDrain);
                                    Action->spikesParam = static_cast<uint16>(spikesDamage);
                                    PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::DreadSpikes);
                                }
                                else
                                {
                                    PEffect->SetSubPower(remainingDrain - abs(damage));
                                }
                            }

                            if (spikesDamage > 0) // do not add HP if spikes damage was absorbed.
                            {
                                Action->spikesMessage = xi::MsgBasic::SpikesEffectHpDrain;
                                PDefender->addHP(spikesDamage);
                            }
                        }
                        PAttacker->takeDamage(spikesDamage, PDefender, xi::AttackType::Magical, xi::DamageType::Dark);
                    }
                    break;

                case SPIKE_REPRISAL:
                    if (Action->resolution == ActionResolution::Block)
                    {
                        PAttacker->takeDamage(spikesDamage, PDefender, xi::AttackType::Magical, xi::DamageType::Light);
                    }
                    else
                    {
                        // only works on shield blocks
                        Action->spikesEffect = ActionReactKind::None;
                        return false;
                    }
                    break;

                default:
                    break;
            }
        }

        // Check for status effect proc. Todo: move to scripts soon™ after item additionalEffect refactor Teo is working on
        HandleSpikesStatusEffect(PAttacker, PDefender, Action);

        battleutils::DirtyExp(PAttacker, PDefender);
        if (PAttacker->isDead())
        {
            battleutils::ClaimMob(PAttacker, PDefender);
        }
        return true;
    }

    // Deal with spikesEffect effect gear
    else if (PDefender->getMod(xi::Mod::ITEM_SUBEFFECT) > 0)
    {
        if (CCharEntity* PCharDef = dynamic_cast<CCharEntity*>(PDefender))
        {
            for (auto&& slot : { SLOT_SUB, SLOT_BODY, SLOT_LEGS, SLOT_HEAD, SLOT_HANDS, SLOT_FEET })
            {
                CItemEquipment* PItem = PCharDef->getEquip(slot);
                if (PItem && !PItem->isType(ITEM_WEAPON))
                {
                    uint8 chance = 0;

                    Action->spikesEffect = ActionReactKind::None;
                    auto spikes_type     = battleutils::GetScaledItemModifier(PDefender, PItem, xi::Mod::ITEM_SUBEFFECT);
                    if (spikes_type > 0 && spikes_type < 7)
                    {
                        Action->spikesEffect = static_cast<ActionReactKind>(spikes_type);
                    }

                    Action->spikesParam = battleutils::GetScaledItemModifier(PDefender, PItem, xi::Mod::ITEM_ADDEFFECT_DMG);
                    chance              = battleutils::GetScaledItemModifier(PDefender, PItem, xi::Mod::ITEM_ADDEFFECT_CHANCE);

                    if (CMobEntity* PMobAtt = dynamic_cast<CMobEntity*>(PDefender))
                    {
                        PMobAtt->m_HiPCLvl = std::max(PMobAtt->m_HiPCLvl, PDefender->GetMLevel());
                    }

                    if (Action->spikesEffect != ActionReactKind::None && HandleSpikesEquip(PAttacker, PDefender, Action, static_cast<uint8>(Action->spikesParam), Action->spikesEffect, chance))
                    {
                        return true;
                    }
                }
            }
        }
    }
    else if (Action->spikesEffect == ActionReactKind::None)
    {
        Action->spikesParam   = 0;
        Action->spikesMessage = xi::MsgBasic::None;
    }
    return false;
}

auto HandleParrySpikesDamage(CBattleEntity* PAttacker, CBattleEntity* PDefender, action_result_t* Action, const int32 damage) -> bool
{
    Action->spikesEffect  = static_cast<ActionReactKind>(PDefender->getMod(xi::Mod::PARRY_SPIKES));
    Action->spikesMessage = xi::MsgBasic::SpikesEffectDmg;
    Action->spikesParam   = std::max<int16>(PDefender->getMod(xi::Mod::PARRY_SPIKES_DMG), 0);

    if (Action->spikesEffect != ActionReactKind::None)
    {
        // calculate damage
        int32 spikesDamage = CalculateSpikeDamage(PAttacker, PDefender, Action, static_cast<uint16>(abs(damage)));
        if (spikesDamage > 0)
        {
            spikesDamage = std::max(spikesDamage - PAttacker->getMod(xi::Mod::PHALANX), 0);
            spikesDamage = HandleOneForAll(PAttacker, spikesDamage);
            spikesDamage = HandleStoneskin(PAttacker, spikesDamage);
        }

        if (spikesDamage < 0) // fit healed spikes into uint16
        {
            Action->spikesParam = static_cast<uint16>(std::clamp(spikesDamage * -1, 0, PAttacker->GetMaxHP() - PAttacker->health.hp));
        }
        else
        {
            Action->spikesParam = static_cast<uint16>(spikesDamage);
        }

        PAttacker->takeDamage(spikesDamage, PDefender, xi::AttackType::Magical, GetSpikesDamageType(Action->spikesEffect));

        battleutils::DirtyExp(PAttacker, PDefender);
        if (PAttacker->isDead())
        {
            battleutils::ClaimMob(PAttacker, PDefender);
        }
        return true;
    }

    return false;
}

auto HandleSpikesEquip(CBattleEntity* PAttacker, CBattleEntity* PDefender, action_result_t* Action, const uint8 damage, const ActionReactKind spikesType, const uint8 chance) -> bool
{
    int lvlDiff = std::clamp((PDefender->GetMLevel() - PAttacker->GetMLevel()), -5, 5) * 2;

    if (xirand::GetRandomNumber(100) < chance + lvlDiff)
    {
        if (spikesType == ActionReactKind::CurseSpikes)
        {
            Action->spikesMessage = xi::MsgBasic::StatusSpikes;
            Action->spikesParam   = static_cast<uint16>(xi::StatusEffect::CurseI);
        }
        /* Todo: wire this up fully.
        else if (spikesType == SUBEFFECT_DEATH_SPIKES)
        {
            Action->spikesMessage = xi::MsgBasic::StatusSpikes;
            Action->spikesParam   = xi::StatusEffect::Ko;
            PDefender->setHP(0);
        }
        */
        else
        {
            auto ratio = std::clamp<uint8>(damage / 4, 1, 255);

            // calculate damage
            int32 spikesDamage = CalculateSpikeDamage(PAttacker, PDefender, Action, damage - xirand::GetRandomNumber<uint16>(ratio) + xirand::GetRandomNumber<uint16>(ratio));
            if (spikesDamage > 0)
            {
                spikesDamage = std::max(spikesDamage - PAttacker->getMod(xi::Mod::PHALANX), 0);
                spikesDamage = HandleOneForAll(PAttacker, spikesDamage);
                spikesDamage = HandleStoneskin(PAttacker, spikesDamage);
            }
            else if (spikesDamage < 0) // fit healed spikes into uint16
            {
                Action->spikesParam = static_cast<uint16>(std::clamp(spikesDamage * -1, 0, PAttacker->GetMaxHP() - PAttacker->health.hp));
            }
            else
            {
                Action->spikesParam = static_cast<uint16>(spikesDamage);
            }

            PAttacker->takeDamage(spikesDamage, PDefender, xi::AttackType::Magical, GetSpikesDamageType(spikesType));
        }

        // Temp till moved to script.
        HandleSpikesStatusEffect(PAttacker, PDefender, Action);

        return true;
    }
    else
    {
        // Technically, these should be the default values and then conditional branches change them
        // However, it wasn't worth the effort when the whole thing is going to be eventually burned down to make way for fully scripted spikes
        Action->spikesEffect  = ActionReactKind::None;
        Action->spikesParam   = 0;
        Action->spikesMessage = xi::MsgBasic::None;
    }

    return false;
}

void HandleSpikesStatusEffect(const CBattleEntity* PAttacker, const CBattleEntity* PDefender, const action_result_t* Action)
{
    int lvlDiff = 0;
    if (PDefender)
    {
        lvlDiff = std::clamp((PDefender->GetMLevel() - PAttacker->GetMLevel()), -5, 5) * 2;
    }

    switch (Action->spikesEffect)
    {
        case ActionReactKind::CurseSpikes:
        {
            if (!PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::CurseI))
            {
                PAttacker->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::CurseI, static_cast<uint16>(xi::StatusEffect::CurseI), 15, 0s, 3min);
            }
            break;
        }
        case ActionReactKind::IceSpikes:
        {
            if (xirand::GetRandomNumber(100) < 20 + lvlDiff && !PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Paralysis))
            {
                PAttacker->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::Paralysis, static_cast<uint16>(xi::StatusEffect::Paralysis), 20, 0s, 30s);
            }
            break;
        }
        case ActionReactKind::ShockSpikes:
        {
            if (xirand::GetRandomNumber(100) < 30 + lvlDiff && !PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Stun))
            {
                PAttacker->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::Stun, static_cast<uint16>(xi::StatusEffect::Stun), 1, 0s, 3s);
            }
            break;
        }
        default:
            break;
    }
}

/************************************************************************
 *                                                                       *
 *  Handle Enspell effect and damage                                     *
 *                                                                       *
 ************************************************************************/

void HandleEnspell(CBattleEntity* PAttacker, CBattleEntity* PDefender, action_result_t* Action, bool isFirstSwing, CItemWeapon* weapon, int32 finaldamage, CAttack& attack)
{
    auto* PChar = dynamic_cast<CCharEntity*>(PAttacker);

    if (PChar)
    {
        if (!settings::get<bool>("map.DISABLE_TREASURE_HUNTER_PROCS"))
        {
            // TODO: cleanup lua further so we can handle all this add effect stuff somewhere else
            // Treasure hunter takes priority over enspells
            if (PChar &&
                finaldamage > 0 &&
                isFirstSwing &&
                PDefender->objtype == TYPE_MOB &&
                PChar->GetMJob() == xi::Job::THF &&
                PChar->hasTrait(xi::Trait::TreasureHunter)) // TH trait as a requirement is assumed, but likely. Could this just be a level 15 check instead?
            {
                auto PMob = dynamic_cast<CMobEntity*>(PDefender);
                if (PMob && PMob->m_THLvl < (12 + PChar->getMod(xi::Mod::TREASURE_HUNTER_CAP))) // TH proc cap is 12 + job gifts
                {
                    int16 playerTH = PChar->getMod(xi::Mod::TREASURE_HUNTER);

                    int16 THdiff = PMob->m_THLvl - playerTH;

                    // Auto upgrade TH to mod level up to TH8
                    if (THdiff < 0 && PMob->m_THLvl < 8)
                    {
                        PMob->m_THLvl = std::min<int16>(8, playerTH);

                        // Recalculate diff
                        THdiff = PMob->m_THLvl - playerTH;
                    }

                    float procRate = 0.04f / std::pow<float>(2.0f, std::max<int16>(0, THdiff)); // Numbers below diff of -1 (i.e. TH 10 vs mobs TH8 level) are not known. Assume no extra bonus for now.

                    // Not known if Feint and Gifts are multiplicative or additive. Currently assuming additive
                    // The mob has an evasion down from feint that applies this mod.
                    // The player has job point gifts that apply this mod.
                    float procRateBonus = 1.0f + (PChar->getMod(xi::Mod::TREASURE_HUNTER_PROC) + PMob->getMod(xi::Mod::TREASURE_HUNTER_PROC)) / 100.0f;

                    // It's unlikely that SATA bonus is multiplicative SA * TA bonus -- the rate would be astronomically higher if it was
                    // Add the two together if they exist
                    float sneakAttackTrickAttackBonus = 0.0f;

                    // BG wiki claims 10x bonus for SA
                    if (attack.IsSneakAttack())
                    {
                        sneakAttackTrickAttackBonus += 10.0f;
                    }

                    // BG wiki claims 10x bonus for TA
                    if (attack.IsTrickAttack())
                    {
                        sneakAttackTrickAttackBonus += 10.0f;
                    }

                    // way greater than epsilon just in case...
                    if (sneakAttackTrickAttackBonus > 1.0f)
                    {
                        procRateBonus *= sneakAttackTrickAttackBonus;
                    }

                    procRate *= procRateBonus;

                    if (xirand::GetRandomNumber<float>(0.0f, 1.0f) <= procRate)
                    {
                        PMob->m_THLvl++;

                        Action->additionalEffect = ActionProcAddEffect::LightDamage; // Looks like enlight, and is reflected in the capture
                        Action->addEffectMessage = static_cast<xi::MsgBasic>(MsgStd::TreasureHunterProc);
                        Action->addEffectParam   = PMob->m_THLvl;
                        return;
                    }
                }
            }
        }
    }

    Action->additionalEffect = ActionProcAddEffect::None;
    Action->addEffectMessage = xi::MsgBasic::None;
    Action->addEffectParam   = 0;

    xi::StatusEffect previous_daze       = xi::StatusEffect::None;
    uint16           previous_daze_power = 0;

    if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::DrainSamba) && PDefender->m_EcoSystem != xi::Ecosystem::Undead)
    {
        previous_daze       = xi::StatusEffect::DrainDaze;
        previous_daze_power = PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::DrainSamba)->GetPower();
    }
    else if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::AspirSamba))
    {
        previous_daze       = xi::StatusEffect::AspirDaze;
        previous_daze_power = PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::AspirSamba)->GetPower();
    }
    else if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::HasteSamba))
    {
        previous_daze       = xi::StatusEffect::HasteDaze;
        previous_daze_power = PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::HasteSamba)->GetPower();
    }

    if (previous_daze != xi::StatusEffect::None)
    {
        if (dynamic_cast<const CCharEntity*>(PAttacker) != nullptr && PAttacker->PParty != nullptr)
        {
            for (auto* PMember : PAttacker->PParty->members)
            {
                PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::DrainDaze, PMember->id);
                PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::HasteDaze, PMember->id);
                PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::AspirDaze, PMember->id);
            }
        }
        else if (PAttacker->objtype == TYPE_TRUST && PAttacker->PMaster)
        {
            // clang-format off
                static_cast<CCharEntity*>(PAttacker->PMaster)->ForPartyWithTrusts(
                [&](CBattleEntity* PMember)
                {
                    PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::DrainDaze, PMember->id);
                    PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::HasteDaze, PMember->id);
                    PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::AspirDaze, PMember->id);
                });
            // clang-format on
        }
        else
        {
            PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::DrainDaze, PAttacker->id);
            PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::HasteDaze, PAttacker->id);
            PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::AspirDaze, PAttacker->id);
        }
        if (dynamic_cast<const CCharEntity*>(PDefender) != nullptr)
        {
            PDefender->StatusEffectContainer->AddStatusEffectSilent(previous_daze, 0, previous_daze_power, 0s, 10s, PAttacker->id);
        }
        else
        {
            if (previous_daze == xi::StatusEffect::DrainDaze && PDefender->m_EcoSystem != xi::Ecosystem::Undead)
            {
                PDefender->StatusEffectContainer->AddStatusEffectSilent(xi::StatusEffect::DrainDaze, 0, previous_daze_power, 0s, 10s, PAttacker->id);
            }
            else
            {
                PDefender->StatusEffectContainer->AddStatusEffectSilent(previous_daze, 0, previous_daze_power, 0s, 10s, PAttacker->id);
            }
        }
    }

    auto checkWeaponAdditionalEffect = [&]() -> bool
    {
        if (dynamic_cast<const CCharEntity*>(PAttacker) != nullptr)
        {
            bool hasGlobalAdditionalEffect     = battleutils::GetScaledItemModifier(PAttacker, weapon, xi::Mod::ITEM_ADDEFFECT_TYPE) > 0;     // additional_effect.lua
            bool hasItemScriptAdditionalEffect = battleutils::GetScaledItemModifier(PAttacker, weapon, xi::Mod::ITEM_ADDEFFECT_SCRIPTED) > 0; // scripts/items/{}.lua

            if (hasGlobalAdditionalEffect && hasItemScriptAdditionalEffect)
            {
                ShowErrorFmt("Item '{}' has misconfigured additional effect data with both item script and add effect global configured", weapon->getName());
            }

            if (hasGlobalAdditionalEffect && luautils::additionalEffectAttack(PAttacker, PDefender, weapon, Action, finaldamage) == 0 && Action->hasAdditionalEffect())
            {
                if (Action->addEffectMessage == xi::MsgBasic::AddEffectDamage && Action->addEffectParam < 0)
                {
                    Action->addEffectMessage = xi::MsgBasic::AddEffectRecoversHp;
                }
                return true;
            }

            if (hasItemScriptAdditionalEffect && luautils::OnItemAdditionalEffect(PAttacker, PDefender, weapon, Action, finaldamage) == 0 && Action->hasAdditionalEffect())
            {
                if (Action->addEffectMessage == xi::MsgBasic::AddEffectDamage && Action->addEffectParam < 0)
                {
                    Action->addEffectMessage = xi::MsgBasic::AddEffectRecoversHp;
                }
                return true;
            }
        }

        return false;
    };

    bool checkedPriorityWeaponAddEffect = false;

    // TODO: grip priority too?
    if (dynamic_cast<const CCharEntity*>(PAttacker) != nullptr && battleutils::GetScaledItemModifier(PAttacker, weapon, xi::Mod::ITEM_ADDEFFECT_PRIORITY) > 0)
    {
        if (checkWeaponAdditionalEffect())
        {
            return; // Lambda handled the function
        }

        checkedPriorityWeaponAddEffect = true;
    }

    bool         hasGrip    = false;
    CItemWeapon* PSubWeapon = nullptr;

    if (isFirstSwing && PChar)
    {
        PSubWeapon = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_SUB));

        if (PSubWeapon && PSubWeapon->getSkillType() == xi::SkillType::None)
        {
            hasGrip = true;
        }
    }

    if ((PAttacker->getMod(xi::Mod::ENSPELL) > 0 && // Enspell overwrites weapon effects
         (PAttacker->getMod(xi::Mod::ENSPELL_CHANCE) == 0 || PAttacker->getMod(xi::Mod::ENSPELL_CHANCE) > xirand::GetRandomNumber(100))) ||
        PAttacker->StatusEffectContainer->GetActiveRuneCount() > 0) // Rune Enhancement means we deal enspell damage
    {
        static ActionProcAddEffect enspell_subeffects[8] = {
            ActionProcAddEffect::FireDamage,
            ActionProcAddEffect::IceDamage,
            ActionProcAddEffect::WindDamage,
            ActionProcAddEffect::EarthDamage,
            ActionProcAddEffect::LightningDamage,
            ActionProcAddEffect::WaterDamage,
            ActionProcAddEffect::LightDamage,
            ActionProcAddEffect::DarkDamage,
        };

        uint8 enspell = (uint8)PAttacker->getMod(xi::Mod::ENSPELL);

        if (enspell == ENSPELL_BLOOD_WEAPON && PDefender->m_EcoSystem != xi::Ecosystem::Undead)
        {
            Action->additionalEffect = ActionProcAddEffect::HPDrain;
            Action->addEffectMessage = xi::MsgBasic::AddEffectHpDrain;

            // Increase HP Absorbed by 2% per JP
            int32 absorbed = Action->param;
            if (PChar)
            {
                absorbed += (int32)floor(
                    absorbed * 0.02f * PChar->PJobPoints->GetJobPointValue(xi::JobPoint::BloodWeaponEffect));
            }

            Action->addEffectParam = PAttacker->addHP(absorbed);

            // TODO: should this flag update also be on non-players?
            if (PChar != nullptr)
            {
                PChar->updatemask |= UPDATE_HP;
            }
        }
        else if (PAttacker->StatusEffectContainer->GetActiveRuneCount() > 0) // Rune Enhancement enspell damage, takes priority over all but blood weapon.
        {
            xi::StatusEffect highestRuneEffect = PAttacker->StatusEffectContainer->GetHighestRuneEffect();
            xi::StatusEffect newestRuneEffect  = PAttacker->StatusEffectContainer->GetNewestRuneEffect();
            int              highestRuneCount  = PAttacker->StatusEffectContainer->GetEffectsCount(highestRuneEffect);

            xi::DamageType damageType = xi::DamageType::None;
            xi::Element    element    = xi::Element::None;

            if (highestRuneCount == 1) // only have unique or one rune, set element to newest.
            {
                element                  = GetRuneEnhancementElement(newestRuneEffect);
                Action->additionalEffect = enspell_subeffects[static_cast<uint16>(newestRuneEffect) - static_cast<uint16>(xi::StatusEffect::Ignis)];
                damageType               = GetRuneEnhancementDamageType(newestRuneEffect);
            }
            else // set element to strongest rune
            {
                element                  = GetRuneEnhancementElement(highestRuneEffect);
                Action->additionalEffect = enspell_subeffects[static_cast<uint16>(highestRuneEffect) - static_cast<uint16>(xi::StatusEffect::Ignis)];
                damageType               = GetRuneEnhancementDamageType(highestRuneEffect);
            }

            Action->addEffectParam = CalculateEnspellDamage(PAttacker, PDefender, 4, element, weapon);

            if (Action->addEffectParam < 0)
            {
                Action->addEffectParam   = -Action->addEffectParam;
                Action->addEffectMessage = xi::MsgBasic::AddEffectRecoversHp;
            }
            else
            {
                Action->addEffectMessage = xi::MsgBasic::AddEffectAdditionalDamage;
            }

            PDefender->takeDamage(Action->addEffectParam, PAttacker, xi::AttackType::Magical, damageType);
        }
        else if (enspell == ENSPELL_AUSPICE && isFirstSwing)
        {
            Action->additionalEffect = ActionProcAddEffect::LightDamage;
            Action->addEffectMessage = xi::MsgBasic::AddEffectAdditionalDamage;
            Action->addEffectParam   = CalculateEnspellDamage(PAttacker, PDefender, 2, xi::Element::Light, weapon);

            if (Action->addEffectParam < 0)
            {
                Action->addEffectParam   = -Action->addEffectParam;
                Action->addEffectMessage = xi::MsgBasic::AddEffectRecoversHp;
            }

            PDefender->takeDamage(Action->addEffectParam, PAttacker, xi::AttackType::Magical, GetEnspellDamageType((ENSPELL)enspell));
        }
        else if (enspell <= ENSPELL_II_DARK) // Elemental enspells
        {
            if (enspell > ENSPELL_I_DARK && isFirstSwing) // Tier II elemental enspell
            {
                // Enlight II and Endark II currently not implemented; may vary
                Action->additionalEffect = enspell_subeffects[enspell - 9];
                Action->addEffectParam   = CalculateEnspellDamage(PAttacker, PDefender, 2, static_cast<xi::Element>(enspell - 8), weapon);
            }
            else if (enspell <= ENSPELL_I_DARK) // Tier I elemental enspell
            {
                Action->additionalEffect = enspell_subeffects[enspell - 1];
                if (enspell >= ENSPELL_I_LIGHT) // Enlight or Endark
                {
                    Action->addEffectParam = CalculateEnspellDamage(PAttacker, PDefender, 3, static_cast<xi::Element>(enspell), weapon);
                }
                else
                {
                    Action->addEffectParam = CalculateEnspellDamage(PAttacker, PDefender, 1, static_cast<xi::Element>(enspell), weapon);
                }
            }

            if (Action->hasAdditionalEffect())
            {
                if (Action->addEffectParam < 0)
                {
                    Action->addEffectParam   = -Action->addEffectParam;
                    Action->addEffectMessage = xi::MsgBasic::AddEffectRecoversHp;
                }
                else
                {
                    Action->addEffectMessage = xi::MsgBasic::AddEffectAdditionalDamage;
                }

                PDefender->takeDamage(Action->addEffectParam, PAttacker, xi::AttackType::Magical, GetEnspellDamageType((ENSPELL)enspell));
            }
        }
    }
    // check weapon for additional effects only if priority hasn't been checked already
    else if (!checkedPriorityWeaponAddEffect && checkWeaponAdditionalEffect())
    {
        return; // Lambda handled the function
    }
    // check script for grip if main failed
    else if (PChar &&
             hasGrip &&
             PSubWeapon &&
             GetScaledItemModifier(PAttacker, PSubWeapon, xi::Mod::ITEM_ADDEFFECT_TYPE) > 0 &&
             luautils::additionalEffectAttack(PAttacker, PDefender, PSubWeapon, Action, finaldamage) == 0 &&
             Action->hasAdditionalEffect())
    {
        if (Action->addEffectMessage == xi::MsgBasic::AddEffectDamage && Action->addEffectParam < 0)
        {
            Action->addEffectMessage = xi::MsgBasic::AddEffectRecoversHp;
        }
    }
    else if ((PAttacker->objtype == TYPE_MOB || PAttacker->objtype == TYPE_PET) && static_cast<CMobEntity*>(PAttacker)->getMobMod(xi::MobMod::AddEffect) > 0)
    {
        luautils::OnAdditionalEffect(PAttacker, PDefender, Action, finaldamage);
        if (Action->addEffectMessage == xi::MsgBasic::AddEffectDamage && Action->addEffectParam < 0)
        {
            Action->addEffectMessage = xi::MsgBasic::AddEffectRecoversHp;
        }
    }
    else
    {
        bool hasDrainDaze = PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::DrainDaze);
        bool hasAspirDaze = PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::AspirDaze);
        bool hasHasteDaze = PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::HasteDaze);

        if (hasDrainDaze || hasAspirDaze || hasHasteDaze)
        {
            int32 delay = PAttacker->GetWeaponDelay(false) / 10; // TODO: What kind of value did this ACTUALLY expect?

            xi::StatusEffect daze       = xi::StatusEffect::None;
            uint32           attackerID = 0;
            uint16           power      = 0;

            if (hasDrainDaze)
            {
                daze = xi::StatusEffect::DrainDaze;
            }
            else if (hasAspirDaze)
            {
                daze = xi::StatusEffect::AspirDaze;
            }
            else if (hasHasteDaze)
            {
                daze = xi::StatusEffect::HasteDaze;
            }

            attackerID = PDefender->StatusEffectContainer->GetStatusEffect(daze)->GetSubID();

            if (dynamic_cast<const CCharEntity*>(PAttacker) != nullptr && PAttacker->PParty != nullptr)
            {
                if (PChar)
                {
                    // clang-format off
                        PChar->ForPartyWithTrusts([&](CBattleEntity* PMember)
                        {
                            if (attackerID == PMember->id)
                            {
                                power = PDefender->StatusEffectContainer->GetStatusEffect(daze)->GetPower();
                            }
                        });
                    // clang-format on
                }
            }
            else if (PAttacker->objtype == TYPE_TRUST)
            {
                if (auto* PMaster = dynamic_cast<CCharEntity*>(PAttacker->PMaster))
                {
                    // clang-format off
                        PMaster->ForPartyWithTrusts([&](CBattleEntity* PMember)
                        {
                            if (attackerID == PMember->id)
                            {
                                power = PDefender->StatusEffectContainer->GetStatusEffect(daze)->GetPower();
                            }
                        });
                    // clang-format on
                }
            }
            else if (PAttacker->PMaster == nullptr)
            {
                if (attackerID == PAttacker->id)
                {
                    power = PDefender->StatusEffectContainer->GetStatusEffect(daze)->GetPower();
                }
            }

            if (daze == xi::StatusEffect::DrainDaze && power > 0)
            {
                uint16 multiplier = (uint16)(3 + 5.5f * (power - 1));
                int16  Samba      = xirand::GetRandomNumber(1, (delay * multiplier) / 100 + 1);

                // vary damage based on lvl diff
                int8 lvlDiff = (PDefender->GetMLevel() - PAttacker->GetMLevel());

                if (lvlDiff > 0)
                {
                    lvlDiff = std::min<int8>(lvlDiff, 10);
                    Samba -= ceil(Samba * lvlDiff * .04); // 4% penalty per level
                }

                if (finaldamage <= 2 || Samba < 0)
                {
                    Samba = 0;
                }
                else if (Samba > (finaldamage / 2))
                {
                    Samba = finaldamage / 2;
                }

                Action->additionalEffect = ActionProcAddEffect::HPDrain;
                Action->addEffectMessage = xi::MsgBasic::AddEffectHpDrain;
                Action->addEffectParam   = Samba;

                PAttacker->addHP(Samba); // does not do any additional damage to targets HP, only heals the attacker

                if (PChar != nullptr)
                {
                    PChar->updatemask |= UPDATE_HP;
                }
            }
            else if (daze == xi::StatusEffect::AspirDaze && power > 0 && PDefender->GetMaxMP() > 0)
            {
                uint16 multiplier = 1 + 2 * (power - 1);
                int16  Samba      = xirand::GetRandomNumber(1, (delay * multiplier) / 100 + 1);

                if (finaldamage <= 2 || Samba < 0)
                {
                    Samba = 0;
                }
                else if (Samba >= finaldamage / 4)
                {
                    Samba = finaldamage / 4;
                }

                Action->additionalEffect = ActionProcAddEffect::MPDrain;
                Action->addEffectMessage = xi::MsgBasic::AddEffectMpDrain;

                int16 mpDrained = PDefender->addMP(-Samba);

                PAttacker->addMP(mpDrained);
                Action->addEffectParam = mpDrained;

                if (PChar != nullptr)
                {
                    PChar->updatemask |= UPDATE_HP;
                }
            }
            else if (daze == xi::StatusEffect::HasteDaze && power > 0)
            {
                Action->additionalEffect = ActionProcAddEffect::Haste;
                // Ability haste added in scripts\globals\effects\haste_samba_haste_effect.lua
                PAttacker->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::HasteSambaHaste, 0, power, 0s, 10s);
                // Status effect removed in CAttackRound constructor (i.e. after next attack round is calculated)
            }
        }
    }
}

auto GetRangedHitRate(CBattleEntity* PAttacker, CBattleEntity* PDefender, bool isBarrage, int16 accBonus) -> uint8
{
    // Check to see if distance is greater than 25 and force hitrate to be 0
    if (distance(PAttacker->loc.p, PDefender->loc.p) > 25)
    {
        return 0;
    }

    double luaHitRate = luautils::callGlobal<double>("xi.combat.physicalHitRate.getRangedHitRate", PAttacker, PDefender, accBonus, false);

    uint8 hitrate = std::floor<uint8>(luaHitRate * 100.0);

    return hitrate;
}

auto GetRangedHitRate(CBattleEntity* PAttacker, CBattleEntity* PDefender, bool isBarrage) -> uint8
{
    return GetRangedHitRate(PAttacker, PDefender, isBarrage, 0);
}

auto GetRangedDamageRatio(CBattleEntity* PAttacker, CBattleEntity* PDefender, bool isCritical, int16 bonusRangedAttack) -> float
{
    float pDIF = 1.0;

    auto* targ_weapon = dynamic_cast<CItemWeapon*>(PAttacker->m_Weapons[SLOT_RANGED]);
    if (!targ_weapon)
    {
        // No ranged weapon, check ammo slot for throwing
        targ_weapon = dynamic_cast<CItemWeapon*>(PAttacker->m_Weapons[SLOT_AMMO]);

        if (!targ_weapon)
        {
            ShowError("battleutils::GetRangedDamageRatio(): No ranged weapon or ammo");
            return pDIF;
        }
    }

    uint8 weaponType = static_cast<uint8>(targ_weapon->getSkillType());

    auto levelCorrectionFunc = lua["xi"]["data"]["levelCorrection"]["isLevelCorrectedZone"];
    auto rangedPDIFFunc      = lua["xi"]["combat"]["physical"]["calculateRangedPDIF"];

    if (rangedPDIFFunc.valid() && levelCorrectionFunc.valid())
    {
        auto levelCorrectionResult = levelCorrectionFunc(PAttacker);
        if (!levelCorrectionResult.valid())
        {
            sol::error err = levelCorrectionResult;
            ShowError("battleutils::GetRangedDamageRatio(): %s", err.what());
            return pDIF;
        }

        auto rangedPDIFFuncResult = rangedPDIFFunc(PAttacker, PDefender, weaponType, 1.0, isCritical, levelCorrectionResult.get<bool>(0), false, 0.0, false, bonusRangedAttack);
        if (!rangedPDIFFuncResult.valid())
        {
            sol::error err = rangedPDIFFuncResult;
            ShowError("battleutils::GetRangedDamageRatio(): %s", err.what());
            return pDIF;
        }
        pDIF = rangedPDIFFuncResult.get<float>(0);
    }
    else
    {
        ShowError("battleutils::GetRangedDamageRatio() failed to run lua calls");
    }

    return std::max(pDIF, 0.f);
}

auto CalculateBaseTP(CBattleEntity* PEntity, int32 delay) -> int16
{
    int16 baseTPReturn = 0;

    auto calculateBaseTPGainFunc = lua["xi"]["combat"]["tp"]["calculateTPReturn"];
    if (calculateBaseTPGainFunc.valid())
    {
        baseTPReturn = calculateBaseTPGainFunc(PEntity, delay);
    }

    return baseTPReturn;
}

auto GetBaseDelay(CBattleEntity* PEntity) -> uint16
{
    if (const auto* PMonipulator = monstrosity::AsMonipulator(PEntity))
    {
        return monstrosity::GetBaseDelay(PMonipulator);
    }

    CCharEntity* PCharEntity = dynamic_cast<CCharEntity*>(PEntity);
    CMobEntity*  PMobEntity  = dynamic_cast<CMobEntity*>(PEntity);
    uint16       baseDelay   = 480; // h2h "unequipped" base delay

    if (PCharEntity)
    {
        CItemWeapon* PMainWeapon = dynamic_cast<CItemWeapon*>(PCharEntity->getEquip(SLOT_MAIN));
        CItemWeapon* PSubWeapon  = dynamic_cast<CItemWeapon*>(PCharEntity->getEquip(SLOT_SUB));

        if (PMainWeapon)
        {
            if (PMainWeapon->getSkillType() == xi::SkillType::HandToHand)
            {
                baseDelay = PMainWeapon->getBaseDelay(); // h2h items include 480 base delay
            }
            else
            {
                baseDelay = PMainWeapon->getBaseDelay();

                // Only add delay if subweapon isnt a grip
                if (PSubWeapon && PSubWeapon->getSkillType() != xi::SkillType::None)
                {
                    baseDelay += PSubWeapon->getBaseDelay();
                }
            }
        }
    }
    else if (PMobEntity)
    {
        CItemWeapon* PWeapon = dynamic_cast<CItemWeapon*>(PMobEntity->m_Weapons[SLOT_MAIN]);
        if (PWeapon)
        {
            baseDelay = PWeapon->getBaseDelay();
        }
    }

    return baseDelay;
}

auto GetBaseRangedDelay(CBattleEntity* PEntity) -> uint16
{
    CCharEntity* PCharEntity = dynamic_cast<CCharEntity*>(PEntity);
    CMobEntity*  PMobEntity  = dynamic_cast<CMobEntity*>(PEntity);

    uint16 baseDelay = 0;

    if (PCharEntity)
    {
        CItemWeapon* PRangedWeapon = dynamic_cast<CItemWeapon*>(PCharEntity->getEquip(SLOT_RANGED));
        CItemWeapon* PAmmo         = dynamic_cast<CItemWeapon*>(PCharEntity->getEquip(SLOT_AMMO));

        if (PRangedWeapon && PRangedWeapon->isRanged())
        {
            if (PRangedWeapon->isThrowing()) // Throwing, like Chakram/Boomerang in ranged slot
            {
                baseDelay = PRangedWeapon->getBaseDelay();
            }
            else if (PAmmo) // Bow/gun etc, but only valid if Ammo is equipped.
            {
                baseDelay = PRangedWeapon->getBaseDelay() + PAmmo->getBaseDelay();
            }
        }
        else if (PAmmo && PAmmo->isRanged()) // Throwing, Pebble/Shuriken in ammo slot
        {
            baseDelay = PAmmo->getBaseDelay();
        }
    }
    else if (PMobEntity)
    {
        CItemWeapon* PWeapon = dynamic_cast<CItemWeapon*>(PMobEntity->m_Weapons[SLOT_MAIN]);
        if (PWeapon)
        {
            baseDelay = PWeapon->getBaseDelay();
        }
    }

    return baseDelay;
}

auto CalculateTPFromDamageDealt(CBattleEntity* PAttacker, const bool& isZanshin, const SLOTTYPE& slot) -> int32
{
    if (PAttacker == nullptr)
    {
        ShowWarning("battleutils::CalculateTPFromDamageDealt() - PAttacker was null.");
        return 0;
    }

    if (slot == SLOT_RANGED || slot == SLOT_AMMO)
    {
        return luautils::callGlobal<int32>("xi.combat.tp.getSingleRangedHitTPReturn", PAttacker);
    }
    else
    {
        return luautils::callGlobal<int32>("xi.combat.tp.getSingleMeleeHitTPReturn", PAttacker, isZanshin);
    }
}

auto CalculateTPFromDamageTaken(CBattleEntity* PAttacker, CBattleEntity* PDefender, int32 damage, uint16 delay) -> int32
{
    if (PAttacker == nullptr || PDefender == nullptr)
    {
        ShowWarning("battleutils::CalculateTPFromDamageTaken() - PAttacker or PDefender was null.");
        return 0;
    }

    int32 tpReturn = luautils::callGlobal<int32>("xi.combat.tp.calculateTPGainOnPhysicalDamage", PAttacker, PDefender, damage, delay);

    return tpReturn;
}

auto TryInterruptSpell(CBattleEntity* PAttacker, CBattleEntity* PDefender, CSpell* PSpell) -> bool
{
    // Early return: Spell can't be interrupted.
    if (PSpell->getSkillType() == xi::SkillType::Singing)
    {
        return false;
    }

    // Early return: Manafont prevents interruptions.
    if (PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Manafont))
    {
        return false;
    }

    // Early return: Chainspell prevents interruptions.
    if (PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Chainspell))
    {
        return false;
    }

    // Calculate level ratio.
    int   baseRate   = (PDefender->objtype == TYPE_MOB) ? 5 : 50;
    float levelRatio = (float)(baseRate + PAttacker->GetMLevel() - PDefender->GetMLevel()) / 100.0f;

    if (levelRatio < 0.01)
    {
        levelRatio = 0.01f;
    }

    // Calculate skill ratio.
    float skillRatio     = 1.0f;
    uint8 meritReduction = 0;

    if (auto* PChar = dynamic_cast<CCharEntity*>(PDefender))
    {
        float skillCap   = GetMaxSkill(PSpell->getSkillType(), PChar->GetMJob(), PChar->GetMLevel());
        float skillLevel = PChar->GetSkill(PSpell->getSkillType());

        // If skill cap is 0, player may be using a spell from their subjob.
        if (skillCap == 0)
        {
            skillCap = GetMaxSkill(PSpell->getSkillType(), PChar->GetSJob(), PChar->GetMLevel()); // This may need to be re-investigated in the future.
        }

        // If skill level is 0, set ratio to 10.
        if (skillLevel <= 0)
        {
            skillRatio = 10.0f;
        }
        else
        {
            skillRatio = skillCap / skillLevel;
        }

        // Fetch player-only interruption rate reduction from merits.
        meritReduction = PChar->PMeritPoints->GetMeritValue(xi::Merit::SpellInterruptionRate, PChar);
    }

    // SIRD reduces the interrupt after all the calculations are done -- as evidenced by the infamous "102% SIRD" builds.
    // Anything less than 102% interrupt results in the ability to be interrupted.
    // Note: the 102% is probably an x/256 x/1024 nonsense -- sometimes 101% works.
    float SIRDRatio = (100.0f - meritReduction - (float)PDefender->getMod(xi::Mod::SPELLINTERRUPT)) / 100.0f;
    float chance    = xirand::GetRandomNumber<float>(1.0f);

    // This are all ratios.
    // levelRatio : 0.01 to infinity.
    // skillRatio:  1.0 to infinity.
    // SIRDRatio:   No limits. Can be negative. A negative value will guarantee NOT being interrupted.
    float finalRatio = levelRatio * skillRatio * SIRDRatio; // TL;DR Higher = Worse = More chances to get interrupted.

    // Early return: You don't get interrupted.
    if (chance >= finalRatio)
    {
        return false;
    }

    // Early return: You can't prevent interruption via Aquaveil effect.
    if (!PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Aquaveil))
    {
        return true;
    }

    // Handle aquaveil.
    auto aquaCount = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Aquaveil)->GetPower();
    if (aquaCount - 1 == 0) // removes the status, but still prevents the interrupt
    {
        PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Aquaveil);
    }
    else
    {
        PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Aquaveil)->SetPower(aquaCount - 1);
    }

    return false;
}

/************************************************************************
 *                                                                       *
 *  Calculate damage based on damage and resistance to damage type       *
 *                                                                       *
 ************************************************************************/

auto TakePhysicalDamage(CBattleEntity* PAttacker, CBattleEntity* PDefender, PHYSICAL_ATTACK_TYPE physicalAttackType, int32 damage, bool isBlocked, uint8 slot, uint16 tpMultiplier, CBattleEntity* taChar, bool giveTPtoVictim, bool giveTPtoAttacker, bool isCounter, bool isCovered, CBattleEntity* POriginalTarget) -> int32
{
    auto* weapon              = GetEntityWeapon(PAttacker, (SLOTTYPE)slot);
    giveTPtoAttacker          = giveTPtoAttacker && !PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::MeikyoShisui);
    giveTPtoVictim            = giveTPtoVictim && physicalAttackType != PHYSICAL_ATTACK_TYPE::DAKEN;
    bool           isRanged   = (slot == SLOT_AMMO || slot == SLOT_RANGED);
    int32          baseDamage = damage;
    xi::AttackType attackType = xi::AttackType::Physical;
    xi::DamageType damageType = xi::DamageType::None;
    if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::FormlessStrikes) && !isCounter)
    {
        attackType        = xi::AttackType::Special;
        uint8 formlessMod = 55; // Start at 55

        // https://www.bg-wiki.com/ffxi/Formless_Strikes
        // Merit value of 1 is +5%, so 60% normal power
        if (auto* PChar = dynamic_cast<CCharEntity*>(PAttacker))
        {
            formlessMod += PChar->PMeritPoints->GetMeritValue(xi::Merit::FormlessStrikes, PChar);
        }

        damage = damage * formlessMod / 100;

        float resist = 1.0f + PDefender->getMod(xi::Mod::UDMGBREATH) / 10000.0f;
        resist       = std::max(resist, 0.0f);
        damage       = (int32)(damage * resist);

        resist = 1.0f + PDefender->getMod(xi::Mod::DMGBREATH) / 10000.0f + PDefender->getMod(xi::Mod::DMG) / 10000.0f;
        resist = std::clamp(resist, 0.5f, 1.5f); // assuming if its floored at .5f its capped at 1.5f but who's stacking +dmgtaken equip anyway???
        damage = (int32)(damage * resist);

        // TODO: Breaths can have elements. Where are those handled for absorption and nullification.

        // Handle damage absorption.
        if (xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::ABSORB_DMG_CHANCE)) // All damage.
        {
            damage = -damage;
        }

        // Handle damage nullification.
        else if (xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_DAMAGE) ||      // All damage.
                 xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_BREATH_DAMAGE)) // Breath damage.
        {
            damage = 0;
        }

        else
        {
            damage = HandleSevereDamage(PDefender, damage, false);
        }

        damage = CheckAndApplyDamageCap(damage, PDefender);
    }
    else
    {
        damageType = weapon ? weapon->getDmgType() : xi::DamageType::None;

        if (isRanged)
        {
            attackType = xi::AttackType::Ranged;
            damage     = RangedDmgTaken(PDefender, damage, damageType, isCovered);
        }
        else
        {
            damage = PhysicalDmgTaken(PDefender, damage, damageType, isCovered);
        }

        // absorb mods are handled in the above functions, but they do not affect counters
        // this is a little hacky, but will work for now
        if (damage < 0 && isCounter)
        {
            damage = -damage;
        }

        if (!isCounter || giveTPtoAttacker) // counters are always considered blunt (assuming h2h) damage, except retaliation (which is the only counter
                                            // that gives TP to the attacker)
        {
            switch (damageType)
            {
                case xi::DamageType::Piercing:
                    damage = damage * (1 + PDefender->getMod(xi::Mod::PIERCE_SDT) / 10000.0f);
                    break;
                case xi::DamageType::Slashing:
                    damage = damage * (1 + PDefender->getMod(xi::Mod::SLASH_SDT) / 10000.0f);
                    break;
                case xi::DamageType::Blunt:
                    damage = damage * (1 + PDefender->getMod(xi::Mod::IMPACT_SDT) / 10000.0f);
                    break;
                case xi::DamageType::HandToHand:
                    damage = damage * (1 + PDefender->getMod(xi::Mod::HTH_SDT) / 10000.0f);
                    break;
                default:
                    break;
            }
        }
        else
        {
            damage = damage * (1 + PDefender->getMod(xi::Mod::HTH_SDT) / 10000.0f);
        }

        if (isBlocked)
        {
            uint8 absorb = 50; // TODO: get trust/pet/etc absorb percents

            // shield def bonus is a flat raw damage reduction that occurs before absorb
            // however do not reduce below 0 or if damage is negative
            if (damage > 0)
            {
                damage = std::max(0, damage - PDefender->getMod(xi::Mod::SHIELD_DEF_BONUS));
            }

            // Shield Mastery
            if (PDefender->getMod(xi::Mod::SHIELD_MASTERY_TP))
            {
                int32 stoneskinPower = 0;
                if (PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Stoneskin))
                {
                    stoneskinPower = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Stoneskin)->GetPower();
                }

                if (damage - stoneskinPower > 0)
                {
                    // If the attack was blocked and has shield mastery, add shield mastery TP bonus
                    // unblocked damage (before block but as if affected by phalanx) must be greater than zero
                    PDefender->addTP(PDefender->getMod(xi::Mod::SHIELD_MASTERY_TP));
                }
            }

            if (const auto PChar = dynamic_cast<CCharEntity*>(PDefender))
            {
                CItemEquipment* slotSub = PChar->getEquip(SLOT_SUB);
                if (slotSub && slotSub->IsShield())
                {
                    absorb = std::clamp(100 - slotSub->getShieldAbsorption(), 0, 100);
                }
            }

            // Reprisal
            if (damage > 0 && PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Reprisal))
            {
                // Reflect a portion of the blocked damage back. This is calculated before Stoneskin, Phalanx, Sentinel or Invincible
                CStatusEffect* reprisalEffect = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Reprisal);

                if (reprisalEffect != nullptr)
                {
                    float spikesBonus   = 1.0f + (PDefender->getMod(xi::Mod::REPRISAL_SPIKES_BONUS) / 100.0f);
                    int16 effectPower   = (int16)(reprisalEffect->GetPower() * spikesBonus);
                    int32 blockedDamage = (damage * (100 - absorb)) / 100;
                    int32 spikesDamage  = 0;

                    if (PDefender->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Invincible, xi::StatusEffect::Sentinel }))
                    {
                        blockedDamage = (baseDamage * (100.0f - absorb)) / 100.0f;
                    }

                    spikesDamage = blockedDamage * (effectPower / 100.0f);

                    // Set Reprisal spike damage
                    PDefender->setModifier(xi::Mod::SPIKES_DMG, spikesDamage);
                }
            }
            damage = (damage * absorb) / 100;
        }
    }

    if (damage > 0)
    {
        damage = std::max(damage - PDefender->getMod(xi::Mod::PHALANX), 0);

        damage = HandleStoneskin(PDefender, damage, attackType);
        HandleAfflatusMiseryDamage(PDefender, damage);
    }
    damage = std::clamp(damage, -99999, 99999);

    damage = CheckAndApplyDamageCap(damage, PDefender);

    // Scarlet Delirium: Updates status effect power with damage bonus
    battleutils::HandleScarletDelirium(PDefender, damage);

    int32 corrected = PDefender->takeDamage(damage, PAttacker, attackType, damageType);
    if (damage < 0)
    {
        damage = -corrected;
    }

    // Only claim a mob and if the allegiance is not PLAYER. This prevents mobs from calling ClaimMob on other mobs or themselves.
    if (PDefender->objtype == TYPE_MOB && PDefender->allegiance != PAttacker->allegiance)
    {
        battleutils::ClaimMob(PDefender, PAttacker);
    }

    if (damage > 0)
    {
        PDefender->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Damage);

        // Check for bind breaking
        BindBreakCheck(PAttacker, PDefender);

        switch (PDefender->objtype)
        {
            case TYPE_MOB:
                if (taChar == nullptr)
                {
                    static_cast<CMobEntity*>(PDefender)->PEnmityContainer->UpdateEnmityFromDamage(PAttacker, damage);
                }
                else
                {
                    static_cast<CMobEntity*>(PDefender)->PEnmityContainer->UpdateEnmityFromDamage(taChar, damage);
                }

                if (static_cast<CMobEntity*>(PDefender)->m_HiPCLvl < PAttacker->GetMLevel())
                {
                    static_cast<CMobEntity*>(PDefender)->m_HiPCLvl = PAttacker->GetMLevel();
                }

                // if the mob is charmed by player
                if (PDefender->PMaster != nullptr && dynamic_cast<const CCharEntity*>(PDefender->PMaster) != nullptr)
                {
                    static_cast<CPetEntity*>(PDefender)
                        ->loc.zone->UpdateEntityPacket(PDefender, ENTITY_UPDATE, UPDATE_COMBAT);

                    if (PAttacker->objtype == TYPE_MOB)
                    {
                        // charmed mob should lose enmity from normal attacks
                        static_cast<CMobEntity*>(PAttacker)->PEnmityContainer->UpdateEnmityFromAttack(PDefender, damage);
                    }
                }
                break;

            case TYPE_PET:
                static_cast<CPetEntity*>(PDefender)->loc.zone->UpdateEntityPacket(PDefender, ENTITY_UPDATE, UPDATE_COMBAT);

                if (PAttacker->objtype == TYPE_MOB)
                {
                    // pets should lose enmity from normal attacks
                    static_cast<CMobEntity*>(PAttacker)->PEnmityContainer->UpdateEnmityFromAttack(PDefender, damage);
                }
                break;
            case TYPE_PC:
                if (PAttacker->objtype == TYPE_MOB)
                {
                    if (isCovered)
                    {
                        static_cast<CMobEntity*>(PAttacker)->PEnmityContainer->UpdateEnmityFromCover(POriginalTarget, PDefender);
                    }
                    else
                    {
                        static_cast<CMobEntity*>(PAttacker)->PEnmityContainer->UpdateEnmityFromAttack(PDefender, damage);
                    }
                }
                break;
            default:
                break;
        }

        // try to interrupt spell if not a ranged attack and not blocked by Shield Mastery
        if (auto* PChar = dynamic_cast<CCharEntity*>(PDefender); (!isRanged) && !((isBlocked) && (PChar) && (charutils::hasTrait(PChar, xi::Trait::ShieldMastery))))
        {
            PDefender->TryHitInterrupt(PAttacker);
        }

        if (giveTPtoAttacker)
        {
            bool isZanshin = physicalAttackType == PHYSICAL_ATTACK_TYPE::ZANSHIN;

            int16 attackerTPReturn = CalculateTPFromDamageDealt(PAttacker, isZanshin, static_cast<SLOTTYPE>(slot));

            PAttacker->addTP((int16)(tpMultiplier * attackerTPReturn));
        }

        if (giveTPtoVictim)
        {
            int32 delay = 0;

            if (isRanged && dynamic_cast<const CCharEntity*>(PAttacker) != nullptr)
            {
                delay = GetBaseRangedDelay(PAttacker);
            }
            else
            {
                delay = GetBaseDelay(PAttacker);
            }

            int16 defenderTPReturn = CalculateTPFromDamageTaken(PAttacker, PDefender, damage, delay);

            PDefender->addTP((int16)(tpMultiplier * defenderTPReturn));
        }
    }
    else if (PDefender->objtype == TYPE_MOB)
    {
        static_cast<CMobEntity*>(PDefender)->PEnmityContainer->UpdateEnmityFromDamage(PAttacker, 0);
    }

    return damage;
}

/************************************************************************
 *                                                                       *
 *  Handle Damage from Weaponskills (dmg type reductions calced in lua)  *
 *                                                                       *
 ************************************************************************/

auto TakeWeaponskillDamage(CBattleEntity* PAttacker, CBattleEntity* PDefender, int32 damage, xi::AttackType attackType, xi::DamageType damageType, uint8 slot, bool primary, float tpMultiplier, uint16 bonusTP, float targetTPMultiplier) -> int32
{
    bool isRanged = (slot == SLOT_AMMO || slot == SLOT_RANGED);

    if (attackType == xi::AttackType::Physical &&
        PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::DefenseBoost) &&
        PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::DefenseBoost)->GetSubPower() != 0 &&
        infront(PAttacker->loc.p, PDefender->loc.p, PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::DefenseBoost)->GetSubPower()))
    {
        damage = 0;
    }

    // Handle damage nullification.
    const bool nullifiedRanged   = attackType == xi::AttackType::Ranged && xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_RANGED_DAMAGE);
    const bool nullifiedPhysical = attackType == xi::AttackType::Physical && xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_PHYSICAL_DAMAGE);
    if (nullifiedRanged || nullifiedPhysical)
    {
        damage = 0;
    }

    if (damage > 0)
    {
        damage = std::max(damage - PDefender->getMod(xi::Mod::PHALANX), 0);
        damage = HandleStoneskin(PDefender, damage, attackType);
    }

    if (!isRanged)
    {
        damage = getOverWhelmDamageBonus(PAttacker, PDefender, damage);
    }

    HandleAfflatusMiseryDamage(PDefender, damage);
    damage = std::clamp(damage, -99999, 99999);

    damage = CheckAndApplyDamageCap(damage, PDefender);

    int32 corrected = PDefender->takeDamage(damage, PAttacker, attackType, damageType);
    if (damage < 0)
    {
        damage = -corrected;
    }

    if (dynamic_cast<const CCharEntity*>(PAttacker) != nullptr)
    {
        battleutils::ClaimMob(PDefender, PAttacker);
    }

    int16 standbyTp = 0;

    if (damage > 0)
    {
        PDefender->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Damage);

        // Check for bind breaking
        BindBreakCheck(PAttacker, PDefender);

        switch (PDefender->objtype)
        {
            case TYPE_MOB:
                // if the mob is charmed by player
                if (PDefender->PMaster != nullptr && dynamic_cast<const CCharEntity*>(PDefender->PMaster) != nullptr)
                {
                    static_cast<CPetEntity*>(PDefender)
                        ->loc.zone->UpdateEntityPacket(PDefender, ENTITY_UPDATE, UPDATE_COMBAT);
                }

                if (static_cast<CMobEntity*>(PDefender)->m_HiPCLvl < PAttacker->GetMLevel())
                {
                    static_cast<CMobEntity*>(PDefender)->m_HiPCLvl = PAttacker->GetMLevel();
                }

                break;

            case TYPE_PET:
                static_cast<CPetEntity*>(PDefender)->loc.zone->UpdateEntityPacket(PDefender, ENTITY_UPDATE, UPDATE_COMBAT);
                break;

            default:
                break;
        }

        // try to interrupt spell
        PDefender->TryHitInterrupt(PAttacker);

        int16 baseTp = 0;

        // Add tp to attacker
        if (primary)
        // Calculate TP Return from WS
        {
            int16 baseTp = CalculateTPFromDamageDealt(PAttacker, false, static_cast<SLOTTYPE>(slot));

            standbyTp = bonusTP + (int16)((tpMultiplier * baseTp));
        }

        // Add TP to defender
        int32 delay = 0;

        if (isRanged)
        {
            delay = GetBaseRangedDelay(PAttacker);
        }
        else
        {
            delay = GetBaseDelay(PAttacker);
        }

        baseTp = CalculateTPFromDamageTaken(PAttacker, PDefender, damage, delay);

        PDefender->addTP((int16)(tpMultiplier * targetTPMultiplier * baseTp));
    }
    else if (PDefender->objtype == TYPE_MOB)
    {
        static_cast<CMobEntity*>(PDefender)->PEnmityContainer->UpdateEnmityFromDamage(PAttacker, 0);
    }

    // Apply TP
    PAttacker->addTP(std::max((PAttacker->getMod(xi::Mod::SAVETP)), standbyTp));

    // Remove Hagakure Effect if present
    if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Hagakure))
    {
        PAttacker->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Hagakure);
    }

    return damage;
}

/************************************************************************
 *                                                                       *
 *  Handle Damage from Spells (dmg type reductions calced in lua)        *
 *                                                                       *
 ************************************************************************/

void TakeSpellDamage(CBattleEntity* PDefender, CBattleEntity* PAttacker, CSpell* PSpell, int32 damage, xi::AttackType attackType, xi::DamageType damageType)
{
    // Scarlet Delirium: Updates status effect power with damage bonus
    battleutils::HandleScarletDelirium(PDefender, damage);

    PDefender->takeDamage(damage, PAttacker, attackType, damageType);

    // Remove effects from damage
    if (PSpell->canTargetEnemy() && damage > 0)
    {
        PDefender->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Damage);

        // Check for bind breaking
        BindBreakCheck(PAttacker, PDefender);

        // Add TP for damaging spells (Only player chars who have the Occult Accumen trait)
        auto spellTpFunc = lua["xi"]["combat"]["tp"]["calculateSpellTP"];
        if (spellTpFunc.valid())
        {
            PAttacker->addTP(spellTpFunc(PAttacker, PSpell));
        }

        // Targets of damaging spells gain TP
        auto tpGainFunc = lua["xi"]["combat"]["tp"]["calculateTPGainOnMagicalDamage"];
        if (tpGainFunc.valid())
        {
            PDefender->addTP(tpGainFunc(PAttacker, PDefender, damage));
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Handle Damage from Swipe/Lunge (dmg type reductions calced in lua)   *
 *                                                                       *
 ************************************************************************/

auto TakeSwipeLungeDamage(CBattleEntity* PDefender, CBattleEntity* PAttacker, int32 damage, xi::AttackType attackType, xi::DamageType damageType) -> int32
{
    damage = CheckAndApplyDamageCap(damage, PDefender);

    PDefender->takeDamage(damage, PAttacker, attackType, damageType);

    // Remove effects from damage
    if (damage > 0)
    {
        PDefender->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Damage);
        // Check for bind breaking
        BindBreakCheck(PAttacker, PDefender);

        // Do targets get TP?
    }

    return damage;
}

/************************************************************************
 *                                                                       *
 *  Calculate Probability attack will hit (20% min - 95~99% max cap)     *
 *  attackNumber: 0=main, 1=sub, 2=kick                                  *
 *                                                                       *
 ************************************************************************/

auto GetHitRateEx(CBattleEntity* PAttacker, CBattleEntity* PDefender, uint8 attackNumber,
                  int16 offsetAccuracy) -> uint8 // subWeaponAttack is for calculating acc of dual wielded sub weapon
{
    int32 hitrate = 75;

    bool hasSneakAttack      = PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::SneakAttack);
    bool hasTrickAttack      = PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::TrickAttack);
    bool isBehind            = behind(PAttacker->loc.p, PDefender->loc.p, 64);
    bool hasAssassin         = PAttacker->hasTrait(xi::Trait::Assassin);
    bool hasValidSneakAttack = hasSneakAttack && isBehind;
    bool hasValidTrickAttack = hasTrickAttack && hasAssassin;

    if (hasValidSneakAttack || (hasValidTrickAttack && getAvailableTrickAttackChar(PAttacker, PDefender)))
    {
        hitrate = 100; // Attack with SA active or TA/Assassin cannot miss
    }
    else
    {
        double luaHitRate = luautils::callGlobal<double>("xi.combat.physicalHitRate.getPhysicalHitRate", PAttacker, PDefender, offsetAccuracy, attackNumber, false);

        hitrate = std::floor<uint8>(luaHitRate * 100);
    }
    return static_cast<uint8>(hitrate);
}

auto GetHitRate(CBattleEntity* PAttacker, CBattleEntity* PDefender) -> uint8
{
    return GetHitRateEx(PAttacker, PDefender, 0, 0); // assume attack 0(main)
}

auto GetHitRate(CBattleEntity* PAttacker, CBattleEntity* PDefender, uint8 attackNumber) -> uint8
{
    return GetHitRateEx(PAttacker, PDefender, attackNumber, 0);
}

auto GetHitRate(CBattleEntity* PAttacker, CBattleEntity* PDefender, uint8 attackNumber, int16 offsetAccuracy) -> uint8
{
    return GetHitRateEx(PAttacker, PDefender, attackNumber, offsetAccuracy);
}

/************************************************************************
 *                                                                       *
 *  Calculate Crit Hit Rate                                              *
 *                                                                       *
 ************************************************************************/

auto GetCritHitRate(CBattleEntity* PAttacker, CBattleEntity* PDefender, bool ignoreSneakTrickAttack, SLOTTYPE weaponSlot) -> uint8
{
    int32 critHitRate = 5;
    if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::MightyStrikes, 0) ||
        PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::MightyStrikes))
    {
        return 100;
    }
    else if (dynamic_cast<const CCharEntity*>(PAttacker) != nullptr && (!ignoreSneakTrickAttack) && PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::SneakAttack))
    {
        const bool targetDoubted = PAttacker->GetMJob() == xi::Job::THF && PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Doubt);
        const bool isUnseen      = behind(PAttacker->loc.p, PDefender->loc.p, 64) || PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Hide);
        if (targetDoubted || isUnseen)
        {
            critHitRate = 100;
        }
    }
    else if (auto* PChar = dynamic_cast<CCharEntity*>(PAttacker); PChar && PAttacker->GetMJob() == xi::Job::THF && charutils::hasTrait(PChar, xi::Trait::Assassin) &&
                                                                  (!ignoreSneakTrickAttack) && PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::TrickAttack))
    {
        CBattleEntity* taChar = battleutils::getAvailableTrickAttackChar(PAttacker, PDefender);
        if (taChar != nullptr)
        {
            critHitRate = 100;
        }
    }
    else
    {
        // apply merit mods and traits
        if (auto* PCharAttacker = dynamic_cast<CCharEntity*>(PAttacker))
        {
            critHitRate += PCharAttacker->PMeritPoints->GetMeritValue(xi::Merit::CritHitRate, PCharAttacker);

            // Add Fencer crit hit rate
            CItemWeapon*    PMain      = dynamic_cast<CItemWeapon*>(PCharAttacker->m_Weapons[SLOT_MAIN]);
            CItemEquipment* PSub       = PCharAttacker->getEquip(SLOT_SUB);
            CItemWeapon*    PSubWeapon = dynamic_cast<CItemWeapon*>(PCharAttacker->m_Weapons[SLOT_SUB]);

            if (PMain && !PMain->isTwoHanded() && !PMain->isHandToHand() &&
                (!PSub || (PSubWeapon && PSubWeapon->getSkillType() == xi::SkillType::None) || PSub->IsShield()))
            {
                critHitRate += PCharAttacker->getMod(xi::Mod::FENCER_CRITHITRATE);
            }
        }

        if (auto* PChar = dynamic_cast<CCharEntity*>(PDefender))
        {
            critHitRate -= PChar->PMeritPoints->GetMeritValue(xi::Merit::EnemyCritRate, PChar);
        }

        // Check for Innin crit rate bonus from behind target
        if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Innin) && behind(PAttacker->loc.p, PDefender->loc.p, 64))
        {
            critHitRate += PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Innin)->GetPower();
        }
        // Check for Yonin enemy crit rate reduction while in front of target
        if (PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Yonin) && infront(PDefender->loc.p, PAttacker->loc.p, 64))
        {
            critHitRate -= PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Yonin)->GetPower();
        }

        critHitRate += GetDexCritBonus(PAttacker, PDefender);
        critHitRate += PAttacker->getMod(xi::Mod::CRITHITRATE);
        critHitRate -= PDefender->getMod(xi::Mod::CRITICAL_HIT_EVASION); // Similar to merits. However, it can be possitive or negative. When mod is negative, it raises crit-hit-rate.

        // need to check for mods that only impact attacks with a specific weapon (like Senjuinrikio)
        if (auto* player = dynamic_cast<CCharEntity*>(PAttacker))
        {
            auto* weapon = dynamic_cast<CItemWeapon*>(player->getEquip(weaponSlot));
            if (weapon && weapon->getModifier(xi::Mod::CRITHITRATE_ONLY_WEP) > 0)
            {
                critHitRate += weapon->getModifier(xi::Mod::CRITHITRATE_ONLY_WEP);
            }
        }

        critHitRate = std::clamp(critHitRate, 0, 100);
    }
    return (uint8)critHitRate;
}

auto GetDexCritBonus(CBattleEntity* PAttacker, CBattleEntity* PDefender) -> int8
{
    // https://www.bg-wiki.com/bg/Critical_Hit_Rate
    int32 attackerDex = PAttacker->DEX();
    int32 defenderAgi = PDefender->AGI();
    int32 dDex        = attackerDex - defenderAgi;
    // only care for values between 0 and 50
    int32 dDexClamp = std::clamp(dDex, 0, 50);

    // Default to +0 crit rate for a delta of 0-6
    int32 critRate = 0;
    if (dDexClamp > 39)
    {
        // 40-50: (dDEX-35)
        critRate = dDexClamp - 35;
    }
    else if (dDexClamp > 29)
    {
        // 30-39: +4
        critRate = 4;
    }
    else if (dDexClamp > 19)
    {
        // 20-29: +3
        critRate = 3;
    }
    else if (dDexClamp > 13)
    {
        // 14-19: +2
        critRate = 2;
    }
    else if (dDexClamp > 6)
    {
        critRate = 1;
    }

    // Crit rate delta from stats caps at 15
    return std::min(critRate, 15);
}

/************************************************************************
 *                                                                       *
 *  Calculate Ranged Crit Hit Rate                                       *
 *                                                                       *
 ************************************************************************/

auto GetRangedCritHitRate(CBattleEntity* PAttacker, CBattleEntity* PDefender) -> uint8
{
    int32 critHitRate = 5;
    // apply merit mods and traits
    if (auto* PCharAttacker = dynamic_cast<CCharEntity*>(PAttacker))
    {
        critHitRate += PCharAttacker->PMeritPoints->GetMeritValue(xi::Merit::CritHitRate, PCharAttacker);
    }

    if (auto* PChar = dynamic_cast<CCharEntity*>(PDefender))
    {
        critHitRate -= PChar->PMeritPoints->GetMeritValue(xi::Merit::EnemyCritRate, PChar);
    }

    // Check for Innin crit rate bonus from behind target
    if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Innin) && behind(PAttacker->loc.p, PDefender->loc.p, 64))
    {
        critHitRate += PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Innin)->GetPower();
    }
    // Check for Yonin enemy crit rate reduction while in front of target
    if (PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Yonin) && infront(PDefender->loc.p, PAttacker->loc.p, 64))
    {
        critHitRate -= PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Yonin)->GetPower();
    }

    // Check for Mighty Strikes since Ranged Attacks do not get the crit bonus
    critHitRate += PAttacker->getMod(xi::Mod::CRITHITRATE) - (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::MightyStrikes) ? 100 : 0);

    critHitRate += GetAGICritBonus(PAttacker, PDefender);
    critHitRate -= PDefender->getMod(xi::Mod::CRITICAL_HIT_EVASION); // Similar to merits. However, it can be possitive or negative. When mod is negative, it raises crit-hit-rate.
    critHitRate = std::clamp(critHitRate, 0, 100);

    return (uint8)critHitRate;
}

auto GetAGICritBonus(CBattleEntity* PAttacker, CBattleEntity* PDefender) -> int8
{
    // https://www.bg-wiki.com/bg/Critical_Hit_Rate
    int32 attackerAgi = PAttacker->AGI();
    int32 defenderAgi = PDefender->AGI();
    int32 dAgi        = attackerAgi - defenderAgi;
    // Only consider positive dAgi
    int32 dAgiPositive = std::max(0, dAgi);

    int32 critRate = dAgiPositive / 10;

    return critRate;
}

/************************************************************************
 *                                                                       *
 *   Formula for calculating damage ratio                                *
 *                                                                       *
 ************************************************************************/

auto GetDamageRatio(CBattleEntity* PAttacker, CBattleEntity* PDefender, bool isCritical, float bonusAttPercent, xi::SkillType weaponType, SLOTTYPE weaponSlot, bool isCannonball) -> float
{
    float pDIF = 1.0f;

    auto levelCorrectionFunc = lua["xi"]["data"]["levelCorrection"]["isLevelCorrectedZone"];
    auto meleePDIFFunc       = lua["xi"]["combat"]["physical"]["calculateMeleePDIF"];

    if (meleePDIFFunc.valid() && levelCorrectionFunc.valid())
    {
        auto levelCorrectionResult = levelCorrectionFunc(PAttacker);
        if (!levelCorrectionResult.valid())
        {
            sol::error err = levelCorrectionResult;
            ShowError("battleutils::GetDamageRatio(): %s", err.what());
            return pDIF;
        }

        auto meleePDIFFuncResult = meleePDIFFunc(PAttacker, PDefender, weaponType, bonusAttPercent, isCritical, levelCorrectionResult.get<bool>(0), false, 0.0, false, weaponSlot, false);
        if (!meleePDIFFuncResult.valid())
        {
            sol::error err = meleePDIFFuncResult;
            ShowError("battleutils::GetDamageRatio(): %s", err.what());
            return pDIF;
        }
        pDIF = meleePDIFFuncResult.get<float>(0);
    }
    else
    {
        ShowError("battleutils::GetDamageRatio() failed to run lua calls");
    }

    return std::max(pDIF, 0.f);
}

/************************************************************************
 *                                                                       *
 *   Formula for Strength                                                *
 *                                                                       *
 ************************************************************************/

auto GetFSTR(CBattleEntity* PAttacker, CBattleEntity* PDefender, uint8 SlotID) -> int32
{
    int32 fSTR = 0;

    if (SlotID == SLOT_RANGED || SlotID == SLOT_AMMO)
    {
        fSTR = luautils::callGlobal<int32>("xi.combat.physical.calculateRangedStatFactor", PAttacker, PDefender);
    }
    else if (SlotID == SLOT_MAIN || SlotID == SLOT_SUB)
    {
        fSTR = luautils::callGlobal<int32>("xi.combat.physical.calculateMeleeStatFactor", PAttacker, PDefender);
    }
    else
    {
        ShowError("battleutils::GetFSTR() failed to run lua calls");
    }

    return fSTR;
}

/************************************************************************
 *                                                                       *
 *  Multihit calculator                                                  *
 *                                                                       *
 ************************************************************************/

auto getHitCount(uint8 hits) -> uint8
{
    uint8 distribution = xirand::GetRandomNumber(100);
    uint8 num          = 1;

    switch (hits)
    {
        case 0:
        case 1:
            break;
        case 2: // cdf = 55,100
            if (distribution < 55)
            {
                break;
            }
            else
            {
                num += 1;
                break;
            }
        case 3: // cdf = 30,80,100
            if (distribution < 30)
            {
                break;
            }
            else if (distribution < 80)
            {
                num += 1;
                break;
            }
            else
            {
                num += 2;
                break;
            }
        case 4: // cdf = 20,50,80,100
            if (distribution < 20)
            {
                break;
            }
            else if (distribution < 50)
            {
                num += 1;
                break;
            }
            else if (distribution < 80)
            {
                num += 2;
                break;
            }
            else
            {
                num += 3;
                break;
            }
        case 5: // cdf = 10,30,60,90,100
            if (distribution < 10)
            {
                break;
            }
            else if (distribution < 30)
            {
                num += 1;
                break;
            }
            else if (distribution < 60)
            {
                num += 2;
                break;
            }
            else if (distribution < 90)
            {
                num += 3;
                break;
            }
            else
            {
                num += 4;
                break;
            }
        case 6: // cdf = 10,30,50,70,90,100
            if (distribution < 10)
            {
                break;
            }
            else if (distribution < 30)
            {
                num += 1;
                break;
            }
            else if (distribution < 50)
            {
                num += 2;
                break;
            }
            else if (distribution < 70)
            {
                num += 3;
                break;
            }
            else if (distribution < 90)
            {
                num += 4;
                break;
            }
            else
            {
                num += 5;
                break;
            }
        case 7: // cdf = 5,20,45,70,85,95,100
            if (distribution < 5)
            {
                break;
            }
            else if (distribution < 20)
            {
                num += 1;
                break;
            }
            else if (distribution < 45)
            {
                num += 2;
                break;
            }
            else if (distribution < 70)
            {
                num += 3;
                break;
            }
            else if (distribution < 85)
            {
                num += 4;
                break;
            }
            else if (distribution < 95)
            {
                num += 5;
                break;
            }
            else
            {
                num += 6;
                break;
            }
        case 8: // cdf = 5,20,45,70,85,95,98,100
            if (distribution < 5)
            {
                break;
            }
            else if (distribution < 20)
            {
                num += 1;
                break;
            }
            else if (distribution < 45)
            {
                num += 2;
                break;
            }
            else if (distribution < 70)
            {
                num += 3;
                break;
            }
            else if (distribution < 85)
            {
                num += 4;
                break;
            }
            else if (distribution < 95)
            {
                num += 5;
                break;
            }
            else if (distribution < 98)
            {
                num += 6;
                break;
            }
            else
            {
                num += 7;
                break;
            }
    }
    return std::min<uint8>(num, 8); // No more than eight hits per attack
}

/************************************************************************
 *                                                                       *
 *  The ecosystem a given ecosystem preys on, or Unclassified.           *
 *                                                                       *
 ************************************************************************/

auto GetEcosystemStrongAgainst(const xi::Ecosystem ecosystem) -> xi::Ecosystem
{
    // Cached from entity_correlation.lua, since aggro checks it per target.
    static const auto strongAgainst = []() -> std::array<xi::Ecosystem, 256>
    {
        auto table = std::array<xi::Ecosystem, 256>{};
        table.fill(xi::Ecosystem::Unclassified);

        const auto dataTable = lua["xi"]["data"]["entityCorrelation"]["dataTable"].get<sol::optional<sol::table>>();
        if (!dataTable.has_value())
        {
            ShowWarning("entityCorrelation.dataTable is missing. Ecosystem correlation is disabled.");
            return table;
        }

        for (const auto& [key, value] : dataTable.value())
        {
            if (!key.is<uint32>() || !value.is<sol::table>())
            {
                continue;
            }

            const auto index = key.as<uint32>();
            if (index >= table.size())
            {
                continue;
            }

            // Column 1 of the row is STRONG_AGAINST, and is nil for anything with no correlation.
            const auto preysOn = value.as<sol::table>().get<sol::optional<uint32>>(1);
            if (preysOn.has_value() && preysOn.value() < table.size())
            {
                table[index] = static_cast<xi::Ecosystem>(preysOn.value());
            }
        }

        return table;
    }();

    return strongAgainst[std::to_underlying(ecosystem)];
}

// hasso zanshin and seigan counters use (25 + ZANSHIN_CAP)% of the zanshin rate
auto GetCappedZanshinRate(CBattleEntity* PEntity) -> uint16
{
    const int32 zanshin = std::clamp(PEntity->getMod(xi::Mod::ZANSHIN) + GetMeritValue(PEntity, xi::Merit::ZanshinAttackRate), 0, 100);
    const int32 cap     = std::max(0, 25 + PEntity->getMod(xi::Mod::ZANSHIN_CAP));

    return static_cast<uint16>(zanshin * cap / 100);
}

/************************************************************************
 *                                                                       *
 *  Chance paralysis will cause you to be paralyzed                      *
 *                                                                       *
 ************************************************************************/

auto IsParalyzed(CBattleEntity* PAttacker) -> bool
{
    return (xirand::GetRandomNumber(100) < PAttacker->getMod(xi::Mod::PARALYZE));
}

/************************************************************************
 *                                                                       *
 *  Chance Shadows (Blink/Utsusemi) will proc                            *
 *                                                                       *
 ************************************************************************/

auto IsAbsorbByShadow(CBattleEntity* PDefender, CBattleEntity* PAttacker) -> bool
{
    // utsus always overwrites blink, so if utsus>0 then we know theres no blink.
    uint16  Shadow    = PDefender->getMod(xi::Mod::UTSUSEMI);
    xi::Mod modShadow = xi::Mod::UTSUSEMI;
    if (Shadow == 0)
    {
        Shadow    = PDefender->getMod(xi::Mod::BLINK);
        modShadow = xi::Mod::BLINK;
        // random chance, assume 80% proc
        if (xirand::GetRandomNumber(100) < 20)
        {
            return false;
        }
    }

    if (Shadow > 0)
    {
        PDefender->setModifier(modShadow, --Shadow);

        if (auto* PChar = dynamic_cast<CCharEntity*>(PDefender))
        {
            PChar->setPersist(CharPersist::Effects);
        }

        // player loses 25 CE every time an attack is absorbed by an utsusemi shadow
        if (xi::Mod::UTSUSEMI == modShadow && dynamic_cast<const CCharEntity*>(PDefender) != nullptr)
        {
            if (auto* PMob = dynamic_cast<CMobEntity*>(PAttacker))
            {
                PMob->PEnmityContainer->UpdateEnmity(PDefender, -25, 0);
            }
        }

        if (Shadow == 0)
        {
            switch (modShadow)
            {
                case xi::Mod::UTSUSEMI:
                    PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::CopyImage);
                    break;
                case xi::Mod::BLINK:
                    PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Blink);
                    break;
                default:
                    break;
            }
        }
        else if (Shadow < 4 && xi::Mod::UTSUSEMI == modShadow)
        {
            if (dynamic_cast<const CCharEntity*>(PDefender) != nullptr)
            {
                CStatusEffect* PStatusEffect = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::CopyImage);

                if (PStatusEffect != nullptr)
                {
                    uint16 icon = static_cast<uint16>(xi::StatusEffect::CopyImage3);
                    switch (Shadow)
                    {
                        case 1:
                            icon = static_cast<uint16>(xi::StatusEffect::CopyImage);
                            break;
                        case 2:
                            icon = static_cast<uint16>(xi::StatusEffect::CopyImage2);
                            break;
                    }
                    PStatusEffect->SetIcon(icon);
                    PDefender->StatusEffectContainer->UpdateStatusIcons();
                }
            }
        }
        return true;
    }

    return false;
}

/************************************************************************
 *                                                                       *
 *  Intimidation from Killer Effects (chance to intimidate)              *
 *                                                                       *
 ************************************************************************/

auto IsIntimidated(CBattleEntity* PAttacker, CBattleEntity* PDefender) -> bool
{
    // cannot intimidate yourself!
    if (PAttacker == PDefender)
    {
        return false;
    }

    int16 KillerEffect = 0;

    switch (PAttacker->m_EcoSystem)
    {
        case xi::Ecosystem::Amorph:
            KillerEffect = PDefender->getMod(xi::Mod::AMORPH_KILLER);
            break;
        case xi::Ecosystem::Aquan:
            KillerEffect = PDefender->getMod(xi::Mod::AQUAN_KILLER);
            break;
        case xi::Ecosystem::Arcana:
            KillerEffect = PDefender->getMod(xi::Mod::ARCANA_KILLER);
            break;
        case xi::Ecosystem::Beast:
            KillerEffect = PDefender->getMod(xi::Mod::BEAST_KILLER);
            break;
        case xi::Ecosystem::Bird:
            KillerEffect = PDefender->getMod(xi::Mod::BIRD_KILLER);
            break;
        case xi::Ecosystem::Demon:
            KillerEffect = PDefender->getMod(xi::Mod::DEMON_KILLER);
            break;
        case xi::Ecosystem::Dragon:
            KillerEffect = PDefender->getMod(xi::Mod::DRAGON_KILLER);
            break;
        case xi::Ecosystem::Empty:
            KillerEffect = PDefender->getMod(xi::Mod::EMPTY_KILLER);
            break;
        case xi::Ecosystem::Humanoid:
            KillerEffect = PDefender->getMod(xi::Mod::HUMANOID_KILLER);
            break;
        case xi::Ecosystem::Lizard:
            KillerEffect = PDefender->getMod(xi::Mod::LIZARD_KILLER);
            break;
        case xi::Ecosystem::Luminion:
            KillerEffect = PDefender->getMod(xi::Mod::LUMINION_KILLER);
            break;
        case xi::Ecosystem::Luminian:
            KillerEffect = PDefender->getMod(xi::Mod::LUMINIAN_KILLER);
            break;
        case xi::Ecosystem::Plantoid:
            KillerEffect = PDefender->getMod(xi::Mod::PLANTOID_KILLER);
            break;
        case xi::Ecosystem::Undead:
            KillerEffect = PDefender->getMod(xi::Mod::UNDEAD_KILLER);
            break;
        case xi::Ecosystem::Vermin:
            KillerEffect = PDefender->getMod(xi::Mod::VERMIN_KILLER);
            break;
        default:
            break;
    }

    // Add intimidation rate from Bully
    if (CStatusEffect* PDoubtEffect = PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Doubt))
    {
        KillerEffect += PDoubtEffect->GetPower();
    }

    // Add intimidation rate from Intimidate status effect
    if (CStatusEffect* PIntimidateEffect = PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Intimidate))
    {
        KillerEffect += PIntimidateEffect->GetPower();
    }

    return (xirand::GetRandomNumber(100) < KillerEffect);
}

/************************************************************************
 *                                                                       *
 *  Get SkillChain Effect                                                *
 *                                                                       *
 ************************************************************************/

auto GetSkillchainSubeffect(const xi::SkillchainType skillchain) -> ActionProcSkillChain
{
    if (skillchain < xi::SkillchainType::None || skillchain > xi::SkillchainType::DarknessIi)
    {
        ShowWarning("battleutils::GetSkillchainSubeffect() - Invalid Element passed to function.");
        return ActionProcSkillChain::None;
    }

    static constexpr ActionProcSkillChain effects[] = {
        ActionProcSkillChain::None,          // None
        ActionProcSkillChain::Transfixion,   // Transfixion
        ActionProcSkillChain::Compression,   // Compression
        ActionProcSkillChain::Liquefaction,  // Liquefaction
        ActionProcSkillChain::Scission,      // Scission
        ActionProcSkillChain::Reverberation, // Reverberation
        ActionProcSkillChain::Detonation,    // Detonation
        ActionProcSkillChain::Induration,    // Induration
        ActionProcSkillChain::Impaction,     // Impaction
        ActionProcSkillChain::Gravitation,   // Gravitation
        ActionProcSkillChain::Distortion,    // Distortion
        ActionProcSkillChain::Fusion,        // Fusion
        ActionProcSkillChain::Fragmentation, // Fragmentation
        ActionProcSkillChain::Light,         // Light
        ActionProcSkillChain::Darkness,      // Darkness
        ActionProcSkillChain::Light,         // LightIi
        ActionProcSkillChain::Darkness,      // DarknessIi
    };

    return effects[std::to_underlying(skillchain)];
}

auto GetSkillchainTier(xi::SkillchainType skillchain) -> uint8
{
    if (skillchain < xi::SkillchainType::None || skillchain > xi::SkillchainType::DarknessIi)
    {
        ShowWarning("battleutils::GetSkillchainTier() - Invalid Element passed to function.");
        return 0;
    }

    static const uint8 tiers[] = {
        0, // None
        1, // Transfixion
        1, // Compression
        1, // Liquefaction
        1, // Scission
        1, // Reverberation
        1, // Detonation
        1, // Induration
        1, // Impaction
        2, // Gravitation
        2, // Distortion
        2, // Fusion
        2, // Fragmentation
        3, // Light
        3, // Darkness
        4, // LightIi
        4, // DarknessIi
    };

    return tiers[std::to_underlying(skillchain)];
}

static const std::map<std::pair<xi::SkillchainType, xi::SkillchainType>, xi::SkillchainType> skillchain_map = {
    // Level 3 Pairs
    { { xi::SkillchainType::Light, xi::SkillchainType::Light }, xi::SkillchainType::LightIi },
    { { xi::SkillchainType::Darkness, xi::SkillchainType::Darkness }, xi::SkillchainType::DarknessIi },

    // Level 2 Pairs
    { { xi::SkillchainType::Distortion, xi::SkillchainType::Gravitation }, xi::SkillchainType::Darkness },
    { { xi::SkillchainType::Fragmentation, xi::SkillchainType::Gravitation }, xi::SkillchainType::Fragmentation },

    { { xi::SkillchainType::Gravitation, xi::SkillchainType::Distortion }, xi::SkillchainType::Darkness },
    { { xi::SkillchainType::Fusion, xi::SkillchainType::Distortion }, xi::SkillchainType::Fusion },

    { { xi::SkillchainType::Gravitation, xi::SkillchainType::Fusion }, xi::SkillchainType::Gravitation },
    { { xi::SkillchainType::Fragmentation, xi::SkillchainType::Fusion }, xi::SkillchainType::Light },

    { { xi::SkillchainType::Distortion, xi::SkillchainType::Fragmentation }, xi::SkillchainType::Distortion },
    { { xi::SkillchainType::Fusion, xi::SkillchainType::Fragmentation }, xi::SkillchainType::Light },

    // Level 1 Pairs > Level 2 Skillchain

    { { xi::SkillchainType::Scission, xi::SkillchainType::Transfixion }, xi::SkillchainType::Distortion },
    { { xi::SkillchainType::Impaction, xi::SkillchainType::Liquefaction }, xi::SkillchainType::Fusion },
    { { xi::SkillchainType::Compression, xi::SkillchainType::Detonation }, xi::SkillchainType::Gravitation },
    { { xi::SkillchainType::Reverberation, xi::SkillchainType::Induration }, xi::SkillchainType::Fragmentation },

    // Level 1 Pairs
    { { xi::SkillchainType::Compression, xi::SkillchainType::Transfixion }, xi::SkillchainType::Compression },
    { { xi::SkillchainType::Reverberation, xi::SkillchainType::Transfixion }, xi::SkillchainType::Reverberation },

    { { xi::SkillchainType::Transfixion, xi::SkillchainType::Compression }, xi::SkillchainType::Transfixion },
    { { xi::SkillchainType::Detonation, xi::SkillchainType::Compression }, xi::SkillchainType::Detonation },

    { { xi::SkillchainType::Scission, xi::SkillchainType::Liquefaction }, xi::SkillchainType::Scission },

    { { xi::SkillchainType::Liquefaction, xi::SkillchainType::Scission }, xi::SkillchainType::Liquefaction },
    { { xi::SkillchainType::Reverberation, xi::SkillchainType::Scission }, xi::SkillchainType::Reverberation },
    { { xi::SkillchainType::Detonation, xi::SkillchainType::Scission }, xi::SkillchainType::Detonation },

    { { xi::SkillchainType::Induration, xi::SkillchainType::Reverberation }, xi::SkillchainType::Induration },
    { { xi::SkillchainType::Impaction, xi::SkillchainType::Reverberation }, xi::SkillchainType::Impaction },

    { { xi::SkillchainType::Scission, xi::SkillchainType::Detonation }, xi::SkillchainType::Scission },

    { { xi::SkillchainType::Compression, xi::SkillchainType::Induration }, xi::SkillchainType::Compression },
    { { xi::SkillchainType::Impaction, xi::SkillchainType::Induration }, xi::SkillchainType::Impaction },

    { { xi::SkillchainType::Liquefaction, xi::SkillchainType::Impaction }, xi::SkillchainType::Liquefaction },
    { { xi::SkillchainType::Detonation, xi::SkillchainType::Impaction }, xi::SkillchainType::Detonation }
};

auto FormSkillchain(const std::list<xi::SkillchainType>& resonance, const std::list<xi::SkillchainType>& skill) -> xi::SkillchainType
{
    for (const auto& resonance_element : resonance)
    {
        for (const auto& skill_element : skill)
        {
            if (auto skillchain = skillchain_map.find({ skill_element, resonance_element }); skillchain != skillchain_map.end())
            {
                return skillchain->second;
            }
        }
    }
    return xi::SkillchainType::None;
}

auto GetSkillChainEffect(const CBattleEntity* PDefender, uint8 primary, uint8 secondary, uint8 tertiary) -> ActionProcSkillChain
{
    CStatusEffect*     PSCEffect           = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain, 0);
    CStatusEffect*     PCBEffect           = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Chainbound, 0);
    xi::SkillchainType skillchain          = xi::SkillchainType::None;
    const auto         combined_properties = primary | (secondary << 4) | (tertiary << 8);

    if (PSCEffect == nullptr && PCBEffect == nullptr)
    {
        // No effect exists, apply an effect using the weaponskill ID as the power with a tier of 0.
        PDefender->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::Skillchain, 0, combined_properties, 0s, 10s, 0, 0, 0);
        return ActionProcSkillChain::None;
    }

    std::list<xi::SkillchainType>       resonanceProperties;
    const std::list<xi::SkillchainType> skillProperties = { static_cast<xi::SkillchainType>(primary), static_cast<xi::SkillchainType>(secondary), static_cast<xi::SkillchainType>(tertiary) };

    // Chainbound active on target
    if (PCBEffect)
    {
        if (PCBEffect->GetStartTime() + 2s < timer::now())
        {
            // Konzen-Ittai
            if (PCBEffect->GetPower() > 1)
            {
                resonanceProperties.emplace_back(xi::SkillchainType::Light);
                resonanceProperties.emplace_back(xi::SkillchainType::Darkness);
                resonanceProperties.emplace_back(xi::SkillchainType::Gravitation);
                resonanceProperties.emplace_back(xi::SkillchainType::Fragmentation);
                resonanceProperties.emplace_back(xi::SkillchainType::Distortion);
                resonanceProperties.emplace_back(xi::SkillchainType::Fusion);
            }
            resonanceProperties.emplace_back(xi::SkillchainType::Liquefaction);
            resonanceProperties.emplace_back(xi::SkillchainType::Induration);
            resonanceProperties.emplace_back(xi::SkillchainType::Reverberation);
            resonanceProperties.emplace_back(xi::SkillchainType::Impaction);
            resonanceProperties.emplace_back(xi::SkillchainType::Compression);

            skillchain = FormSkillchain(resonanceProperties, skillProperties);
        }
        PDefender->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::Skillchain, 0, combined_properties, 0s, 10s, 0, 0, 0);
        PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Chainbound);
        PSCEffect = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Skillchain, 0);
    }
    // Previous effect exists
    else if (PSCEffect && PSCEffect->GetStartTime() + 3s < timer::now())
    {
        if (PSCEffect->GetTier() == 0)
        {
            if (!PSCEffect->GetPower())
            {
                ShowWarning("PSCEffect Power was 0.");
                return ActionProcSkillChain::None;
            }

            // Previous effect is an opening effect, meaning the power is
            // actually the ID of the opening weaponskill.  We need all 3
            // of the possible skillchain properties on the initial link.
            const auto properties = PSCEffect->GetPower();
            resonanceProperties.emplace_back(static_cast<xi::SkillchainType>(properties & 0b1111));
            resonanceProperties.emplace_back(static_cast<xi::SkillchainType>((properties >> 4) & 0b1111));
            resonanceProperties.emplace_back(static_cast<xi::SkillchainType>((properties >> 8) & 0b1111));
            skillchain = FormSkillchain(resonanceProperties, skillProperties);
        }
        else
        {
            // Previous effect is not an opening effect, meaning the power is
            // The skill chain ID resonating.
            resonanceProperties.emplace_back(static_cast<xi::SkillchainType>(PSCEffect->GetPower()));
            skillchain = FormSkillchain(resonanceProperties, skillProperties);
        }
    }

    if (!PSCEffect)
    {
        return ActionProcSkillChain::None;
    }

    if (skillchain != xi::SkillchainType::None)
    {
        PSCEffect->SetStartTime(timer::now());
        PSCEffect->SetDuration(PSCEffect->GetDuration() - 1s);
        PSCEffect->SetTier(GetSkillchainTier(skillchain));
        PSCEffect->SetPower(std::to_underlying(skillchain));
        PSCEffect->SetSubPower(std::min(PSCEffect->GetSubPower() + 1, 5)); // Linked, limited to 5

        return GetSkillchainSubeffect(skillchain);
    }

    PSCEffect->SetStartTime(timer::now());
    PSCEffect->SetDuration(10s);
    PSCEffect->SetTier(0);
    PSCEffect->SetPower(combined_properties);
    PSCEffect->SetSubPower(0);

    return ActionProcSkillChain::None;
}

auto GetSkillchainMagicElement(xi::SkillchainType skillchain) -> std::vector<xi::Element>
{
    static const HashMap<xi::SkillchainType, std::vector<xi::Element>> resonanceToElement = {
        { xi::SkillchainType::None, {} },
        { xi::SkillchainType::Transfixion, { xi::Element::Light } },
        { xi::SkillchainType::Compression, { xi::Element::Dark } },
        { xi::SkillchainType::Liquefaction, { xi::Element::Fire } },
        { xi::SkillchainType::Scission, { xi::Element::Earth } },
        { xi::SkillchainType::Reverberation, { xi::Element::Water } },
        { xi::SkillchainType::Detonation, { xi::Element::Wind } },
        { xi::SkillchainType::Induration, { xi::Element::Ice } },
        { xi::SkillchainType::Impaction, { xi::Element::Thunder } },

        { xi::SkillchainType::Gravitation, { xi::Element::Dark, xi::Element::Earth } },
        { xi::SkillchainType::Distortion, { xi::Element::Water, xi::Element::Ice } },
        { xi::SkillchainType::Fusion, { xi::Element::Light, xi::Element::Fire } },
        { xi::SkillchainType::Fragmentation, { xi::Element::Wind, xi::Element::Thunder } },

        { xi::SkillchainType::Light, { xi::Element::Light, xi::Element::Fire, xi::Element::Wind, xi::Element::Thunder } },
        { xi::SkillchainType::Darkness, { xi::Element::Dark, xi::Element::Earth, xi::Element::Water, xi::Element::Ice } },
        { xi::SkillchainType::LightIi, { xi::Element::Light, xi::Element::Fire, xi::Element::Wind, xi::Element::Thunder } },
        { xi::SkillchainType::DarknessIi, { xi::Element::Dark, xi::Element::Earth, xi::Element::Water, xi::Element::Ice } }
    };

    return resonanceToElement.at(skillchain);
}

auto TakeSkillchainDamage(CBattleEntity* PAttacker, CBattleEntity* PDefender, int32 lastSkillDamage, CBattleEntity* taChar) -> int32
{
    if (PAttacker == nullptr || PDefender == nullptr)
    {
        ShowWarning("battleutils::TakeSkillchainDamage() - PAttacker or PDefender was null.");
        return 0;
    }

    // Call out to lua for all damage functions. Also processes actual damage application.
    int32 damage = luautils::callGlobal<int32>("xi.combat.skillchain.calculateSkillchainDamage", PAttacker, PDefender, lastSkillDamage);

    battleutils::ClaimMob(PDefender, PAttacker);
    PDefender->updatemask |= UPDATE_STATUS;

    PDefender->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Damage);

    switch (PDefender->objtype)
    {
        case TYPE_PC:
        {
            if (PDefender->animation == xi::Animation::Sit || (PDefender->animation >= xi::Animation::Sitchair0 && PDefender->animation <= xi::Animation::Sitchair10))
            {
                PDefender->animation = xi::Animation::None;
                PDefender->updatemask |= UPDATE_HP;
            }
            break;
        }

        case TYPE_MOB:
        {
            static_cast<CMobEntity*>(PDefender)->PEnmityContainer->UpdateEnmityFromDamage(taChar ? taChar : PAttacker, std::abs(damage)); // assume negative damage (healing) deals the same enmity as dealing damage
            break;
        }

        default:
        {
            break;
        }
    }

    return damage;
}

auto GetEntityArmor(CBattleEntity* PEntity, SLOTTYPE Slot) -> CItemEquipment*
{
    if (Slot < SLOT_HEAD || Slot > SLOT_LINK2)
    {
        ShowWarning("Invalid Slot Type (%d) passed to function.", static_cast<uint8>(Slot));
        return nullptr;
    }

    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        return (PChar->getEquip(Slot));
    }

    return nullptr;
}

auto GetEntityWeapon(CBattleEntity* PEntity, SLOTTYPE Slot) -> CItemWeapon*
{
    if (Slot < SLOT_MAIN || Slot > SLOT_AMMO)
    {
        ShowWarning("battleutils::GetEntityWeapon() - Received invalid slot type.");
        return nullptr;
    }

    return dynamic_cast<CItemWeapon*>(PEntity->m_Weapons[Slot]);
}

void MakeEntityStandUp(CBattleEntity* PEntity)
{
    if (PEntity == nullptr)
    {
        ShowWarning("battleutils::MakeEntityStandUp() - PEntity was null.");
        return;
    }

    if (auto* PPlayer = dynamic_cast<CCharEntity*>(PEntity))
    {
        if (PPlayer->animation == xi::Animation::Healing)
        {
            PPlayer->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Healing);
            PPlayer->updatemask |= UPDATE_HP;
        }
        else if (PPlayer->animation == xi::Animation::Sit || (PPlayer->animation >= xi::Animation::Sitchair0 && PPlayer->animation <= xi::Animation::Sitchair10))
        {
            PPlayer->animation = xi::Animation::None;
            PPlayer->updatemask |= UPDATE_HP;

            CPetEntity* PPet = dynamic_cast<CPetEntity*>(PPlayer->PPet);
            if (PPet && (PPet->getPetType() == PET_TYPE::WYVERN || PPet->getPetType() == PET_TYPE::AUTOMATON))
            {
                PPet->animation = xi::Animation::None;
                PPet->updatemask |= UPDATE_HP;
            }
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Handle NIN tool usage                                                *
 *  (for all entities except characters, default to true)                *
 *                                                                       *
 ************************************************************************/

auto HasNinjaTool(CBattleEntity* PEntity, CSpell* PSpell, bool ConsumeTool) -> bool
{
    if (PEntity == nullptr || PSpell == nullptr)
    {
        ShowWarning("battleutils::HasNinjaTool() - PEntity or PSpell was null.");
        return false;
    }

    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        uint8  SlotID = 0;
        uint16 toolID = PSpell->getMPCost();

        auto*      PInventory       = PChar->getStorage(xi::Container::Inventory);
        const auto findUnlockedTool = [PInventory](const uint16 itemId) -> uint8
        {
            for (const uint8 slot : PInventory->SearchItems(itemId))
            {
                if (!PInventory->GetItem(slot)->isBusy())
                {
                    return slot;
                }
            }

            return ERROR_SLOTID;
        };

        SlotID = findUnlockedTool(toolID);
        if (SlotID == ERROR_SLOTID)
        {
            if (PChar->GetMJob() == xi::Job::NIN)
            {
                switch (toolID)
                {
                    case ITEMID::UCHITAKE:
                    case ITEMID::TSURARA:
                    case ITEMID::KAWAHORI_OGI:
                    case ITEMID::MAKIBISHI:
                    case ITEMID::HIRAISHIN:
                    case ITEMID::MIZU_DEPPO:
                        toolID = ITEMID::INOSHISHINOFUDA;
                        break;

                    case ITEMID::RYUNO:
                    case ITEMID::MOKUJIN:
                    case ITEMID::SANJAKU_TENUGUI:
                    case ITEMID::KABENRO:
                    case ITEMID::SHINOBI_TABI:
                    case ITEMID::SHIHEI:
                    case ITEMID::RANKA:
                    case ITEMID::FURUSUMI:

                        toolID = ITEMID::SHIKANOFUDA;
                        break;

                    case ITEMID::SOSHI:
                    case ITEMID::KODOKU:
                    case ITEMID::KAGINAWA:
                    case ITEMID::JUSATSU:
                    case ITEMID::SAIRUI_RAN:
                    case ITEMID::JINKO:
                        toolID = ITEMID::CHONOFUDA;
                        break;

                    default:
                        return false;
                }
                SlotID = findUnlockedTool(toolID);
                if (SlotID == ERROR_SLOTID)
                {
                    return false;
                }
            }
            else
            {
                return false;
            }
        }

        // Should only make it to this point if a ninja tool was found.

        // Check For Futae Effect
        bool hasFutae = PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Futae);
        // Futae only applies to Elemental Wheel Tools
        bool useFutae = (toolID == ITEMID::UCHITAKE || toolID == ITEMID::TSURARA || toolID == ITEMID::KAWAHORI_OGI || toolID == ITEMID::MAKIBISHI ||
                         toolID == ITEMID::HIRAISHIN || toolID == ITEMID::MIZU_DEPPO);

        // If you have Futae active, Ninja Tool Expertise does not apply.
        if (ConsumeTool && hasFutae && useFutae)
        {
            // Futae Takes 2 of Your Tools
            if (auto transaction = ItemClaimTransaction::start(PChar); !transaction || !transaction->take(xi::Container::Inventory, SlotID, 2) || !transaction->commit())
            {
                ShowErrorFmt("battleutils: {} could not spend the tools in slot {}", PChar->getName(), SlotID);
                return false;
            }
            else
            {
                PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
            }
        }
        else
        {
            uint16 meritBonus = 0;

            if (charutils::hasTrait(PChar, xi::Trait::NinjaToolExpertise))
            {
                meritBonus = PChar->PMeritPoints->GetMeritValue(xi::Merit::NinjaToolExpertise, PChar);
            }

            uint16 chance = (PChar->getMod(xi::Mod::NINJA_TOOL) + meritBonus);

            if (ConsumeTool)
            {
                const bool expertiseProc = xirand::GetRandomNumber(100) < chance;

                if (!expertiseProc)
                {
                    if (auto transaction = ItemClaimTransaction::start(PChar); !transaction || !transaction->take(xi::Container::Inventory, SlotID, 1) || !transaction->commit())
                    {
                        ShowErrorFmt("battleutils: {} could not spend the tool in slot {}", PChar->getName(), SlotID);
                        return false;
                    }
                    else
                    {
                        PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
                    }
                }
            }
        }
    }
    return true;
}

/*
    pass result of worldAngle(anchorEntity, firstEntity) instead of calculating everytime to allow TA to be more efficient
    Note the order of worldAngle calls, the anchor must be first in all comparisons
    Calculates world angle between other entity and anchor entity,
    then determines if the difference of those angles is within acceptable range for moves that require the three to be "in a straight line"
    Used for Trick Attack and Cover: separate checks for distance/party membership must be done to confirm eligability
*/
inline auto areInLine(uint8 firstEntityWorldAngle, CBattleEntity* anchorEntity, CBattleEntity* otherEntity) -> bool
{
    // X-degree angle threshold, centered on the firstPlayer's world angle
    // X = 10 => 10/2 * 255 / 360 ~ 3.5 rotation diff, rounded to 4 which really gives X~11.3
    int16 angleDiff = angleDifference(firstEntityWorldAngle, worldAngle(anchorEntity->loc.p, otherEntity->loc.p));

    // Useful for debugging if trick attack/cover aren't reliably calculating eligability, but chatty otherwise
    // ShowDebug("InLine check angleDiff: %d", angleDiff);

    return std::abs(angleDiff) <= worldAngleMaxDeviance;
}

/*
 *  Find if any party members are in position for trick attack.  Do this by comparing the world angle between:
 *  1. the TA user and the TA target
 *  2. the TA user and the Mob
 *  First, build a list of players that are closer to the mob than the TA user,
 *   then sort by distance and choose the first that succeeds in meeting the criteria of areInline function
 */

auto getAvailableTrickAttackChar(CBattleEntity* taUser, CBattleEntity* PMob) -> CBattleEntity*
{
    TracyZoneScoped;

    if (!taUser->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::TrickAttack))
    {
        return nullptr;
    }

    // angle and distance between mob and TA user
    uint8                                         angleTAmob = worldAngle(PMob->loc.p, taUser->loc.p);
    auto                                          distTAmob  = distance(taUser->loc.p, PMob->loc.p);
    std::vector<std::pair<float, CBattleEntity*>> taTargetList;

    if (taUser->PParty != nullptr)
    {
        // Collect all potential TA targets who are closer to the mob than the TA user

        // clang-format off
            taUser->ForAlliance([&PMob, distTAmob, &taTargetList](CBattleEntity* PMember)
            {
                float distTAtarget = distance(PMember->loc.p, PMob->loc.p);
                // require closer target not be closer than .5 yalms (.5*.5=.25 distsquared) to mob
                if (distTAtarget >= worldAngleMinDistance && distTAtarget < distTAmob)
                {
                    taTargetList.emplace_back(distTAtarget, PMember);
                }

                if (auto* PChar = dynamic_cast<CCharEntity*>(PMember))
                {
                    for (auto* PTrust : PChar->PTrusts)
                    {
                        distTAtarget = distance(PTrust->loc.p, PMob->loc.p);
                        // require closer target not be closer than .5 yalms (.5*.5=.25 distsquared) to mob
                        if (distTAtarget >= worldAngleMinDistance && distTAtarget < distTAmob)
                        {
                            taTargetList.emplace_back(distTAtarget, PTrust);
                        }
                    }
                }
            });
        // clang-format on
    }

    // Check TA user's fellow
    /*
    if (auto* PChar = dynamic_cast<CCharEntity*>(taUser))
    {
        if (PChar->PFellow)
        {
            if (auto* fellow = dynamic_cast<CBattleEntity*>(PChar->PFellow))
            {
                float distTAtarget = distance(fellow->loc.p, PMob->loc.p);
                // require closer target not be closer than .5 yalms (.5*.5=.25 distsquared) to mob
                if (distTAtarget >= worldAngleMinDistance && distTAtarget < distTAmob)
                {
                    taTargetList.emplace_back(distTAtarget, fellow);
                }
            }
        }
    }
    */

    if (!taTargetList.empty())
    {
        // sorts by distance then by pointer id (only if floats are equal)
        std::ranges::sort(taTargetList);
        for (const auto& [dist, potentialTAtarget] : taTargetList)
        {
            if (taUser->id == potentialTAtarget->id || // can't TA self
                potentialTAtarget->isDead())           // Dead entity should not be TA-able
            {
                continue;
            }

            if (areInLine(angleTAmob, PMob, potentialTAtarget))
            {
                return potentialTAtarget;
            }
        }
    }

    // No Trick attack party member available
    return nullptr;
}

/************************************************************************
 *                                                                       *
 *  Add enmity to PSource for all the MOB targets who have               *
 *  PTarget on their enmity list.                                        *
 *                                                                       *
 ************************************************************************/

void GenerateCureEnmity(CBattleEntity* PSource, CBattleEntity* PTarget, int32 amount, int32 fixedCE, int32 fixedVE)
{
    if (!PSource || !PTarget)
    {
        ShowWarning("battleutils::GenerateCureEnmity - PSource or PTarget was null.");
        return;
    }

    for (auto* PEntity : *PTarget->PNotorietyContainer)
    {
        if (CMobEntity* PCurrentMob = dynamic_cast<CMobEntity*>(PEntity))
        {
            if (PCurrentMob->m_HiPCLvl > 0 && PCurrentMob->PEnmityContainer->HasID(PTarget->id))
            {
                PCurrentMob->PEnmityContainer->UpdateEnmityFromCure(PSource, PTarget->GetMLevel(), amount, fixedCE, fixedVE);
            }
        }
    }
}

// Generate enmity for all targets in range
void GenerateInRangeEnmity(CBattleEntity* PSource, int32 CE, int32 VE)
{
    if (PSource == nullptr)
    {
        ShowWarning("battleutils::GenerateInRangeEnmity() - PSource received as null.");
        return;
    }

    auto* PIterSource = dynamic_cast<CCharEntity*>(PSource);
    if (!PIterSource)
    {
        PIterSource = dynamic_cast<CCharEntity*>(PSource->PMaster);
    }

    if (PIterSource)
    {
        FOR_EACH_PAIR_CAST_SECOND(CMobEntity*, PCurrentMob, PIterSource->SpawnMOBList)
        {
            if (PCurrentMob->m_HiPCLvl > 0 && PCurrentMob->PEnmityContainer->HasID(PSource->id))
            {
                PCurrentMob->PEnmityContainer->UpdateEnmity(PSource, CE, VE, false, false, false);
            }
        }
    }
}

// handle "type 1" enmity reset
void handleKillshotEnmity(CBattleEntity* PAttacker, CBattleEntity* PTarget)
{
    // Handle killshot enmity reset if applicable
    if (PAttacker->objtype == TYPE_MOB && PTarget)
    {
        if (PTarget->isDead())
        {
            auto* PMob = static_cast<CMobEntity*>(PAttacker);

            if (auto* PHighest = PMob->PEnmityContainer->GetHighestEnmity(); PHighest && PHighest->targid == PTarget->targid)
            {
                PMob->PEnmityContainer->Clear(PTarget->id);
            }
        }
    }
}

void handleSecondaryTargetEnmity(CBattleEntity* PAttacker, CBattleEntity* PTarget)
{
    if (PAttacker->objtype == TYPE_MOB && PTarget)
    {
        auto* PMob = static_cast<CMobEntity*>(PAttacker);

        // Secondary targets won't get targeted anymore if they were killed from this action
        if (PTarget->isDead())
        {
            PMob->PEnmityContainer->SetActive(PTarget->id, false);
        }
        else // Inactive targets will get set back to active if hit (and not dead)
        {
            PMob->PEnmityContainer->SetActive(PTarget->id, true);
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Transfer Enmity (used with ACCOMPLICE & COLLABORATOR ability type)   *
 *                                                                       *
 ************************************************************************/

void TransferEnmity(CBattleEntity* PHateReceiver, CBattleEntity* PHateGiver, CMobEntity* PMob, uint8 percentToTransfer)
{
    // Ensure the players have a battle target..
    if (PMob == nullptr || (PMob)->PEnmityContainer == nullptr)
    {
        return;
    }

    PMob->PEnmityContainer->LowerEnmityByPercent(PHateGiver, percentToTransfer, PHateReceiver);
}

/************************************************************************
 *                                                                       *
 *  Handle Soul Eater effect                                             *
 *                                                                       *
 ************************************************************************/

auto doSoulEaterEffect(CCharEntity* m_PChar, uint32 damage) -> uint16
{
    if (m_PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Souleater))
    {
        // Souleater's HP consumed is 10% (base) + x% from gear (ONLY HIGHEST) + x% from gear augments.
        float souleaterBonus    = m_PChar->getMaxGearMod(xi::Mod::SOULEATER_EFFECT) * 0.01;
        float souleaterBonusII  = m_PChar->getMod(xi::Mod::SOULEATER_EFFECT_II) * 0.01;
        float stalwartSoulBonus = 1.f - std::max(static_cast<float>(m_PChar->getMod(xi::Mod::STALWART_SOUL)) / 100, 0.f);
        float bonusDamage       = m_PChar->health.hp * (0.1f + std::max(souleaterBonus + souleaterBonusII, 0.f));

        if (bonusDamage >= 1)
        {
            m_PChar->addHP(-HandleStoneskin(m_PChar, (int32)(bonusDamage * stalwartSoulBonus)));

            if (m_PChar->GetMJob() == xi::Job::DRK)
            {
                damage += bonusDamage;
            }
            else
            {
                damage += bonusDamage / 2;
            }
        }
    }
    return damage;
}

auto doConsumeManaEffect(CCharEntity* m_PChar) -> uint16
{
    auto bonusDmg = 0;
    if (m_PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::ConsumeMana))
    {
        bonusDmg += (uint32)(floor(m_PChar->health.mp / 10));
        m_PChar->health.mp = 0;
        m_PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::ConsumeMana);
    }
    return bonusDmg;
}

/************************************************************************
 *                                                                       *
 *  Calculate Samurai Store TP value (from merit)                        *
 *                                                                       *
 ************************************************************************/

auto getStoreTPbonusFromMerit(CBattleEntity* PEntity) -> uint8
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        if (PChar->GetMJob() == xi::Job::SAM)
        {
            return PChar->PMeritPoints->GetMeritValue(xi::Merit::StoreTpEffect, PChar);
        }
    }
    return 0;
}

/************************************************************************
 *                                                                       *
 *  Calculate Samurai Overwhelm damage bonus                             *
 *                                                                       *
 ************************************************************************/

auto getOverWhelmDamageBonus(CBattleEntity* PAttacker, CBattleEntity* PDefender, int32 damage) -> int32
{
    if (auto PChar = dynamic_cast<CCharEntity*>(PAttacker)) // Some mobskills use TakeWeaponskillDamage function, which calls upon this one.
    {
        // must be in front of mob
        if (infront(PChar->loc.p, PDefender->loc.p, 64))
        {
            uint8 meritCount = PChar->PMeritPoints->GetMeritValue(xi::Merit::Overwhelm, PChar);
            float tmpDamage  = static_cast<float>(damage);

            switch (meritCount)
            {
                case 1:
                    tmpDamage += tmpDamage * 0.05f;
                    break;
                case 2:
                    tmpDamage += tmpDamage * 0.10f;
                    break;
                case 3:
                    tmpDamage += tmpDamage * 0.15f;
                    break;
                case 4:
                    tmpDamage += tmpDamage * 0.17f;
                    break;
                case 5:
                    tmpDamage += tmpDamage * 0.19f;
                    break;
                default:
                    break;
            }
            damage = static_cast<int32>(floor(tmpDamage));
        }
    }
    return damage;
}

auto getBarrageShotCount(CBattleEntity* PBattleEntity) -> uint8
{
    /*
    Ranger level 30, four shots.
    Ranger level 50, five shots.
    Ranger level 75, six shots.
    Ranger level 90, seven shots.
    Ranger level 99, eight shots.
    */

    // TODO: verify all RNG trusts that use Barrage have RNG main job
    uint16 lvl       = PBattleEntity->GetMJob() == xi::Job::RNG ? PBattleEntity->GetMLevel() : PBattleEntity->GetSLevel();
    uint8  shotCount = 0;

    if (lvl < 30)
    {
        return 0;
    }
    else if (lvl < 50)
    {
        shotCount = 3;
    }
    else if (lvl < 75)
    {
        shotCount = 4;
    }
    else if (lvl < 90)
    {
        shotCount = 5;
    }
    else if (lvl < 99)
    {
        shotCount = 6;
    }
    else
    {
        shotCount = 7;
    }

    shotCount += PBattleEntity->getMod(xi::Mod::BARRAGE_COUNT);

    // only archery + marksmanship can use barrage
    if (auto* PChar = dynamic_cast<CCharEntity*>(PBattleEntity))
    {
        CItemWeapon* PItem = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));

        if (PItem && PItem->getSkillType() != xi::SkillType::Archery && PItem->getSkillType() != xi::SkillType::Marksmanship)
        {
            return 0;
        }

        // make sure we have enough ammo for all these shots
        CItemWeapon* PAmmo = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));

        // TODO: Check if this should be here. Recycle can proc and potentially allow more shots to land
        if (PAmmo && PAmmo->getQuantity() < shotCount + 1u) // This function is additive to the first shot. So one ammo is already consumed before we get here
        {
            shotCount = PAmmo->getQuantity() - 1;
        }
    }

    return shotCount;
}

void applyCharm(CBattleEntity* PCharmer, CBattleEntity* PVictim, timer::duration charmTime)
{
    PVictim->isCharmed = true;

    if (PVictim->objtype == TYPE_MOB)
    {
        CCharEntity* PChar = dynamic_cast<CCharEntity*>(PCharmer);
        CMobEntity*  PMob  = dynamic_cast<CMobEntity*>(PVictim);
        PVictim->PMaster   = PCharmer;
        PCharmer->PPet     = PVictim;

        // make the mob disengage
        if (PCharmer->PPet->PAI->IsEngaged())
        {
            PCharmer->PPet->PAI->Disengage();
        }

        // clear the victims emnity list
        PMob->PEnmityContainer->Clear();

        // set the mobs ai to petAi
        PCharmer->PPet->PAI->SetController(std::make_unique<CPetController>(PMob));
        PCharmer->PPet->charmTime = timer::now() + charmTime;

        // this will make him transition back to roaming if sleeping
        PCharmer->PPet->animation = xi::Animation::None;
        PCharmer->updatemask |= UPDATE_HP;

        if (PChar)
        {
            charutils::BuildingCharAbilityTable(PChar);
            std::memset(&PChar->m_PetCommands, 0, sizeof(PChar->m_PetCommands));
            PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
            PChar->pushPacket<CCharStatusPacket>(PChar);
            PChar->pushPacket<CPetSyncPacket>(PChar);
        }
        // clang-format off
            PCharmer->ForAlliance([&PVictim](CBattleEntity* PMember)
            {
                if (static_cast<CCharEntity*>(PMember)->PClaimedMob == PVictim)
                {
                    static_cast<CCharEntity*>(PMember)->PClaimedMob = nullptr;
                }
            });
        // clang-format on
        PMob->m_OwnerID.clean();
        PVictim->updatemask |= UPDATE_STATUS;
    }

    else if (auto* PChar = dynamic_cast<CCharEntity*>(PVictim))
    {
        if (PVictim->PPet)
        {
            petutils::DespawnPet(PVictim);
        }

        PChar->ClearTrusts();

        battleutils::RelinquishClaim(PChar);
        PVictim->PMaster = PCharmer;
        PVictim->PAI->SetController(std::make_unique<CPlayerCharmController>(PChar));
        PVictim->updatemask |= UPDATE_ALL_CHAR;

        // Prevent auto attacks for a little bit to simulate retail
        // On retail, you don't engage for a little bit, which we have no mechanism for yet
        // TODO: implement the delays on engage (also applies to mobs) and verify exact timings for those things.
        PVictim->PAI->Inactive(5000ms, false);
    }
    PVictim->allegiance = PCharmer->allegiance;
    PVictim->updatemask |= UPDATE_HP;
}

void unCharm(CBattleEntity* PEntity)
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        PEntity->isCharmed = false;
        PEntity->PAI->SetController(std::make_unique<CPlayerController>(PChar));

        PEntity->PMaster = nullptr;
        if (PEntity->PAI->IsEngaged())
        {
            PEntity->PAI->Disengage();
        }
        PEntity->updatemask |= UPDATE_ALL_CHAR;
    }
}

void ClaimMob(CBattleEntity* PDefender, CBattleEntity* PAttacker, bool passing)
{
    TracyZoneScoped;

    if (PDefender == nullptr || (PDefender && PDefender->objtype != TYPE_MOB))
    { // Do not try to claim anything but mobs (trusts, pets, players don't count)
        return;
    }

    if (PDefender && PDefender->objtype == TYPE_MOB && PDefender->allegiance == PAttacker->allegiance)
    { // mobs that are allied with the attacker do not need to be claimed and will not update enmity
        return;
    }

    if (auto* mob = dynamic_cast<CMobEntity*>(PDefender))
    {
        CBattleEntity* original = PAttacker;
        if (dynamic_cast<const CCharEntity*>(PAttacker) == nullptr)
        {
            if (PAttacker->PMaster && dynamic_cast<const CCharEntity*>(PAttacker->PMaster) != nullptr)
            { // claim by master
                PAttacker = PAttacker->PMaster;
            }
            else
            {
                return;
            }
        }
        CBattleEntity* battleTarget = original->GetBattleTarget();
        if (!passing)
        {
            mob->PEnmityContainer->UpdateEnmity(original, 0, 0, true, true);
        }

        if (mob->getMobMod(xi::MobMod::ClaimType) == static_cast<int16>(xi::ClaimType::Unclaimable))
        {
            return;
        }

        if (PAttacker)
        {
            CCharEntity* attacker = static_cast<CCharEntity*>(PAttacker);
            if (!passing)
            {
                battleutils::DirtyExp(PDefender, PAttacker);
            }
            if (!battleTarget || battleTarget == PDefender || battleTarget != attacker->PClaimedMob || PDefender->isDead())
            {
                if (PDefender->isAlive() && attacker->PClaimedMob && attacker->PClaimedMob != PDefender && attacker->PClaimedMob->isAlive() &&
                    attacker->PClaimedMob->m_OwnerID.UniqueNo == attacker->id)
                { // unclaim any other living mobs owned by attacker
                    static_cast<CMobController*>(attacker->PClaimedMob->PAI->GetController())->TapDeclaimTime();
                    attacker->PClaimedMob = nullptr;
                }
                if (!mob->GetCallForHelpFlag())
                {
                    if (battleutils::HasClaim(PAttacker, PDefender))
                    { // mob is currently claimed by your alliance, update ownership
                        mob->m_OwnerID = EntityId(PAttacker);
                        if (PDefender->isAlive())
                        { // ignore killing blow
                            mob->updatemask |= UPDATE_STATUS;
                            attacker->PClaimedMob = PDefender;
                        }
                    }
                    else
                    { // mob is unclaimed
                        if (PDefender->isDead())
                        { // always give rewards on the killing blow
                            mob->m_OwnerID = EntityId(PAttacker);
                            return;
                        }
                        CBattleEntity* highestClaim = mob->PEnmityContainer->GetHighestEnmity();
                        if (highestClaim && highestClaim->objtype == TYPE_TRUST)
                        {
                            highestClaim = static_cast<CTrustEntity*>(highestClaim)->PMaster;
                        }
                        // clang-format off
                            PAttacker->ForAlliance([&](CBattleEntity* PMember)
                            {
                                if (!highestClaim || highestClaim == PMember || highestClaim == PMember->PPet)
                                { // someone in your alliance is top of hate list, claim for your alliance
                                    mob->m_OwnerID = EntityId(PAttacker);
                                    if (PDefender->isAlive())
                                    { // ignore killing blow
                                        mob->updatemask |= UPDATE_STATUS;
                                        attacker->PClaimedMob = PDefender;
                                    }
                                }
                            });
                        // clang-format on
                    }
                }
            }
        }
    }
}

void DirtyExp(CBattleEntity* PDefender, CBattleEntity* PAttacker)
{
    if (PDefender->objtype == TYPE_MOB)
    {
        CMobEntity* mob = static_cast<CMobEntity*>(PDefender);
        if (dynamic_cast<const CCharEntity*>(PAttacker) == nullptr)
        {
            if (PAttacker->PMaster && dynamic_cast<const CCharEntity*>(PAttacker->PMaster) != nullptr)
            {
                PAttacker = PAttacker->PMaster;
            }
            else
            {
                PAttacker = nullptr;
            }
        }
        if (PAttacker)
        {
            uint8 pcinzone = 0;
            uint8 maxLevel = 0;
            // clang-format off
                PAttacker->ForAlliance([&pcinzone, &maxLevel, &mob](CBattleEntity* PMember)
                {
                    if (PMember->getZone() == mob->getZone() && distance(PMember->loc.p, mob->loc.p) < 100)
                    {
                        maxLevel = std::max(maxLevel, PMember->GetMLevel());
                        pcinzone++;
                    }
                });
            // clang-format on
            mob->m_HiPartySize = std::max(pcinzone, mob->m_HiPartySize);
            mob->m_HiPCLvl     = std::max(maxLevel, mob->m_HiPCLvl);
        }
    }
}

void RelinquishClaim(CCharEntity* PChar)
{
    CBattleEntity* mob = PChar->PClaimedMob;
    if (mob && mob->isAlive() && mob->m_OwnerID.UniqueNo == PChar->id)
    { // if we currently own a mob
        bool found = false;
        // clang-format off
            static_cast<CBattleEntity*>(PChar)->ForAlliance([&PChar, &mob, &found](CBattleEntity* PMember)
            {
                CCharEntity* member = static_cast<CCharEntity*>(PMember);
                if (member != PChar && !found && member->getZone() == PChar->getZone() && member->isAlive() &&
                    (!member->PClaimedMob || member->PClaimedMob == mob))
                { // check if we can pass claim to someone else
                    found = true;
                    battleutils::ClaimMob(mob, PMember, true);
                }
            });
        // clang-format on
        if (!found)
        { // if mob didn't pass to someone else, unclaim it
            static_cast<CMobController*>(mob->PAI->GetController())->TapDeclaimTime();
        }
    }
    PChar->PClaimedMob = nullptr;
}

// CEnmityContainer::Clear will eventually clear an entry from a CNotorietyContainer
// If you are iterating over a CNotorietyContainer, make sure to copy it and iterate over that to call ForceDeaggro
void ForceDeaggro(CMobEntity* PAttacker, CBattleEntity* PDefender)
{
    if (!PDefender)
    {
        return;
    }

    bool isPC = PDefender->objtype == TYPE_PC;

    if (auto PMob = PAttacker; PMob)
    {
        if (auto EnmityContainer = PMob->PEnmityContainer; EnmityContainer)
        {
            EnmityContainer->Clear(PDefender->id);

            auto PNewTarget = EnmityContainer->GetHighestEnmity();
            if (PNewTarget)
            {
                PMob->PAI->GetController()->ChangeTarget(EntityId(PNewTarget));
            }
            else
            {
                PMob->PAI->Disengage();
            }

            if (isPC)
            {
                RelinquishClaim(static_cast<CCharEntity*>(PDefender));
            }
        }
    }
}

// Checks to see if the mob has a damage cap value
// This is used for instances like Suttung, Antaeus, Crustacean Conundrum bcnm, Colonization reives
auto CheckAndApplyDamageCap(int32 damage, CBattleEntity* PDefender) -> int32
{
    int32 damageCap     = PDefender->getMod(xi::Mod::RECEIVED_DAMAGE_CAP);     // The max damage cap
    int32 damageVariant = PDefender->getMod(xi::Mod::RECEIVED_DAMAGE_VARIANT); // The value you want the damage to have a variance by

    // If the target has no mod or the damage is less than the cap return normal damage
    if (damageCap == 0 || damage < damageCap)
    {
        return damage;
    }

    damage = std::clamp(damage, 0, damageCap);

    // If for whatever reason your damage variant is set too high set the variant to 0 as a fail safe
    if (damageVariant > damageCap)
    {
        ShowWarning("battleutils::CheckAndApplyDamageCap - RECEIVED_DAMAGE_VARIANT is > than RECEIVED_DAMAGE_CAP");
        damageVariant = 0;
    }

    // see https://bugs.llvm.org/show_bug.cgi?id=18767#c1 ; essentially, [min, max) range on this RNG call excludes the max
    // so we must add +1 to our max to achieve the range we want
    damage -= xirand::GetRandomNumber<int32>(0, damageVariant + 1);

    return std::clamp(damage, damageCap - damageVariant, damageCap);
}

// TODO: Study using lua functions.
auto MagicDmgTaken(CBattleEntity* PDefender, int32 damage, xi::Element element) -> int32
{
    xi::Mod absorb[8]    = { xi::Mod::FIRE_ABSORB, xi::Mod::ICE_ABSORB, xi::Mod::WIND_ABSORB, xi::Mod::EARTH_ABSORB, xi::Mod::LTNG_ABSORB, xi::Mod::WATER_ABSORB, xi::Mod::LIGHT_ABSORB, xi::Mod::DARK_ABSORB };
    xi::Mod nullarray[8] = { xi::Mod::FIRE_NULL, xi::Mod::ICE_NULL, xi::Mod::WIND_NULL, xi::Mod::EARTH_NULL, xi::Mod::LTNG_NULL, xi::Mod::WATER_NULL, xi::Mod::LIGHT_NULL, xi::Mod::DARK_NULL };

    xi::DamageType damageType = static_cast<xi::DamageType>(std::to_underlying(xi::DamageType::Elemental) + std::to_underlying(element));

    // Liement here
    float liement = CheckLiementAbsorb(PDefender, damageType);
    if (liement < 0) // Liement absorbed, short circuit early before MDT/DT
    {
        return (int32)(damage * liement);
    }

    float resist = 1.0f + PDefender->getMod(xi::Mod::UDMGMAGIC) / 10000.0f;
    resist       = std::max(resist, 0.0f);
    damage       = (int32)(damage * resist);

    resist = 1.0f + PDefender->getMod(xi::Mod::DMGMAGIC) / 10000.0f + PDefender->getMod(xi::Mod::DMG) / 10000.0f;
    resist = std::max(resist, 0.5f);

    resist += PDefender->getMod(xi::Mod::DMGMAGIC_II) / 10000.0f;
    resist = std::max(resist, 0.125f); // Total cap with MDT-% II included is 87.5%
    damage = (int32)(damage * resist);

    // Handle damage absorption.
    if (xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::ABSORB_DMG_CHANCE) ||                                              // All damage.
        xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::MAGIC_ABSORB) ||                                                   // Magical damage
        (element != xi::Element::None && xirand::GetRandomNumber(100) < PDefender->getMod(absorb[std::to_underlying(element) - 1]))) // Elemental damage.
    {
        damage = -damage;
    }

    // Handle damage nullification.
    else if (xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_DAMAGE) ||                                                       // All damage.
             xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_MAGICAL_DAMAGE) ||                                               // Magical damage
             (element != xi::Element::None && xirand::GetRandomNumber(100) < PDefender->getMod(nullarray[std::to_underlying(element) - 1]))) // Elemental damage.
    {
        damage = 0;
    }
    else
    {
        damage = HandleSevereDamage(PDefender, damage, false);
    }

    damage = CheckAndApplyDamageCap(damage, PDefender);

    return damage;
}

auto PhysicalDmgTaken(CBattleEntity* PDefender, int32 damage, xi::DamageType damageType, bool IsCovered) -> int32
{
    float resist = 1.0f + PDefender->getMod(xi::Mod::UDMGPHYS) / 10000.0f;
    resist       = std::max(resist, 0.0f);
    damage       = (int32)(damage * resist);

    resist = 1.0f + PDefender->getMod(xi::Mod::DMGPHYS) / 10000.0f + PDefender->getMod(xi::Mod::DMG) / 10000.0f;
    resist = std::max(resist, 0.5f);                             // PDT caps at -50%
    resist += PDefender->getMod(xi::Mod::DMGPHYS_II) / 10000.0f; // Add Burtgang reduction after 50% cap. Extends cap to -68%
    damage = (int32)(damage * resist);

    if (damage > 0 && PDefender->getMod(xi::Mod::AUTO_EQUALIZER) > 0)
    {
        const auto reductionRate = std::floor(damage / static_cast<float>(PDefender->GetMaxHP()) * PDefender->getMod(xi::Mod::AUTO_EQUALIZER)) / 100.0f;
        damage                   = static_cast<int32>(std::floor(damage * (1.0f - std::min(reductionRate, 0.90f))));
    }

    // Handle damage absorption.
    if (xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::ABSORB_DMG_CHANCE) || // All damage.
        xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::PHYS_ABSORB))         // Physical damage.
    {
        damage = -damage;
    }

    // Handle damage nullification.
    else if (xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_DAMAGE) ||        // All damage.
             xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_PHYSICAL_DAMAGE)) // Physical damage.
    {
        damage = 0;
    }

    else
    {
        damage = HandleSevereDamage(PDefender, damage, true);

        ConvertDmgToMP(PDefender, damage, IsCovered);

        damage = HandleFanDance(PDefender, damage);
    }

    damage = CheckAndApplyDamageCap(damage, PDefender);

    return damage;
}

auto RangedDmgTaken(CBattleEntity* PDefender, int32 damage, xi::DamageType damageType, bool IsCovered) -> int32
{
    float resist = 1.0f + PDefender->getMod(xi::Mod::UDMGRANGE) / 10000.0f;
    resist       = std::max(resist, 0.0f);
    damage       = (int32)(damage * resist);

    resist = 1.0f + PDefender->getMod(xi::Mod::DMGRANGE) / 10000.0f + PDefender->getMod(xi::Mod::DMG) / 10000.0f;
    resist = std::max(resist, 0.5f);
    damage = (int32)(damage * resist);

    if (damage > 0 && PDefender->getMod(xi::Mod::AUTO_EQUALIZER) > 0)
    {
        const auto reductionRate = std::floor(damage / static_cast<float>(PDefender->GetMaxHP()) * PDefender->getMod(xi::Mod::AUTO_EQUALIZER)) / 100.0f;
        damage                   = static_cast<int32>(std::floor(damage * (1.0f - std::min(reductionRate, 0.90f))));
    }

    // Handle damage absorption.
    if (xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::ABSORB_DMG_CHANCE) || // All damage.
        xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::PHYS_ABSORB))         // Physical damage. TODO: Consider new modifier for ranged specific.
    {
        damage = -damage;
    }

    // Handle damage nullification.
    else if (xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_DAMAGE) ||      // All damage.
             xirand::GetRandomNumber(100) < PDefender->getMod(xi::Mod::NULL_RANGED_DAMAGE)) // Ranged damage.
    {
        damage = 0;
    }
    else
    {
        damage = HandleSevereDamage(PDefender, damage, true);

        ConvertDmgToMP(PDefender, damage, IsCovered);

        damage = HandleFanDance(PDefender, damage);
    }

    damage = CheckAndApplyDamageCap(damage, PDefender);

    return damage;
}

void HandleIssekiganEnmityBonus(CBattleEntity* PDefender, CBattleEntity* PAttacker)
{
    if (PAttacker->objtype == TYPE_MOB && PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Issekigan))
    {
        // Issekigan is Known to Grant 300 CE per parry, but unknown how it effects VE (per bgwiki). So VE is left alone for now.
        // JP is known to give 10 VE per point
        // Only give jpBonus if the defender is a player, as mobs don't have job points.
        const auto* PChar   = dynamic_cast<CCharEntity*>(PDefender);
        uint16      jpBonus = PChar ? PChar->PJobPoints->GetJobPointValue(xi::JobPoint::IssekiganEffect) * 10 : 0;
        static_cast<CMobEntity*>(PAttacker)->PEnmityContainer->UpdateEnmity(PDefender, 300, 0 + jpBonus, false, false);
    }
}

void HandleAfflatusMiseryAccuracyBonus(CBattleEntity* PAttacker)
{
    if (PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::AfflatusMisery) && PAttacker->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Auspice))
    {
        // We keep track of the running total of Accuracy Bonus as part of the Sub Power of the Effect
        // This is used to re-adjust Mod::ACC when the effect wears off

        uint16 accBonus = PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::AfflatusMisery)->GetSubPower();

        // Per BGWiki, this bonus is thought to cap at +30
        if (accBonus < 30)
        {
            accBonus = accBonus + 10;
            PAttacker->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::AfflatusMisery)->SetSubPower(accBonus);

            // Update the Accuracy Modifer as well, so that this is reflected
            // throughout the battle system
            PAttacker->addModifier(xi::Mod::ACC, 10);
        }
    }
}

void HandleAfflatusMiseryDamage(CBattleEntity* PDefender, int32 damage)
{
    if (PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::AfflatusMisery) && damage > 0)
    {
        PDefender->setModifier(xi::Mod::AFFLATUS_MISERY, damage);
    }
}

void HandleTacticalParry(CBattleEntity* PEntity)
{
    if (CCharEntity* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        if (charutils::hasTrait(PChar, xi::Trait::TacticalParry))
        {
            int16 tpBonus = PChar->getMod(xi::Mod::TACTICAL_PARRY);
            PChar->addTP(tpBonus);
        }
    }
}

void HandleTacticalGuard(CBattleEntity* PEntity)
{
    if (CCharEntity* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        if (charutils::hasTrait(PChar, xi::Trait::TacticalGuard))
        {
            int16 tpBonus = PChar->getMod(xi::Mod::TACTICAL_GUARD);
            PChar->addTP(tpBonus);
        }
    }
}

auto HandleTranquilHeart(CBattleEntity* PEntity) -> float
{
    float reductionPercent = 0.0f;

    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity); PChar && charutils::hasTrait(PChar, xi::Trait::TranquilHeart))
    {
        int16 healingSkill = PEntity->GetSkill(xi::SkillType::HealingMagic);
        reductionPercent   = ((healingSkill / 10.0f) * 0.5f);

        // Reduction Percent Caps at 25%
        reductionPercent = std::min(reductionPercent, 25.0f);

        reductionPercent = reductionPercent / 100.0f;
    }

    return reductionPercent;
}

void BindBreakCheck(CBattleEntity* PAttacker, CBattleEntity* PDefender)
{
    if (PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Bind))
    {
        uint16 BindBreakChance = 950; // 0-1000 (100.0%) scale. Maybe change to a float later..

        // Previously there was a tiered comparative level check here which gave different rates
        // depending on the level difference between the attacker and the defender.
        // These rates seemed very low, and have been removed, absent true research on retail.
        // EMobDifficulty mobCheck = charutils::CheckMob(PAttacker->GetMLevel(), PDefender->GetMLevel());
        // The level comparison and switch has been removed.

        if (BindBreakChance > xirand::GetRandomNumber(1000))
        {
            PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Bind);
        }
    }
}

auto HandleOneForAll(CBattleEntity* PDefender, int32 damage) -> int32
{
    if (damage > 0)
    {
        auto* PEffect = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::OneForAll);
        if (PEffect != nullptr)
        {
            damage = std::max(damage - PEffect->GetPower(), 0);
        }
    }
    return damage;
}

auto HandleStoneskin(CBattleEntity* PDefender, int32 damage, xi::AttackType attackType) -> int32
{
    if (damage <= 0)
    {
        return damage;
    }

    if (!PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Stoneskin))
    {
        return damage;
    }

    // subType 1 = physical/ranged only, 2 = magical only (frozen_mist / hydro_wave / Rampart)
    if (attackType != xi::AttackType::None)
    {
        if (auto* PEffect = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Stoneskin))
        {
            const uint32 stoneskinType = PEffect->GetSubID();
            if (stoneskinType == 2)
            {
                if (attackType == xi::AttackType::Physical || attackType == xi::AttackType::Ranged)
                {
                    return damage;
                }
            }
            else if (stoneskinType == 1)
            {
                if (attackType == xi::AttackType::Magical || attackType == xi::AttackType::Breath || attackType == xi::AttackType::Special)
                {
                    return damage;
                }
            }
        }
    }

    int16 stoneskinPower = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Stoneskin)->GetPower();
    if (stoneskinPower > damage)
    {
        PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Stoneskin)->SetPower(stoneskinPower - damage);
        return 0;
    }

    PDefender->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Stoneskin);
    return damage - stoneskinPower;
}

auto HandleSevereDamage(CBattleEntity* PDefender, int32 damage, bool isPhysical) -> int32
{
    damage = HandleSevereDamageEffect(PDefender, xi::StatusEffect::Migawari, damage, true);
    // TODO: Earthen Armor effect
    // TODO: Sentinel's Scherzo effect

    if (isPhysical && PDefender->objtype == TYPE_PET && PDefender->getMod(xi::Mod::AUTO_SCHURZEN) != 0 && damage >= PDefender->health.hp &&
        static_cast<CPetEntity*>(PDefender)->PMaster->StatusEffectContainer->GetEffectsCount(xi::StatusEffect::EarthManeuver) >= 1)
    {
        damage = PDefender->health.hp - 1;
        static_cast<CPetEntity*>(PDefender)->PMaster->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::EarthManeuver);
    }

    return damage;
}

auto HandleFanDance(CBattleEntity* PDefender, int32 damage) -> int32
{
    // Handle Fan Dance
    if (PDefender->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::FanDance))
    {
        int   power  = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::FanDance)->GetPower();
        float resist = 1.0f - (power / 10000.0f);
        damage       = (int32)(damage * resist);
        if (power > 2000)
        {
            // reduce fan dance effectiveness by 10% each hit, to a min of 20%
            PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::FanDance)->SetPower(power - 1000);
        }
    }
    return damage;
}

void HandleScarletDelirium(CBattleEntity* PDefender, int32 damage)
{
    // Check for Scarlet Delirium and update Effect Power with bonus from damage
    CStatusEffect* effectScarDel = PDefender->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::ScarletDelirium);

    // Damage bonus calculation, update Effect Power
    if (effectScarDel && effectScarDel->GetPower() == 0)
    {
        // Damage to Max HP Ratio
        float  hppRatio = std::clamp<float>(static_cast<float>(damage) / static_cast<float>(PDefender->GetMaxHP()) / 2.0f, 0.0f, 0.5f);
        uint16 power    = std::floor(hppRatio * 1000);
        uint16 jpValue  = effectScarDel->GetSubPower();
        auto   duration = 90s + std::chrono::seconds(jpValue);

        // Convert status effect from "Absorb damage" mode to "Provide damage bonus" mode
        PDefender->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::ScarletDelirium);
        PDefender->StatusEffectContainer->AddStatusEffectSilent(xi::StatusEffect::ScarletDelirium1, static_cast<uint16>(xi::StatusEffect::ScarletDelirium1), power, 0s, duration);
    }
}

auto HandleSevereDamageEffect(CBattleEntity* PDefender, xi::StatusEffect effect, int32 damage, bool removeEffect) -> int32
{
    if (PDefender->StatusEffectContainer->HasStatusEffect(effect))
    {
        int32 maxHp = PDefender->GetMaxHP();

        // The Threshold for Damage is Stored in the Effect Power
        float threshold = (PDefender->StatusEffectContainer->GetStatusEffect(effect)->GetPower() / 100.00f);

        // We calcluate the Damage Threshold off of Max HP & the Threshold Percentage
        float damageThreshold = maxHp * threshold;

        // Severe Damage is when the Attack's Damage Exceeds a Certain Threshold
        if (damage > damageThreshold)
        {
            uint16 severeReduction = PDefender->StatusEffectContainer->GetStatusEffect(effect)->GetSubPower();
            severeReduction        = std::clamp((100 - severeReduction), 0, 100) / 100;
            damage                 = damage * severeReduction;

            if (removeEffect)
            {
                PDefender->StatusEffectContainer->DelStatusEffect(effect);
            }
        }
    }

    return damage;
}

/************************************************************************
 *                                                                       *
 *  Handle the /assist command                                           *
 *                                                                       *
 ************************************************************************/

void assistTarget(CCharEntity* PChar, uint16 TargID)
{
    // get the entity we want to assist
    CBattleEntity* EntityToAssist = static_cast<CBattleEntity*>(PChar->GetEntity(TargID, TYPE_MOB | TYPE_PC));
    if (EntityToAssist != nullptr)
    {
        if (dynamic_cast<const CCharEntity*>(EntityToAssist) != nullptr && EntityToAssist->battleTarget().isSet())
        {
            // get that players engaged target
            CBattleEntity* EntityToLockon = EntityToAssist->GetBattleTarget();
            if (EntityToLockon != nullptr)
            {
                // lock on to the new target!
                PChar->pushPacket<GP_SERV_COMMAND_ASSIST>(PChar, EntityToLockon);
            }
        }
        else if (EntityToAssist->battleTarget().isSet())
        {
            // lock on to the new target!
            PChar->pushPacket<GP_SERV_COMMAND_ASSIST>(PChar, EntityToAssist->GetBattleTarget());
        }
    }
}

auto GetDayElement() -> xi::Element
{
    DAYTYPE weekday = static_cast<DAYTYPE>(vanadiel_time::get_weekday());
    switch (weekday)
    {
        case FIRESDAY:
            return xi::Element::Fire;
        case EARTHSDAY:
            return xi::Element::Earth;
        case WATERSDAY:
            return xi::Element::Water;
        case WINDSDAY:
            return xi::Element::Wind;
        case ICEDAY:
            return xi::Element::Ice;
        case LIGHTNINGDAY:
            return xi::Element::Thunder;
        case LIGHTSDAY:
            return xi::Element::Light;
        case DARKSDAY:
            return xi::Element::Dark;
        default:
            return xi::Element::None;
    }
}

auto GetWeather(CBattleEntity* PEntity, bool ignoreScholar) -> xi::Weather
{
    if (PEntity == nullptr || zoneutils::GetZone(PEntity->getZone()) == nullptr)
    {
        return xi::Weather::None;
    }

    return GetWeather(PEntity, ignoreScholar, zoneutils::GetZone(PEntity->getZone())->weather().current());
}

auto GetWeather(CBattleEntity* PEntity, bool ignoreScholar, xi::Weather zoneWeather) -> xi::Weather
{
    if (PEntity == nullptr)
    {
        return xi::Weather::None;
    }

    auto scholarSpell = xi::Weather::None;

    if (!ignoreScholar) // Do not need to check for status effects if we're ignoring scholar spells
    {
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Firestorm))
        {
            scholarSpell = xi::Weather::HotSpell;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Rainstorm))
        {
            scholarSpell = xi::Weather::Rain;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Sandstorm))
        {
            scholarSpell = xi::Weather::DustStorm;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Windstorm))
        {
            scholarSpell = xi::Weather::Wind;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Hailstorm))
        {
            scholarSpell = xi::Weather::Snow;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Thunderstorm))
        {
            scholarSpell = xi::Weather::Thunder;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Aurorastorm))
        {
            scholarSpell = xi::Weather::Auroras;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Voidstorm))
        {
            scholarSpell = xi::Weather::Gloom;
        }
    }

    if (ignoreScholar || scholarSpell == xi::Weather::None || static_cast<uint16_t>(zoneWeather) == (static_cast<uint16_t>(scholarSpell) + 1))
    { // Strong weather overwrites scholar spell weak weather
        return zoneWeather;
    }
    else if (scholarSpell == zoneWeather)
    {
        return static_cast<xi::Weather>(static_cast<uint16_t>(zoneWeather) + 1); // Storm spells stack with weather
    }
    else
    {
        return scholarSpell;
    }
}

auto WeatherMatchesElement(const xi::Weather weather, const xi::Element element) -> bool
{
    switch (element)
    {
        case xi::Element::None:
            return false; // Can't match with no element...
        case xi::Element::Fire:
            switch (weather)
            {
                case xi::Weather::HotSpell:
                case xi::Weather::HeatWave:
                    return true;
                default:
                    return false;
            }
            break;
        case xi::Element::Ice:
            switch (weather)
            {
                case xi::Weather::Snow:
                case xi::Weather::Blizzards:
                    return true;
                default:
                    return false;
            }
            break;
        case xi::Element::Wind:
            switch (weather)
            {
                case xi::Weather::Wind:
                case xi::Weather::Gales:
                    return true;
                default:
                    return false;
            }
            break;
        case xi::Element::Earth:
            switch (weather)
            {
                case xi::Weather::DustStorm:
                case xi::Weather::SandStorm:
                    return true;
                default:
                    return false;
            }
            break;
        case xi::Element::Thunder:
            switch (weather)
            {
                case xi::Weather::Thunder:
                case xi::Weather::Thunderstorms:
                    return true;
                default:
                    return false;
            }
            break;
        case xi::Element::Water:
            switch (weather)
            {
                case xi::Weather::Rain:
                case xi::Weather::Squall:
                    return true;
                default:
                    return false;
            }
            break;
        case xi::Element::Light:
            switch (weather)
            {
                case xi::Weather::Auroras:
                case xi::Weather::StellarGlare:
                    return true;
                default:
                    return false;
            }
            break;
        case xi::Element::Dark:
            switch (weather)
            {
                case xi::Weather::Gloom:
                case xi::Weather::Darkness:
                    return true;
                default:
                    return false;
            }
            break;
        default:
            return false;
    }
}

void DrawIn(CBattleEntity* PTarget, const position_t pos, const float offset, const float degrees)
{
    const float radian     = degrees * (M_PI / 180.0f);
    position_t  nearEntity = nearPosition(pos, offset, radian);

    // Target may be in the middle of zoning (Alliance-based Draw-In)
    if (!PTarget->loc.zone)
    {
        return;
    }

    // If geometry blocks the path from the source eyeline to the draw-in point, abort the
    // draw-in - navmesh snapToValidPosition below will handle snapping to a valid position.
    constexpr float ENTITY_HEIGHT = 2.0f;

    const auto src = Vector3{ pos.x, pos.y - ENTITY_HEIGHT, pos.z };
    const auto dst = Vector3{ nearEntity.x, nearEntity.y - ENTITY_HEIGHT, nearEntity.z };
    if (PTarget->loc.zone->xiMesh()->rayIntersect(src, dst))
    {
        return;
    }

    // Snap nearEntity to a guaranteed valid position
    PTarget->loc.zone->navMesh()->snapToValidPosition(nearEntity);

    // Move the target a little higher, just in case
    nearEntity.y -= 1.0f;

    if (PTarget->status != xi::Status::CutsceneOnly)
    {
        // don't draw in dead players for now!
        // see tractor
        if (PTarget->isDead() || PTarget->isMounted())
        {
            // don't do anything
        }
        else
        {
            // draw in!
            PTarget->loc.zone->PushPacket(PTarget, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_WPOS>(PTarget, nearEntity));
            PTarget->loc.zone->PushPacket(PTarget, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE>(PTarget, PTarget, 0, 0, xi::MsgBasic::DrawnIn));
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Add the COR Wild Card effect to a specific character                 *
 *                                                                       *
 ************************************************************************/

void DoWildCardToEntity(CCharEntity* PCaster, CCharEntity* PTarget, const uint8 roll)
{
    // No matter the roll, all basic abilities are reset
    PTarget->PRecastContainer->ResetAbilities();

    if (roll >= 3)
    {
        PTarget->updatemask |= UPDATE_HP;
    }

    switch (roll)
    {
        case 3: // 3 grants 1000 TP
            PTarget->health.tp = 1000;
            break;

        case 4: // 4 grants 3000 TP
            PTarget->health.tp = 3000;
            break;

        case 5: // Resets Lv1 1HRs and restores 50% MP
            // Wild Card is excluded.
            // TODO: COR Job Points allow Wild Card to reset itself 1-20% of the time
            if (PTarget->GetMJob() != xi::Job::COR)
            {
                PTarget->PRecastContainer->Del(xi::RecastType::Ability, xi::Recast::Special);
            }

            if (PTarget->health.maxmp > 0 && (PTarget->health.mp < (PTarget->health.maxmp / 2)))
            {
                PTarget->health.mp = PTarget->health.maxmp / 2;
            }
            break;

        case 6: // Resets Lv1/Lv96 1HRs and restores 100% MP
            PTarget->PRecastContainer->Del(xi::RecastType::Ability, xi::Recast::Special2);
            // Wild Card is excluded.
            // TODO: COR Job Points allow Wild Card to reset itself 1-20% of the time
            if (PTarget->GetMJob() != xi::Job::COR)
            {
                PTarget->PRecastContainer->Del(xi::RecastType::Ability, xi::Recast::Special);
            }

            PTarget->addMP(PTarget->health.maxmp);
            break;
        default:
            break;
    }

    PTarget->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PTarget);
}

/************************************************************************
 *                                                                       *
 *   Does the random deal effect to a specific character (reset ability) *
 *                                                                       *
 ************************************************************************/
auto DoRandomDealToEntity(CCharEntity* PChar, CBattleEntity* PTarget) -> bool
{
    std::vector<uint16> resetCandidateList;
    std::vector<uint16> activeCooldownList;

    if (PChar == nullptr || PTarget == nullptr)
    {
        // Invalid User or Target
        return false;
    }

    RecastList_t* recastList = PTarget->PRecastContainer->GetRecastList(xi::RecastType::Ability);

    // Get position of abilites and add to the 2 lists
    for (size_t i = 0; i < recastList->size(); ++i)
    {
        Recast_t* recast = &recastList->at(i);

        // Do not reset 1hrs or Random Deal
        if (recast->ID != xi::Recast::Special && recast->ID != xi::Recast::Special2 && recast->ID != xi::Recast::RandomDeal)
        {
            resetCandidateList.push_back(static_cast<uint16>(i));
            if (recast->RecastTime > 0s)
            {
                activeCooldownList.push_back(static_cast<uint16>(i));
            }
        }
    }

    if (resetCandidateList.empty() || activeCooldownList.empty())
    {
        // Evade because we have no abilities that can be reset
        return false;
    }

    uint8 loadedDeck       = PChar->PMeritPoints->GetMeritValue(xi::Merit::LoadedDeck, PChar);
    uint8 loadedDeckChance = 50 + loadedDeck;
    uint8 resetTwoChance   = std::min<int8>(PChar->getMod(xi::Mod::RANDOM_DEAL_BONUS), 50);

    if (loadedDeck > 0) // Loaded Deck Merit Version
    {
        if (activeCooldownList.size() > 1)
        {
            // Shuffle active cooldowns and take first (loaded deck)
            xirand::ShuffleInPlace(activeCooldownList);
            loadedDeckChance = 100;
        }

        if (loadedDeckChance >= xirand::GetRandomNumber(100))
        {
            PTarget->PRecastContainer->DeleteByIndex(xi::RecastType::Ability, activeCooldownList.at(0));

            // Reset 2 abilities by chance
            if (activeCooldownList.size() > 1 && resetTwoChance >= xirand::GetRandomNumber(100))
            {
                PTarget->PRecastContainer->DeleteByIndex(xi::RecastType::Ability, activeCooldownList.at(1));
            }
            if (PChar != PTarget)
            {
                if (auto PCharTarget = dynamic_cast<CCharEntity*>(PTarget))
                {
                    // Update target's recast state: caster's will be handled in CCharEntity::OnAbility.
                    PCharTarget->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PCharTarget);
                }
            }
            return true;
        }

        // Evade because we failed to reset with loaded deck
        return false;
    }
    else // Standard Version
    {
        if (resetCandidateList.size() > 1)
        {
            // Shuffle if more than 1 ability
            xirand::ShuffleInPlace(resetCandidateList);
        }

        // Reset first ability (shuffled or only)
        PTarget->PRecastContainer->DeleteByIndex(xi::RecastType::Ability, resetCandidateList.at(0));

        // Reset 2 abilities by chance (could be 2 abilities that don't need resets)
        if (resetCandidateList.size() > 1 && activeCooldownList.size() > 1 && resetTwoChance >= xirand::GetRandomNumber(1, 100))
        {
            PTarget->PRecastContainer->DeleteByIndex(xi::RecastType::Ability, resetCandidateList.at(1));
        }

        if (PChar != PTarget)
        {
            if (auto PCharTarget = dynamic_cast<CCharEntity*>(PTarget))
            {
                // Update target's recast state: caster's will be handled in CCharEntity::OnAbility.
                PCharTarget->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PCharTarget);
            }
        }

        return true;
    }
}

// turn towards target unless mob behavior ignores this (but can be forced to anyway)
void turnTowardsTarget(CBaseEntity* PEntity, CBaseEntity* PTarget, bool force)
{
    // Quick rejects
    if (!PEntity || !PTarget)
    {
        return;
    }

    CMobEntity* PMob = dynamic_cast<CMobEntity*>(PEntity);

    // Big mobs typically should ignore this -- Such as dragons/wyrms or other big things.
    // Some TP moves like Petro Eyes from normal dragons _also_ ignore their standard behavior, so we must allow it sometimes.
    if (PMob && ((PMob->m_Behavior & xi::Behavior::NoTurn) != xi::Behavior::None) && !force)
    {
        return;
    }

    PEntity->loc.p.rotation = worldAngle(PEntity->loc.p, PTarget->loc.p);
    PEntity->updatemask |= UPDATE_POS;
    PEntity->loc.zone->UpdateEntityPacket(PTarget, ENTITY_UPDATE, UPDATE_POS);
}

/************************************************************************
 *                                                                       *
 *  Reduce input delay by Snapshot and Velocity shot                     *
 *                                                                       *
 ************************************************************************/

auto GetRangedDelayReduction(CBattleEntity* battleEntity, int16 delay) -> int16
{
    auto SnapShotReductionPercent{ battleEntity->getMod(xi::Mod::SNAPSHOT) };

    if (auto* PChar = dynamic_cast<CCharEntity*>(battleEntity))
    {
        if (charutils::hasTrait(PChar, xi::Trait::Snapshot))
        {
            SnapShotReductionPercent += PChar->PMeritPoints->GetMeritValue(xi::Merit::Snapshot, PChar);
        }
    }

    // https://www.bg-wiki.com/ffxi/Snapshot
    SnapShotReductionPercent = std::min<int16>(SnapShotReductionPercent, 70); // Cap of 70%

    auto VelocityShotReductionPercent = 0;
    if (battleEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::VelocityShot))
    {
        VelocityShotReductionPercent = 15 + battleEntity->getMod(xi::Mod::VELOCITY_SNAPSHOT_BONUS);
    }

    return (int16)(delay * ((100 - SnapShotReductionPercent) / 100.0f) * ((100 - VelocityShotReductionPercent) / 100.0f));
}

/************************************************************************
 *                                                                       *
 *  Get any ranged attack bonuses here                                   *
 *                                                                       *
 ************************************************************************/

auto GetRangedAttackBonuses(CBattleEntity* battleEntity) -> int32
{
    if (dynamic_cast<const CCharEntity*>(battleEntity) == nullptr)
    {
        return 0;
    }

    int32 bonus = 0;

    // bonus from velocity shot mod
    if (battleEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::VelocityShot))
    {
        bonus += battleEntity->getMod(xi::Mod::VELOCITY_RATT_BONUS);
    }

    return bonus;
}

/************************************************************************
 *                                                                       *
 *  Get any ranged accuracy bonuses here                                 *
 *                                                                       *
 ************************************************************************/

auto GetRangedAccuracyBonuses(CBattleEntity* battleEntity) -> int32
{
    if (dynamic_cast<const CCharEntity*>(battleEntity) == nullptr)
    {
        return 0;
    }

    int32 bonus = 0;

    // Bonus from barrage mod
    if (battleEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Barrage))
    {
        bonus += battleEntity->getMod(xi::Mod::BARRAGE_ACC);
    }

    return bonus;
}

void AddTraits(CBattleEntity* PEntity, TraitList_t* traitList, uint8 level)
{
    auto* PChar = dynamic_cast<CCharEntity*>(PEntity);

    for (auto&& PTrait : *traitList)
    {
        if (level >= PTrait->getLevel() && PTrait->getLevel() > 0)
        {
            bool add = true;

            for (std::size_t j = 0; j < PEntity->TraitList.size(); ++j)
            {
                CTrait* PExistingTrait = PEntity->TraitList.at(j);

                if (PExistingTrait->getID() == PTrait->getID())
                {
                    // Check if we still have the merit required for this trait
                    if (PChar)
                    {
                        if (PExistingTrait->getMerit() != xi::Merit::None)
                        {
                            if (PChar->PMeritPoints->GetMerit(PExistingTrait->getMerit())->count == 0)
                            {
                                PEntity->delTrait(PExistingTrait);
                                break;
                            }
                            else if (PExistingTrait->getMerit() == PTrait->getMerit())
                            {
                                add = false;
                                break;
                            }
                        }
                    }

                    if (PExistingTrait->getRank() < PTrait->getRank())
                    {
                        PEntity->delTrait(PExistingTrait);
                        break;
                    }
                    else if (PExistingTrait->getRank() > PTrait->getRank() || PExistingTrait->getMod() == PTrait->getMod())
                    {
                        add = false;
                        break;
                    }
                }
            }

            // Don't add traits that aren't merited yet
            if (PChar)
            {
                if (PTrait->getMerit() != xi::Merit::None && PChar->PMeritPoints->GetMerit(PTrait->getMerit())->count == 0)
                {
                    add = false;
                }
            }

            // Allow scripts to filter traits per entity and zone
            if (add && !luautils::callGlobal<bool>("xi.traits.canApplyTrait", PTrait, PEntity, PEntity->loc.zone))
            {
                add = false;
            }

            if (add)
            {
                PEntity->addTrait(PTrait);
            }
        }
    }
}

auto HasClaim(CBattleEntity* PEntity, CBattleEntity* PTarget) -> bool
{
    if (PEntity == nullptr)
    {
        ShowWarning("PEntity is null.");
        return false;
    }

    if (PTarget == nullptr)
    {
        ShowWarning("PTarget is null.");
        return false;
    }

    CBattleEntity* PMaster = PEntity;

    if (PEntity->PMaster != nullptr)
    {
        PMaster = PEntity->PMaster;
    }

    if (PTarget->m_OwnerID.UniqueNo == PMaster->id)
    {
        return true;
    }

    bool found = false;

    // clang-format off
        PMaster->ForAlliance([&PTarget, &found](CBattleEntity* PChar)
        {
            if (PChar->id == PTarget->m_OwnerID.UniqueNo)
            {
                found = true;
            }
        });
    // clang-format on

    return found;
}

auto CalculateSpellCastTime(CBattleEntity* PEntity, CMagicState* PMagicState) -> timer::duration
{
    CSpell* PSpell = PMagicState->GetSpell();
    if (PSpell == nullptr)
    {
        return 0s;
    }

    // Check Quick Magic procs
    int16 quickMagicRate = PEntity->getMod(xi::Mod::QUICK_MAGIC);
    if (xirand::GetRandomNumber(100) < quickMagicRate)
    {
        PMagicState->SetInstantCast(true);
        return 0s;
    }

    bool applyArts = true;
    auto base      = PSpell->getCastTime();
    auto cast      = base;

    if (PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Hasso, xi::StatusEffect::Seigan }))
    {
        cast = std::chrono::floor<std::chrono::milliseconds>(cast * 1.5);
    }

    if (PSpell->getSpellGroup() == xi::SpellGroup::Black)
    {
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Alacrity))
        {
            uint16 bonus = 0;
            // Only apply Alacrity/celerity mod if the spell element matches the weather.
            if (battleutils::WeatherMatchesElement(battleutils::GetWeather(PEntity, false), PSpell->getElement()))
            {
                bonus += PEntity->getMod(xi::Mod::ALACRITY_CELERITY_EFFECT);
            }

            // SCH JP: Stratagem II - 1% reduction in cast time per point
            if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
            {
                bonus += PChar->PJobPoints->GetJobPointValue(xi::JobPoint::StratagemEffectIi);
            }

            cast -= std::chrono::floor<std::chrono::milliseconds>(base * ((50 + bonus) / 100.0f));
            applyArts = false;
        }
        // Add Black & Dark Magic Casting Time -% bonus to Bio, Absorbs, Drain, Aspir, Dread Spikes, Stun, Tractor, Endark
        // https://www.bg-wiki.com/ffxi/Abs._Burgeonet_%2B2
        // https://www.bg-wiki.com/ffxi/Fallen%27s_Burgeonet
        else if (PSpell->getSkillType() == xi::SkillType::DarkMagic)
        {
            cast      = std::chrono::floor<std::chrono::milliseconds>(cast * (1.0f + ((PEntity->getMod(xi::Mod::BLACK_MAGIC_CAST) + PEntity->getMod(xi::Mod::DARK_MAGIC_CAST)) / 100.0f)));
            applyArts = false;
        }
        else if (applyArts)
        {
            if (PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::DarkArts, xi::StatusEffect::AddendumBlack }))
            {
                // Add any "Grimoire: Reduces spellcasting time" bonuses
                cast = std::chrono::floor<std::chrono::milliseconds>(cast * (1.0f + (PEntity->getMod(xi::Mod::BLACK_MAGIC_CAST) + PEntity->getMod(xi::Mod::GRIMOIRE_SPELLCASTING)) / 100.0f));
            }
            else
            {
                cast = std::chrono::floor<std::chrono::milliseconds>(cast * (1.0f + PEntity->getMod(xi::Mod::BLACK_MAGIC_CAST) / 100.0f));
            }
        }
    }
    else if (PSpell->getSpellGroup() == xi::SpellGroup::White)
    {
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Celerity))
        {
            uint16 bonus = 0;
            // Only apply Alacrity/celerity mod if the spell element matches the weather.
            if (battleutils::WeatherMatchesElement(battleutils::GetWeather(PEntity, false), PSpell->getElement()))
            {
                bonus += PEntity->getMod(xi::Mod::ALACRITY_CELERITY_EFFECT);
            }

            // SCH JP: Stratagem II - 1% reduction in cast time per point
            if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
            {
                bonus += PChar->PJobPoints->GetJobPointValue(xi::JobPoint::StratagemEffectIi);
            }

            cast -= std::chrono::floor<std::chrono::milliseconds>(base * ((50 + bonus) / 100.0f));
            applyArts = false;
        }
        else if (applyArts)
        {
            if (PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::LightArts, xi::StatusEffect::AddendumWhite }))
            {
                // Add any "Grimoire: Reduces spellcasting time" bonuses
                cast = std::chrono::floor<std::chrono::milliseconds>(cast * (1.0f + (PEntity->getMod(xi::Mod::WHITE_MAGIC_CAST) + PEntity->getMod(xi::Mod::GRIMOIRE_SPELLCASTING)) / 100.0f));
            }
            else
            {
                cast = std::chrono::floor<std::chrono::milliseconds>(cast * (1.0f + PEntity->getMod(xi::Mod::WHITE_MAGIC_CAST) / 100.0f));
            }
        }
    }
    else if (PSpell->getSpellGroup() == xi::SpellGroup::Summoning)
    {
        auto amount = 1000ms * PEntity->getMod(xi::Mod::SUMMONING_MAGIC_CAST);

        if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity); PChar && settings::get<bool>("main.ENABLE_SMN_MAGIC_CAST_TIME_MERIT"))
        {
            amount += std::chrono::floor<std::chrono::milliseconds>(base * 0.01 * PChar->PMeritPoints->GetMeritValue(xi::Merit::SummoningMagicCastTime, PChar));
        }

        if (cast > amount)
        {
            cast -= std::max<timer::duration>(amount, 0s);
        }
        else
        {
            cast = 0s;
        }
    }
    else if (PSpell->getSpellGroup() == xi::SpellGroup::Song)
    {
        // Effect power: cast time reduction (%)
        if (auto* PPianissimo = PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Pianissimo); PPianissimo && PSpell->getAOE() == xi::SpellAoe::Pianissimo)
        {
            cast = std::chrono::floor<std::chrono::milliseconds>(base * (1.0f - PPianissimo->GetPower() / 100.0f));
        }
        // Effect power: instant cast chance (%)
        if (auto* PNightingale = PEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Nightingale))
        {
            if (xirand::GetRandomNumber(100) < PNightingale->GetPower())
            {
                return 0s;
            }
            cast = std::chrono::floor<std::chrono::milliseconds>(cast * 0.5f);
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Troubadour))
        {
            cast = std::chrono::floor<std::chrono::milliseconds>(cast * 1.5f);
        }
        uint16 songcasting = PEntity->getMod(xi::Mod::SONG_SPELLCASTING_TIME);
        cast               = std::chrono::floor<std::chrono::milliseconds>(cast * (1.0f - (std::min<uint16>(songcasting, 50) / 100.0f)));
    }
    else if (PSpell->getSpellGroup() == xi::SpellGroup::Ninjutsu)
    {
        if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
        {
            uint8 jpValue = PChar->PJobPoints->GetJobPointValue(xi::JobPoint::NinjutsuCastTimeBonus);
            cast          = std::chrono::floor<std::chrono::milliseconds>(cast * (1.0f - (0.03f * jpValue)));
        }
    }

    int16 fastCast = std::clamp<int16>(PEntity->getMod(xi::Mod::FASTCAST), -100, 50);
    if (PSpell->getSkillType() == xi::SkillType::ElementalMagic) // Elemental Celerity reductions
    {
        fastCast += PEntity->getMod(xi::Mod::ELEMENTAL_CELERITY);
    }
    else if (PSpell->isCure()) // Cure cast time reductions
    {
        fastCast += PEntity->getMod(xi::Mod::CURE_CAST_TIME);
        if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
        {
            fastCast += PChar->PMeritPoints->GetMeritValue(xi::Merit::CureCastTime, PChar);
        }
    }
    else if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity); PSpell->getSkillType() == xi::SkillType::Geomancy && PChar)
    {
        fastCast += PChar->PJobPoints->GetJobPointValue(xi::JobPoint::WidenedCompassEffect);
    }

    fastCast                  = std::clamp<int16>(fastCast, -100, 80);
    int16 uncappedFastCast    = std::clamp<int16>(PEntity->getMod(xi::Mod::UFASTCAST), -100, 100);
    int16 inspirationFastCast = std::clamp<int16>(PEntity->getMod(xi::Mod::INSPIRATION_FAST_CAST), -100, 100);

    // Add in fast cast from Divine Benison
    if (PSpell->isNa())
    {
        uncappedFastCast = std::clamp<int16>(uncappedFastCast + PEntity->getMod(xi::Mod::DIVINE_BENISON), -100, 100);
    }

    float sumFastCast = std::clamp<float>((float)(fastCast + uncappedFastCast + inspirationFastCast), -100.0f, 100.0f);

    return std::chrono::floor<std::chrono::milliseconds>(cast * ((100.0f - sumFastCast) / 100.0f));
}

auto CalculateSpellCost(CBattleEntity* PEntity, CSpell* PSpell) -> uint16
{
    if (PSpell == nullptr)
    {
        ShowWarning("battleutils::CalculateMPCost Spell is nullptr");
        return 0;
    }

    // ninja tools or bard song
    if (!PSpell->hasMPCost())
    {
        return 0;
    }

    bool   applyArts = true;
    uint16 base      = PSpell->getMPCost();
    if (PSpell->getID() == xi::Spell::Embrava || PSpell->getID() == xi::Spell::Kaustra) // Embrava/Kaustra
    {
        base = (uint16)(PEntity->health.maxmp * 0.2);
    }

    int16 cost = base;

    if (PSpell->getSpellGroup() == xi::SpellGroup::Black)
    {
        if (PSpell->getAOE() == xi::SpellAoe::RadialMani && PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Manifestation))
        {
            cost *= 2;
            applyArts = false;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Parsimony))
        {
            cost /= 2;
            applyArts = false;
        }
        else if (applyArts)
        {
            cost += (int16)(base * (PEntity->getMod(xi::Mod::BLACK_MAGIC_COST) / 100.0f));
        }
    }
    else if (PSpell->getSpellGroup() == xi::SpellGroup::White)
    {
        if (PSpell->getAOE() == xi::SpellAoe::RadialAcce && PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Accession))
        {
            cost *= 2;
            applyArts = false;
        }
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Penury))
        {
            cost /= 2;
            applyArts = false;
        }
        else if (applyArts)
        {
            cost += (int16)(base * (PEntity->getMod(xi::Mod::WHITE_MAGIC_COST) / 100.0f));
        }
    }

    const auto mpCostReduction = PEntity->getMod(xi::Mod::MP_COST_REDUCTION);
    if (mpCostReduction > 0)
    {
        cost = cost * (1.f - static_cast<float>(mpCostReduction) / 100.f);
    }

    if (xirand::GetRandomNumber(100) < (PEntity->getMod(xi::Mod::NO_SPELL_MP_DEPLETION)))
    {
        cost = 0;
    }
    return std::clamp<int16>(cost, 0, 9999);
}

auto CanAffordSpell(CBattleEntity* PEntity, CSpell* PSpell, uint8 flags) -> bool
{
    if (PEntity == nullptr)
    {
        return false;
    }

    // Check if entity bypasses MP costs
    if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Manafont) ||
        (flags & MAGICFLAGS_IGNORE_MP))
    {
        return true;
    }

    // Special handling for mobs with NO_SPELL_COST modifier
    if (auto PMob = dynamic_cast<CMobEntity*>(PEntity))
    {
        if (PMob->getMobMod(xi::MobMod::NoSpellCost) > 0)
        {
            return true;
        }
    }

    // Check if spell has MP cost and if entity has enough MP
    if (PSpell->hasMPCost())
    {
        uint16 spellCost = CalculateSpellCost(PEntity, PSpell);
        return PEntity->health.mp >= spellCost;
    }

    return true; // No MP cost required
}

auto CalculateSpellRecastTime(CBattleEntity* PEntity, CSpell* PSpell) -> timer::duration
{
    if (PSpell == nullptr)
    {
        return 0s;
    }

    auto base   = PSpell->getRecastTime();
    auto recast = base;

    const auto recastReductionCap                 = settings::get<float>("map.SPELL_RECAST_REDUCTION_CAP");
    const auto alacrityCelerityRecastReductionCap = recastReductionCap + 10.0f;

    const auto recastCapFloor = [base](float reductionCap)
    {
        return std::chrono::floor<std::chrono::milliseconds>(base * (1.0f - (reductionCap / 100.0f)));
    };

    // get Fast Cast reduction, caps at 80%/2 = 40% reduction in recast -- https://www.bg-wiki.com/ffxi/Fast_Cast
    float fastCastReduction = std::clamp(static_cast<float>(PEntity->getMod(xi::Mod::FASTCAST)) / 2.0f, 0.0f, 40.0f);
    // no known cap (limited by Inspiration merits + Futhark Trousers augment for a total retail cap value of 60%/2 = 30%)
    float inspirationRecastReduction = static_cast<float>(PEntity->getMod(xi::Mod::INSPIRATION_FAST_CAST)) / 2.0f;

    // Apply Fast Cast & Inspiration
    recast = std::chrono::floor<std::chrono::milliseconds>(recast * ((100.0f - (fastCastReduction + inspirationRecastReduction)) / 100.0f));

    // Apply Haste (Magic and Gear)
    int32 hasteMagic = std::clamp<int32>(PEntity->getMod(xi::Mod::HASTE_MAGIC), -10000, 4375); // 43.75% cap -- handle 100% slow for weakness
    int32 hasteGear  = std::min<int32>(PEntity->getMod(xi::Mod::HASTE_GEAR), 2500);            // 25% haste cap, slow is uncapped
    int32 haste      = hasteMagic + hasteGear;
    recast           = std::chrono::floor<std::chrono::milliseconds>(recast * ((10000.0f - haste) / 10000.0f));

    if (PSpell->getSpellGroup() == xi::SpellGroup::Song)
    {
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Nightingale))
        {
            recast = std::chrono::floor<std::chrono::milliseconds>(recast * 0.5f);
        }

        // The following modifiers are not multiplicative - as such they must be applied last.
        if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
        {
            if (PSpell->getID() == xi::Spell::MagicFinale) // apply Finale recast merits
            {
                recast -= std::chrono::seconds(PChar->PMeritPoints->GetMeritValue(xi::Merit::FinaleRecast, PChar));
            }

            if (PSpell->getID() == xi::Spell::FoeLullaby || PSpell->getID() == xi::Spell::FoeLullabyIi || PSpell->getID() == xi::Spell::HordeLullaby ||
                PSpell->getID() == xi::Spell::HordeLullabyIi) // apply Lullaby recast merits
            {
                recast -= std::chrono::seconds(PChar->PMeritPoints->GetMeritValue(xi::Merit::LullabyRecast, PChar));
            }
        }
        recast -= std::chrono::seconds(PEntity->getMod(xi::Mod::SONG_RECAST_DELAY));
    }

    if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Composure))
    {
        recast = std::chrono::floor<std::chrono::milliseconds>(recast * 1.25f);
    }

    if (PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::Hasso, xi::StatusEffect::Seigan }))
    {
        recast = std::chrono::floor<std::chrono::milliseconds>(recast * 1.5f);
    }

    recast = std::max<timer::duration>(recast, recastCapFloor(recastReductionCap));

    int32 recastMod = 0;
    switch (PSpell->getSkillType())
    {
        case xi::SkillType::ElementalMagic:
            recastMod = PEntity->getMod(xi::Mod::ELEMENTAL_MAGIC_RECAST);
            break;
        case xi::SkillType::BlueMagic:
            recastMod = PEntity->getMod(xi::Mod::BLUE_MAGIC_RECAST);
            break;
        case xi::SkillType::HealingMagic:
            recastMod = PEntity->getMod(xi::Mod::HEALING_MAGIC_RECAST);
            break;
        case xi::SkillType::EnfeeblingMagic:
            recastMod = PEntity->getMod(xi::Mod::ENFEEBLING_MAGIC_RECAST);
            break;
        case xi::SkillType::EnhancingMagic:
            recastMod = PEntity->getMod(xi::Mod::ENHANCING_MAGIC_RECAST);
            break;
        default:
            break;
    }

    recast = std::chrono::floor<std::chrono::milliseconds>(recast * ((100.0f + recastMod) / 100.0f));

    // Light/Dark arts recast bonus/penalties applies after other bonuses
    if (PSpell->getSpellGroup() == xi::SpellGroup::Black)
    {
        if (PSpell->getAOE() == xi::SpellAoe::RadialMani && PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Manifestation))
        {
            if (PEntity->GetMJob() == xi::Job::SCH)
            {
                recast *= 2;
            }
            else
            {
                recast *= 3;
            }
        }
        else if (PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::DarkArts, xi::StatusEffect::AddendumBlack }))
        {
            // Add any "Grimoire: Reduces spellcasting time" bonuses + Dark Arts bonus
            recast = std::chrono::floor<std::chrono::milliseconds>(recast * ((100.0f + PEntity->getMod(xi::Mod::BLACK_MAGIC_RECAST) + PEntity->getMod(xi::Mod::GRIMOIRE_SPELLCASTING)) / 100.0f));
        }
        else
        {
            recast = std::chrono::floor<std::chrono::milliseconds>(recast * ((100.0f + PEntity->getMod(xi::Mod::BLACK_MAGIC_RECAST)) / 100.0f));
        }

        recast = std::max<timer::duration>(recast, recastCapFloor(recastReductionCap));

        // https://www.bg-wiki.com/ffxi/Alacrity
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Alacrity))
        {
            recast = std::chrono::floor<std::chrono::milliseconds>(recast * 0.60); // 40% reduction from Alacrity alone

            auto reductionCap = recastReductionCap;

            // the relic feet bonus only applies when the spell element matches the weather, and only then does the cap extend to 90%
            if (battleutils::WeatherMatchesElement(battleutils::GetWeather(PEntity, false), PSpell->getElement()))
            {
                uint16 bonus = PEntity->getMod(xi::Mod::ALACRITY_CELERITY_EFFECT);
                if (bonus > 0)
                {
                    recast       = std::chrono::floor<std::chrono::milliseconds>(recast * ((100 - bonus) / 100.0f));
                    reductionCap = alacrityCelerityRecastReductionCap;
                }
            }

            recast = std::max<timer::duration>(recast, recastCapFloor(reductionCap));
        }
    }
    else if (PSpell->getSpellGroup() == xi::SpellGroup::White)
    {
        if (PSpell->getAOE() == xi::SpellAoe::RadialAcce && PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Accession))
        {
            if (PEntity->GetMJob() == xi::Job::SCH)
            {
                recast *= 2;
            }
            else
            {
                recast *= 3;
            }
        }

        if (PEntity->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::LightArts, xi::StatusEffect::AddendumWhite }))
        {
            // Add any "Grimoire: Reduces spellcasting time" bonuses + Light Arts bonus
            recast = std::chrono::floor<std::chrono::milliseconds>(recast * ((100.0f + PEntity->getMod(xi::Mod::WHITE_MAGIC_RECAST) + PEntity->getMod(xi::Mod::GRIMOIRE_SPELLCASTING)) / 100.0f));
        }
        else
        {
            recast = std::chrono::floor<std::chrono::milliseconds>(recast * ((100.0f + PEntity->getMod(xi::Mod::WHITE_MAGIC_RECAST)) / 100.0f));
        }

        recast = std::max<timer::duration>(recast, recastCapFloor(recastReductionCap));

        // https://www.bg-wiki.com/ffxi/Celerity
        if (PEntity->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Celerity))
        {
            recast = std::chrono::floor<std::chrono::milliseconds>(recast * 0.60); // 40% reduction from Celerity alone

            auto reductionCap = recastReductionCap;

            // the relic feet bonus only applies when the spell element matches the weather, and only then does the cap extend to 90%
            if (battleutils::WeatherMatchesElement(battleutils::GetWeather(PEntity, false), PSpell->getElement()))
            {
                uint16 bonus = PEntity->getMod(xi::Mod::ALACRITY_CELERITY_EFFECT);
                if (bonus > 0)
                {
                    recast       = std::chrono::floor<std::chrono::milliseconds>(recast * ((100 - bonus) / 100.0f));
                    reductionCap = alacrityCelerityRecastReductionCap;
                }
            }

            recast = std::max<timer::duration>(recast, recastCapFloor(reductionCap));
        }
    }

    recast = std::max<timer::duration>(recast, 0s);

    return recast;
}

auto CalculateWeaponSkillTP(CBattleEntity* PEntity, CWeaponSkill* PWeaponSkill, int16 spentTP) -> int16
{
    // apply TP Bonus
    int16 tp = spentTP + PEntity->getMod(xi::Mod::TP_BONUS);

    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        uint8 damslot = SLOT_MAIN;
        if (PWeaponSkill->getID() >= 192 && PWeaponSkill->getID() <= 221)
        {
            damslot = SLOT_RANGED;
        }

        // remove TP Bonus from offhand weapon
        // TODO -- don't remove TP bonus if this TP bonus is from an augment (or perhaps add a second TP bonus stat.)
        if (PChar->m_Weapons[SLOT_SUB])
        {
            tp -= battleutils::GetScaledItemModifier(PEntity, PChar->m_Weapons[SLOT_SUB], xi::Mod::TP_BONUS);
        }

        // if ranged WS, remove TP bonus from mainhand weapon
        if (damslot == SLOT_RANGED)
        {
            if (PChar->m_Weapons[SLOT_MAIN])
            {
                tp -= battleutils::GetScaledItemModifier(PEntity, PChar->m_Weapons[SLOT_MAIN], xi::Mod::TP_BONUS);
            }
        }
        else
        {
            // if melee WS, remove TP bonus from ranged weapon
            // TODO -- don't remove TP bonus if this TP bonus is from an augment (or perhaps add a second TP bonus stat.)
            if (PChar->m_Weapons[SLOT_RANGED])
            {
                tp -= battleutils::GetScaledItemModifier(PEntity, PChar->m_Weapons[SLOT_RANGED], xi::Mod::TP_BONUS);
            }

            // Add Fencer TP Bonus
            CItemWeapon*    PMain      = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[SLOT_MAIN]);
            CItemEquipment* PSub       = PChar->getEquip(SLOT_SUB);
            CItemWeapon*    PSubWeapon = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[SLOT_SUB]);

            if (PMain && !PMain->isTwoHanded() && !PMain->isHandToHand() &&
                (!PSub || (PSubWeapon && PSubWeapon->getSkillType() == xi::SkillType::None) || PSub->IsShield()))
            {
                tp += PEntity->getMod(xi::Mod::FENCER_TP_BONUS);
            }
        }
    }

    return std::min(tp, (int16)3000);
}

auto RemoveAmmo(CCharEntity* PChar, int quantity) -> bool
{
    CItemWeapon* PItem = static_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));

    if (PItem)
    {
        if ((PItem->getQuantity() - quantity) < 1)
        {
            auto  eloc = PChar->equipLocation(SLOT_AMMO);
            uint8 slot = eloc ? eloc->Slot : 0;
            auto  loc  = eloc ? eloc->Container : xi::Container::Inventory;
            charutils::UnequipItem(PChar, SLOT_AMMO);
            if (auto transaction = ItemClaimTransaction::start(PChar); !transaction || !transaction->take(loc, slot, quantity) || !transaction->commit())
            {
                ShowErrorFmt("battleutils: {} did not spend {} ammo in slot {}", PChar->getName(), quantity, slot);
            }
            else
            {
                PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
            }

            return true;
        }
        else
        {
            const auto ammoLoc = PChar->equipLocation(SLOT_AMMO);
            if (!ammoLoc)
            {
                ShowErrorFmt("battleutils: {} has ammo equipped but no ammo location", PChar->getName());
                return false;
            }

            if (auto transaction = ItemClaimTransaction::start(PChar); !transaction || !transaction->take(ammoLoc->Container, ammoLoc->Slot, quantity) || !transaction->commit())
            {
                ShowErrorFmt("battleutils: {} did not spend {} ammo in slot {}", PChar->getName(), quantity, ammoLoc->Slot);
            }
            else
            {
                PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
            }

            return false;
        }
    }
    return false;
}

auto GetMeritValue(CBattleEntity* PEntity, xi::Merit merit) -> int32
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        return PChar->PMeritPoints->GetMeritValue(merit, PChar);
    }
    return 0;
}

auto GetScaledItemModifier(CBattleEntity* PEntity, CItemEquipment* PItem, xi::Mod mod, bool isDelevel /* = false */) -> int32
{
    if (!PEntity || !PItem)
    {
        ShowWarning("battleutils::GetScaledItemModifier() - PEntity or PItem received as null.");
        return 0;
    }

    // When a player delevels - their level has already been decremented by the time we perform this check
    // To avoid not removing all of the stats given upon equip, we run this check with the previous level.
    int playerLevel = isDelevel ? PEntity->GetMLevel() + 1 : PEntity->GetMLevel();

    if (playerLevel < PItem->getReqLvl())
    {
        auto modAmount = PItem->getModifier(mod);
        switch (mod)
        {
            case xi::Mod::DEF:
            case xi::Mod::MAIN_DMG_RATING:
            case xi::Mod::SUB_DMG_RATING:
            case xi::Mod::RANGED_DMG_RATING:
                modAmount *= 3;
                modAmount /= 4;
                break;
            case xi::Mod::HP:
            case xi::Mod::MP:
                modAmount /= 2;
                break;
            case xi::Mod::STR:
            case xi::Mod::DEX:
            case xi::Mod::VIT:
            case xi::Mod::AGI:
            case xi::Mod::INT:
            case xi::Mod::MND:
            case xi::Mod::CHR:
            case xi::Mod::ATT:
            case xi::Mod::RATT:
            case xi::Mod::ACC:
            case xi::Mod::RACC:
            case xi::Mod::MATT:
            case xi::Mod::MACC:
                modAmount /= 3;
                break;
            default:
                modAmount = 0;
                break;
        }
        return modAmount / PItem->getReqLvl();
    }
    else
    {
        return PItem->getModifier(mod);
    }
}

auto GetSpikesDamageType(const ActionReactKind spikesType) -> xi::DamageType
{
    switch (spikesType)
    {
        // Action packet animation string order
        case ActionReactKind::BlazeSpikes:
            return xi::DamageType::Fire;
        case ActionReactKind::IceSpikes:
            return xi::DamageType::Ice;
        case ActionReactKind::DreadSpikes:
            return xi::DamageType::Dark;
        case ActionReactKind::CurseSpikes:
            return xi::DamageType::None;
        case ActionReactKind::ShockSpikes:
            return xi::DamageType::Thunder;
        case ActionReactKind::ReprisalSpikes:
            return xi::DamageType::Light;
        case ActionReactKind::WindSpikes:
            return xi::DamageType::Wind;
        case ActionReactKind::EarthSpikes:
            return xi::DamageType::Earth;
        case ActionReactKind::WaterSpikes:
            return xi::DamageType::Water;
        case ActionReactKind::DeathSpikes:
            return xi::DamageType::Dark;
        default:
            return xi::DamageType::None;
    }
}

auto GetEnspellDamageType(ENSPELL enspellType) -> xi::DamageType
{
    switch (enspellType)
    {
        case ENSPELL_I_FIRE:
        case ENSPELL_II_FIRE:
            return xi::DamageType::Fire;
        case ENSPELL_I_ICE:
        case ENSPELL_II_ICE:
            return xi::DamageType::Ice;
        case ENSPELL_I_WIND:
        case ENSPELL_II_WIND:
            return xi::DamageType::Wind;
        case ENSPELL_I_EARTH:
        case ENSPELL_II_EARTH:
            return xi::DamageType::Earth;
        case ENSPELL_I_THUNDER:
        case ENSPELL_II_THUNDER:
            return xi::DamageType::Thunder;
        case ENSPELL_I_WATER:
        case ENSPELL_II_WATER:
            return xi::DamageType::Water;
        case ENSPELL_I_LIGHT:
        case ENSPELL_II_LIGHT:
            return xi::DamageType::Light;
        case ENSPELL_I_DARK:
        case ENSPELL_II_DARK:
            return xi::DamageType::Dark;
        default:
            return xi::DamageType::None;
    }
}

auto GetRuneEnhancementDamageType(xi::StatusEffect runeEffect) -> xi::DamageType
{
    switch (runeEffect)
    {
        case xi::StatusEffect::Ignis:
            return xi::DamageType::Fire;
        case xi::StatusEffect::Gelus:
            return xi::DamageType::Ice;
        case xi::StatusEffect::Flabra:
            return xi::DamageType::Wind;
        case xi::StatusEffect::Tellus:
            return xi::DamageType::Earth;
        case xi::StatusEffect::Sulpor:
            return xi::DamageType::Thunder;
        case xi::StatusEffect::Unda:
            return xi::DamageType::Water;
        case xi::StatusEffect::Lux:
            return xi::DamageType::Light;
        case xi::StatusEffect::Tenebrae:
            return xi::DamageType::Dark;
        default:
            return xi::DamageType::None;
    }
}

auto GetRuneEnhancementElement(xi::StatusEffect runeEffect) -> xi::Element
{
    switch (runeEffect)
    {
        case xi::StatusEffect::Ignis:
            return xi::Element::Fire;
        case xi::StatusEffect::Gelus:
            return xi::Element::Ice;
        case xi::StatusEffect::Flabra:
            return xi::Element::Wind;
        case xi::StatusEffect::Tellus:
            return xi::Element::Earth;
        case xi::StatusEffect::Sulpor:
            return xi::Element::Thunder;
        case xi::StatusEffect::Unda:
            return xi::Element::Water;
        case xi::StatusEffect::Lux:
            return xi::Element::Light;
        case xi::StatusEffect::Tenebrae:
            return xi::Element::Dark;
        default:
            return xi::Element::None;
    }
}

auto GetCoverAbilityUser(CBattleEntity* PCoverAbilityTarget, CBattleEntity* PMob) -> CBattleEntity*
{
    CBattleEntity* PCoverAbilityUser    = nullptr;
    uint32         coverAbilityTargetID = PCoverAbilityTarget->id;

    // If the cover ability target is in a party, try to find a cover ability user
    if (PCoverAbilityTarget->PParty != nullptr)
    {
        for (auto* PMember : PCoverAbilityTarget->PParty->members)
        {
            if (coverAbilityTargetID == PMember->GetLocalVar("COVER_ABILITY_TARGET") &&
                PMember->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Cover) &&
                PMember->isAlive())
            {
                PCoverAbilityUser = PMember;
                break;
            }
        }

        if (PCoverAbilityUser != nullptr)
        {
            // using same variable names as trick attack function, for consistent understanding
            uint8 angleTAmob = worldAngle(PMob->loc.p, PCoverAbilityUser->loc.p);
            float distTAmob  = distance(PCoverAbilityUser->loc.p, PMob->loc.p);

            // check if cover user is within melee range and that cover target is in-line behind
            if (distTAmob <= PMob->GetMeleeRange(PCoverAbilityUser) &&           // make sure cover user is within melee range
                distTAmob >= worldAngleMinDistance &&                            // require closer target not be closer than .5 yalms (.5*.5=.25 distsquared) to mob
                distTAmob < distance(PCoverAbilityTarget->loc.p, PMob->loc.p) && // make sure cover user is closer to the mob than cover target
                areInLine(angleTAmob, PMob, PCoverAbilityTarget))
            {
                return PCoverAbilityUser;
            }
        }
    }
    return nullptr;
}

auto IsMagicCovered(CCharEntity* PCoverAbilityUser) -> bool
{
    return PCoverAbilityUser != nullptr && PCoverAbilityUser->getMod(xi::Mod::COVER_MAGIC_AND_RANGED) == 1;
}

void ConvertDmgToMP(CBattleEntity* PDefender, int32 damage, bool IsCovered)
{
    double dmgToMPMods = 0.0;

    // If attack was covered, get cover ability user's COVER_TO_MP mod
    if (IsCovered)
    {
        dmgToMPMods += PDefender->getMod(xi::Mod::COVER_TO_MP);
    }

    // Get ABSORB_PHYSDMG_TO_MP mod
    dmgToMPMods += PDefender->getMod(xi::Mod::ABSORB_PHYSDMG_TO_MP);

    // Calculate final absorbed MP
    int16 absorbedMP = static_cast<int16>(damage * (dmgToMPMods / 100.0));

    if (absorbedMP > 0)
    {
        PDefender->addMP(absorbedMP);
    }
}

auto CheckLiementAbsorb(CBattleEntity* PBattleEntity, xi::DamageType DamageType) -> float
{
    if (PBattleEntity)
    {
        auto* liementEffect = PBattleEntity->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Liement, 0);

        if (liementEffect)
        {
            uint16 absorbPower    = liementEffect->GetPower();
            uint16 absorbTypeBits = liementEffect->GetSubPower();
            uint16 numBits        = sizeof(absorbTypeBits) * 8;

            uint8 runeAbsorbCount = 0;

            for (int i = 0; i < numBits / 4; i++) // unpacking is limited to the size of the return value of GetPower/GetSubPower. If this ever expands more Runes can be packed.
            {
                xi::DamageType packedDamageType = static_cast<xi::DamageType>((absorbTypeBits >> i * 4) & 0xF); // unpack damage type 4 bits at a time

                if (packedDamageType == DamageType)
                {
                    runeAbsorbCount++;
                }
            }

            if (runeAbsorbCount > 0)
            {
                PBattleEntity->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Liement); // Liement absorbs once and disappears.
                float absorbMultiplier = (85 + runeAbsorbCount * absorbPower) / 100.0;

                return absorbMultiplier * -1;
            }
        }
    }
    return 1.0;
}

void addEcosystemKillerEffects(CBattleEntity* PBattleEntity)
{
    // Killer Effect
    switch (PBattleEntity->m_EcoSystem)
    {
        case xi::Ecosystem::Amorph:
            PBattleEntity->addModifier(xi::Mod::BIRD_KILLER, 5);
            break;
        case xi::Ecosystem::Aquan:
            PBattleEntity->addModifier(xi::Mod::AMORPH_KILLER, 5);
            break;
        case xi::Ecosystem::Arcana:
            PBattleEntity->addModifier(xi::Mod::UNDEAD_KILLER, 5);
            break;
        case xi::Ecosystem::Beast:
            PBattleEntity->addModifier(xi::Mod::LIZARD_KILLER, 5);
            break;
        case xi::Ecosystem::Bird:
            PBattleEntity->addModifier(xi::Mod::AQUAN_KILLER, 5);
            break;
        case xi::Ecosystem::Demon:
            PBattleEntity->addModifier(xi::Mod::DRAGON_KILLER, 5);
            break;
        case xi::Ecosystem::Dragon:
            PBattleEntity->addModifier(xi::Mod::DEMON_KILLER, 5);
            break;
        case xi::Ecosystem::Lizard:
            PBattleEntity->addModifier(xi::Mod::VERMIN_KILLER, 5);
            break;
        case xi::Ecosystem::Luminion:
            PBattleEntity->addModifier(xi::Mod::LUMINIAN_KILLER, 5);
            break;
        case xi::Ecosystem::Luminian:
            PBattleEntity->addModifier(xi::Mod::LUMINION_KILLER, 5);
            break;
        case xi::Ecosystem::Plantoid:
            PBattleEntity->addModifier(xi::Mod::BEAST_KILLER, 5);
            break;
        case xi::Ecosystem::Undead:
            PBattleEntity->addModifier(xi::Mod::ARCANA_KILLER, 5);
            break;
        case xi::Ecosystem::Vermin:
            PBattleEntity->addModifier(xi::Mod::PLANTOID_KILLER, 5);
            break;
        default:
            break;
    }
}

}; // namespace battleutils
