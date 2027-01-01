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

#include "0x106_bazaar_buy.h"
#include "data/enums/item_state.h"
#include "items/item_access.h"
#include "items/transactions/bazaar_purchase.h"

#include <limits>

#include "entities/char_entity.h"
#include "map_session.h"
#include "packets/c2s/validation.h"
#include "packets/s2c/0x01d_item_same.h"
#include "packets/s2c/0x020_item_attr.h"
#include "packets/s2c/0x105_bazaar_list.h"
#include "packets/s2c/0x106_bazaar_buy.h"
#include "packets/s2c/0x107_bazaar_close.h"
#include "packets/s2c/0x109_bazaar_sell.h"
#include "packets/s2c/0x10a_bazaar_sale.h"
#include "utils/charutils.h"
#include "utils/itemutils.h"
#include "zone/zone.h"

auto GP_CLI_COMMAND_BAZAAR_BUY::validate(MapSession* PSession, const CCharEntity* PChar) const -> PacketValidationResult
{
    // TODO: Short-circuit PV so we can bring all the other checks into this function
    return PacketValidator(PChar)
        .blockedBy({ BlockedState::InEvent })
        .range("BuyNum", this->BuyNum, 1, 99);
}

void GP_CLI_COMMAND_BAZAAR_BUY::process(MapSession* PSession, CCharEntity* PChar) const
{
    auto* PEntity = PChar->BazaarID.resolve<CCharEntity>();
    if (!PEntity)
    {
        return;
    }

    auto* PTarget = static_cast<CCharEntity*>(PEntity);
    if (PTarget->id != PChar->BazaarID.UniqueNo)
    {
        return;
    }

    CItemContainer* PBazaar         = PTarget->getStorage(xi::Container::Inventory);
    CItemContainer* PBuyerInventory = PChar->getStorage(xi::Container::Inventory);
    if (PBazaar == nullptr || PBuyerInventory == nullptr)
    {
        return;
    }

    CItem* PBazaarItem = PBazaar->GetItem(this->BazaarItemIndex);
    if (PBazaarItem == nullptr)
    {
        return;
    }

    if (PChar->id == PTarget->id || PBuyerInventory->GetFreeSlotsCount() == 0)
    {
        PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_BUY>(PTarget, GP_BAZAAR_BUY_STATE::ERR);

        if (settings::get<bool>("logging.DEBUG_BAZAARS"))
        {
            if (PChar->id == PTarget->id)
            {
                DebugBazaarsFmt("Bazaar Interaction [Purchase Failed / Self Bazaar] - Character: {}, Item: {}", PChar->name, PBazaarItem->getName());
            }
            if (PBuyerInventory->GetFreeSlotsCount() == 0)
            {
                DebugBazaarsFmt("Bazaar Interaction [Purchase Failed / Inventory Full] - Buyer: {}, Seller: {}, Item: {}", PChar->name, PTarget->name, PBazaarItem->getName());
            }
        }

        return;
    }

    // Obtain the players gil
    const CItem* PCharGil = PBuyerInventory->GetItem(0);
    if (PCharGil == nullptr)
    {
        // Player has no gil
        PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_BUY>(PTarget, GP_BAZAAR_BUY_STATE::ERR);
        return;
    }

    if ((PBazaarItem->getCharPrice() != 0) && (PBazaarItem->getQuantity() >= this->BuyNum))
    {
        const uint64 basePrice  = static_cast<uint64>(PBazaarItem->getCharPrice()) * this->BuyNum;
        const uint64 totalPrice = (PChar->loc.zone->GetTax() * basePrice) / 10000 + basePrice;

        if (totalPrice > std::numeric_limits<uint32>::max())
        {
            ShowWarningFmt("Bazaar Interaction [Price Overflow] - Buyer: {}, Seller: {}, Price: {}", PChar->name, PTarget->name, totalPrice);
            PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_BUY>(PTarget, GP_BAZAAR_BUY_STATE::ERR);
            return;
        }

        const uint32 Price        = static_cast<uint32>(basePrice);
        uint32       PriceWithTax = static_cast<uint32>(totalPrice);

        // Validate this player can afford said item
        if (PCharGil->getQuantity() < PriceWithTax)
        {
            PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_BUY>(PTarget, GP_BAZAAR_BUY_STATE::ERR);

            // Exploit attempt
            ShowWarningFmt("Bazaar Interaction [Insufficient Gil] - Buyer: {}, Seller: {}, Buyer Gil: {}, Price: {}", PChar->name, PTarget->name, PCharGil->getQuantity(), PriceWithTax);

            return;
        }

        auto transaction = BazaarPurchaseTransaction::start(PChar, PTarget, this->BazaarItemIndex, this->BuyNum, Price, PriceWithTax);
        if (!transaction || !transaction->commit())
        {
            PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_BUY>(PTarget, GP_BAZAAR_BUY_STATE::ERR);
            return;
        }

        const auto deliveredSlot = transaction->deliveredSlot();
        if (!deliveredSlot)
        {
            ShowErrorFmt("GP_CLI_COMMAND_BAZAAR_BUY: {} bought from {} without receiving anything", PChar->getName(), PTarget->getName());
            PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_BUY>(PTarget, GP_BAZAAR_BUY_STATE::ERR);

            return;
        }

        CItem* PItem = PBuyerInventory->GetItem(*deliveredSlot);

        if (settings::get<bool>("map.AUDIT_PLAYER_BAZAAR"))
        {
            // TODO: Don't pass around Scheduler& through PSession
            PSession->scheduler->postToWorkerThread(
                [itemID        = PItem->getID(),
                 quantity      = this->BuyNum,
                 sellerID      = PTarget->id,
                 sellerName    = PTarget->getName(),
                 purchaserID   = PChar->id,
                 purchaserName = PChar->getName(),
                 price         = PriceWithTax,
                 date          = earth_time::timestamp()]
                {
                    constexpr auto query = db::Query("INSERT INTO audit_bazaar(itemid, quantity, seller, seller_name, purchaser, purchaser_name, price, date) VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
                    if (!db::preparedStmt(query, itemID, quantity, sellerID, sellerName, purchaserID, purchaserName, price, date))
                    {
                        ShowErrorFmt("Failed to log bazaar purchase (ItemID: {}, Quantity: {}, Seller: {}, Purchaser: {}, Price: {})", itemID, quantity, sellerName, purchaserName, price);
                    }
                });
        }

        PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_BUY>(PTarget, GP_BAZAAR_BUY_STATE::OK);

        PTarget->pushPacket<GP_SERV_COMMAND_BAZAAR_SALE>(PChar, PItem);

        PTarget->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PBazaar->GetItem(this->BazaarItemIndex), xi::Container::Inventory, this->BazaarItemIndex);
        PTarget->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PTarget);

        DebugBazaarsFmt("Bazaar Interaction [Purchase Successful] - Buyer: {}, Seller: {}, Item: {}, Qty: {}, Cost: {}", PChar->name, PTarget->name, PItem->getName(), this->BuyNum, PriceWithTax);

        const auto* PListedItem = PBazaar->FindItem(
            [](CItem* PBazaarItem)
            {
                return PBazaarItem->getCharPrice() != 0;
            });

        const bool BazaarIsEmpty = PListedItem == nullptr;

        for (std::size_t i = 0; i < PTarget->BazaarCustomers.size(); ++i)
        {
            PEntity = PTarget->BazaarCustomers[i].resolve<CCharEntity>();
            if (!PEntity)
            {
                continue;
            }

            if (auto* PCustomer = static_cast<CCharEntity*>(PEntity); PCustomer->id == PTarget->BazaarCustomers[i].UniqueNo)
            {
                if (PCustomer->id != PChar->id)
                {
                    PCustomer->pushPacket<GP_SERV_COMMAND_BAZAAR_SELL>(PChar, this->BazaarItemIndex, this->BuyNum);
                }
                PCustomer->pushPacket<GP_SERV_COMMAND_BAZAAR_LIST>(PBazaar->GetItem(this->BazaarItemIndex), this->BazaarItemIndex, PChar->loc.zone->GetTax());

                if (BazaarIsEmpty)
                {
                    PCustomer->pushPacket<GP_SERV_COMMAND_BAZAAR_CLOSE>(PTarget);

                    DebugBazaarsFmt("Bazaar Interaction [Bazaar Emptied] - Buyer: {}, Seller: {}", PChar->name, PTarget->name);
                }
            }
        }

        if (BazaarIsEmpty)
        {
            PTarget->updatemask |= UPDATE_HP;
        }

        return;
    }

    PChar->pushPacket<GP_SERV_COMMAND_BAZAAR_BUY>(PTarget, GP_BAZAAR_BUY_STATE::ERR);
}
