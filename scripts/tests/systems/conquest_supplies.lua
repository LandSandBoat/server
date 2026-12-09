describe('Conquest supplies', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        xi.test.world:setRegionOwner(xi.region.RONFAURE, xi.nation.SANDORIA)
        player = xi.test.world:spawnPlayer({ zone = xi.zone.SOUTHERN_SAN_DORIA })
    end)

    it('takes back Ronfaure Supplies at a city guard after the conquest tally', function()
        player.entities:gotoAndTrigger('Aravoge_TK', { eventId = 32762, finishOption = 65541 })
        player.assert:hasKI(xi.keyItem.RONFAURE_SUPPLIES)

        -- One Earth week, so the next conquest tally has passed.
        xi.test.world:skipVanaDays(25 * 7)
        player.entities:gotoAndTrigger('Aravoge_TK')

        player.assert.no:hasKI(xi.keyItem.RONFAURE_SUPPLIES)
    end)

    it('takes back supplies for other regions after the conquest tally', function()
        xi.test.world:setRegionOwner(xi.region.ZULKHEIM, xi.nation.SANDORIA)
        player.entities:gotoAndTrigger('Aravoge_TK', { eventId = 32762, finishOption = 65542 })
        player.assert:hasKI(xi.keyItem.ZULKHEIM_SUPPLIES)

        xi.test.world:skipVanaDays(25 * 7)
        player.entities:gotoAndTrigger('Aravoge_TK')

        player.assert.no:hasKI(xi.keyItem.ZULKHEIM_SUPPLIES)
    end)

    it('lets Ronfaure Supplies be delivered before the conquest tally', function()
        player.entities:gotoAndTrigger('Aravoge_TK', { eventId = 32762, finishOption = 65541 })

        player:gotoZone(xi.zone.WEST_RONFAURE)
        player.entities:gotoAndTrigger('Doladepaiton_RK', { eventId = 32763, finishOption = 2 })

        player.assert.no:hasKI(xi.keyItem.RONFAURE_SUPPLIES)
    end)

    it('opens the menu after the tally when the supplies were removed by hand', function()
        player.entities:gotoAndTrigger('Aravoge_TK', { eventId = 32762, finishOption = 65541 })
        player:delKeyItem(xi.keyItem.RONFAURE_SUPPLIES)

        xi.test.world:skipVanaDays(25 * 7)

        player.entities:gotoAndTrigger('Aravoge_TK', { eventId = 32762 })
    end)
end)
