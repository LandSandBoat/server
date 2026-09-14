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

#include "puppetutils.h"
#include "battleutils.h"
#include "charutils.h"
#include "data/enums/automaton_frame.h"
#include "data/enums/automaton_head.h"
#include "data/enums/msg_basic.h"
#include "entities/automaton_entity.h"
#include "enums/automaton.h"
#include "items/item_puppet.h"
#include "itemutils.h"
#include "lua/luautils.h"
#include "packets/s2c/0x029_battle_message.h"
#include "petutils.h"
#include "status_effect_container.h"

namespace puppetutils
{

namespace
{

// Returns automaton model ID for given frame and head
auto calculateAutomatonModel(const xi::AutomatonFrame frame, const xi::AutomatonHead head) -> uint16
{
    switch (frame)
    {
        case xi::AutomatonFrame::Harlequin:
            switch (head)
            {
                case xi::AutomatonHead::Harlequin:
                    return 0x07B9;
                case xi::AutomatonHead::Valoredge:
                    return 0x07BA;
                case xi::AutomatonHead::Sharpshot:
                    return 0x07BC;
                case xi::AutomatonHead::Stormwaker:
                    return 0x07BB;
                case xi::AutomatonHead::Soulsoother:
                    return 0x07D3;
                case xi::AutomatonHead::Spiritreaver:
                    return 0x07D7;
                case xi::AutomatonHead::None:
                    break;
            }
            break;
        case xi::AutomatonFrame::Valoredge:
            switch (head)
            {
                case xi::AutomatonHead::Harlequin:
                    return 0x07BE;
                case xi::AutomatonHead::Valoredge:
                    return 0x07BF;
                case xi::AutomatonHead::Sharpshot:
                    return 0x07C1;
                case xi::AutomatonHead::Stormwaker:
                    return 0x07C0;
                case xi::AutomatonHead::Soulsoother:
                    return 0x07D4;
                case xi::AutomatonHead::Spiritreaver:
                    return 0x07D8;
                case xi::AutomatonHead::None:
                    break;
            }
            break;
        case xi::AutomatonFrame::Sharpshot:
            switch (head)
            {
                case xi::AutomatonHead::Harlequin:
                    return 0x07C3;
                case xi::AutomatonHead::Valoredge:
                    return 0x07C4;
                case xi::AutomatonHead::Sharpshot:
                    return 0x07C6;
                case xi::AutomatonHead::Stormwaker:
                    return 0x07C5;
                case xi::AutomatonHead::Soulsoother:
                    return 0x07D5;
                case xi::AutomatonHead::Spiritreaver:
                    return 0x07D9;
                case xi::AutomatonHead::None:
                    break;
            }
            break;
        case xi::AutomatonFrame::Stormwaker:
            switch (head)
            {
                case xi::AutomatonHead::Harlequin:
                    return 0x07C8;
                case xi::AutomatonHead::Valoredge:
                    return 0x07C9;
                case xi::AutomatonHead::Sharpshot:
                    return 0x07CB;
                case xi::AutomatonHead::Stormwaker:
                    return 0x07CA;
                case xi::AutomatonHead::Soulsoother:
                    return 0x07D6;
                case xi::AutomatonHead::Spiritreaver:
                    return 0x07DA;
                case xi::AutomatonHead::None:
                    break;
            }
            break;
        case xi::AutomatonFrame::None:
            break;
    }

    return 0x07B9; // Fallback: Harlequin frame + Harlequin head
}

} // namespace

void LoadAutomaton(CCharEntity* PChar)
{
    TracyZoneScoped;

    constexpr auto query = db::Query(
        "SELECT unlocked_attachments, automatonid, equipped_attachments FROM char_pet "
        "WHERE charid = ?");

    const auto rset = db::preparedStmt(query, PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        db::extractFromBlob(rset, "unlocked_attachments", PChar->m_unlockedAttachments);

        if (PChar->GetMJob() == xi::Job::PUP || PChar->GetSJob() == xi::Job::PUP)
        {
            if (const auto name = petutils::GetPetName(xi::PetId::HarlequinFrame, rset->get<uint16>("automatonid")); !name.empty())
            {
                PChar->automatonInfo_.automatonName = name;
            }

            AutomatonEquip tempEquip{};
            db::extractFromBlob(rset, "equipped_attachments", tempEquip);

            // If any of this happens then the Automaton failed to load properly and should just reset (Should only occur with older characters or if DB is
            // missing)
            if (tempEquip.head < xi::AutomatonHead::Harlequin ||
                tempEquip.head > xi::AutomatonHead::Spiritreaver ||
                tempEquip.frame < xi::AutomatonFrame::Harlequin ||
                tempEquip.frame > xi::AutomatonFrame::Stormwaker)
            {
                PChar->setAutomatonHead(xi::AutomatonHead::Harlequin);
                tempEquip.head = xi::AutomatonHead::Harlequin;
                PChar->setAutomatonFrame(xi::AutomatonFrame::Harlequin);
                tempEquip.frame = xi::AutomatonFrame::Harlequin;

                for (int i = 0; i < 12; i++)
                {
                    tempEquip.attachments[i] = 0;
                }

                for (int i = 0; i < 6; i++)
                {
                    PChar->setAutomatonElementMax(i, 5);
                }

                PChar->setAutomatonElementMax(6, 3);
                PChar->setAutomatonElementMax(7, 3);

                for (int i = 0; i < 8; i++)
                {
                    PChar->automatonInfo_.elementEquip[i] = 0;
                }
            }

            // Add the elemental bonus before we set the head and frame
            PChar->setAutomatonElementalCapacityBonus(PChar->getMod(xi::Mod::AUTO_ELEM_CAPACITY));

            setHead(PChar, tempEquip.head);
            setFrame(PChar, tempEquip.frame);

            petutils::CalculateAutomatonStats(PChar, PChar->PPet);

            // Always load Optic Fiber and Optic Fiber II first
            for (int i = 0; i < 12; i++)
            {
                if (static_cast<AutomatonAttachment>(tempEquip.attachments[i]) == AutomatonAttachment::OpticFiber ||
                    static_cast<AutomatonAttachment>(tempEquip.attachments[i]) == AutomatonAttachment::OpticFiberII)
                {
                    setAttachment(PChar, i, tempEquip.attachments[i]);
                }
            }

            for (int i = 0; i < 12; i++)
            {
                if (static_cast<AutomatonAttachment>(tempEquip.attachments[i]) != AutomatonAttachment::OpticFiber &&
                    static_cast<AutomatonAttachment>(tempEquip.attachments[i]) != AutomatonAttachment::OpticFiberII)
                {
                    setAttachment(PChar, i, tempEquip.attachments[i]);
                }
            }
        }
    }
}

void SaveAttachments(CCharEntity* PChar)
{
    db::preparedStmt("UPDATE char_pet SET "
                     "unlocked_attachments = ? "
                     "WHERE charid = ? LIMIT 1",
                     PChar->m_unlockedAttachments,
                     PChar->id);
}

void SaveAutomaton(CCharEntity* PChar)
{
    if (PChar->GetMJob() == xi::Job::PUP || PChar->GetSJob() == xi::Job::PUP)
    {
        db::preparedStmt("UPDATE char_pet SET "
                         "equipped_attachments = ? "
                         "WHERE charid = ? LIMIT 1",
                         PChar->automatonInfo_.equip,
                         PChar->id);
    }
}

auto UnlockAttachment(CCharEntity* PChar, const CItem* PItem) -> bool
{
    const uint16 id = PItem->getID();

    if (!PItem->isType(ITEM_PUPPET))
    {
        return false;
    }

    const auto slot = static_cast<const CItemPuppet*>(PItem)->getEquipSlot();
    if (slot == xi::PuppetSlot::Attachment)
    {
        if (addBit(id & 0xFF, reinterpret_cast<uint8*>(PChar->m_unlockedAttachments.attachments), sizeof(PChar->m_unlockedAttachments.attachments)))
        {
            SaveAttachments(PChar);
            charutils::SendExtendedJobPackets(PChar);
            return true;
        }
        return false;
    }
    else if (slot == xi::PuppetSlot::Frame)
    {
        if (addBit(id & 0x0F, &PChar->m_unlockedAttachments.frames, sizeof(PChar->m_unlockedAttachments.frames)))
        {
            SaveAttachments(PChar);
            charutils::SendExtendedJobPackets(PChar);
            return true;
        }
        return false;
    }
    else if (slot == xi::PuppetSlot::Head)
    {
        if (addBit(id & 0x0F, &PChar->m_unlockedAttachments.heads, sizeof(PChar->m_unlockedAttachments.heads)))
        {
            SaveAttachments(PChar);
            charutils::SendExtendedJobPackets(PChar);
            return true;
        }
        return false;
    }
    return false;
}

auto HasAttachment(const CCharEntity* PChar, const CItem* PItem) -> bool
{
    const uint16 id = PItem->getID();
    if (!PItem->isType(ITEM_PUPPET))
    {
        return false;
    }

    const auto slot = static_cast<const CItemPuppet*>(PItem)->getEquipSlot();

    // Note: getEquipSlot() returns xi::PuppetSlot values (1-based),
    // not AutomatonSlot packet indices (0-based).
    switch (slot)
    {
        case xi::PuppetSlot::Attachment:
            return hasBit(id & 0xFF, reinterpret_cast<const uint8*>(PChar->m_unlockedAttachments.attachments), sizeof(PChar->m_unlockedAttachments.attachments));
        case xi::PuppetSlot::Frame:
            return hasBit(id & 0x0F, &PChar->m_unlockedAttachments.frames, sizeof(PChar->m_unlockedAttachments.frames));
        case xi::PuppetSlot::Head:
            return hasBit(id & 0x0F, &PChar->m_unlockedAttachments.heads, sizeof(PChar->m_unlockedAttachments.heads));
        default:
            return false;
    }
}

void setAttachment(CCharEntity* PChar, uint8 slotId, uint8 attachment)
{
    auto* PAttachment = xi::items::lookup<CItemPuppet>(0x2100 + attachment);
    if (attachment != 0)
    {
        if (PAttachment && !HasAttachment(PChar, PAttachment))
        {
            return;
        }

        for (int i = 0; i < 12; i++)
        {
            if (attachment == PChar->getAutomatonAttachment(i))
            {
                return;
            }
        }
    }

    const uint8 oldAttachment = PChar->getAutomatonAttachment(slotId);
    if (attachment != 0 && oldAttachment != 0)
    {
        setAttachment(PChar, slotId, 0);
    }

    if (attachment != 0)
    {
        if (PAttachment && PAttachment->getEquipSlot() == xi::PuppetSlot::Attachment)
        {
            bool valid = true;

            // Validate if the attachment fits the current automaton head/frame element capacity
            for (int element = 0; element < 8; element++)
            {
                const auto currentElementCapacity = PChar->getAutomatonElementCapacity(element);
                const auto elementMax             = PChar->getAutomatonElementMax(element);
                const auto attachmentElementPower = ((PAttachment->getElementSlots() >> (element * 4)) & 0xF);

                if (currentElementCapacity + attachmentElementPower > elementMax)
                {
                    valid = false;
                    break;
                }
            }

            if (valid)
            {
                for (int element = 0; element < 8; element++)
                {
                    PChar->addAutomatonElementCapacity(element, (PAttachment->getElementSlots() >> (element * 4)) & 0xF);
                }
                PChar->setAutomatonAttachment(slotId, attachment);
                return;
            }
        }

        // Invalid attachment or doesn't fit - restore old
        setAttachment(PChar, slotId, oldAttachment);
    }
    else
    {
        attachment = PChar->getAutomatonAttachment(slotId);

        if (attachment != 0)
        {
            PAttachment = xi::items::lookup<CItemPuppet>(0x2100 + attachment);

            if (PAttachment && PAttachment->getEquipSlot() == xi::PuppetSlot::Attachment)
            {
                for (int element = 0; element < 8; element++)
                {
                    PChar->addAutomatonElementCapacity(element, -static_cast<int8>((PAttachment->getElementSlots() >> (element * 4)) & 0xF));
                }

                PChar->setAutomatonAttachment(slotId, 0);
            }
        }
    }
}

void setFrame(CCharEntity* PChar, xi::AutomatonFrame frame)
{
    uint8 tempElementMax[8];

    for (int element = 0; element < 8; element++)
    {
        tempElementMax[element] = PChar->getAutomatonElementMax(element);
    }

    if (static_cast<uint8>(PChar->getAutomatonFrame()) != 0)
    {
        const auto* POldFrame = xi::items::lookup<CItemPuppet>(0x2000 + static_cast<uint8>(PChar->getAutomatonFrame()));
        if (POldFrame == nullptr || POldFrame->getEquipSlot() != xi::PuppetSlot::Frame)
        {
            return;
        }
        for (int element = 0; element < 8; element++)
        {
            tempElementMax[element] -= (POldFrame->getElementSlots() >> (element * 4)) & 0xF;
        }
    }

    // Check if they actually have the frame
    auto* PFrame = xi::items::lookup<CItemPuppet>(0x2000 + static_cast<uint8>(frame));
    if (PFrame == nullptr || PFrame->getEquipSlot() != xi::PuppetSlot::Frame || (frame != xi::AutomatonFrame::Harlequin && !HasAttachment(PChar, PFrame)))
    {
        return;
    }

    for (int element = 0; element < 8; element++)
    {
        tempElementMax[element] += (PFrame->getElementSlots() >> (element * 4)) & 0xF;
    }

    PChar->setAutomatonFrame(frame);
    PChar->automatonInfo_.automatonLook.modelid = calculateAutomatonModel(frame, PChar->getAutomatonHead());

    for (int element = 0; element < 8; element++)
    {
        PChar->setAutomatonElementMax(element, tempElementMax[element]);
    }
}

void setHead(CCharEntity* PChar, xi::AutomatonHead head)
{
    uint8 tempElementMax[8];

    for (int element = 0; element < 8; element++)
    {
        tempElementMax[element] = PChar->getAutomatonElementMax(element);
    }

    if (static_cast<uint8>(PChar->getAutomatonHead()) != 0)
    {
        const auto* POldHead = xi::items::lookup<CItemPuppet>(0x2000 + static_cast<uint8>(PChar->getAutomatonHead()));
        if (POldHead == nullptr || POldHead->getEquipSlot() != xi::PuppetSlot::Head)
        {
            return;
        }
        for (int element = 0; element < 8; element++)
        {
            tempElementMax[element] -= (POldHead->getElementSlots() >> (element * 4)) & 0xF;
        }
    }

    // Check if they actually have the head
    auto* PHead = xi::items::lookup<CItemPuppet>(0x2000 + static_cast<uint8>(head));
    if (PHead == nullptr || PHead->getEquipSlot() != xi::PuppetSlot::Head || (head != xi::AutomatonHead::Harlequin && !HasAttachment(PChar, PHead)))
    {
        return;
    }

    for (int element = 0; element < 8; element++)
    {
        tempElementMax[element] += (PHead->getElementSlots() >> (element * 4)) & 0xF;
    }

    PChar->setAutomatonHead(head);
    PChar->automatonInfo_.automatonLook.modelid = calculateAutomatonModel(PChar->getAutomatonFrame(), head);

    for (int element = 0; element < 8; element++)
    {
        PChar->setAutomatonElementMax(element, tempElementMax[element]);
    }
}

auto getSkillCap(const CCharEntity* PChar, const xi::SkillType skill, const uint8 level) -> uint16
{
    if (PChar == nullptr)
    {
        ShowWarning("puppetutils::getSkillCap() - Null PChar passed to function.");
        return 0;
    }

    if (skill < xi::SkillType::AutomatonMelee || skill > xi::SkillType::AutomatonMagic)
    {
        return 0;
    }

    const auto frame    = static_cast<uint8>(PChar->getAutomatonFrame());
    const auto head     = static_cast<uint8>(PChar->getAutomatonHead());
    const auto skillKey = static_cast<uint8>(skill);

    const auto maybeSkillCaps = lua["xi"]["pets"]["automaton"]["skillCaps"].get<sol::optional<sol::table>>();
    if (!maybeSkillCaps)
    {
        ShowError("puppetutils::getSkillCap() - Missing xi.pets.automaton.skillCaps");
        return 0;
    }

    const auto& skillCaps = *maybeSkillCaps;

    const auto maybeFrames = skillCaps["frames"].get<sol::optional<sol::table>>();
    if (!maybeFrames)
    {
        ShowError("puppetutils::getSkillCap() - Missing xi.pets.automaton.skillCaps.frames");
        return 0;
    }

    const auto& frames = *maybeFrames;

    const auto maybeFrameCaps = frames[frame].get<sol::optional<sol::table>>();
    if (!maybeFrameCaps)
    {
        ShowErrorFmt("puppetutils::getSkillCap() - Missing automaton skill caps for frame {}", static_cast<uint16>(frame));
        return 0;
    }

    const auto& frameCaps = *maybeFrameCaps;

    // Grab the skill cap for the frame, then apply the bonus from the head if applicable.
    int8 rank = 0;

    const auto maybeFrameRank = frameCaps[skillKey].get<sol::optional<int8>>();
    if (maybeFrameRank)
    {
        rank = *maybeFrameRank;
    }

    const auto maybeHeads = skillCaps["heads"].get<sol::optional<sol::table>>();
    if (maybeHeads)
    {
        const auto& heads = *maybeHeads;

        const auto maybeHeadCaps = heads[head].get<sol::optional<sol::table>>();
        if (maybeHeadCaps)
        {
            const auto& headCaps = *maybeHeadCaps;

            const auto maybeHeadRank = headCaps[skillKey].get<sol::optional<int8>>();
            if (maybeHeadRank)
            {
                rank += *maybeHeadRank;
            }
        }
    }

    // Handle automaton frames with no native skill being combined with heads that give a bonus to that rank.
    if (rank < 0)
    {
        rank = 13 + rank;
    }

    return battleutils::GetMaxSkill(rank, std::min<uint8>(level, 99));
}

void TrySkillUP(CAutomatonEntity* PAutomaton, xi::SkillType SkillID, uint8 lvl)
{
    auto* PChar = dynamic_cast<CCharEntity*>(PAutomaton->PMaster);
    if (!PChar)
    {
        ShowWarning("puppetutils::TrySkillUP() - PMaster was null, or was not a player.");
        return;
    }

    if (getSkillCap(PChar, SkillID, PAutomaton->GetMLevel()) != 0 && !(PAutomaton->WorkingSkills.skill[static_cast<uint8>(SkillID)] & 0x8000))
    {
        const uint16 CurSkill = PChar->RealSkills.skill[static_cast<uint8>(SkillID)];
        uint16       MaxSkill = getSkillCap(PChar, SkillID, std::min(PAutomaton->GetMLevel(), lvl));

        const int16  Diff          = MaxSkill - CurSkill / 10;
        const uint16 skillTier     = CurSkill / 100;
        double       SkillUpChance = Diff / 5.0 + settings::get<double>("map.SKILLUP_CHANCE_MULTIPLIER") * (2.0 - log10(1.0 + skillTier));

        double random = xirand::GetRandomNumber(1.);

        SkillUpChance = std::min(SkillUpChance, 0.5);

        SkillUpChance *= ((100.0f + PAutomaton->getMod(xi::Mod::COMBAT_SKILLUP_RATE)) / 100.0f);

        if (Diff > 0 && random < SkillUpChance)
        {
            double chance      = 0;
            uint8  SkillAmount = 1;
            uint8  tier        = std::min(1 + (Diff / 5), 5);

            for (uint8 i = 0; i < 4; ++i) // 1 + 4 possible additional ones (maximum 5)
            {
                random = xirand::GetRandomNumber(1.);

                switch (tier)
                {
                    case 5:
                        chance = 0.900;
                        break;
                    case 4:
                        chance = 0.700;
                        break;
                    case 3:
                        chance = 0.500;
                        break;
                    case 2:
                        chance = 0.300;
                        break;
                    case 1:
                        chance = 0.200;
                        break;
                    default:
                        chance = 0.000;
                        break;
                }

                if (chance < random || SkillAmount == 5)
                {
                    break;
                }

                tier -= 1;
                SkillAmount += 1;
            }
            MaxSkill = MaxSkill * 10;

            // Do skill amount multiplier (Will only be applied if default setting is changed)
            if (settings::get<uint8>("map.SKILLUP_AMOUNT_MULTIPLIER") > 1)
            {
                SkillAmount += static_cast<uint8>(SkillAmount * settings::get<uint8>("map.SKILLUP_AMOUNT_MULTIPLIER"));
                SkillAmount = std::min<uint8>(SkillAmount, 9);
            }

            if (SkillAmount + CurSkill >= MaxSkill)
            {
                SkillAmount = MaxSkill - CurSkill;
                PAutomaton->WorkingSkills.skill[static_cast<uint8>(SkillID)] |= 0x8000;
            }

            PChar->RealSkills.skill[static_cast<uint8>(SkillID)] += SkillAmount;
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PAutomaton, PAutomaton, static_cast<uint8>(SkillID), SkillAmount, xi::MsgBasic::SkillGain);

            if ((CurSkill / 10) < (CurSkill + SkillAmount) / 10) // if gone up a level
            {
                PChar->WorkingSkills.skill[static_cast<uint8>(SkillID)] += 1;
                PAutomaton->WorkingSkills.skill[static_cast<uint8>(SkillID)] += 1;
                if (SkillID == xi::SkillType::AutomatonMagic)
                {
                    const uint16 amaSkill                     = PAutomaton->WorkingSkills.skill[static_cast<uint8>(xi::SkillType::AutomatonMagic)];
                    PAutomaton->WorkingSkills.automaton_magic = amaSkill;
                    PAutomaton->WorkingSkills.healing         = amaSkill;
                    PAutomaton->WorkingSkills.enhancing       = amaSkill;
                    PAutomaton->WorkingSkills.enfeebling      = amaSkill;
                    PAutomaton->WorkingSkills.elemental       = amaSkill;
                    PAutomaton->WorkingSkills.dark            = amaSkill;
                }

                charutils::SendExtendedJobPackets(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PAutomaton, PAutomaton, static_cast<uint8>(SkillID), (CurSkill + SkillAmount) / 10, xi::MsgBasic::SkillLevelUp);
            }
            charutils::SaveCharSkills(PChar, static_cast<uint8>(SkillID));
        }
    }
}

void CheckAttachmentsForManeuver(const CCharEntity* PChar, const xi::StatusEffect maneuver, const bool gain)
{
    auto* PAutomaton = dynamic_cast<CAutomatonEntity*>(PChar->PPet);
    if (PAutomaton)
    {
        uint8 element = static_cast<uint8>(static_cast<uint16>(maneuver) - static_cast<uint16>(xi::StatusEffect::FireManeuver));
        for (uint8 i = 0; i < 12; i++)
        {
            if (PAutomaton->attachment(i) != 0)
            {
                auto* PAttachment = xi::items::lookup<CItemPuppet>(0x2100 + PAutomaton->attachment(i));

                if (PAttachment && (PAttachment->getElementSlots() >> (element * 4)) & 0xF)
                {
                    if (gain)
                    {
                        luautils::OnManeuverGain(PAutomaton, PAttachment, PChar->StatusEffectContainer->GetEffectsCount(maneuver));
                    }
                    else
                    {
                        luautils::OnManeuverLose(PAutomaton, PAttachment, PChar->StatusEffectContainer->GetEffectsCount(maneuver));
                    }
                }
            }
        }
    }
}

void EquipAttachments(CAutomatonEntity* PAutomaton)
{
    if (PAutomaton)
    {
        for (uint8 i = 0; i < 12; i++)
        {
            if (PAutomaton->attachment(i) != 0)
            {
                auto* PAttachment = xi::items::lookup<CItemPuppet>(0x2100 + PAutomaton->attachment(i));
                if (PAttachment)
                {
                    luautils::OnAttachmentEquip(PAutomaton, PAttachment);
                }
            }
        }
    }
}

void UpdateAttachments(const CCharEntity* PChar)
{
    auto* PAutomaton = dynamic_cast<CAutomatonEntity*>(PChar->PPet);
    if (PAutomaton)
    {
        for (uint8 i = 0; i < 12; i++)
        {
            if (PAutomaton->attachment(i) != 0)
            {
                auto* PAttachment = xi::items::lookup<CItemPuppet>(0x2100 + PAutomaton->attachment(i));

                if (PAttachment)
                {
                    int32 maneuver = static_cast<int32>(xi::StatusEffect::FireManeuver);
                    for (int j = 0; j < 8; j++)
                    {
                        if (PAttachment->getElementSlots() >> (j * 4) & 0xF)
                        {
                            maneuver += j;
                            break;
                        }
                    }
                    luautils::OnUpdateAttachment(PAutomaton, PAttachment, PChar->StatusEffectContainer->GetEffectsCount(static_cast<xi::StatusEffect>(maneuver)));
                }
            }
        }
    }
}

void PreLevelRestriction(const CCharEntity* PChar)
{
    auto* PAutomaton = dynamic_cast<CAutomatonEntity*>(PChar->PPet);
    if (PAutomaton)
    {
        for (int i = 0; i < 12; i++)
        {
            uint8 attachment = PAutomaton->attachment(i);

            if (attachment != 0)
            {
                const auto* PAttachment = xi::items::lookup<CItemPuppet>(0x2100 + attachment);

                if (PAttachment)
                {
                    // Attachment scripts may have custom unequip logic that needs to run before the restriction is applied
                    // If they were to delMod after the restriction is applied, under/overflow may occur.
                    // This will also clear the localVars holding previously applied modifiers
                    luautils::OnAttachmentUnequip(PAutomaton, PAttachment);
                }
            }
        }
    }
}

void PostLevelRestriction(const CCharEntity* PChar)
{
    auto* PAutomaton = dynamic_cast<CAutomatonEntity*>(PChar->PPet);
    if (PAutomaton)
    {
        for (int i = 0; i < 12; i++)
        {
            const uint8 attachment = PAutomaton->attachment(i);
            if (attachment != 0)
            {
                auto* PAttachment = xi::items::lookup<CItemPuppet>(0x2100 + attachment);
                if (PAttachment)
                {
                    // Attachment scripts may have custom equip logic that needs to be computed against the LvRestricted puppet stats
                    luautils::OnAttachmentEquip(PAutomaton, PAttachment);
                }
            }
        }

        // Now re-run the maneuvers apply logic on all attachments
        UpdateAttachments(PChar);
    }
}

auto CalculateAutomatonSkills(CCharEntity* PMaster, uint8 mlvl) -> skills_t&
{
    auto& tempSkills = PMaster->automatonInfo_.automatonSkills;

    tempSkills.automaton_melee  = std::min<uint16>(puppetutils::getSkillCap(PMaster, xi::SkillType::AutomatonMelee, mlvl), PMaster->RealSkills.skill[static_cast<uint8>(xi::SkillType::AutomatonMelee)] / 10);
    tempSkills.automaton_ranged = std::min<uint16>(puppetutils::getSkillCap(PMaster, xi::SkillType::AutomatonRanged, mlvl), PMaster->RealSkills.skill[static_cast<uint8>(xi::SkillType::AutomatonRanged)] / 10);
    tempSkills.automaton_magic  = std::min<uint16>(puppetutils::getSkillCap(PMaster, xi::SkillType::AutomatonMagic, mlvl), PMaster->RealSkills.skill[static_cast<uint8>(xi::SkillType::AutomatonMagic)] / 10);

    // Set capped flags
    for (int i = 22; i <= 24; ++i)
    {
        if ((tempSkills.skill[i] & 0x7FFF) == (puppetutils::getSkillCap(PMaster, (xi::SkillType)i, mlvl)))
        {
            tempSkills.skill[i] |= 0x8000;
        }
    }

    auto magicBonus  = PMaster->getMod(xi::Mod::AUTO_MAGIC_SKILL);
    auto meleeBonus  = PMaster->getMod(xi::Mod::AUTO_MELEE_SKILL);
    auto rangedBonus = PMaster->getMod(xi::Mod::AUTO_RANGED_SKILL);

    // Look up the merits that grants bonuses, apply bonus if applicable
    if (const auto magicBonusMerit = meritNameSpace::GetSkillMerit(static_cast<xi::SkillType>(xi::SkillType::AutomatonMagic)))
    {
        magicBonus += PMaster->PMeritPoints->GetMeritValue(*magicBonusMerit, PMaster);
    }

    if (const auto meleeBonusMerit = meritNameSpace::GetSkillMerit(static_cast<xi::SkillType>(xi::SkillType::AutomatonMelee)))
    {
        meleeBonus += PMaster->PMeritPoints->GetMeritValue(*meleeBonusMerit, PMaster);
    }

    if (const auto rangedBonusMerit = meritNameSpace::GetSkillMerit(static_cast<xi::SkillType>(xi::SkillType::AutomatonRanged)))
    {
        rangedBonus += PMaster->PMeritPoints->GetMeritValue(*rangedBonusMerit, PMaster);
    }

    tempSkills.automaton_magic = tempSkills.automaton_magic + magicBonus;

    // copy magic skills into generic skills
    tempSkills.healing    = tempSkills.automaton_magic;
    tempSkills.enhancing  = tempSkills.automaton_magic;
    tempSkills.enfeebling = tempSkills.automaton_magic;
    tempSkills.elemental  = tempSkills.automaton_magic;
    tempSkills.dark       = tempSkills.automaton_magic;

    tempSkills.automaton_ranged = tempSkills.automaton_ranged + rangedBonus;
    tempSkills.automaton_melee  = tempSkills.automaton_melee + meleeBonus;

    return tempSkills;
}

} // namespace puppetutils
