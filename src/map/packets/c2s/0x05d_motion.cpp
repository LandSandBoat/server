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

#include "0x05d_motion.h"

#include "data/enums/msg_basic.h"
#include "entities/char_entity.h"
#include "items.h"
#include "items/item_equipment.h"
#include "lua/luautils.h"
#include "packets/c2s/validation.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x05a_motionmes.h"
#include "utils/jailutils.h"
#include "zone.h"

namespace
{

const std::set validBells = {
    DREAM_BELL,
    DREAM_BELL_P1,
    LADY_BELL,
    LADY_BELL_P1,
};

} // namespace

auto GP_CLI_COMMAND_MOTION::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    return PacketValidator(PChar)
        .blockedBy({ BlockedState::InEvent })
        .oneOf<xi::EmoteMode>(this->Mode)
        .range("Number", this->Number, xi::Emote::Point, xi::Emote::Aim);
}

void GP_CLI_COMMAND_MOTION::process(MapSession* PSession, CCharEntity* PChar) const
{
    if (jailutils::InPrison(PChar))
    {
        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::CantBeUsedInArea);
        return;
    }

    // Attempting to use bell emote without a bell.
    if (static_cast<xi::Emote>(this->Number) == xi::Emote::Bell)
    {
        // This is the actual observed behavior. Even with a different weapon type equipped,
        // having a bell in the lockstyle is sufficient. On the other hand, if any other
        // weapon is lockstyle'd over an equipped bell, the emote will be rejected.
        // For what it's worth, geomancer bells don't count as a bell for this emote.

        // Look for a bell in the style.
        auto mainWeapon = PChar->styleItems[SLOT_MAIN];
        if (mainWeapon == 0)
        {
            // Nothing equipped in the style, look at what's actually equipped.
            mainWeapon = PChar->getEquip(SLOT_MAIN) != nullptr
                             ? PChar->getEquip(SLOT_MAIN)->getID()
                             : 0;
        }

        if (!validBells.contains(static_cast<ITEMID>(mainWeapon)))
        {
            return;
        }

        if (this->Param < 0x06 || this->Param > 0x1e)
        {
            // Invalid note.
            return;
        }
    }
    // Attempting to use locked job emote.
    else if (static_cast<xi::Emote>(this->Number) == xi::Emote::Job && this->Param)
    {
        const uint8 jobIndex = this->Param - 0x1E;

        if (this->Param < 0x1E || jobIndex >= MAX_JOBTYPE || !(PChar->jobs.unlocked & (1 << jobIndex)))
        {
            return;
        }
    }

    auto motionPacket = std::make_unique<GP_SERV_COMMAND_MOTIONMES>(PChar, this->UniqueNo, this->ActIndex, static_cast<xi::Emote>(this->Number), static_cast<xi::EmoteMode>(this->Mode), this->Param);

    // Retail sends a failed /aim only to the player.
    if (static_cast<xi::Emote>(this->Number) == xi::Emote::Aim && motionPacket->getParam() == 65535)
    {
        PChar->pushPacket(std::move(motionPacket));
    }
    else
    {
        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::move(motionPacket));
    }

    luautils::OnPlayerEmote(PChar, static_cast<xi::Emote>(this->Number));
}
