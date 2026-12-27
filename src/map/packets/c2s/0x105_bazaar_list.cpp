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

#include "0x105_bazaar_list.h"

#include "entities/char_entity.h"
#include "packets/c2s/validation.h"
#include "packets/s2c/0x105_bazaar_list.h"
#include "packets/s2c/0x108_bazaar_shopping.h"
#include "zone/zone.h"

auto GP_CLI_COMMAND_BAZAAR_LIST::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    return PacketValidator(PChar)
        .blockedBy({ BlockedState::InEvent })
        .mustEqual(PChar->BazaarID.UniqueNo, 0, "Character already has a Bazaar ID")
        .mustEqual(PChar->BazaarID.ActIndex, 0, "Character already has a Bazaar Target ID");
}

void GP_CLI_COMMAND_BAZAAR_LIST::process(MapSession* PSession, CCharEntity* PChar) const
{
    CCharEntity* PTarget = this->UniqueNo != 0 ? PChar->loc.zone->GetCharByID(this->UniqueNo) : static_cast<CCharEntity*>(PChar->GetEntity(PChar->m_TargID, TYPE_PC));

    if (PTarget != nullptr && PTarget->id == this->UniqueNo && PTarget->hasBazaar() && PTarget->m_moghouseID == PChar->m_moghouseID)
    {
        PChar->BazaarID = EntityId(PTarget);

        auto EntityID = PChar->entityId();

        if (!PChar->m_isGMHidden || (PChar->m_isGMHidden && PTarget->m_GMlevel >= PChar->m_GMlevel))
        {
            PTarget->pushPacket<GP_SERV_COMMAND_BAZAAR_SHOPPING>(PChar, GP_SERV_COMMAND_BAZAAR_SHOPPING_STATE::Enter);
        }

        PTarget->BazaarCustomers.emplace_back(EntityID);

        auto* PContainer = PTarget->getStorage(xi::Container::Inventory);
        PContainer->ForEachItem(
            [&](CItem* PItem)
            {
                if (PItem->getCharPrice() != 0)
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_LIST>(PItem, PItem->getSlotID(), PChar->loc.zone->GetTax());
                }
            });

        DebugBazaarsFmt("Bazaar Interaction [View Wares] - Buyer: {}, Seller: {}", PChar->name, PTarget->name);
    }
}
