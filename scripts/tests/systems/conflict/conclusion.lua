-----------------------------------
-- Conflict (Ballista): the end of a match, from the last round to the closing line-up.
--
-- A timeline event is fixed to the steady clock when it is queued, from the gap between its
-- Vana'diel time and the wall clock. skipTime moves only the steady clock, so a conclusion queued
-- after skipping is still a whole match length away. A match that ended before the wall clock
-- concludes on the next tick instead.
-----------------------------------

describe('Conflict (Ballista) conclusion', function()
    ---@type CClientEntityPair
    local p1
    ---@type CClientEntityPair
    local p2

    -- One Vana'diel minute is 2.4 Earth seconds.
    local realSecondsPerVanaMinute = 2.4

    local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
    assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

    local function startMatch(matchType, startTime, length)
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1     = xi.allegiance.SAN_DORIA,
            team2     = xi.allegiance.BASTOK,
            type      = matchType,
            startTime = startTime,
            length    = length,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        p2 = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)

        return conflict
    end

    local function countAnnouncements(announcements, messageId)
        local count = 0
        for _, call in ipairs(announcements.calls) do
            if call.args[3] == messageId then
                count = count + 1
            end
        end

        return count
    end

    local function score(player, petras)
        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        entry:addPetras(petras)
        entry:scorePetras()
    end

    before_each(function()
        p1 = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    describe('All or Nothing', function()
        -- Each match ended an hour ago, so the whole closing ceremony is already due.
        local length = 30

        it('names the side ahead as the victor and hands the high scorer to the closing line-up', function()
            local conflict      = startMatch(xi.conflictType.ALL_OR_NOTHING, xi.conflict.currentVanaTimestamp() - length - 60, length)
            local announcements = spy('xi.conflict.zoneAnnouncement')
            local lineups       = spy('xi.conflict.lineupPlayer')

            score(p1, 3)

            xi.conflict.setupAllOrNothingTimeline(conflict)
            xi.test.world:skipTime(1)
            xi.test.world:tick(xi.tick.ZONE)

            local rounds1, rounds2 = conflict:getTeamRounds()

            assert(conflict:getState() == xi.conflictState.POST_GAME, 'the match should be over')
            assert(rounds1 == 1 and rounds2 == 0, string.format('the end should award the match to the side ahead, got %d to %d', rounds1, rounds2))
            assert(countAnnouncements(announcements, zoneInfo.text.IS_VICTORIOUS_OFFSET + xi.nation.SANDORIA) == 1, 'San d\'Oria should be named the victor')
            assert(countAnnouncements(announcements, zoneInfo.text.FINAL_SCORE_DRAW) == 0, 'a won match should not be called a draw')

            -- The unnamed NPC listed just before the Herald calls the result.
            local herald = xi.conflict.getHeraldEntity(p1:getZone())
            assert(herald, 'setup: Jugner Forest should spawn a Herald')

            for _, call in ipairs(announcements.calls) do
                if
                    call.args[3] == zoneInfo.text.TIME_HAS_EXPIRED or
                    call.args[3] == zoneInfo.text.IS_VICTORIOUS_OFFSET + xi.nation.SANDORIA
                then
                    assert(call.args[2], 'the announcer should exist')
                    assert(call.args[2]:getID() == herald:getID() - 1, string.format('message %d should come from the announcer', call.args[3]))
                end
            end

            lineups:called(2)
            for _, call in ipairs(lineups.calls) do
                local results = call.args[5]
                assert(results and results.highScorer, 'the closing line-up should be handed the results')
                assert(results.highScorer:getName() == p1:getName(), string.format('the line-up named %s as the high scorer', results.highScorer:getName()))
            end
        end)

        it('calls a level score a draw', function()
            local conflict      = startMatch(xi.conflictType.ALL_OR_NOTHING, xi.conflict.currentVanaTimestamp() - length - 60, length)
            local announcements = spy('xi.conflict.zoneAnnouncement')

            xi.conflict.setupAllOrNothingTimeline(conflict)
            xi.test.world:skipTime(1)
            xi.test.world:tick(xi.tick.ZONE)

            local rounds1, rounds2 = conflict:getTeamRounds()

            assert(conflict:getState() == xi.conflictState.POST_GAME, 'the match should be over')
            assert(rounds1 == 0 and rounds2 == 0, string.format('a level score should award nothing, got %d to %d', rounds1, rounds2))
            assert(countAnnouncements(announcements, zoneInfo.text.FINAL_SCORE_DRAW) == 1, 'the draw was not announced')
            assert(countAnnouncements(announcements, zoneInfo.text.IS_VICTORIOUS_OFFSET + xi.nation.SANDORIA) == 0, 'a draw should name no victor')
            assert(countAnnouncements(announcements, zoneInfo.text.IS_VICTORIOUS_OFFSET + xi.nation.BASTOK) == 0, 'a draw should name no victor')
        end)
    end)

    describe('Best of Three', function()
        -- Rounds of 20 Vana'diel minutes with 40-minute breaks: 0-20, 60-80 and 120-140.
        local length       = 140
        local roundSeconds = math.ceil(20 * realSecondsPerVanaMinute)
        local breakSeconds = math.ceil(40 * realSecondsPerVanaMinute)

        it('stops combat for the break, awards the round and starts the next one', function()
            local conflict = startMatch(xi.conflictType.BEST_OF_THREE, xi.conflict.currentVanaTimestamp(), length)

            xi.conflict.setupBestOfThreeTimeline(conflict)
            xi.test.world:skipTime(1)
            xi.test.world:tick(xi.tick.ZONE)

            assert(conflict:isCombatEnabled(), 'setup: round one should be under way')
            assert(conflict:getPhase() == 1, string.format('setup: round one should be phase 1, got %d', conflict:getPhase()))

            score(p1, 3)

            xi.test.world:skipTime(roundSeconds + 2)
            xi.test.world:tick(xi.tick.ZONE)

            local rounds1, rounds2 = conflict:getTeamRounds()

            assert(not conflict:isCombatEnabled(), 'combat should be off for the break')
            assert(conflict:getPhase() == 2, string.format('the break should be phase 2, got %d', conflict:getPhase()))
            assert(rounds1 == 1 and rounds2 == 0, string.format('round one should go to the side ahead, got %d to %d', rounds1, rounds2))

            xi.test.world:skipTime(breakSeconds)
            xi.test.world:tick(xi.tick.ZONE)

            assert(conflict:isCombatEnabled(), 'combat should be back on for round two')
            assert(conflict:getPhase() == 3, string.format('round two should be phase 3, got %d', conflict:getPhase()))
        end)

        -- Round one to San d'Oria, round two to Bastok, then round three to whoever scores in it.
        -- p1 leads the match on petras throughout, so San d'Oria holds the high scorer.
        local function playThreeRounds(conflict, finalRoundScorer)
            xi.conflict.setupBestOfThreeTimeline(conflict)
            xi.test.world:skipTime(1)
            xi.test.world:tick(xi.tick.ZONE)

            score(p1, 5)

            xi.test.world:skipTime(roundSeconds + 2)
            xi.test.world:tick(xi.tick.ZONE)
            xi.test.world:skipTime(breakSeconds)
            xi.test.world:tick(xi.tick.ZONE)

            score(p2, 1)

            xi.test.world:skipTime(roundSeconds)
            xi.test.world:tick(xi.tick.ZONE)
            xi.test.world:skipTime(breakSeconds)
            xi.test.world:tick(xi.tick.ZONE)

            assert(conflict:getPhase() == 5, string.format('setup: round three should be phase 5, got %d', conflict:getPhase()))

            score(finalRoundScorer, 1)

            xi.test.world:skipTime(roundSeconds)
            xi.test.world:tick(xi.tick.ZONE)
        end

        it('gives the high scorer\'s side two rounds for taking the final round', function()
            local conflict = startMatch(xi.conflictType.BEST_OF_THREE, xi.conflict.currentVanaTimestamp(), length)

            playThreeRounds(conflict, p1)

            local rounds1, rounds2 = conflict:getTeamRounds()
            assert(rounds1 == 3 and rounds2 == 1, string.format('the final round should count double, got %d to %d', rounds1, rounds2))
        end)

        it('names the side with more rounds the victor, even behind on petras', function()
            local conflict      = startMatch(xi.conflictType.BEST_OF_THREE, xi.conflict.currentVanaTimestamp(), length)
            local announcements = spy('xi.conflict.zoneAnnouncement')

            playThreeRounds(conflict, p2)

            local rounds1, rounds2 = conflict:getTeamRounds()
            assert(rounds1 == 1 and rounds2 == 2, string.format('the final round should count once for the other side, got %d to %d', rounds1, rounds2))

            -- The conclusion was queued a whole match length ahead.
            xi.test.world:skipTime(math.ceil(length * realSecondsPerVanaMinute) + 10)
            xi.test.world:tick(xi.tick.ZONE)

            assert(conflict:getState() == xi.conflictState.POST_GAME, 'the match should be over')
            assert(countAnnouncements(announcements, zoneInfo.text.IS_VICTORIOUS_OFFSET + xi.nation.BASTOK) == 1, 'Bastok took more rounds and should be named the victor')
            assert(countAnnouncements(announcements, zoneInfo.text.IS_VICTORIOUS_OFFSET + xi.nation.SANDORIA) == 0, 'the side ahead on petras should not be named the victor')
        end)
    end)
end)
