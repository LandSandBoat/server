local packetReader = require('scripts.tests.helpers.packet_reader')

describe('Leaving a bazaar', function()
    ---@type CClientEntityPair
    local seller
    ---@type CClientEntityPair
    local otherSeller
    ---@type CClientEntityPair
    local buyer

    local goods = xi.item.WIND_CRYSTAL
    local price = 100

    -- Puts one crystal on display and returns its slot.
    local function stockBazaar(player)
        player:addItem(goods)

        local item = player:findItem(goods, xi.inv.INVENTORY)
        assert(item, 'The goods never reached the seller')

        local slot = item:getSlotID()
        player.actions:bazaarPrice(slot, price)

        return slot
    end

    -- True when the server answers the buyer with the goods on display (0x105).
    local function canOpen(player)
        buyer.packets:clear()
        buyer.actions:bazaarOpen(player)

        for _, packet in ipairs(buyer.packets:getIncoming()) do
            if packet.type == 0x105 then
                return true
            end
        end

        return false
    end

    before_each(function()
        seller      = xi.test.world:spawnPlayer({ zone = xi.zone.GM_HOME })
        otherSeller = xi.test.world:spawnPlayer({ zone = xi.zone.GM_HOME })
        buyer       = xi.test.world:spawnPlayer({ zone = xi.zone.GM_HOME })

        stockBazaar(seller)
    end)

    it('is needed before another bazaar opens', function()
        stockBazaar(otherSeller)

        assert(canOpen(seller), 'The first bazaar did not open')
        assert(not canOpen(otherSeller), 'A second bazaar opened while the buyer was still at the first')

        buyer.actions:bazaarExit()

        assert(canOpen(otherSeller), 'The second bazaar did not open after leaving the first')
    end)

    it('tells the seller and takes the buyer off their list of customers', function()
        assert(canOpen(seller), 'The bazaar did not open')
        seller.packets:clear()
        buyer.packets:clear()

        buyer.actions:bazaarExit()

        local exits = 0
        for _, packet in ipairs(seller.packets:getIncoming()) do
            if
                packet.type == 0x108 and
                packetReader.readU32(packet.data, 0x04) == buyer:getID() and
                packetReader.readU32(packet.data, 0x08) == 1 -- State: Exit
            then
                exits = exits + 1
            end
        end

        assert(exits == 1, string.format('The seller was told %d times that the buyer left', exits))

        -- Changing prices closes the bazaar for everyone still at it (0x107).
        stockBazaar(seller)

        for _, packet in ipairs(buyer.packets:getIncoming()) do
            assert(packet.type ~= 0x107, 'The bazaar closed on a buyer who had already left')
        end
    end)

    it('lets the buyer shop elsewhere after the seller has left the zone', function()
        local slot = stockBazaar(otherSeller)
        buyer:addGil(price * 2)

        assert(canOpen(seller), 'The first bazaar did not open')
        seller:gotoZone(xi.zone.LA_THEINE_PLATEAU)

        buyer.actions:bazaarExit()

        assert(canOpen(otherSeller), 'The second bazaar did not open')
        buyer.actions:bazaarBuy(slot, 1)

        buyer.assert:hasItem(goods)
        assert(not otherSeller:hasItem(goods), 'The second seller kept the goods')
    end)

    it('lets the buyer visit the same seller again when they come back', function()
        assert(canOpen(seller), 'The bazaar did not open')
        seller:gotoZone(xi.zone.LA_THEINE_PLATEAU)

        buyer.actions:bazaarExit()

        seller:gotoZone(xi.zone.GM_HOME)

        assert(canOpen(seller), 'The bazaar did not open again')
    end)

    it('does nothing for a player who is not at a bazaar', function()
        seller.packets:clear()

        buyer.actions:bazaarExit()

        for _, packet in ipairs(seller.packets:getIncoming()) do
            assert(packet.type ~= 0x108, 'The seller was told about a buyer who never came')
        end

        assert(canOpen(seller), 'The bazaar did not open')
    end)
end)
