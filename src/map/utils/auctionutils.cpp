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

#include "auctionutils.h"

#include "common/logging.h"
#include "common/settings.h"
#include "common/timer.h"
#include "common/tracy.h"

#include "entities/char_entity.h"

#include "packets/c2s/0x04e_auc.h"
#include "packets/s2c/0x01d_item_same.h"
#include "packets/s2c/0x04c_auc.h"
#include "roe.h"

#include "items/transactions/item_claim.h"
#include "utils/charutils.h"
#include "utils/itemutils.h"

namespace
{

const auto isPartiallyUsed = [](CItem* PItem) -> bool
{
    if (PItem->isSubType(ITEM_CHARGED))
    {
        const auto PChargedItem = static_cast<CItemUsable*>(PItem);
        return PChargedItem->getCurrentCharges() < PChargedItem->getMaxCharges();
    }

    return false;
};

} // namespace

void auctionutils::SellingItems(CCharEntity* PChar, GP_AUC_PARAM_ASKCOMMIT param)
{
    TracyZoneScoped;

    DebugAuctionsFmt("AH: SellingItems: player: {}, Commission: {}, ItemWorkIndex: {}, ItemNo: {}, ItemStacks: {}",
                     PChar->getName(),
                     param.Commission,
                     param.ItemWorkIndex,
                     param.ItemNo,
                     param.ItemStacks);

    CItem* PItem = PChar->getStorage(xi::Container::Inventory)->GetItem(param.ItemWorkIndex);
    if (!PItem)
    {
        return;
    }

    if (PItem->getID() == param.ItemNo && !PItem->isBusy() && !PItem->hasFlag(xi::ItemFlag::NoAuction))
    {
        if (isPartiallyUsed(PItem))
        {
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::AskCommit, 197, 0, 0, 0, 0);
            return;
        }

        PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::AskCommit, PItem, param.ItemStacks, param.Commission);
    }
}

void auctionutils::OpenListOfSales(CCharEntity* PChar)
{
    TracyZoneScoped;

    DebugAuctionsFmt("AH: OpenListOfSales: player: {}", PChar->getName());

    if (const auto curTick = timer::now(); curTick > PChar->m_AHHistoryTimestamp + 5s)
    {
        PChar->m_ah_history.clear();
        PChar->m_AHHistoryTimestamp = curTick;
        PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Info);

        // A single SQL query for the player's AH history which is stored in a Char Entity struct + vector.
        const auto rset = db::preparedStmt("SELECT itemid, price, stack FROM auction_house WHERE seller = ? AND sale=0 ORDER BY id ASC LIMIT 7", PChar->id);
        if (rset && rset->rowsCount())
        {
            while (rset->next())
            {
                PChar->m_ah_history.emplace_back(AuctionHistory_t{
                    .itemid = rset->get<uint16>("itemid"),
                    .stack  = rset->get<uint8>("stack"),
                    .price  = rset->get<uint32>("price"),
                    .status = 0,
                });
            }
        }

        DebugAuctionsFmt("AH: {} has {} items up on the AH", PChar->getName(), PChar->m_ah_history.size());
    }
    else
    {
        PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Info, 246, 0, 0, 0, 0); // try again in a little while msg
    }
}

void auctionutils::RetrieveListOfItemsSoldByPlayer(CCharEntity* PChar)
{
    TracyZoneScoped;

    DebugAuctionsFmt("AH: RetrieveListOfItemsSoldByPlayer: player: {}", PChar->getName());

    const auto totalItemsOnAh = PChar->m_ah_history.size();

    for (size_t auctionSlot = 0; auctionSlot < totalItemsOnAh; auctionSlot++)
    {
        PChar->pushPacket<GP_SERV_COMMAND_AUC>(static_cast<GP_CLI_COMMAND_AUC_COMMAND>(0x0C), static_cast<uint8>(auctionSlot), PChar);
    }
}

void auctionutils::ProofOfPurchase(CCharEntity* PChar, GP_AUC_PARAM_LOT param)
{
    TracyZoneScoped;

    DebugAuctionsFmt("AH: ProofOfPurchase: player: {}, LimitPrice: {}, ItemWorkIndex: {}, ItemStacks: {}",
                     PChar->getName(),
                     param.LimitPrice,
                     param.ItemWorkIndex,
                     param.ItemStacks);

    auto transaction = ItemClaimTransaction::start(PChar);
    if (!transaction)
    {
        return;
    }

    CItem* PItem = transaction->claimSlot(xi::Container::Inventory, param.ItemWorkIndex);

    if (PItem && !PItem->hasFlag(xi::ItemFlag::NoAuction) && PItem->getQuantity() >= param.ItemStacks)
    {
        if (isPartiallyUsed(PItem))
        {
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotIn, 197, 0, 0, 0, 0);
            return;
        }

        uint32 auctionFee = 0;
        if (param.ItemStacks == 0) // Selling a stack
        {
            if (PItem->getStackSize() == 1 || PItem->getStackSize() != PItem->getQuantity())
            {
                ShowErrorFmt("AH: Incorrect quantity of item {}", PItem->getName());
                PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotIn, 197, 0, 0, 0, 0); // Failed to place up
                return;
            }
            auctionFee = static_cast<uint32>(settings::get<uint32>("map.AH_BASE_FEE_STACKS") + (param.LimitPrice * settings::get<float>("map.AH_TAX_RATE_STACKS") / 100));
        }
        else // Selling a single item
        {
            auctionFee = static_cast<uint32>(settings::get<uint32>("map.AH_BASE_FEE_SINGLE") + (param.LimitPrice * settings::get<float>("map.AH_TAX_RATE_SINGLE") / 100));
        }

        auctionFee = std::clamp<uint32>(auctionFee, 0, settings::get<uint32>("map.AH_MAX_FEE"));

        if (!transaction->pay(auctionFee))
        {
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotIn, 197, 0, 0, 0, 0); // Not enough gil to pay fee
            return;
        }

        // Get the current number of items the player has for sale
        const auto ahListings = [&]() -> uint32
        {
            const auto rset = db::preparedStmt("SELECT COUNT(*) FROM auction_house WHERE seller = ? AND sale = 0", PChar->id);
            if (rset && rset->rowsCount() && rset->next())
            {
                return rset->get<uint32>(0);
            }

            return 0;
        }();

        const auto ahListLimit = settings::get<uint8>("map.AH_LIST_LIMIT");
        if (ahListLimit && ahListings >= ahListLimit)
        {
            DebugAuctionsFmt("AH: Player {} has reached the AH listing limit of {}", PChar->getName(), ahListLimit);
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotIn, 197, 0, 0, 0, 0); // Failed to place up
            return;
        }

        const auto listedQuantity = static_cast<int32>(param.ItemStacks != 0 ? 1 : PItem->getStackSize());
        const auto listedItemId   = PItem->getID();
        const auto listedItemName = PItem->getName();

        if (!transaction->take(xi::Container::Inventory, param.ItemWorkIndex, listedQuantity))
        {
            ShowErrorFmt("AH: Cannot take item {} from {} to list it", listedItemName, PChar->getName());
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotIn, 197, 0, 0, 0, 0); // failed to place up
            return;
        }

        if (!db::preparedStmt("INSERT INTO auction_house(itemid, stack, seller, seller_name, date, price) VALUES(?, ?, ?, ?, ?, ?)",
                              listedItemId,
                              param.ItemStacks == 0,
                              PChar->id,
                              PChar->getName(),
                              earth_time::timestamp(),
                              param.LimitPrice))
        {
            ShowErrorFmt("AH: Cannot insert item {} to database, returning it", listedItemName);
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotIn, 197, 0, 0, 0, 0); // failed to place up
            return;
        }

        if (!transaction->commit())
        {
            return;
        }

        PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotIn, 1, 0, 0, 0, 0);                                     // Merchandise put up on auction msg
        PChar->pushPacket<GP_SERV_COMMAND_AUC>(static_cast<GP_CLI_COMMAND_AUC_COMMAND>(0x0C), static_cast<uint8>(ahListings), PChar); // Inform history of slot

        roeutils::event(ROE_AUCTION_LISTING, PChar, RoeDatagram("itemid", listedItemId));
    }
}

auto auctionutils::PurchasingItems(CCharEntity* PChar, GP_AUC_PARAM_BID param) -> bool
{
    TracyZoneScoped;

    DebugAuctionsFmt("AH: PurchasingItems: player: {}, BidPrice: {}, ItemNo: {}, ItemStacks: {}",
                     PChar->getName(),
                     param.BidPrice,
                     param.ItemNo,
                     param.ItemStacks);

    if (PChar->getStorage(xi::Container::Inventory)->GetFreeSlotsCount() == 0)
    {
        PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Bid, 0xE5, 0, 0, 0, 0);
    }
    else
    {
        const CItem* PItem = xi::items::lookup(param.ItemNo);

        if (PItem != nullptr)
        {
            if (PItem->hasFlag(xi::ItemFlag::Rare))
            {
                for (uint8 LocID = 0; LocID < MAX_CONTAINER_ID; ++LocID)
                {
                    if (PChar->getStorage(static_cast<xi::Container>(LocID))->SearchItem(param.ItemNo) != ERROR_SLOTID)
                    {
                        PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Bid, 0xE5, 0, 0, 0, 0);
                        return false;
                    }
                }
            }

            const CItem* PGil = PChar->getStorage(xi::Container::Inventory)->GetItem(0);
            if (!PGil || PGil->getQuantity() < param.BidPrice)
            {
                PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Bid, 0xC5, param.ItemNo, param.BidPrice, param.ItemStacks, PItem->getStackSize());
                return false;
            }

            auto transaction = ItemClaimTransaction::start(PChar);
            if (!transaction)
            {
                return false;
            }

            const auto boughtQuantity = static_cast<uint32>(param.ItemStacks == 0 ? PItem->getStackSize() : 1);

            bool listingFound = false;

            // pay() refuses a balance that is short, and the auction_house_buy trigger pays the seller when the row is marked sold, so the two unwind together
            const auto success = db::transaction(
                [&]()
                {
                    if (!db::preparedStmt("SET @ah_sale_quantity = ?", boughtQuantity))
                    {
                        throw std::runtime_error(fmt::format("AH: could not record the quantity of item {} sold to {} ({})", param.ItemNo, PChar->getName(), PChar->id));
                    }

                    const auto rset = db::preparedStmt("UPDATE auction_house SET buyer = ?, buyer_name = ?, sale = ?, sell_date = ? WHERE itemid = ? AND buyer_name IS NULL "
                                                       "AND stack = ? AND price <= ? ORDER BY price ASC, id ASC LIMIT 1",
                                                       PChar->id,
                                                       PChar->getName(),
                                                       param.BidPrice,
                                                       earth_time::timestamp(),
                                                       param.ItemNo,
                                                       param.ItemStacks == 0,
                                                       param.BidPrice);
                    if (!db::preparedStmt("SET @ah_sale_quantity = NULL"))
                    {
                        throw std::runtime_error(fmt::format("AH: could not clear the quantity of item {} sold to {} ({})", param.ItemNo, PChar->getName(), PChar->id));
                    }

                    if (!rset)
                    {
                        throw std::runtime_error(fmt::format("AH: could not mark item {} sold to {} ({})", param.ItemNo, PChar->getName(), PChar->id));
                    }

                    if (!rset->rowsAffected())
                    {
                        DebugAuctionsFmt("AH: no listing of item {} at or below {} gil for {}", param.ItemNo, param.BidPrice, PChar->getName());
                        return;
                    }

                    listingFound = true;

                    if (!transaction->pay(param.BidPrice))
                    {
                        throw std::runtime_error(fmt::format("AH: {} ({}) bought item {} for {} gil but cannot pay for it", PChar->getName(), PChar->id, param.ItemNo, param.BidPrice));
                    }

                    if (!transaction->give(xi::Container::Inventory, param.ItemNo, boughtQuantity))
                    {
                        throw std::runtime_error(fmt::format("AH: {} ({}) bought item {} x{} but it could not be added to their inventory", PChar->getName(), PChar->id, param.ItemNo, boughtQuantity));
                    }
                });

            if (success && listingFound && transaction->commit())
            {
                PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Bid, 0x01, param.ItemNo, param.BidPrice, param.ItemStacks, PItem->getStackSize());
                PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);

                return true;
            }
        }

        // You were unable to buy the {qty} {item}
        if (PItem)
        {
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Bid, 0xC5, param.ItemNo, param.BidPrice, param.ItemStacks, PItem->getStackSize());
        }
        else
        {
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::Bid, 0xC5, param.ItemNo, param.BidPrice, param.ItemStacks, 0);
        }
    }

    return false;
}

void auctionutils::CancelSale(CCharEntity* PChar, int8_t AucWorkIndex)
{
    TracyZoneScoped;

    DebugAuctionsFmt("AH: CancelSale: player: {}, AucWorkIndex: {}", PChar->getName(), AucWorkIndex);

    // AucWorkIndex can technically be -1 but this is checked at the packet handler level.
    if (AucWorkIndex < PChar->m_ah_history.size())
    {
        AuctionHistory_t canceledItem = PChar->m_ah_history[AucWorkIndex];

        const CItem* PListedItem = xi::items::lookup(canceledItem.itemid);
        const bool   isRareHeld  = PListedItem && PListedItem->hasFlag(xi::ItemFlag::Rare) && charutils::HasItem(PChar, canceledItem.itemid);
        if (PChar->getStorage(xi::Container::Inventory)->GetFreeSlotsCount() == 0 || isRareHeld)
        {
            PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotCancel, 0xE5, PChar, static_cast<uint8_t>(AucWorkIndex), true);
            return;
        }

        auto transaction = ItemClaimTransaction::start(PChar);
        if (!transaction)
        {
            return;
        }

        bool listingFound = false;

        const auto success = db::transaction(
            [&]()
            {
                const auto rset = db::preparedStmt("DELETE FROM auction_house WHERE seller = ? AND itemid = ? AND stack = ? AND price = ? AND sale = 0 LIMIT 1",
                                                   PChar->id,
                                                   canceledItem.itemid,
                                                   canceledItem.stack,
                                                   canceledItem.price);
                if (!rset)
                {
                    throw std::runtime_error(fmt::format("AH: could not remove listing of item {} for {} ({})", canceledItem.itemid, PChar->getName(), PChar->id));
                }

                if (!rset->rowsAffected())
                {
                    DebugAuctionsFmt("AH: no open listing of item {} at {} gil to cancel for {}", canceledItem.itemid, canceledItem.price, PChar->getName());
                    return;
                }

                listingFound = true;

                const CItem* PDelItem = xi::items::lookup(canceledItem.itemid);
                if (!PDelItem)
                {
                    throw std::runtime_error(fmt::format("AH: {} ({}) cancelled a listing of unknown item id {}", PChar->getName(), PChar->id, canceledItem.itemid));
                }

                const auto returnedQuantity = canceledItem.stack != 0 ? PDelItem->getStackSize() : 1;
                if (!transaction->give(xi::Container::Inventory, canceledItem.itemid, returnedQuantity, Silence::Yes))
                {
                    throw std::runtime_error(fmt::format("AH: {} ({}) cancelled item {} x{} but it could not be returned to their inventory", PChar->getName(), PChar->id, canceledItem.itemid, returnedQuantity));
                }
            });

        if (success && listingFound)
        {
            if (transaction->commit())
            {
                PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotCancel, 0, PChar, static_cast<uint8_t>(AucWorkIndex), false);
                PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
            }

            return;
        }
    }

    // Let client know something went wrong
    PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotCancel, 0xE5, PChar, static_cast<uint8_t>(AucWorkIndex), true); // Inventory full, unable to remove msg
}

void auctionutils::UpdateSaleListByPlayer(CCharEntity* PChar, int8_t AucWorkIndex)
{
    TracyZoneScoped;

    // AucWorkIndex can technically be -1 but this is checked at the packet handler level.
    DebugAuctionsFmt("AH: UpdateSaleListByPlayer: player: {}, AucWorkIndex: {}", PChar->getName(), AucWorkIndex);
    PChar->pushPacket<GP_SERV_COMMAND_AUC>(GP_CLI_COMMAND_AUC_COMMAND::LotCheck, AucWorkIndex, PChar);
}
