-----------------------------------
-- Conflict (Ballista): the city Pursuivant.
--
-- Stands in the four capitals and in Whitegate, lends out the three Ballista key items, and
-- teleports a ticket holder to the next match. Every line is offered only to a licensed
-- adventurer of rank 3, and the client picks which one it sends back, so each gate is checked
-- here against an answer the menu would never have offered.
-----------------------------------

describe('Conflict Pursuivant', function()
    ---@type CClientEntityPair
    local player

    local portBastokEvent = 304

    local borrow =
    {
        earring = 5,
        shovel  = 6,
        band    = 7,
    }

    before_each(function()
        player = xi.test.world:spawnPlayer()

        player:setNation(xi.nation.BASTOK)
        player:setRank(3)
        player:addKeyItem(xi.keyItem.BALLISTA_LICENSE)
        player:gotoZone(xi.zone.PORT_BASTOK)
    end)

    it('ignores the position a client sends back from the menu', function()
        player.entities:gotoAndTrigger('Pursuivant')

        local _, moved = player.events:updateWithPosition(portBastokEvent, 0, { x = player:getXPos() + 200, y = player:getYPos(), z = player:getZPos() })
        player.events:finish(portBastokEvent, 0)

        assert(not moved, 'the Pursuivant menu let the client move itself')
    end)

    it('lends a key item and takes it back on the next visit', function()
        player.entities:gotoAndTrigger('Pursuivant', { eventId = portBastokEvent, finishOption = borrow.earring })
        player.assert:hasKI(xi.keyItem.BALLISTA_EARRING)

        player.entities:gotoAndTrigger('Pursuivant', { eventId = portBastokEvent, finishOption = borrow.earring })
        player.assert.no:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)

    it('lends the shovel and the band from their own menu lines', function()
        player.entities:gotoAndTrigger('Pursuivant', { eventId = portBastokEvent, finishOption = borrow.shovel })
        player.entities:gotoAndTrigger('Pursuivant', { eventId = portBastokEvent, finishOption = borrow.band })

        player.assert:hasKI(xi.keyItem.PETRA_SHOVEL)
        player.assert:hasKI(xi.keyItem.BALLISTA_BAND)
        player.assert.no:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)

    it('lends nothing below rank 3', function()
        player:setRank(2)

        player.entities:gotoAndTrigger('Pursuivant', { eventId = portBastokEvent, finishOption = borrow.shovel })

        player.assert.no:hasKI(xi.keyItem.PETRA_SHOVEL)
    end)

    it('lends nothing without a license', function()
        player:delKeyItem(xi.keyItem.BALLISTA_LICENSE)

        player.entities:gotoAndTrigger('Pursuivant', { eventId = portBastokEvent, finishOption = borrow.band })

        player.assert.no:hasKI(xi.keyItem.BALLISTA_BAND)
    end)

    it('spends an Instaport on the teleport', function()
        player:addKeyItem(xi.keyItem.BALLISTA_INSTAPORT)

        -- Pinned to a zone the suite already holds, so the trip loads nothing other files expect unloaded.
        stub('xi.conflict.getNextBallistaInfo', { zoneId = xi.zone.JUGNER_FOREST })

        player.entities:gotoAndTrigger('Pursuivant', { eventId = portBastokEvent, updates = { 3 } })

        -- The trip waits on two timers in a row, so the clock steps through each.
        for _ = 1, 5 do
            xi.test.world:skipTime(1)
        end

        player.assert.no:hasKI(xi.keyItem.BALLISTA_INSTAPORT)

        assert(player:getZoneID() == xi.zone.JUGNER_FOREST, string.format('the player is in zone %d, not Jugner Forest', player:getZoneID()))
    end)

    it('holds on to the fare when the teleport is refused', function()
        player:delKeyItem(xi.keyItem.BALLISTA_LICENSE)
        player:addKeyItem(xi.keyItem.BALLISTA_INSTAPORT)

        player.entities:gotoAndTrigger('Pursuivant', { eventId = portBastokEvent, updates = { 3 } })

        xi.test.world:skipTime(5)
        xi.test.world:tick(xi.tick.ZONE)

        player.assert:hasKI(xi.keyItem.BALLISTA_INSTAPORT)
    end)
end)
