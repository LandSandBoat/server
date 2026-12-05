-----------------------------------
-- Conflict (Ballista): moving entries between sides.
--
-- The job and side-size balancers themselves are covered with sign-up, and the rook gates with
-- the rooks.
-----------------------------------

describe('Conflict (Ballista) balancing', function()
    ---@type CClientEntityPair
    local p1

    local playerConfig =
    {
        zone  = xi.zone.JUGNER_FOREST,
        job   = xi.job.WAR,
        level = 75,
    }

    local function startMatch()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        return zone:getConflict()
    end

    before_each(function()
        p1 = xi.test.world:spawnPlayer(playerConfig)
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('moves a player between teams on request', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)

        local entry = p1:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        assert(entry:getTeamIndex() == 0, 'setup: player should start on team 0')

        entry:changeTeam()
        assert(entry:getTeamIndex() == 1, 'changeTeam with no argument should swap sides')

        entry:changeTeam(0)
        assert(entry:getTeamIndex() == 0, 'changeTeam should honour an explicit team index')

        local count1, count2 = conflict:getTeamCounts()
        assert(count1 == 1, 'team 0 should hold the player after the swaps')
        assert(count2 == 0, 'team 1 should be empty after the swaps')
    end)
end)
