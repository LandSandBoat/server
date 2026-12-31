local stackPrice = 1000

describe('Auction house', function()
    ---@type CClientEntityPair
    local seller
    ---@type CClientEntityPair
    local buyer

    local function receiveProceeds(boxSlot)
        seller.packets:clear()
        seller.actions:deliveryBoxOpen()
        seller.actions:deliveryBoxReceive(boxSlot)
        xi.test.world:tick()

        local proceeds = seller.packets:deliveries()[1]
        assert(proceeds and proceeds.itemId == xi.item.GIL, 'seller did not receive the sale proceeds')

        return proceeds
    end

    before_each(function()
        seller = xi.test.world:spawnPlayer({ zone = xi.zone.LOWER_JEUNO })
        buyer  = xi.test.world:spawnPlayer({ zone = xi.zone.LOWER_JEUNO })
        seller:addItem(xi.item.GIL, 1000)
        buyer:addItem(xi.item.GIL, stackPrice)
    end)

    it('records the stack size of a sold stack in the seller delivery box', function()
        local crystals = assert(seller:addItem({ id = xi.item.FIRE_CRYSTAL, quantity = 12 }))
        seller.actions:auctionSell(crystals:getSlotID(), stackPrice, true)
        seller.assert.no:hasItem(xi.item.FIRE_CRYSTAL)

        buyer.actions:auctionBuy(xi.item.FIRE_CRYSTAL, stackPrice, true)
        buyer.assert:hasItem(xi.item.FIRE_CRYSTAL)

        local proceeds = receiveProceeds(0)
        assert(proceeds.quantity == stackPrice, string.format('proceeds are %d gil', proceeds.quantity))
        assert(proceeds.soldItemId == xi.item.FIRE_CRYSTAL, string.format('proceeds are for item %d', proceeds.soldItemId))
        assert(proceeds.soldQuantity == 12, string.format('proceeds record %d sold, expected the stack of 12', proceeds.soldQuantity))
    end)

    it('records one item for a single sale after a stack sale', function()
        local crystals = assert(seller:addItem({ id = xi.item.FIRE_CRYSTAL, quantity = 12 }))
        seller.actions:auctionSell(crystals:getSlotID(), stackPrice, true)
        buyer.actions:auctionBuy(xi.item.FIRE_CRYSTAL, stackPrice, true)
        assert(receiveProceeds(0).soldQuantity == 12, 'stack sale did not record 12')

        local crystal = assert(seller:addItem({ id = xi.item.ICE_CRYSTAL, quantity = 1 }))
        seller.actions:auctionSell(crystal:getSlotID(), 100, false)
        buyer:addItem(xi.item.GIL, 100)
        buyer.actions:auctionBuy(xi.item.ICE_CRYSTAL, 100, false)
        buyer.assert:hasItem(xi.item.ICE_CRYSTAL)

        local proceeds = receiveProceeds(1)
        assert(proceeds.soldItemId == xi.item.ICE_CRYSTAL, string.format('proceeds are for item %d', proceeds.soldItemId))
        assert(proceeds.soldQuantity == 1, string.format('proceeds record %d sold, expected 1', proceeds.soldQuantity))
    end)
end)
