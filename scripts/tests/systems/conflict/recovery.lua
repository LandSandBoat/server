-----------------------------------
-- Conflict (Ballista): picking a match back up after a restart.
--
-- A scheduled match is kept in the database, and creating it again with the same start time
-- recovers it, which is what a map server restart does. The harness can't drop a match without
-- running its destructor, which saves combat as off, so these lean on the replay to turn it back on.
-----------------------------------

describe('Conflict (Ballista) restart recovery', function()
    ---@type CClientEntityPair
    local p1

    local entryFee = 2000
    local startGil = 10000

    local function spawnEntrant()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        player:addGil(startGil)

        return player
    end

    before_each(function()
        p1 = spawnEntrant()
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('recovers the pot, scores, entries and rounds of a scheduled match', function()
        local p2   = spawnEntrant()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        -- Far enough out that the sign-up timeline schedules nothing in this case, and clear of the
        -- start times the timeline cases use.
        local settings =
        {
            team1       = xi.allegiance.SAN_DORIA,
            team2       = xi.allegiance.BASTOK,
            signupFee   = entryFee,
            isScheduled = true,
            startTime   = xi.conflict.currentVanaTimestamp() + 3 * xi.conflict.vanaTime.MINUTES_PER_DAY,
            length      = xi.conflict.vanaTime.MINUTES_PER_DAY,
        }

        zone:initializeConflict(settings)

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the scheduled match was not created')

        conflict:setState(xi.conflictState.SIGN_UP)
        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)

        local entry1 = p1:getConflictEntry()
        assert(entry1, 'setup: the player should hold an entry')
        entry1:addPetras(3)
        entry1:scorePetras()

        conflict:addTeamRoundWon(0)

        assert(zone:initializeConflict(settings), 'the match could not be created again')

        local recovered = zone:getConflict()
        assert(recovered, 'the recovered match is missing')

        local score1, score2   = recovered:getTeamScores()
        local rounds1, rounds2 = recovered:getTeamRounds()

        assert(recovered:getState() == xi.conflictState.ACTIVE, 'the state should survive the restart')
        assert(recovered:getGilOnHerald() == entryFee * 2, string.format('both fees should still be on the Herald, got %d', recovered:getGilOnHerald()))
        assert(score1 == 3 and score2 == 0, string.format('the scores should survive the restart, got %d to %d', score1, score2))
        assert(rounds1 == 1 and rounds2 == 0, string.format('the rounds should survive the restart, got %d to %d', rounds1, rounds2))
        assert(#recovered:getEntries() == 2, string.format('both entries should survive the restart, got %d', #recovered:getEntries()))

        local highScorer = recovered:getHighScorer()
        assert(highScorer, 'the high scorer should survive the restart')
        assert(highScorer:getTeamIndex() == 0, 'the high scorer should still be on team 0')
        assert(highScorer:getTotalScoredPetras() == 3, 'the high scorer should keep their petras')

        -- Seating the player again finds the recovered entry, so no second fee is taken.
        recovered:addPlayer(p1, 0)

        local rejoined = p1:getConflictEntry()
        assert(rejoined, 'the player should find their recovered entry')
        assert(rejoined:getTotalScoredPetras() == 3, 'the rejoined entry should keep its petras')
        assert(p1:getGil() == startGil - entryFee, 'rejoining should not charge the fee again')
    end)

    -- Nobody is connected when a restart replays an end that passed while the server was down, so
    -- an absent entrant there has not walked out.
    it('keeps the pot and points for an entrant who reconnects after a restart spanning the end', function()
        local p2   = spawnEntrant()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        -- The end is already behind the wall clock, so the replay reaches it on the first ticks.
        local length   = 60
        local settings =
        {
            team1       = xi.allegiance.SAN_DORIA,
            team2       = xi.allegiance.BASTOK,
            signupFee   = entryFee,
            isScheduled = true,
            startTime   = xi.conflict.currentVanaTimestamp() - length - 5,
            length      = length,
        }

        zone:initializeConflict(settings)

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the scheduled match was not created')

        conflict:setState(xi.conflictState.SIGN_UP)
        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:configureGameSetup(1, 1)
        conflict:setState(xi.conflictState.ACTIVE)

        local entry1 = p1:getConflictEntry()
        assert(entry1, 'setup: the player should hold an entry')
        entry1:addPetras(3)
        entry1:scorePetras()

        assert(zone:initializeConflict(settings), 'the match could not be created again')

        local recovered = zone:getConflict()
        assert(recovered, 'the recovered match is missing')

        for _ = 1, 3 do
            xi.test.world:skipTime(1)
            xi.test.world:tick(xi.tick.ZONE)
        end

        assert(recovered:getState() == xi.conflictState.POST_GAME, 'the replayed end should have closed the match')
        assert(not recovered:hasPlayerLeft(p1), 'the winner forfeited while the server was coming back up')
        assert(not recovered:hasPlayerLeft(p2), 'the loser forfeited while the server was coming back up')

        -- Reconnecting.
        p1:gotoZone(xi.zone.BATALLIA_DOWNS)
        p1:gotoZone(xi.zone.JUGNER_FOREST)

        local rejoined = p1:getConflictEntry()
        assert(rejoined, 'the reconnected winner should find their entry')
        assert(rejoined:leave() == entryFee * 2, 'the reconnected winner should take the whole pot')
        assert(p1:getCurrency('ballista_point') > 0, 'the winner was paid no Ballista points')
        assert(p2:getCurrency('ballista_point') > 0, 'the loser was paid no Ballista points')
    end)

    -- A recovered match replays its past-due events, and a round already awarded must not pay twice.
    it('does not award a replayed round end a second time', function()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        -- A best of three of a day runs rounds of 453 minutes with 40 between them, so starting
        -- 460 minutes ago puts the first round end just behind and the second round start ahead.
        zone:initializeConflict({
            team1     = xi.allegiance.SAN_DORIA,
            team2     = xi.allegiance.BASTOK,
            type      = xi.conflictType.BEST_OF_THREE,
            startTime = xi.conflict.currentVanaTimestamp() - 460,
            length    = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.ACTIVE)

        -- Round one is already awarded, and round two has a leader.
        conflict:addTeamRoundWon(0)
        conflict:setPhase(2)

        local entry = p1:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        entry:addPetras(3)
        entry:scorePetras()

        xi.conflict.setupBestOfThreeTimeline(conflict)

        xi.test.world:skipTime(1)
        xi.test.world:tick(xi.tick.ZONE)

        local rounds1, rounds2 = conflict:getTeamRounds()
        assert(rounds1 == 1 and rounds2 == 0, string.format('the replayed round end paid again: %d to %d', rounds1, rounds2))
    end)

    it('brings back combat and the level cap of a running match', function()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        local settings =
        {
            team1       = xi.allegiance.SAN_DORIA,
            team2       = xi.allegiance.BASTOK,
            isScheduled = true,
            startTime   = xi.conflict.currentVanaTimestamp() - 30,
            length      = xi.conflict.vanaTime.MINUTES_PER_DAY,
            levelCap    = 50,
        }

        zone:initializeConflict(settings)

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the scheduled match was not created')

        conflict:setState(xi.conflictState.SIGN_UP)
        conflict:addPlayer(p1, 0)
        conflict:configureGameSetup(1, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)
        conflict:setLevelRestrictionEnabled(true)

        assert(zone:initializeConflict(settings), 'the match could not be created again')

        local recovered = zone:getConflict()
        assert(recovered, 'the recovered match is missing')

        -- The replay rebuilds the timeline first, then runs the past-due start.
        for _ = 1, 3 do
            xi.test.world:skipTime(1)
            xi.test.world:tick(xi.tick.ZONE)
        end

        assert(recovered:isCombatEnabled(), 'combat stayed off after the restart')

        -- Seated directly: the replayed line-up leaves the Herald mid-speech, which would line up a player zoning in.
        recovered:addPlayer(p1, 0)

        assert(p1:hasStatusEffect(xi.effect.LEVEL_RESTRICTION), 'the level cap was not put back')
        assert(p1:getMainLvl() == 50, string.format('the rejoined player is level %d, expected 50', p1:getMainLvl()))
    end)

    it('pays Ballista points to an entrant who stays offline through a restart spanning the end', function()
        local p2   = spawnEntrant()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        local length   = 60
        local settings =
        {
            team1       = xi.allegiance.SAN_DORIA,
            team2       = xi.allegiance.BASTOK,
            signupFee   = entryFee,
            isScheduled = true,
            startTime   = xi.conflict.currentVanaTimestamp() - length - 10,
            length      = length,
        }

        zone:initializeConflict(settings)

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the scheduled match was not created')

        conflict:setState(xi.conflictState.SIGN_UP)
        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:configureGameSetup(1, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)

        -- Gone before the restart and never back.
        p2:gotoZone(xi.zone.BATALLIA_DOWNS)
        local pointsBefore = p2:getCurrency('ballista_point')

        assert(zone:initializeConflict(settings), 'the match could not be created again')

        local recovered = zone:getConflict()
        assert(recovered, 'the recovered match is missing')

        for _ = 1, 3 do
            xi.test.world:skipTime(1)
            xi.test.world:tick(xi.tick.ZONE)
        end

        assert(recovered:getState() == xi.conflictState.POST_GAME, 'setup: the replayed end should have closed the match')
        assert(p2:getCurrency('ballista_point') > pointsBefore, 'the offline entrant was paid no Ballista points')
    end)
end)
