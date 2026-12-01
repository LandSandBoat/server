-----------------------------------
-- Conflict (Ballista): Garrison stands down in a zone while a match is underway.
-----------------------------------

describe('Conflict (Ballista) and Garrison', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
    end)

    -- The client holds the Garrison cutscene open as long as it likes, so a match can begin first.
    it('refuses to start Garrison when the cutscene ends during a match', function()
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        local start = stub('xi.garrison.start')
        player:setLocalVar('GARRISON_NPC', zones[xi.zone.JUGNER_FOREST].npc.OVERSEER_BASE)

        -- The Garrison confirmation cutscene for the player's nation starts Garrison before the match.
        local garrisonEvent = 32753 + player:getNation()
        xi.garrison.onEventFinish(player, garrisonEvent, 0)
        start:called(1)

        conflict:setState(xi.conflictState.ACTIVE)
        assert(xi.conflict.isMatchUnderway(zone), 'setup: the match should be underway')

        xi.garrison.onEventFinish(player, garrisonEvent, 0)
        start:called(1)
    end)
end)
