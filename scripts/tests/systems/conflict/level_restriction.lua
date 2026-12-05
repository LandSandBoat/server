-----------------------------------
-- Conflict (Ballista): the level cap a match puts on its entrants.
--
-- The cap lasts while the match is under way and the player is in it. Ending the match, a
-- discharge or leaving the zone all lift it.
-----------------------------------

describe('Conflict (Ballista) level restriction', function()
    ---@type CClientEntityPair
    local player

    local levelCap = 50

    local function startMatch()
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1    = xi.allegiance.SAN_DORIA,
            team2    = xi.allegiance.BASTOK,
            length   = xi.conflict.vanaTime.MINUTES_PER_DAY,
            levelCap = levelCap,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(player, 0)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)
        conflict:setLevelRestrictionEnabled(true)

        assert(player:hasStatusEffect(xi.effect.LEVEL_RESTRICTION), 'setup: the cap should be on')

        return conflict
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('brings the player down to the cap', function()
        startMatch()

        assert(player:getMainLvl() == levelCap, string.format('the capped player is level %d', player:getMainLvl()))
    end)

    it('lifts the cap when the match ends', function()
        local conflict = startMatch()

        conflict:setState(xi.conflictState.POST_GAME)

        assert(not player:hasStatusEffect(xi.effect.LEVEL_RESTRICTION), 'the cap outlived the match')
        assert(player:getMainLvl() == 75, string.format('the player is level %d after the match', player:getMainLvl()))
    end)

    it('lifts the cap on a discharge', function()
        startMatch()

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        assert(entry:leave(), 'setup: the discharge should go through')

        assert(not player:hasStatusEffect(xi.effect.LEVEL_RESTRICTION), 'the cap outlived the discharge')
        assert(player:getMainLvl() == 75, string.format('the player is level %d after the discharge', player:getMainLvl()))
    end)

    it('lifts the cap when the player leaves the zone', function()
        startMatch()

        player:gotoZone(xi.zone.BATALLIA_DOWNS)

        assert(not player:hasStatusEffect(xi.effect.LEVEL_RESTRICTION), 'the cap followed the player out of the zone')
        assert(player:getMainLvl() == 75, string.format('the player is level %d outside the zone', player:getMainLvl()))
    end)

    -- Joining a synced party strips effects that end on zoning, and the cap must not be one.
    it('keeps the cap when the player joins a level synced party', function()
        startMatch()

        local leader = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        local member = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 30 })

        leader.actions:inviteToParty(member)
        member.actions:acceptPartyInvite()
        leader.actions:setLevelSync(member)

        leader.actions:inviteToParty(player)
        player.actions:acceptPartyInvite()

        assert(#player:getParty() == 3, 'setup: the player should have joined the party')
        assert(player:hasStatusEffect(xi.effect.LEVEL_RESTRICTION), 'joining a synced party lifted the cap')
    end)
end)
