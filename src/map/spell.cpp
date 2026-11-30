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

#include <array>
#include <cstring>

#include "common/types/hash_map.h"
#include "data/datasets/animation_locks/dataset.h"
#include "data/datasets/spells/dataset.h"

#include "lua/luautils.h"

#include "blue_spell.h"
#include "mob_spell_list.h"
#include "monstrosity.h"
#include "spell.h"

#include "data/enums/msg_basic.h"
#include "entities/char_entity.h"
#include "entities/pet_entity.h"
#include "enums/four_cc.h"
#include "status_effect_container.h"
#include "utils/blueutils.h"
#include "utils/dataset_loader.h"

CSpell::CSpell(xi::Spell id)
: m_ID(id)
{
}

auto CSpell::clone() -> std::unique_ptr<CSpell>
{
    // no make_unique because it requires the copy constructor to be public
    return std::unique_ptr<CSpell>(new CSpell(*this));
}

void CSpell::setTotalTargets(uint16 total)
{
    m_totalTargets = total;
}

auto CSpell::getTotalTargets() const -> uint16
{
    return m_totalTargets;
}

void CSpell::setID(xi::Spell id)
{
    m_ID = id;
}

auto CSpell::getID() -> xi::Spell
{
    return m_ID;
}

auto CSpell::getJob(xi::Job JobID) -> uint8
{
    return m_job[std::to_underlying(JobID)];
}

void CSpell::setJob(const std::map<xi::Job, uint8>& jobs)
{
    m_job.fill(255);
    for (const auto& [job, level] : jobs)
    {
        m_job[std::to_underlying(job)] = level;
    }
}

auto CSpell::getCastTime() const -> timer::duration
{
    return m_castTime;
}

void CSpell::setCastTime(timer::duration CastTime)
{
    m_castTime = CastTime;
}

auto CSpell::getRecastTime() const -> timer::duration
{
    return m_recastTime;
}

void CSpell::setRecastTime(timer::duration RecastTime)
{
    m_recastTime = RecastTime;
}

auto CSpell::getName() -> const std::string&
{
    return m_name;
}

void CSpell::setName(const std::string& name)
{
    m_name = name;
}

auto CSpell::getSpellGroup() const -> xi::SpellGroup
{
    return m_spellGroup;
}

auto CSpell::getSpellFamily() -> xi::SpellFamily
{
    return m_spellFamily;
}

void CSpell::setSpellGroup(xi::SpellGroup SpellGroup)
{
    m_spellGroup = SpellGroup;
}

void CSpell::setSpellFamily(xi::SpellFamily SpellFamily)
{
    m_spellFamily = SpellFamily;
}

auto CSpell::getSkillType() const -> xi::SkillType
{
    return m_skillType;
}

void CSpell::setSkillType(xi::SkillType SkillType)
{
    m_skillType = SkillType;
}

auto CSpell::isBuff() const -> bool
{
    return (getValidTarget() & xi::TargetType::Self) != xi::TargetType::None && (getValidTarget() & xi::TargetType::Enemy) == xi::TargetType::None;
}

auto CSpell::statusEffect() const -> Maybe<xi::StatusEffect>
{
    return statusEffect_;
}

void CSpell::setStatusEffect(const Maybe<xi::StatusEffect> statusEffect)
{
    statusEffect_ = statusEffect;
}

auto CSpell::statusEffectTier() const -> uint8
{
    return statusEffectTier_;
}

void CSpell::setStatusEffectTier(const uint8 tier)
{
    statusEffectTier_ = tier;
}

auto CSpell::tookEffect() const -> bool
{
    return !(m_message == xi::MsgBasic::MagicNoEffect || m_message == xi::MsgBasic::MagicResistedTarget || m_message == xi::MsgBasic::NoEffect || m_message == xi::MsgBasic::MagicResist || m_message == xi::MsgBasic::MagicCompleteResist || m_message == xi::MsgBasic::MagicFail);
}

auto CSpell::hasMPCost() -> bool
{
    return m_spellGroup != xi::SpellGroup::Song && m_spellGroup != xi::SpellGroup::Ninjutsu && m_spellGroup != xi::SpellGroup::Trust;
}

auto CSpell::isHeal() -> bool
{
    return ((getValidTarget() & xi::TargetType::Self) != xi::TargetType::None && getSkillType() == xi::SkillType::HealingMagic) || m_ID == xi::Spell::Pollen || m_ID == xi::Spell::WildCarrot ||
           m_ID == xi::Spell::HealingBreeze || m_ID == xi::Spell::MagicFruit;
}

auto CSpell::isCure() -> bool
{
    return ((static_cast<uint16>(m_ID) >= 1 && static_cast<uint16>(m_ID) <= 11) || m_ID == xi::Spell::Cura || m_ID == xi::Spell::CuraIi ||
            m_ID == xi::Spell::CuraIii);
}

auto CSpell::isDebuff() -> bool
{
    return ((getValidTarget() & xi::TargetType::Enemy) != xi::TargetType::None && getSkillType() == xi::SkillType::EnfeeblingMagic) || m_spellFamily == xi::SpellFamily::EleDot ||
           m_spellFamily == xi::SpellFamily::Bio || m_ID == xi::Spell::Stun || m_ID == xi::Spell::Curse;
}

auto CSpell::isNa() -> bool
{
    return (static_cast<uint16>(m_ID) >= 14 && static_cast<uint16>(m_ID) <= 20) || m_ID == xi::Spell::Erase;
}

auto CSpell::isRaise() -> bool
{
    return (static_cast<uint16>(m_ID) >= 12 && static_cast<uint16>(m_ID) <= 13) || m_ID == xi::Spell::RaiseIii || m_ID == xi::Spell::Arise;
}

auto CSpell::isSevere() -> bool
{
    return m_ID == xi::Spell::Death || m_ID == xi::Spell::Impact || m_ID == xi::Spell::Meteor || m_ID == xi::Spell::MeteorIi || m_ID == xi::Spell::Comet;
}

auto CSpell::canHitShadow() -> bool
{
    return m_ID != xi::Spell::MeteorIi && canTargetEnemy();
}

auto CSpell::dealsDamage() const -> bool
{
    // damage or drain hp
    return m_message == xi::MsgBasic::MagicDmg || m_message == xi::MsgBasic::MagicDrainsHp || m_message == xi::MsgBasic::MagicBurstDamage || m_message == xi::MsgBasic::MagicBurstDrainsHp;
}

auto CSpell::getRadius() const -> float
{
    return m_radius;
}

auto CSpell::getZoneMisc() const -> xi::ZoneMisc
{
    return m_zoneMisc;
}

void CSpell::setZoneMisc(xi::ZoneMisc Misc)
{
    m_zoneMisc = Misc;
}

auto CSpell::getAnimationID() const -> ActionAnimation
{
    return static_cast<ActionAnimation>(m_animation);
}

void CSpell::setAnimationID(uint16 AnimationID)
{
    m_animation = AnimationID;
}

auto CSpell::getAnimationTime() const -> timer::duration
{
    return m_animationTime;
}

void CSpell::setAnimationTime(timer::duration AnimationTime)
{
    m_animationTime = AnimationTime;
}

auto CSpell::getMPCost() const -> uint16
{
    return m_mpCost;
}

void CSpell::setMPCost(uint16 MP)
{
    m_mpCost = MP;
}

auto CSpell::canTargetEnemy() const -> bool
{
    return (getValidTarget() & xi::TargetType::Enemy) != xi::TargetType::None && (getValidTarget() & xi::TargetType::Self) == xi::TargetType::None;
}

auto CSpell::getAOE() const -> xi::SpellAoe
{
    return m_AOE;
}

void CSpell::setAOE(const xi::SpellAoe AOE)
{
    m_AOE = AOE;
}

auto CSpell::getValidTarget() const -> xi::TargetType
{
    return m_ValidTarget;
}

void CSpell::setValidTarget(xi::TargetType ValidTarget)
{
    m_ValidTarget = ValidTarget;
}

auto CSpell::getMessage() const -> xi::MsgBasic
{
    return m_message;
}

void CSpell::setMessage(const xi::MsgBasic message)
{
    m_message = message;
}

auto CSpell::getMagicBurstMessage() const -> xi::MsgBasic
{
    return m_MagicBurstMessage;
}

void CSpell::setMagicBurstMessage(const xi::MsgBasic message)
{
    m_MagicBurstMessage = message;
}

auto CSpell::getModifier() const -> ActionModifier
{
    return m_MessageModifier;
}

void CSpell::setModifier(const ActionModifier modifier)
{
    m_MessageModifier = modifier;
}

auto CSpell::isCritical() const -> bool
{
    return critical_;
}

void CSpell::setCritical(const bool isCritical)
{
    critical_ = isCritical;
}

void CSpell::setPrimaryTargetID(uint32 targid)
{
    m_primaryTargetID = targid;
}

auto CSpell::getElement() const -> uint16
{
    return m_element;
}

void CSpell::setElement(uint16 element)
{
    m_element = element;
}

void CSpell::setCE(int32 ce)
{
    m_CE = ce;
}

auto CSpell::getCE() const -> int32
{
    return m_CE;
}

void CSpell::setRadius(float radius)
{
    m_radius = radius;
}

void CSpell::setVE(int32 ve)
{
    m_VE = ve;
}

auto CSpell::getVE() const -> int32
{
    return m_VE;
}

void CSpell::setModifiedRecast(timer::duration mrec)
{
    m_modifiedRecastTime = mrec;
}

auto CSpell::getModifiedRecast() const -> timer::duration
{
    return m_modifiedRecastTime;
}

auto CSpell::getRequirements() const -> xi::SpellRequirement
{
    return m_requirements;
}

void CSpell::setRequirements(const xi::SpellRequirement requirements)
{
    m_requirements = requirements;
}

auto CSpell::getFlag() const -> uint8
{
    return m_flag;
}

void CSpell::setFlag(uint8 flag)
{
    m_flag = flag;
}

auto CSpell::getContent() const -> xi::Content
{
    return m_content;
}

auto CSpell::getRange() const -> float
{
    return m_range;
}

auto CSpell::getPrimaryTargetID() const -> uint32
{
    return m_primaryTargetID;
}

auto CSpell::getFourCC(const bool interrupt) const -> FourCC
{
    switch (this->getSpellGroup())
    {
        case xi::SpellGroup::White:
            return interrupt ? FourCC::WhiteMagicInterrupt : FourCC::WhiteMagicCast;
        case xi::SpellGroup::Black:
            return interrupt ? FourCC::BlackMagicInterrupt : FourCC::BlackMagicCast;
        case xi::SpellGroup::Blue:
            return interrupt ? FourCC::BlueMagicInterrupt : FourCC::BlueMagicCast;
        case xi::SpellGroup::Song:
            return interrupt ? FourCC::SongMagicInterrupt : FourCC::SongMagicCast;
        case xi::SpellGroup::Ninjutsu:
            return interrupt ? FourCC::NinjutsuMagicInterrupt : FourCC::NinjutsuMagicCast;
        case xi::SpellGroup::Summoning:
            return interrupt ? FourCC::SummonMagicInterrupt : FourCC::SummonMagicCast;
        case xi::SpellGroup::Geomancy:
            return interrupt ? FourCC::GeomancyMagicInterrupt : FourCC::GeomancyMagicCast;
        case xi::SpellGroup::Trust:
            return interrupt ? FourCC::TrustMagicInterrupt : FourCC::TrustMagicCast;
        case xi::SpellGroup::None:
        default:
            // Uh...
            return FourCC::WhiteMagicInterrupt;
    }
}

void CSpell::setContent(const xi::Content content)
{
    m_content = content;
}

void CSpell::setRange(float range)
{
    m_range = range;
}

// Implement namespace to work with spells
namespace spell
{

namespace
{

std::array<CSpell*, MAX_SPELL_ID> PSpellList;           // spell list
std::map<uint16, uint16>          PMobSkillToBlueSpell; // maps the skill id (key) to spell id (value).

} // namespace

// Load a list of spells
void LoadSpellList()
{
    const auto animationLocks = xi::data::loadDataset<xi::data::datasets::animation_locks::Dataset>();

    for (const auto& entry : xi::data::loadDataset<xi::data::datasets::spells::Dataset>())
    {
        CSpell* PSpell = nullptr;

        const auto id = entry.Id;
        if (entry.Group == xi::SpellGroup::Blue)
        {
            PSpell = new CBlueSpell(id);
        }
        else
        {
            PSpell = new CSpell(id);
        }

        PSpell->setName(entry.Name);

        PSpell->setJob(entry.JobLevels);

        PSpell->setSpellGroup(entry.Group);
        PSpell->setSpellFamily(entry.Family);
        PSpell->setValidTarget(entry.Targets);
        PSpell->setSkillType(entry.Skill);
        PSpell->setCastTime(entry.CastTime);
        PSpell->setRecastTime(entry.RecastTime);
        PSpell->setAnimationID(entry.Animation);
        PSpell->setAnimationTime(animationLocks.find(ActionCategory::MagicFinish, entry.Animation).value_or(std::chrono::milliseconds(2000)));
        PSpell->setMPCost(entry.MpCost);
        PSpell->setAOE(entry.Aoe);
        PSpell->setElement(static_cast<uint16>(entry.Element));
        PSpell->setZoneMisc(entry.ZoneMisc);
        PSpell->setMessage(entry.Message);
        PSpell->setMagicBurstMessage(entry.MagicBurstMessage);
        PSpell->setCE(static_cast<int32>(entry.CumulativeEnmity));
        PSpell->setVE(static_cast<int32>(entry.VolatileEnmity));
        PSpell->setRequirements(entry.Requirements);
        PSpell->setContent(entry.Content);
        PSpell->setRange(entry.Range);
        PSpell->setRadius(entry.Radius);

        PSpell->setStatusEffect(entry.StatusEffect);
        PSpell->setStatusEffectTier(entry.StatusEffectTier);

        PSpellList[std::to_underlying(entry.Id)] = PSpell;

        std::string switchKey = "";
        switch (PSpell->getSpellGroup())
        {
            case xi::SpellGroup::White:
            {
                switchKey = "white";
            }
            break;
            case xi::SpellGroup::Black:
            {
                switchKey = "black";
            }
            break;
            case xi::SpellGroup::Song:
            {
                switchKey = "songs";
            }
            break;
            case xi::SpellGroup::Ninjutsu:
            {
                switchKey = "ninjutsu";
            }
            break;
            case xi::SpellGroup::Summoning:
            {
                switchKey = "summoning";
            }
            break;
            case xi::SpellGroup::Blue:
            {
                switchKey = "blue";
            }
            break;
            case xi::SpellGroup::Geomancy:
            {
                switchKey = "geomancy";
            }
            break;
            case xi::SpellGroup::Trust:
            {
                switchKey = "trust";
            }
            break;
            default:
            {
                ShowError("spell::LoadSpellList: Spell %s doesnt have a SpellGroup", PSpell->getName());
            }
            break;
        }

        const auto filename = fmt::format("./scripts/actions/spells/{}/{}.lua", switchKey, PSpell->getName());
        luautils::LoadLuaObjectFromFile(filename);
    }

    auto rset = db::preparedStmt("SELECT spellid, mob_skill_id, set_points, trait_category, trait_category_weight, "
                                 "primary_sc, secondary_sc, tertiary_sc, knockback "
                                 "FROM blue_spell_list");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        const auto spellId = rset->get<uint16>("spellid");
        if (spellId >= MAX_SPELL_ID || PSpellList[spellId] == nullptr || PSpellList[spellId]->getSpellGroup() != xi::SpellGroup::Blue)
        {
            continue;
        }

        if (!luautils::IsContentEnabled(PSpellList[spellId]->getContent()))
        {
            continue;
        }

        auto* PBlueSpell = static_cast<CBlueSpell*>(PSpellList[spellId]);

        PBlueSpell->setMonsterSkillId(rset->get<uint16>("mob_skill_id"));
        PBlueSpell->setSetPoints(rset->get<uint16>("set_points"));
        PBlueSpell->setTraitCategory(rset->get<uint16>("trait_category"));
        PBlueSpell->setTraitWeight(rset->get<uint16>("trait_category_weight"));
        PBlueSpell->setPrimarySkillchain(rset->get<uint16>("primary_sc"));
        PBlueSpell->setSecondarySkillchain(rset->get<uint16>("secondary_sc"));
        PBlueSpell->setTertiarySkillchain(rset->get<uint16>("tertiary_sc"));
        PBlueSpell->setKnockback(rset->getOrDefault<Knockback>("knockback", Knockback::None));
        PMobSkillToBlueSpell.insert(std::make_pair(rset->get<uint16>("mob_skill_id"), spellId));
    }

    rset = db::preparedStmt("SELECT spellId, modId, value FROM blue_spell_mods");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        const auto spellId = rset->get<uint16>("spellId");
        const auto modID   = rset->get<xi::Mod>("modId");
        const auto value   = rset->get<int16>("value");

        if (spellId < MAX_SPELL_ID && PSpellList[spellId] && PSpellList[spellId]->getSpellGroup() == xi::SpellGroup::Blue)
        {
            static_cast<CBlueSpell*>(PSpellList[spellId])->addModifier(CModifier(modID, value));
        }
    }
}

auto GetSpellByMonsterSkillId(uint16 SkillID) -> CSpell*
{
    std::map<uint16, uint16>::iterator it = PMobSkillToBlueSpell.find(SkillID);
    if (it == PMobSkillToBlueSpell.end())
    {
        return nullptr;
    }
    else
    {
        uint16 spellId = it->second;

        // False positive: this is CSpell*, so it's OK
        // cppcheck-suppress CastIntegerToAddressAtReturn
        return PSpellList[spellId];
    }
}

// Get Spell By ID
auto GetSpell(xi::Spell spellId) -> CSpell*
{
    const auto id = std::to_underlying(spellId);
    if (id >= MAX_SPELL_ID)
    {
        ShowWarning("Spell ID (%d) exceeds MAX_SPELL_ID.", static_cast<uint16>(spellId));
        return nullptr;
    }
    // False positive: this is CSpell*, so it's OK
    // cppcheck-suppress CastIntegerToAddressAtReturn
    return PSpellList[id];
}

auto lookupIdByName(const std::string_view name) -> Maybe<xi::Spell>
{
    static const auto byName = []
    {
        HashMap<std::string, xi::Spell> names;
        for (auto* PSpell : PSpellList)
        {
            if (PSpell)
            {
                names.try_emplace(PSpell->getName(), PSpell->getID());
            }
        }

        return names;
    }();

    const auto entry = byName.find(std::string{ name });
    if (entry == byName.end())
    {
        return std::nullopt;
    }

    return entry->second;
}

auto CanUseSpell(CBattleEntity* PCaster, xi::Spell spellId) -> bool
{
    CSpell* spell = GetSpell(spellId);
    return CanUseSpell(PCaster, spell);
}

// Check If user can cast spell
auto CanUseSpell(CBattleEntity* PCaster, CSpell* spell) -> bool
{
    if (spell == nullptr)
    {
        return false;
    }

    bool                 usable       = false;
    xi::SpellRequirement requirements = xi::SpellRequirement::None;

    // A Monipulator casts with its species' jobs.
    const auto [mainJob, subJob] = [&]() -> std::pair<xi::Job, xi::Job>
    {
        if (const auto* PMonipulator = monstrosity::AsMonipulator(PCaster))
        {
            const auto species = monstrosity::GetSpeciesJobs(PMonipulator);
            return { species.mainJob, species.subJob };
        }

        return { PCaster->GetMJob(), PCaster->GetSJob() };
    }();

    switch (PCaster->objtype)
    {
        case TYPE_MOB:
            // Unable to cast because caster is hidden or untargetable
            if (PCaster->IsNameHidden() || static_cast<CMobEntity*>(PCaster)->GetUntargetable())
            {
                return false;
            }
            // Mobs can cast any non-given char spell
            return true;

        case TYPE_PC:
            // every PC can use trusts
            if (spell->getSpellGroup() == xi::SpellGroup::Trust || luautils::OnCanUseSpell(PCaster, spell))
            {
                return true;
            }
            [[fallthrough]];
        case TYPE_FELLOW:
        case TYPE_NPC:
            requirements = spell->getRequirements();

            // Make sure caster has the right main job and level
            if (PCaster->GetMLevel() >= spell->getJob(mainJob))
            {
                usable = true;
                if ((requirements & xi::SpellRequirement::TabulaRasa) != xi::SpellRequirement::None)
                {
                    if (!PCaster->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::TabulaRasa))
                    {
                        usable = false;
                    }
                }
                if (mainJob == xi::Job::SCH)
                {
                    if ((requirements & xi::SpellRequirement::AddendumBlack) != xi::SpellRequirement::None)
                    {
                        if (!PCaster->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::AddendumBlack, xi::StatusEffect::Enlightenment }))
                        {
                            usable = false;
                        }
                    }
                    else if ((requirements & xi::SpellRequirement::AddendumWhite) != xi::SpellRequirement::None)
                    {
                        if (!PCaster->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::AddendumWhite, xi::StatusEffect::Enlightenment }))
                        {
                            usable = false;
                        }
                    }
                }
                if (auto* PChar = dynamic_cast<CCharEntity*>(PCaster); spell->getSpellGroup() == xi::SpellGroup::Blue && PChar)
                {
                    if ((requirements & xi::SpellRequirement::UnbridledLearning) != xi::SpellRequirement::None)
                    {
                        if (!PCaster->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::UnbridledLearning, xi::StatusEffect::UnbridledWisdom }))
                        {
                            usable = false;
                        }
                    }
                    else if (!blueutils::IsSpellSet(PChar, static_cast<CBlueSpell*>(spell)))
                    {
                        usable = false;
                    }
                }
                if (usable)
                {
                    return true;
                }
            }

            // Make sure caster has the right sub job and level
            if (PCaster->GetSLevel() >= spell->getJob(subJob) && (requirements & xi::SpellRequirement::MainJobOnly) == xi::SpellRequirement::None)
            {
                usable = true;
                if ((requirements & xi::SpellRequirement::TabulaRasa) != xi::SpellRequirement::None)
                {
                    if (!PCaster->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::TabulaRasa))
                    {
                        usable = false;
                    }
                }
                if (subJob == xi::Job::SCH)
                {
                    if ((requirements & xi::SpellRequirement::AddendumBlack) != xi::SpellRequirement::None)
                    {
                        if (!PCaster->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::AddendumBlack, xi::StatusEffect::Enlightenment }))
                        {
                            usable = false;
                        }
                    }
                    else if ((requirements & xi::SpellRequirement::AddendumWhite) != xi::SpellRequirement::None)
                    {
                        if (!PCaster->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::AddendumWhite, xi::StatusEffect::Enlightenment }))
                        {
                            usable = false;
                        }
                    }
                }
                if (auto* PChar = dynamic_cast<CCharEntity*>(PCaster); spell->getSpellGroup() == xi::SpellGroup::Blue && PChar)
                {
                    if ((requirements & xi::SpellRequirement::UnbridledLearning) != xi::SpellRequirement::None)
                    {
                        if (!PCaster->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::UnbridledLearning, xi::StatusEffect::UnbridledWisdom }))
                        {
                            usable = false;
                        }
                    }
                    else if (!blueutils::IsSpellSet(PChar, static_cast<CBlueSpell*>(spell)))
                    {
                        usable = false;
                    }
                }
            }
            return usable;

        case TYPE_PET:
            if (static_cast<CPetEntity*>(PCaster)->getPetType() == PET_TYPE::AUTOMATON)
            {
                usable = true;
            }
            [[fallthrough]];
        case TYPE_TRUST:
            // Unable to cast because caster is hidden or untargetable
            if (PCaster->IsNameHidden() || static_cast<CMobEntity*>(PCaster)->GetUntargetable())
            {
                return false;
            }

            if (usable)
            {
                return true;
            }

            // Ensure pet or trust is level appropriate
            if (PCaster->GetMLevel() < static_cast<CMobEntity*>(PCaster)->m_SpellListContainer->GetSpellMinLevel(spell->getID()))
            {
                return false;
            }
            return true;

        default:
            break;
    }
    return false;
}

// This is a utility method for mobutils, when we want to work out if we can give monsters a spell
// but they are on an odd job (e.g. PLDs getting -ga3)
auto CanUseSpellWith(xi::Spell spellId, xi::Job job, uint8 level) -> bool
{
    if (GetSpell(spellId) != nullptr)
    {
        uint8 jobMLevel = PSpellList[static_cast<size_t>(spellId)]->getJob(job);

        return level > jobMLevel;
    }
    return false;
}

}; // namespace spell
