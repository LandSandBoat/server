/*
===========================================================================

  Copyright (c) 2025 LandSandBoat Dev Teams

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

#include "0x044_extended_job_pup.h"

#include "entities/automaton_entity.h"
#include "entities/char_entity.h"
#include "merit.h"
#include "utils/puppetutils.h"

GP_SERV_COMMAND_EXTENDED_JOB::PUP::PUP(CCharEntity* PChar, const bool mjob)
{
    auto& packet = this->data();

    const auto  PAutomaton = dynamic_cast<CAutomatonEntity*>(PChar->PPet);
    const uint8 jobLevel   = mjob ? PChar->GetMLevel() : PChar->GetSLevel();

    packet.Job            = static_cast<uint8_t>(xi::Job::PUP);
    packet.IsSubJob       = !mjob;
    packet.Head           = PChar->getAutomatonHead();
    packet.Frame          = PChar->getAutomatonFrame();
    packet.UnlockedHeads  = PChar->m_unlockedAttachments.heads;
    packet.UnlockedFrames = PChar->m_unlockedAttachments.frames;
    for (int i = 0; i < 12; ++i)
    {
        packet.Attachments[i] = PChar->getAutomatonAttachment(i);
    }

    for (int i = 0; i < 8; ++i)
    {
        packet.UnlockedAttachments[i] = PChar->m_unlockedAttachments.attachments[i];
    }

    std::memcpy(packet.Name, PChar->automatonInfo_.automatonName.c_str(), std::min(PChar->automatonInfo_.automatonName.size(), sizeof(packet.Name)));

    if (PAutomaton)
    {
        packet.HP    = PAutomaton->health.hp == 0 ? PAutomaton->GetMaxHP() : PAutomaton->health.hp;
        packet.MaxHP = PAutomaton->GetMaxHP();
        packet.MP    = PAutomaton->health.mp;
        packet.MaxMP = PAutomaton->GetMaxMP();
    }
    else
    {
        packet.HP    = PChar->automatonInfo_.automatonHealth.maxhp;
        packet.MaxHP = PChar->automatonInfo_.automatonHealth.maxhp;
        packet.MP    = PChar->automatonInfo_.automatonHealth.maxmp;
        packet.MaxMP = PChar->automatonInfo_.automatonHealth.maxmp;
    }

    const uint16 ameCap   = puppetutils::getSkillCap(PChar, xi::SkillType::AutomatonMelee, jobLevel);
    uint16       ameBonus = PChar->getMod(xi::Mod::AUTO_MELEE_SKILL);
    const uint16 araCap   = puppetutils::getSkillCap(PChar, xi::SkillType::AutomatonRanged, jobLevel);
    uint16       araBonus = PChar->getMod(xi::Mod::AUTO_RANGED_SKILL);
    const uint16 amaCap   = puppetutils::getSkillCap(PChar, xi::SkillType::AutomatonMagic, jobLevel);
    uint16       amaBonus = PChar->getMod(xi::Mod::AUTO_MAGIC_SKILL);

    // Look up the merits that grants bonuses, apply bonus if applicable
    if (const auto magicBonusMerit = meritNameSpace::GetSkillMerit(static_cast<xi::SkillType>(xi::SkillType::AutomatonMagic)))
    {
        amaBonus += PChar->PMeritPoints->GetMeritValue(*magicBonusMerit, PChar);
    }

    if (const auto meleeBonusMerit = meritNameSpace::GetSkillMerit(static_cast<xi::SkillType>(xi::SkillType::AutomatonMelee)))
    {
        ameBonus += PChar->PMeritPoints->GetMeritValue(*meleeBonusMerit, PChar);
    }

    if (const auto rangedBonusMerit = meritNameSpace::GetSkillMerit(static_cast<xi::SkillType>(xi::SkillType::AutomatonRanged)))
    {
        araBonus += PChar->PMeritPoints->GetMeritValue(*rangedBonusMerit, PChar);
    }

    packet.MeleeSkill     = std::min<uint16>(ameCap, PChar->RealSkills.skill[static_cast<uint8>(xi::SkillType::AutomatonMelee)] / 10) + ameBonus;
    packet.MeleeSkillCap  = ameCap + ameBonus;
    packet.RangedSkill    = std::min<uint16>(araCap, PChar->RealSkills.skill[static_cast<uint8>(xi::SkillType::AutomatonRanged)] / 10) + araBonus;
    packet.RangedSkillCap = araCap + araBonus;
    packet.MagicSkill     = std::min<uint16>(amaCap, PChar->RealSkills.skill[static_cast<uint8>(xi::SkillType::AutomatonMagic)] / 10) + amaBonus;
    packet.MagicSkillCap  = amaCap + amaBonus;

    if (puppetutils::getSkillCap(PChar, xi::SkillType::AutomatonMagic, jobLevel) == 0)
    {
        packet.MagicSkill    = amaBonus;
        packet.MagicSkillCap = amaBonus;
    }

    if (puppetutils::getSkillCap(PChar, xi::SkillType::AutomatonRanged, jobLevel) == 0)
    {
        packet.RangedSkill    = araBonus;
        packet.RangedSkillCap = araBonus;
    }

    if (PAutomaton)
    {
        packet.STR      = PAutomaton->stats.STR;
        packet.BonusSTR = PAutomaton->getMod(xi::Mod::STR);
        packet.DEX      = PAutomaton->stats.DEX;
        packet.BonusDEX = PAutomaton->getMod(xi::Mod::DEX);
        packet.VIT      = PAutomaton->stats.VIT;
        packet.BonusVIT = PAutomaton->getMod(xi::Mod::VIT);
        packet.AGI      = PAutomaton->stats.AGI;
        packet.BonusAGI = PAutomaton->getMod(xi::Mod::AGI);
        packet.INT      = PAutomaton->stats.INT;
        packet.BonusINT = PAutomaton->getMod(xi::Mod::INT);
        packet.MND      = PAutomaton->stats.MND;
        packet.BonusMND = PAutomaton->getMod(xi::Mod::MND);
        packet.CHR      = PAutomaton->stats.CHR;
        packet.BonusCHR = PAutomaton->getMod(xi::Mod::CHR);
    }
    else
    {
        packet.STR = PChar->automatonInfo_.automatonStats.STR;
        packet.DEX = PChar->automatonInfo_.automatonStats.DEX;
        packet.VIT = PChar->automatonInfo_.automatonStats.VIT;
        packet.AGI = PChar->automatonInfo_.automatonStats.AGI;
        packet.INT = PChar->automatonInfo_.automatonStats.INT;
        packet.MND = PChar->automatonInfo_.automatonStats.MND;
        packet.CHR = PChar->automatonInfo_.automatonStats.CHR;
    }

    packet.BonusElementalCapacity = PChar->getMod(xi::Mod::AUTO_ELEM_CAPACITY);
}
