describe('Einherjar Glowing Lamp', function()
    ---@type CClientEntityPair
    local player

    local function enterChamber(chamberId)
        local chamberData = xi.einherjar.createNewChamber(chamberId, player)
        assert(chamberData, 'chamber should be created')

        xi.einherjar.makeLamp(player, chamberData.id, chamberData.startTime, chamberData.endTime)
        xi.einherjar.onChamberEnter(chamberData, player)

        return chamberData
    end

    local function dropLamp()
        local lamp = player:findItem(xi.item.GLOWING_LAMP, xi.inv.INVENTORY)
        assert(lamp, 'player should hold a lamp in inventory')

        player.actions:dropItem(xi.inv.INVENTORY, lamp:getSlotID(), 1)
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.HAZHALM_TESTING_GROUNDS, level = 75 })
    end)

    it('dropping the only lamp into the recycle bin ejects the player', function()
        local chamberData = enterChamber(xi.einherjar.chamber.ROSSWEISSE)

        dropLamp()

        assert(player:findItem(xi.item.GLOWING_LAMP, xi.inv.RECYCLE_BIN), 'lamp should be in the recycle bin')
        assert(chamberData.players[player:getID()] == nil, 'player should have left the chamber')
        assert(player:getCharVar('[ein]chamber') == 0, 'chamber char var should be cleared')
    end)

    it('dropping the only lamp with the recycle bin disabled ejects the player', function()
        xi.test.world:setSetting('map.ENABLE_ITEM_RECYCLE_BIN', false)
        local chamberData = enterChamber(xi.einherjar.chamber.GRIMGERDE)

        dropLamp()

        assert(player:findItem(xi.item.GLOWING_LAMP) == nil, 'lamp should be gone')
        assert(chamberData.players[player:getID()] == nil, 'player should have left the chamber')
        assert(player:getCharVar('[ein]chamber') == 0, 'chamber char var should be cleared')
    end)

    it('dropping one of two lamps keeps the player in the chamber', function()
        local chamberData = enterChamber(xi.einherjar.chamber.SIEGRUNE)
        xi.einherjar.makeLamp(player, chamberData.id, chamberData.startTime, chamberData.endTime)

        dropLamp()

        assert(chamberData.players[player:getID()] ~= nil, 'player should still be in the chamber')

        -- The first lamp is still in the bin, the second drop must not count it
        dropLamp()

        assert(chamberData.players[player:getID()] == nil, 'player should have left the chamber')
    end)

    it('using the only lamp duplicates it and keeps the player in the chamber', function()
        local chamberData = enterChamber(xi.einherjar.chamber.HELMWIGE)
        local lamp = player:findItem(xi.item.GLOWING_LAMP, xi.inv.INVENTORY)
        assert(lamp, 'player should hold a lamp in inventory')

        player.actions:useItem(player, lamp:getSlotID())
        xi.test.world:tickEntity(player)
        xi.test.world:skipTime(5)
        xi.test.world:tickEntity(player)

        assert(#player:findItems(xi.item.GLOWING_LAMP, xi.inv.INVENTORY) == 2, 'player should hold two lamps')
        assert(chamberData.players[player:getID()] ~= nil, 'player should still be in the chamber')
    end)
end)
