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

#include "0x104_bazaar_exit.h"

#include "entities/char_entity.h"
#include "packets/c2s/validation.h"
#include "packets/s2c/0x108_bazaar_shopping.h"

auto GP_CLI_COMMAND_BAZAAR_EXIT::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    // No parameters to validate.
    return PacketValidator(PChar)
        .blockedBy({ BlockedState::InEvent });
}

void GP_CLI_COMMAND_BAZAAR_EXIT::process(MapSession* PSession, CCharEntity* PChar) const
{
    auto* PEntity = PChar->BazaarID.resolve<CCharEntity>();
    if (!PEntity)
    {
        // The seller left the zone first. Still forget them, or 0x105 refuses every other bazaar.
        PChar->BazaarID.clean();
        return;
    }

    if (auto* PTarget = static_cast<CCharEntity*>(PEntity); PTarget->id == PChar->BazaarID.UniqueNo)
    {
        std::erase_if(PTarget->BazaarCustomers,
                      [PChar](const auto& customer)
                      {
                          return customer.UniqueNo == PChar->id;
                      });
        if (!PChar->m_isGMHidden || (PChar->m_isGMHidden && PTarget->m_GMlevel >= PChar->m_GMlevel))
        {
            PTarget->pushPacket<GP_SERV_COMMAND_BAZAAR_SHOPPING>(PChar, GP_SERV_COMMAND_BAZAAR_SHOPPING_STATE::Exit);
        }

        DebugBazaarsFmt("Bazaar Interaction [Leave Bazaar] - Buyer: {}, Seller: {}", PChar->name, PTarget->name);
    }

    PChar->BazaarID.clean();
}
