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

#include "0x0dc_config.h"

#include "aman.h"
#include "entities/char_entity.h"
#include "enums/msg_std.h"
#include "packets/c2s/validation.h"
#include "packets/char_status.h"
#include "packets/char_sync.h"
#include "packets/s2c/0x009_message.h"
#include "packets/s2c/0x051_grap_list.h"
#include "packets/s2c/0x053_systemmes.h"
#include "packets/s2c/0x0b4_config.h"
#include "status_effect_container.h"
#include "utils/charutils.h"

auto GP_CLI_COMMAND_CONFIG::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    return PacketValidator(PChar)
        .blockedBy({ BlockedState::InEvent })
        .oneOf<GP_CLI_COMMAND_CONFIG_SETFLG>(this->SetFlg);
}

void GP_CLI_COMMAND_CONFIG::process(MapSession* PSession, CCharEntity* PChar) const
{
    const bool value = this->SetFlg == static_cast<uint8_t>(GP_CLI_COMMAND_CONFIG_SETFLG::On);

    bool updated = false;

    // Flag set if the client is looking for party. (/invite)
    if (this->InviteFlg && PChar->playerConfig.InviteFlg != value)
    {
        updated                       = true;
        PChar->playerConfig.InviteFlg = value;

        // seeking a party and accepting requests are mutually exclusive
        if (value)
        {
            PChar->playerConfig.RecruitFlg = false;
        }
    }

    // Flag set if the client is away. (/away)
    if (this->AwayFlg && PChar->playerConfig.AwayFlg != value)
    {
        updated                     = true;
        PChar->playerConfig.AwayFlg = value;
    }

    // Flag set if the client is anon. (/anon)
    // Block turning /anon on during Level Sync.
    // https://www.playonline.com/pcd/verup/ff11/detail/3654/detail.html
    // https://www.playonline.com/pcd/verup/ff11us/detail/3661/detail.html
    if (this->AnonymityFlg && PChar->playerConfig.AnonymityFlg != value &&
        (!value || !PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelSync)))
    {
        updated                          = true;
        PChar->playerConfig.AnonymityFlg = value;
        PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, value ? MsgStd::CharacterInfoHidden : MsgStd::CharacterInfoShown);
    }

    // Flag set if the client has auto-target disabled. (/autotarget)
    if (this->AutoTargetOffFlg && PChar->playerConfig.AutoTargetOffFlg != value)
    {
        updated                              = true;
        PChar->playerConfig.AutoTargetOffFlg = value;
    }

    // Flag set if the client is looking for party using the auto-group system. (/autogroup)
    if (this->AutoPartyFlg && PChar->playerConfig.AutoPartyFlg != value)
    {
        updated                          = true;
        PChar->playerConfig.AutoPartyFlg = value;
    }

    // Flag set if the client has enabled mentor status. (/mentor)
    if (this->MentorFlg && PChar->playerConfig.MentorFlg != value)
    {
        if (PChar->aman().hasMentorUnlocked())
        {
            updated                       = true;
            PChar->playerConfig.MentorFlg = value;
        }
    }

    // Flag set if the client has disabled the 'New Adventurer' status. (Red question mark.)
    if (this->NewAdventurerOffFlg && PChar->playerConfig.NewAdventurerOffFlg != value)
    {
        if (!PChar->playerConfig.NewAdventurerOffFlg) // Can only turn it off, not on.
        {
            updated                                 = true;
            PChar->playerConfig.NewAdventurerOffFlg = value;
        }
    }

    // Flag set if the client has disabled displaying headgear. (/displayhead)
    if (this->DisplayHeadOffFlg && PChar->playerConfig.DisplayHeadOffFlg != value)
    {
        updated                               = true;
        PChar->playerConfig.DisplayHeadOffFlg = value;

        if (PChar->getEquip(SLOT_HEAD))
        {
            // Only blink if you have headgear
            PChar->pushPacket<GP_SERV_COMMAND_GRAP_LIST>(PChar);
        }

        PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>(value ? MsgStd::HeadgearHide : MsgStd::HeadgearShow);
    }

    // Flag set if the client has enabled recruitment requests. (/rec)
    if (this->RecruitFlg && PChar->playerConfig.RecruitFlg != value)
    {
        updated                        = true;
        PChar->playerConfig.RecruitFlg = value;

        if (value)
        {
            PChar->playerConfig.InviteFlg = false;
        }
    }

    // Retail replies with these packets even if no changes were made.
    PChar->pushPacket<GP_SERV_COMMAND_CONFIG>(PChar);
    PChar->pushPacket<CCharStatusPacket>(PChar);

    if (updated)
    {
        // This packet is often sent even if no changes were made, but not always.
        PChar->pushPacket<CCharSyncPacket>(PChar);

        PChar->updatemask |= UPDATE_HP;
        charutils::SaveCharStats(PChar);
        charutils::SavePlayerSettings(PChar);
    }
}
