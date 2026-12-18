local ffi = require('ffi')

describe('Starlight Celebration: Mog House gifts', function()
    ---@type CClientEntityPair
    local player

    -- Every random roll returns this value, or its minimum while this is nil.
    -- A second stub on the same function is not restored cleanly, so tests set the value instead.
    local roll

    local function installFurniture(itemId, container, x, floor)
        player:addItem(itemId)
        local item = player:findItem(itemId, xi.inv.INVENTORY)
        assert(item)
        player.actions:moveItem(xi.inv.INVENTORY, item:getSlotID(), container, 1)
        item = player:findItem(itemId, container)
        assert(item)

        -- The harness only places furniture on the first floor.
        if floor == 2 then
            -- Packet 0x0FA holds the item at 0x04, the slot at 0x06, the container at 0x07, the floor at 0x08 and x at 0x09.
            local packet = ffi.new('uint8_t[16]')
            packet[4]    = itemId % 256
            packet[5]    = math.floor(itemId / 256)
            packet[6]    = item:getSlotID()
            packet[7]    = container
            packet[8]    = 1
            packet[9]    = x
            player.packets:send(0x0FA, packet, assert(ffi.sizeof(packet)))
        else
            player.actions:placeFurniture(container, item:getSlotID(), x, 0)
        end

        player.actions:finishFurnishing()
        assert(item:isInstalled(), 'furniture was not installed')
        assert(item:getExData().on2ndFloor == (floor == 2), 'furniture was placed on the wrong floor')

        return item
    end

    before_each(function()
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        player = xi.test.world:spawnPlayer({ zone = xi.zone.BASTOK_MINES })
        player:setNation(xi.nation.BASTOK)
        player:gotoMogHouse(xi.zone.BASTOK_MINES)
        assert(player:inMogHouse(xi.mogHouse.OWN))
        roll = nil
        stub('math.randomInt', function(minimum, maximum)
            return math.min(roll or minimum, maximum)
        end)
    end)

    -- skipVanaDays(25) moves the clock one Earth day, past a JST midnight.
    it('gives one food gift a day after a midnight has passed', function()
        installFurniture(xi.item.DREAM_PLATTER, xi.inv.MOG_SAFE, 0)
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 3)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a gift was offered before midnight')
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30018 })
        player.assert:hasItem(xi.item.ROAST_TURKEY)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a second food gift was offered the same day')
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30018 })
        assert(player:getItemCount(xi.item.ROAST_TURKEY) == 2)
    end)

    it('gives the second food of the Dream Coffer', function()
        -- The highest roll that still gives a gift.
        roll = 95
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30019 })
        player.assert:hasItem(xi.item.GATEAU_AUX_FRAISES)
    end)

    it('gives the second food of the Dream Stocking', function()
        roll = 2
        installFurniture(xi.item.DREAM_STOCKING, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30020 })
        player.assert:hasItem(xi.item.SERVING_OF_BLACK_PUDDING)
    end)

    it('draws the food furnishing at random among those installed', function()
        roll = 3
        installFurniture(xi.item.DREAM_PLATTER, xi.inv.MOG_SAFE, 0)
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 3)
        installFurniture(xi.item.DREAM_STOCKING, xi.inv.MOG_SAFE, 5)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30020 })
    end)

    it('waits for the next midnight after a missed food roll', function()
        -- The lowest roll that misses.
        roll = 96
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a missed roll gave a gift')
        roll = nil
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a second roll was allowed the same day')
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30019 })
    end)

    it('counts only first-floor furniture in Mog Safe 1', function()
        player:setMoghouseFlag(0x20)
        player:changeContainerSize(xi.inv.MOG_SAFE_2, 10)
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 0, 2)
        installFurniture(xi.item.DREAM_PLATTER, xi.inv.MOG_SAFE_2, 0)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'second-floor or Mog Safe 2 furniture qualified')
        installFurniture(xi.item.DREAM_STOCKING, xi.inv.MOG_SAFE, 3)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30020 })
    end)

    it('offers no gift in a Mog House outside the home nation', function()
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        player:setNation(xi.nation.SANDORIA)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a Mog House outside the home nation offered a gift')
        player:setNation(xi.nation.BASTOK)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30019 })
    end)

    it('offers no gift outside the 2007 event', function()
        local month = 2
        stub('JstMonth', function()
            return month
        end)

        -- The 2007 event outside its dates, then the default mode in December.
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 0)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a gift was offered outside the event dates')
        month = 12
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 0)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a gift was offered in the default December mode')
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30019 })
    end)

    it('starts the wait at the first Moogle visit for furniture placed outside the event', function()
        local month = 12
        stub('JstMonth', function()
            return month
        end)

        -- The default mode in December, then the 2007 event outside its dates.
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 0)
        installFurniture(xi.item.DREAM_PLATTER, xi.inv.MOG_SAFE, 0)
        month = 2
        xi.test.world:setSetting('main.STARLIGHT_YEAR', 2007)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 0)
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 3)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'furniture placed outside the event gave a gift at once')
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30018 })
    end)

    it('requires a new midnight after a furnishing is put away and placed again outside the event dates', function()
        local item = installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        stub('JstMonth', 2)
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 0)

        -- Packet 0x0FB holds the item at 0x04, the slot at 0x06 and the container at 0x07.
        local packet = ffi.new('uint8_t[8]')
        packet[4]    = xi.item.DREAM_COFFER % 256
        packet[5]    = math.floor(xi.item.DREAM_COFFER / 256)
        packet[6]    = item:getSlotID()
        packet[7]    = xi.inv.MOG_SAFE
        player.packets:send(0x0FB, packet, assert(ffi.sizeof(packet)))
        player.actions:finishFurnishing()
        assert(not item:isInstalled(), 'furniture was not removed')
        player.actions:placeFurniture(xi.inv.MOG_SAFE, item:getSlotID(), 0, 0)
        player.actions:finishFurnishing()
        assert(item:isInstalled())
        xi.test.world:setSetting('main.STARLIGHT_YEAR_ROUND', 1)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a furnishing placed again outside the event dates gave a gift at once')
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30019 })
    end)

    it('starts the wait when a furnishing is placed in a Mog House outside the home nation', function()
        player:setNation(xi.nation.SANDORIA)
        installFurniture(xi.item.DREAM_PLATTER, xi.inv.MOG_SAFE, 0)
        player:setNation(xi.nation.BASTOK)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30018 })
    end)

    it('rolls for no gift without a free slot', function()
        installFurniture(xi.item.DREAM_PLATTER, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        while player:getFreeSlotsCount() > 0 do
            assert(player:addItem(xi.item.BRONZE_SWORD))
        end

        -- A roll here would miss and spend the day.
        roll = 100
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'a gift was offered with a full bag')
        roll = nil
        player:delItem(xi.item.BRONZE_SWORD, 1)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30018 })
        player.assert:hasItem(xi.item.ROAST_TURKEY)
    end)

    it('does not spend the daily food gift when the bag fills during the event', function()
        installFurniture(xi.item.DREAM_PLATTER, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle')
        assert(player:isInEvent(), 'the food gift was not offered')
        while player:getFreeSlotsCount() > 0 do
            assert(player:addItem(xi.item.BRONZE_SWORD))
        end

        player.events:finish()
        player.assert.no:hasItem(xi.item.ROAST_TURKEY)
        player:delItem(xi.item.BRONZE_SWORD, 1)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30018 })
        assert(player:getItemCount(xi.item.ROAST_TURKEY) == 1)
    end)

    it('does not spend the daily food gift when the event is cancelled', function()
        installFurniture(xi.item.DREAM_COFFER, xi.inv.MOG_SAFE, 0)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30019, finishOption = utils.EVENT_CANCELLED_OPTION })
        player.assert.no:hasItem(xi.item.CANDY_RING)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30019 })
        player.assert:hasItem(xi.item.CANDY_RING)
    end)

    it('gives the Special Present for ten Dream Power once a tree is ready and a Dream Hat is on', function()
        -- The tree gift has no roll to miss.
        roll = 100
        installFurniture(xi.item.BASTOKAN_HOLIDAY_TREE, xi.inv.MOG_SAFE, 0)
        player:addItem(xi.item.DREAM_HAT)
        player:setCharVar('[Starlight2007]DreamPower', 9)
        xi.test.world:skipVanaDays(25)

        -- Without the hat a talk gives no gift and leaves the wait as it is, even below ten Dream Power.
        player.entities:gotoAndTrigger('Moogle')
        player:setCharVar('[Starlight2007]DreamPower', 12)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'the tree gift was offered without a Dream Hat on')
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30017, finishOption = utils.EVENT_CANCELLED_OPTION })
        player.assert.no:hasItem(xi.item.SPECIAL_PRESENT)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 12)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30017 })
        player.assert:hasItem(xi.item.SPECIAL_PRESENT)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 2)

        -- The tree waits for another midnight after its gift.
        player:delItem(xi.item.SPECIAL_PRESENT, 1)
        player:setCharVar('[Starlight2007]DreamPower', 10)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'the tree gave a second present the same day')
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30017 })
    end)

    it('spends ten Dream Power only when the Special Present fits', function()
        installFurniture(xi.item.BASTOKAN_HOLIDAY_TREE, xi.inv.MOG_SAFE, 0)
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player:setCharVar('[Starlight2007]DreamPower', 12)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle')
        assert(player:isInEvent(), 'the tree gift was not offered')
        while player:getFreeSlotsCount() > 0 do
            assert(player:addItem(xi.item.BRONZE_SWORD))
        end

        player.events:finish()
        player.assert.no:hasItem(xi.item.SPECIAL_PRESENT)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 12)
        player:delItem(xi.item.BRONZE_SWORD, 1)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30017 })
        player.assert:hasItem(xi.item.SPECIAL_PRESENT)
        assert(player:getCharVar('[Starlight2007]DreamPower') == 2)
    end)

    it('withholds the tree present while a Dream Hat +1 or a Special Present is held', function()
        installFurniture(xi.item.WINDURSTIAN_HOLIDAY_TREE, xi.inv.MOG_SAFE, 0)
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player:setCharVar('[Starlight2007]DreamPower', 10)
        xi.test.world:skipVanaDays(25)
        for _, itemId in ipairs({ xi.item.DREAM_HAT_P1, xi.item.SPECIAL_PRESENT }) do
            player:addItem(itemId)
            player.entities:gotoAndTrigger('Moogle')
            assert(not player:isInEvent(), string.format('the tree gift was offered while item %d was held', itemId))
            player:delItem(itemId, 1)
        end

        player.entities:gotoAndTrigger('Moogle', { eventId = 30017 })
    end)

    it('requires another midnight after talking with a Dream Hat on and too little Dream Power', function()
        installFurniture(xi.item.SAN_DORIAN_HOLIDAY_TREE, xi.inv.MOG_SAFE, 0)
        player:addItem(xi.item.DREAM_HAT)
        player:equipItem(xi.item.DREAM_HAT, nil, xi.slot.HEAD)
        player:setCharVar('[Starlight2007]DreamPower', 9)
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'the tree gift was offered below ten Dream Power')
        player:setCharVar('[Starlight2007]DreamPower', 10)
        player.entities:gotoAndTrigger('Moogle')
        assert(not player:isInEvent(), 'the talk below ten Dream Power did not restart the wait')
        xi.test.world:skipVanaDays(25)
        player.entities:gotoAndTrigger('Moogle', { eventId = 30017 })
    end)
end)
