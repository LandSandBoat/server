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

#include "0x0ea_sit.h"

#include "entities/char_entity.h"
#include "entities/pet_entity.h"
#include "packets/c2s/validation.h"
#include "status_effect_container.h"

auto GP_CLI_COMMAND_SIT::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    return PacketValidator(PChar)
        .blockedBy({ BlockedState::InEvent, BlockedState::Dead, BlockedState::AbnormalStatus, BlockedState::Crafting, BlockedState::Fishing, BlockedState::PreventAction })
        .oneOf<GP_CLI_COMMAND_SIT_MODE>(this->Mode);
}

void GP_CLI_COMMAND_SIT::process(MapSession* PSession, CCharEntity* PChar) const
{
    // Retail accurate: Can inject /sit while healing/logging out, but it cancels the effect.
    PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Healing);

    switch (static_cast<GP_CLI_COMMAND_SIT_MODE>(this->Mode))
    {
        case GP_CLI_COMMAND_SIT_MODE::Toggle:
            PChar->animation = PChar->animation == xi::Animation::Sit ? xi::Animation::None : xi::Animation::Sit;
            break;
        case GP_CLI_COMMAND_SIT_MODE::On:
            PChar->animation = xi::Animation::Sit;
            break;
        case GP_CLI_COMMAND_SIT_MODE::Off:
            PChar->animation = xi::Animation::None;
            break;
    }

    PChar->updatemask |= UPDATE_HP;

    if (auto* PPet = dynamic_cast<CPetEntity*>(PChar->PPet))
    {
        if (PPet->getPetType() == xi::PetType::Wyvern || PPet->getPetType() == xi::PetType::Automaton)
        {
            PPet->animation = PChar->animation;
            PPet->updatemask |= UPDATE_HP;
        }
    }
}
