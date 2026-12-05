-----------------------------------
-- Conflict (Ballista): the field Pursuivant, who lends the Ballista Earring at a team's camp.
--
-- The client picks the option it sends back, so the gate is checked against an answer the menu
-- would not have offered.
-----------------------------------

describe('Conflict (Ballista) field Pursuivant', function()
    ---@type CClientEntityPair
    local player

    local pursuivantEvent = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).events.PURSUIVANT

    local option =
    {
        BORROW = 1,
        RETURN = 2,
    }

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })

        player:setNation(xi.nation.SANDORIA)
        player:setRank(3)
        player:addKeyItem(xi.keyItem.BALLISTA_LICENSE)

        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        -- A hidden NPC ignores a talk, and the match timeline only posts them at the start.
        local pursuivant = xi.conflict.getPursuivantEntity(zone, xi.nation.SANDORIA)
        assert(pursuivant, 'setup: Jugner Forest should spawn a San d\'Orian Pursuivant')
        pursuivant:setStatus(xi.status.NORMAL)
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('lends the Ballista Earring to a match entrant and takes it back', function()
        local conflict = player:getZone():getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(player, 0)
        conflict:setState(xi.conflictState.ACTIVE)

        player.entities:gotoAndTrigger('San_dOrian_Pursuivant', { eventId = pursuivantEvent, finishOption = option.BORROW })
        player.assert:hasKI(xi.keyItem.BALLISTA_EARRING)

        player.entities:gotoAndTrigger('San_dOrian_Pursuivant', { eventId = pursuivantEvent, finishOption = option.RETURN })
        player.assert.no:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)

    it('lends nothing to a player outside the match', function()
        player.entities:gotoAndTrigger('San_dOrian_Pursuivant', { eventId = pursuivantEvent, finishOption = option.BORROW })

        player.assert.no:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)

    it('lends nothing to an entrant without a licence', function()
        player:delKeyItem(xi.keyItem.BALLISTA_LICENSE)

        local conflict = player:getZone():getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(player, 0)
        conflict:setState(xi.conflictState.ACTIVE)

        player.entities:gotoAndTrigger('San_dOrian_Pursuivant', { eventId = pursuivantEvent, finishOption = option.BORROW })

        player.assert.no:hasKI(xi.keyItem.BALLISTA_EARRING)
    end)
end)
