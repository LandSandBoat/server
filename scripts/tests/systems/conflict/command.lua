-----------------------------------
-- Conflict (Ballista): the !ballista GM command.
-----------------------------------

describe('Conflict (Ballista) GM command', function()
    local command = require('scripts.commands.ballista')

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('starts an ad-hoc match, but never over the scheduled one', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        local zone   = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1       = xi.allegiance.SAN_DORIA,
            team2       = xi.allegiance.BASTOK,
            isScheduled = true,
            startTime   = xi.conflict.currentVanaTimestamp() + 5 * xi.conflict.vanaTime.MINUTES_PER_DAY,
            length      = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        command.onTrigger(player, 'start')

        local current = zone:getConflict()
        assert(current and current:isScheduled(), 'the scheduled match was replaced')
        assert(not player:getConflictEntry(), 'the refused start should not seat the player')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        command.onTrigger(player, 'start')

        current = zone:getConflict()
        assert(current and not current:isScheduled(), 'an ad-hoc match should give way')
        assert(player:getConflictEntry(), 'the new match should seat the player')
    end)

    it('refuses to end the scheduled match', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        local zone   = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1       = xi.allegiance.SAN_DORIA,
            team2       = xi.allegiance.BASTOK,
            isScheduled = true,
            startTime   = xi.conflict.currentVanaTimestamp() + 7 * xi.conflict.vanaTime.MINUTES_PER_DAY,
            length      = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the scheduled match was not created')
        conflict:setState(xi.conflictState.ACTIVE)

        local rookVisibility = spy('xi.conflict.setRookVisibility')

        command.onTrigger(player, 'end')

        rookVisibility:called(0)
        assert(conflict:getState() == xi.conflictState.ACTIVE, 'the command ended the scheduled match')
    end)

    it('refuses to end a match that is already over', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })

        command.onTrigger(player, 'start')
        command.onTrigger(player, 'end')

        local conflict = player:getZone():getConflict()
        assert(conflict and conflict:getState() == xi.conflictState.POST_GAME, 'setup: the match should have ended')

        local rookVisibility = spy('xi.conflict.setRookVisibility')

        command.onTrigger(player, 'end')

        rookVisibility:called(0)
    end)

    it('pays no Ballista points for a match it started', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })

        command.onTrigger(player, 'start')

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the command should have seated the player')
        entry:addPetras(3)
        entry:scorePetras()

        command.onTrigger(player, 'end')

        local conflict = player:getZone():getConflict()
        assert(conflict and conflict:getState() == xi.conflictState.POST_GAME, 'setup: the match should have ended')
        assert(player:getCurrency('ballista_point') == 0, 'a GM test match paid Ballista points')
    end)
end)
