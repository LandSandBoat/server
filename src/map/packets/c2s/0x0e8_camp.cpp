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

#include "0x0e8_camp.h"

#include "0x0e7_reqlogout.h"
#include "ai/ai_container.h"
#include "entities/char_entity.h"
#include "entities/pet_entity.h"
#include "packets/c2s/validation.h"
#include "packets/char_status.h"
#include "status_effect_container.h"

auto GP_CLI_COMMAND_CAMP::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    // JP wiki: a Monipulator cannot /heal.
    return PacketValidator(PChar)
        .blockedBy({ BlockedState::InEvent, BlockedState::Dead, BlockedState::AbnormalStatus, BlockedState::Crafting, BlockedState::Fishing, BlockedState::PreventAction, BlockedState::Engaged, BlockedState::Monstrosity })
        .oneOf<GP_CLI_COMMAND_REQLOGOUT_MODE>(this->Mode)
        .mustNotEqual(
            PChar->animation == xi::Animation::Healing &&
                this->Mode == static_cast<uint32_t>(GP_CLI_COMMAND_CAMP_MODE::On),
            true,
            "Requested healing when already healing")
        .mustNotEqual(
            PChar->animation != xi::Animation::Healing &&
                this->Mode == static_cast<uint32_t>(GP_CLI_COMMAND_CAMP_MODE::Off),
            true,
            "Requested stop healing when not healing");
}

void GP_CLI_COMMAND_CAMP::process(MapSession* PSession, CCharEntity* PChar) const
{
    auto enableHealing = [&]()
    {
        PChar->PAI->ClearStateStack();
        if (PChar->PPet && PChar->PPet->objtype == TYPE_PET && static_cast<CPetEntity*>(PChar->PPet)->getPetType() == xi::PetType::Automaton)
        {
            PChar->PPet->PAI->Disengage();
        }

        const auto healingTickDelay = std::chrono::seconds(settings::get<uint8>("map.HEALING_TICK_DELAY"));
        if (PChar->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::Healing, 0, 0, healingTickDelay, 0s))
        {
            PChar->pushPacket<CCharStatusPacket>(PChar);
        }
    };

    auto disableHealing = [&]()
    {
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Healing);
    };

    // Note: The status effect lua takes care of changing the animation.
    switch (static_cast<GP_CLI_COMMAND_CAMP_MODE>(this->Mode))
    {
        case GP_CLI_COMMAND_CAMP_MODE::Toggle:
            if (PChar->animation == xi::Animation::Healing)
            {
                disableHealing();
            }
            else
            {
                enableHealing();
            }
            break;
        case GP_CLI_COMMAND_CAMP_MODE::On:
            enableHealing();
            break;
        case GP_CLI_COMMAND_CAMP_MODE::Off:
            disableHealing();
            break;
    }
}
