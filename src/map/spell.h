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
#include "common/types/maybe.h"
#include "data/enums/content.h"
#include "data/enums/element.h"
#include "data/enums/job.h"
#include "data/enums/skill_type.h"
#include "data/enums/spell.h"
#include "data/enums/spell_aoe.h"
#include "data/enums/spell_family.h"
#include "data/enums/spell_group.h"
#include "data/enums/spell_requirement.h"
#include "data/enums/status_effect.h"
#include "data/enums/zone_misc.h"
#include "entities/battle_entity.h"

#include "data/enums/target_type.h"
#include <map>
#include <string_view>

enum class ActionAnimation : uint16_t;
enum class ActionModifier : uint32_t;
enum class FourCC : uint32_t;

enum SPELLFLAG
{
    SPELLFLAG_NONE = 0x00,
    // 0x01 is available
    SPELLFLAG_WIPE_SHADOWS   = 0x02, // Wipe shadows even if single target and miss/resist (example: "Maiden's Virelai")
    SPELLFLAG_IGNORE_SHADOWS = 0x04, // Ignore shadows and hit player anyways (example: Mobs "Death" spell)
    SPELLFLAG_NO_START_MSG   = 0x08, // Doesn't emit "<caster> starts casting <spell>"
    SPELLFLAG_NO_FINISH_MSG  = 0x10, // Doesn't emit finish message when magic state completes
};

#define MAX_SPELL_ID 1024U

class CSpell
{
public:
    CSpell(xi::Spell id);
    virtual ~CSpell() = default;
    virtual auto clone() -> std::unique_ptr<CSpell>;

    auto canTargetEnemy() const -> bool;
    auto isBuff() const -> bool;
    auto isSevere() -> bool;          // damage spells that have severe effects like Death or Impact
    auto dealsDamage() const -> bool; // checks if the spell deals hp damage to target, this is relative to message

    auto getTotalTargets() const -> uint16;
    auto getID() -> xi::Spell;
    auto getJob(xi::Job JobID) -> uint8;
    auto getMPCost() const -> uint16;
    auto getCastTime() const -> timer::duration;
    auto getMobCastTime() const -> timer::duration;
    auto getRecastTime() const -> timer::duration;
    auto getValidTarget() const -> xi::TargetType;
    auto getAnimationID() const -> ActionAnimation;
    auto getAnimationTime() const -> timer::duration;
    auto getSpellGroup() const -> xi::SpellGroup;
    auto getSpellFamily() -> xi::SpellFamily;
    auto getSkillType() const -> xi::SkillType;
    auto getZoneMisc() const -> xi::ZoneMisc;
    auto getAOE() const -> xi::SpellAoe;
    auto getElement() const -> xi::Element;
    auto getMessage() const -> xi::MsgBasic;
    auto getMagicBurstMessage() const -> xi::MsgBasic;
    auto getCE() const -> int32;
    auto getVE() const -> int32;
    auto getModifiedRecast() const -> timer::duration;
    auto getRadius() const -> float;
    auto getRequirements() const -> xi::SpellRequirement;
    auto getFlag() const -> uint8;
    auto getContent() const -> xi::Content;
    auto getRange() const -> float;
    auto getPrimaryTargetID() const -> uint32;
    auto getFourCC(bool interrupt = false) const -> FourCC;
    auto tookEffect() const -> bool; // returns true if the spell landed, not resisted or missed
    auto hasMPCost() -> bool;        // checks if spell costs mp to use
    auto isHeal() -> bool;           // is a heal spell
    auto isCure() -> bool;           // is a Cure spell
    auto isDebuff() -> bool;         // is a debuff spell
    auto isNa() -> bool;             // is a -na spell
    auto isRaise() -> bool;          // is a raise spell (e.g. Trust: Ferreous Coffin)
    auto canHitShadow() -> bool;     // check if spell ignores shadows
    auto statusEffect() const -> Maybe<xi::StatusEffect>;
    auto statusEffectTier() const -> uint8;

    void setRadius(float radius);
    void setTotalTargets(uint16 total);
    void setID(xi::Spell id);
    void setJob(const std::map<xi::Job, uint8>& jobs);
    void setMPCost(uint16 MP);
    void setCastTime(timer::duration CastTime);
    void setMobCastTime(timer::duration castTime);
    void setRecastTime(timer::duration RecastTime);
    void setValidTarget(xi::TargetType ValidTarget);
    void setAnimationID(uint16 AnimationID);
    void setAnimationTime(timer::duration AnimationTime);
    void setSpellGroup(xi::SpellGroup SpellGroup);
    void setSpellFamily(xi::SpellFamily SpellFamily);
    void setSkillType(xi::SkillType SkillType);
    void setZoneMisc(xi::ZoneMisc Misc);
    void setAOE(xi::SpellAoe AOE);
    void setElement(xi::Element element);
    void setMessage(xi::MsgBasic message);
    void setMagicBurstMessage(xi::MsgBasic message);
    auto getModifier() const -> ActionModifier;
    void setModifier(ActionModifier modifier); // set Spell modifier message, MUST reset the modifier on use otherwise it will be stale
    auto isCritical() const -> bool;
    void setCritical(bool isCritical);
    void setPrimaryTargetID(uint32);

    void setCE(int32 ce);
    void setVE(int32 ve);
    void setRequirements(xi::SpellRequirement requirements);
    void setModifiedRecast(timer::duration mrec);
    void setFlag(uint8 flag);
    void setContent(xi::Content content);
    void setRange(float range);
    void setStatusEffect(Maybe<xi::StatusEffect> statusEffect);
    void setStatusEffectTier(uint8 tier);

    auto getName() -> const std::string&;
    void setName(const std::string& name);

protected:
    CSpell(const CSpell&)                    = default;
    auto operator=(const CSpell&) -> CSpell& = default;
    CSpell(CSpell&&)                         = default;
    auto operator=(CSpell&&) -> CSpell&      = default;

private:
    xi::Spell                      m_ID;                // spell id
    uint32                         m_primaryTargetID{}; // primary target ID
    timer::duration                m_castTime{};        // time to cast spell
    timer::duration                m_mobCastTime{};     // time for a mob to cast spell
    timer::duration                m_recastTime{};      // recast time
    uint16                         m_animation{};       // animation for spell
    timer::duration                m_animationTime{};
    xi::SkillType                  m_skillType{};
    float                          m_range{};
    float                          m_radius{};
    uint16                         m_totalTargets{};
    uint16                         m_mpCost{}; // mpCost/itemId for ninjitsu tool
    std::array<uint8, MAX_JOBTYPE> m_job{};
    xi::TargetType                 m_ValidTarget{};                        // target pc/npc/both
    xi::SpellGroup                 m_spellGroup{ xi::SpellGroup::None };   // spellgroup
    xi::SpellFamily                m_spellFamily{ xi::SpellFamily::None }; // spell family
    xi::ZoneMisc                   m_zoneMisc{};                           // spellcasting conditions
    xi::SpellAoe                   m_AOE{};                                // aoe or single target spell
    xi::Element                    m_element{};                            // element of spell
    xi::MsgBasic                   m_message{};                            // message id
    xi::MsgBasic                   m_MagicBurstMessage{};                  // Message used for magic bursts.
    ActionModifier                 m_MessageModifier{};                    // Message modifier, "Cover!", "Resist!" or "Immunobreak!"
    bool                           critical_{};                            // transient critical hit flag for action packets
    int32                          m_CE{};                                 // cumulative enmity of spell
    int32                          m_VE{};                                 // volatile enmity of spell
    std::string                    m_name;                                 // spell name
    timer::duration                m_modifiedRecastTime{};                 // recast time after modifications
    xi::SpellRequirement           m_requirements{};                       // requirements before being able to cast spell
    uint8                          m_flag{};
    xi::Content                    m_content{};
    Maybe<xi::StatusEffect>        statusEffect_{};
    uint8                          statusEffectTier_{};
};

// Namespace to work with spells
namespace spell
{

void LoadSpellList();

auto GetSpellByMonsterSkillId(uint16 SkillID) -> CSpell*;
auto GetSpell(xi::Spell spellId) -> CSpell*;
auto CanUseSpell(CBattleEntity* PCaster, xi::Spell spellId) -> bool;
auto CanUseSpell(CBattleEntity* PCaster, CSpell* PSpell) -> bool;
auto CanUseSpellWith(xi::Spell spellId, xi::Job job, uint8 level) -> bool;

}; // namespace spell
