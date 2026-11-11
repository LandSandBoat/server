-----------------------------------
-- Conflict (Ballista): the !ballista GM command.
-----------------------------------

describe('Conflict (Ballista) GM command', function()
    local command = require('scripts.commands.ballista')

    it('starts an ad-hoc match, but never over the scheduled one', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        local zone   = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1       = xi.allegiance.SAN_DORIA,
            team2       = xi.allegiance.BASTOK,
            isScheduled = true,
            startTime   = xi.conflict.currentVanaTimestamp() + 3 * xi.conflict.vanaTime.MINUTES_PER_DAY,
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
end)
