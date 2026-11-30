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

#include "0x102_extended_job.h"

#include "blue_spell.h"
#include "entities/automaton_entity.h"
#include "entities/char_entity.h"
#include "packets/c2s/validation.h"
#include "packets/s2c/0x061_clistatus.h"
#include "packets/s2c/0x0ac_command_data.h"
#include "recast_container.h"
#include "utils/blueutils.h"
#include "utils/charutils.h"
#include "utils/petutils.h"
#include "utils/puppetutils.h"
#include "zone.h"

auto GP_CLI_COMMAND_EXTENDED_JOB::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    auto pv = PacketValidator(PChar)
                  .blockedBy({ BlockedState::InEvent });

    // Packet is used for 3 different systems. Validation differs based on the job.
    if ((PChar->GetMJob() == xi::Job::BLU || PChar->GetSJob() == xi::Job::BLU) && this->Data.bluData.JobIndex == static_cast<uint8>(xi::Job::BLU))
    {
        // Case 1: Blue Mage spells
        // TODO: Check if they own the spell they are trying to equip.
    }
    else if (((PChar->GetMJob() == xi::Job::PUP || PChar->GetSJob() == xi::Job::PUP) && this->Data.pupData.JobIndex == static_cast<uint8>(xi::Job::PUP)))
    {
        // Case 2: Puppetmaster attachments
        pv.mustEqual(dynamic_cast<CAutomatonEntity*>(PChar->PPet), nullptr, "Player has a deployed automaton.");
        // TODO: Check if they own the attachments they are trying to equip.
    }
    else if (PChar->loc.zone->GetID() == xi::ZoneId::Feretory && PChar->m_PMonstrosity != nullptr)
    {
        // Case 3: Monstrosity equipment change
        if (this->Data.monData.Flags0.SpeciesFlag)
        {
            // Player requesting a species change
            // TODO: Capture actual accepted IDs in a vector in a namespace
            pv.range("SpeciesIndex", this->Data.monData.SpeciesIndex, 1, 511);
        }

        if (this->Data.monData.Flags0.InstinctFlag)
        {
            // Player requesting an instinct change
            for (std::size_t idx = 0; idx < 12; ++idx)
            {
                // Ignore instincts being unequipped or unset
                if (this->Data.monData.Slots[idx] != 0xFFFF && this->Data.monData.Slots[idx] != 0x0)
                {
                    // TODO: Capture actual range in a vector in a namespace
                    pv.range("Slots", this->Data.monData.Slots[idx], 3, 799);
                }
            }
        }

        if (this->Data.monData.Flags0.Descriptor1Flag)
        {
            // 0 to unset. Last entry has ID 248.
            pv.range("Descriptor1Index", this->Data.monData.Descriptor1Index, 0, 248);
        }

        if (this->Data.monData.Flags0.Descriptor2Flag)
        {
            // 0 to unset. Last entry has ID 248.
            pv.range("Descriptor2Index", this->Data.monData.Descriptor2Index, 0, 248);
        }
    }
    else
    {
        return PacketValidationResult().addError("Did not match any of the extended job system.");
    }

    return pv;
}

void GP_CLI_COMMAND_EXTENDED_JOB::process(MapSession* PSession, CCharEntity* PChar) const
{
    if ((PChar->GetMJob() == xi::Job::BLU || PChar->GetSJob() == xi::Job::BLU) && this->Data.bluData.JobIndex == static_cast<uint8>(xi::Job::BLU))
    {
        const auto bluData = this->Data.bluData;

        // This may be a request to add or remove set spells, so lets check.

        const uint8 spellToAdd      = bluData.SpellId; // this is non-zero if client wants to add.
        uint8       spellInQuestion = 0;
        int8        spellIndex      = -1;

        if (spellToAdd == 0x00)
        {
            for (size_t i = 0; i < sizeof(bluData.Spells); i++)
            {
                if (bluData.Spells[i] > 0)
                {
                    spellInQuestion = bluData.Spells[i];
                    spellIndex      = static_cast<int8>(i);
                    auto* spell     = static_cast<CBlueSpell*>(spell::GetSpell(
                        static_cast<xi::Spell>(spellInQuestion + 0x200))); // the spells in this packet are offsetted by 0x200 from their spell IDs.

                    if (spell != nullptr)
                    {
                        if (PChar->m_SetBlueSpells[spellIndex] == 0x00)
                        {
                            ShowWarning("GP_CLI_COMMAND_EXTENDED_JOB: Player %s trying to unset BLU spell they don't have set!", PChar->getName());
                            return;
                        }
                        else
                        {
                            blueutils::SetBlueSpell(PChar, spell, spellIndex, false);
                        }
                    }
                    else
                    {
                        ShowDebug("GP_CLI_COMMAND_EXTENDED_JOB: Cannot resolve spell id %u ", spellInQuestion);
                        return;
                    }
                }
            }

            charutils::BuildingCharTraitsTable(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
            charutils::SendExtendedJobPackets(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
            PChar->UpdateHealth();
        }
        else
        {
            // loop all 20 slots and find which index they are playing with
            for (size_t i = 0; i < sizeof(bluData.Spells); i++)
            {
                if (bluData.Spells[i] > 0)
                {
                    spellInQuestion = bluData.Spells[i];
                    spellIndex      = static_cast<int8>(i);
                    break;
                }
            }

            if (spellIndex != -1 && spellInQuestion != 0)
            {
                CBlueSpell* spell = static_cast<CBlueSpell*>(spell::GetSpell(
                    static_cast<xi::Spell>(spellInQuestion + 0x200))); // the spells in this packet are offsetted by 0x200 from their spell IDs.

                if (spell != nullptr)
                {
                    const uint8 mLevel = PChar->m_LevelRestriction != 0 && PChar->m_LevelRestriction < PChar->GetMLevel() ? PChar->m_LevelRestriction : PChar->GetMLevel();
                    const uint8 sLevel = floor(mLevel / 2);

                    if (mLevel < spell->getJob(PChar->GetMJob()) && sLevel < spell->getJob(PChar->GetSJob()))
                    {
                        ShowWarning("GP_CLI_COMMAND_EXTENDED_JOB: Player %s trying to set BLU spell at invalid level!", PChar->getName());
                        return;
                    }

                    blueutils::SetBlueSpell(PChar, spell, spellIndex, true);
                    charutils::BuildingCharTraitsTable(PChar);
                    PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
                    charutils::SendExtendedJobPackets(PChar);
                    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
                    PChar->UpdateHealth();
                }
                else
                {
                    ShowDebug("GP_CLI_COMMAND_EXTENDED_JOB: Cannot resolve spell id %u ", spellInQuestion);
                }
            }
            else
            {
                ShowDebug("No match found. ");
            }
        }

        // Regardless what the set spell action is, force recast on all currently-set blu spells
        for (uint8 i = 0; i < 20; i++)
        {
            if (PChar->m_SetBlueSpells[i] != 0)
            {
                const auto spellId = static_cast<xi::Spell>(PChar->m_SetBlueSpells[i] + 0x200);
                auto*      PSpell  = spell::GetSpell(spellId);
                if (auto* PBlueSpell = dynamic_cast<CBlueSpell*>(PSpell))
                {
                    PChar->PRecastContainer->Add(xi::RecastType::Magic, static_cast<xi::Recast>(PBlueSpell->getID()), 60s);
                }
            }
        }
    }
    else if ((PChar->GetMJob() == xi::Job::PUP || PChar->GetSJob() == xi::Job::PUP) && this->Data.pupData.JobIndex == static_cast<uint8>(xi::Job::PUP))
    {
        const auto pupData = this->Data.pupData;

        if (pupData.ItemId == 0x00)
        {
            // remove all attachments specified
            for (size_t i = static_cast<size_t>(AutomatonSlot::Attachment1); i < sizeof(pupData.Slots); i++)
            {
                if (pupData.Slots[i] != 0)
                {
                    // Minus 2 since the first two slots in packet are reserved for head and frame.
                    puppetutils::setAttachment(PChar, static_cast<uint8>(i - 2), 0x00);
                }
            }
        }
        else
        {
            if (pupData.Slots[static_cast<uint8_t>(AutomatonSlot::Head)] != 0)
            {
                puppetutils::setHead(PChar, static_cast<xi::AutomatonHead>(pupData.Slots[static_cast<uint8_t>(AutomatonSlot::Head)]));
            }
            else if (pupData.Slots[static_cast<uint8_t>(AutomatonSlot::Frame)] != 0)
            {
                puppetutils::setFrame(PChar, static_cast<xi::AutomatonFrame>(pupData.Slots[static_cast<uint8_t>(AutomatonSlot::Frame)]));
            }
            else
            {
                for (size_t i = static_cast<size_t>(AutomatonSlot::Attachment1); i < sizeof(pupData.Slots); i++)
                {
                    if (pupData.Slots[i] != 0)
                    {
                        // Minus 2 since the first two slots in packet are reserved for head and frame.
                        puppetutils::setAttachment(PChar, static_cast<uint8>(i - 2), pupData.Slots[i]);
                    }
                }
            }
        }

        petutils::CalculateAutomatonStats(PChar, PChar->PPet);
        charutils::SendExtendedJobPackets(PChar);
        puppetutils::SaveAutomaton(PChar);
    }
    else if (PChar->loc.zone->GetID() == xi::ZoneId::Feretory && PChar->m_PMonstrosity != nullptr)
    {
        monstrosity::HandleEquipChangePacket(PChar, this->Data.monData);
    }
}
