-----------------------------------
-- Conflict (Ballista): leaving a match, and what the Herald pays out.
--
-- The Herald holds every entry fee until the match resolves. Walking away before it starts is
-- free, walking out of a live match forfeits the fee, the winning side splits the pot, and a draw
-- returns what each player put in.
-----------------------------------

describe('Conflict (Ballista) rewards', function()
    ---@type CClientEntityPair
    local p1
    ---@type CClientEntityPair
    local p2

    local entryFee = 2000
    local startGil = 10000

    local function spawnEntrant()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
        player:addGil(startGil)

        return player
    end

    local function startMatch()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1     = xi.allegiance.SAN_DORIA,
            team2     = xi.allegiance.BASTOK,
            signupFee = entryFee,
            length    = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        -- Posts the Herald, which the last match's cleanup hid.
        xi.conflict.startSignup(conflict)
        conflict:setSignupState(xi.conflictSignupState.NATIONS)

        return conflict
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

    it('refunds the fee to someone who leaves before the match starts', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)

        assert(p1:getGil() == startGil - entryFee, 'setup: the fee should have been taken')

        local refund = p1:getConflictEntry():leave()

        assert(refund == entryFee, string.format('leaving during sign-up should refund the fee, got %s', tostring(refund)))
        assert(p1:getGil() == startGil, 'the refund did not reach the purse')
    end)

    it('keeps the fee when someone walks out of a live match', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.ACTIVE)

        local payout = p1:getConflictEntry():leave()

        assert(payout == 0, string.format('leaving a live match should forfeit the fee, got %s', tostring(payout)))
        assert(p1:getGil() == startGil - entryFee, 'a forfeit should not touch the purse')
    end)

    it('returns the fee to everyone when the match is drawn', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)

        conflict:setState(xi.conflictState.ACTIVE)

        -- Neither side scored, so there is no winner.
        conflict:setState(xi.conflictState.POST_GAME)

        assert(not conflict:getWinningTeam(), 'a level score should have no winner')

        assert(p1:getConflictEntry():leave() == entryFee, 'a draw should refund team 0')
        assert(p2:getConflictEntry():leave() == entryFee, 'a draw should refund team 1')
        assert(p1:getGil() == startGil, 'the team 0 refund did not reach the purse')
        assert(p2:getGil() == startGil, 'the team 1 refund did not reach the purse')
    end)

    it('holds a refund the gil cap would cut until the player has room', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setState(xi.conflictState.POST_GAME)

        p1:setGil(999999999)

        assert(not p1:getConflictEntry():leave(), 'a refund past the gil cap should be refused')
        assert(p1:getGil() == 999999999, 'setup: the purse should still be full')

        p1:setGil(0)

        assert(p1:getConflictEntry():leave() == entryFee, 'the refund should still be owed')
        assert(p1:getGil() == entryFee, 'the refund did not reach the purse')
    end)

    it('refunds a cancelled match with the parting gift', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.CANCELLED)

        local heraldEvent = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).events.HERALD

        p1.entities:gotoAndTrigger('Herald', { eventId = heraldEvent, finishOption = xi.conflict.herald.option.CLAIM_REWARD_FIRST + 1 })

        p1.assert:hasKI(xi.keyItem.BALLISTA_INSTAWARP)
        p1.assert:hasKI(xi.keyItem.BALLISTA_INSTAPORT)
        assert(p1:getGil() == startGil, 'a cancelled match should refund the fee')
    end)

    it('hands out the parting gift after a drawn match', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setState(xi.conflictState.POST_GAME)

        local heraldEvent = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).events.HERALD
        local giveReward  = spy('npcUtil.giveReward')

        p1.entities:gotoAndTrigger('Herald', { eventId = heraldEvent, finishOption = xi.conflict.herald.option.CLAIM_REWARD_FIRST + 1 })

        p1.assert:hasKI(xi.keyItem.BALLISTA_INSTAWARP)
        p1.assert:hasKI(xi.keyItem.BALLISTA_INSTAPORT)
        assert(p1:getGil() == startGil, 'a draw should refund the fee')
        giveReward:called(1)
        assert(giveReward.calls[1].args[2].exp == nil, 'a draw should pay no experience')
    end)

    it('pays the pot to the winning side and nothing to the loser', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)

        conflict:setState(xi.conflictState.ACTIVE)

        -- Team 0 scores, so it takes the match.
        local entry1 = p1:getConflictEntry()
        assert(entry1, 'setup: the player should hold an entry')
        entry1:addPetras(3)
        entry1:scorePetras()

        conflict:setState(xi.conflictState.POST_GAME)

        assert(conflict:getWinningTeam() == 0, 'team 0 scored and should have won')

        -- Both fees are on the Herald, and the one winner takes them.
        assert(p1:getConflictEntry():leave() == entryFee * 2, 'the winner should take the whole pot')
        assert(p2:getConflictEntry():leave() == 0, 'the losing side should get nothing')
        assert(p1:getGil() == startGil + entryFee, 'the pot did not reach the winner\'s purse')
        assert(p2:getGil() == startGil - entryFee, 'the loser\'s purse should not change')
    end)

    it('pays ballista points to both sides when the match ends', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)

        local entry1 = p1:getConflictEntry()
        assert(entry1, 'setup: the player should hold an entry')
        entry1:addPetras(5)
        entry1:scorePetras()

        assert(p1:getCurrency('ballista_point') == 0, 'setup: nothing should be banked before the match ends')

        conflict:setState(xi.conflictState.POST_GAME)

        assert(conflict:getWinningTeam() == 0, 'setup: team 0 should have taken it')

        local winnerPoints = p1:getCurrency('ballista_point')
        local loserPoints  = p2:getCurrency('ballista_point')

        assert(winnerPoints == 60 + 5 * 2, string.format('the winner was paid %d', winnerPoints))
        assert(loserPoints == 30, string.format('the loser was paid %d', loserPoints))
    end)

    -- The record that keeps them out of the next match's priority entry.
    it('records the match for everyone who fought in it', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)
        conflict:setState(xi.conflictState.POST_GAME)

        assert(p1:getCharVar('[Conflict]LastMatch') == conflict:getStartTime(), 'the match was not recorded')
        assert(p2:getCharVar('[Conflict]LastMatch') == conflict:getStartTime(), 'the match was not recorded')
    end)

    it('records nothing for a match that never reached combat', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.POST_GAME)

        assert(p1:getCharVar('[Conflict]LastMatch') == 0, 'a match that never began was recorded')
    end)

    it('pays no points for a match that never reached combat', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setState(xi.conflictState.POST_GAME)

        assert(conflict:getState() == xi.conflictState.POST_GAME, 'the match should still close')
        assert(p1:getCurrency('ballista_point') == 0, 'a match without combat paid the winner')
        assert(p2:getCurrency('ballista_point') == 0, 'a match without combat paid the loser')
    end)

    -- Sitting out the match in another zone must not pay better than discharging at the Herald.
    it('pays nothing to an entrant who left the zone before the end', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)

        p2:gotoZone(xi.zone.BASTOK_MARKETS)
        assert(not p2:getConflictEntry(), 'setup: the player should no longer hold an entry')

        conflict:setState(xi.conflictState.POST_GAME)

        assert(p1:getCurrency('ballista_point') > 0, 'the entrant who stayed was paid nothing')
        assert(p2:getCurrency('ballista_point') == 0, 'the absent entrant was paid')
        assert(conflict:hasPlayerLeft(p2), 'the absent entrant should have forfeited the entry')
    end)

    it('records the match for an entrant who fought and then left', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)

        p2:gotoZone(xi.zone.BASTOK_MARKETS)
        conflict:setState(xi.conflictState.POST_GAME)

        assert(p2:getCharVar('[Conflict]LastMatch') == conflict:getStartTime(), 'the departed entrant was not recorded')
    end)

    -- The pot cannot be rebuilt from the entries after anyone has collected: a winner takes more
    -- than they put in, so counting the fees back would hand the rest a share already paid out.
    it('tracks the pot as gil moves on and off the Herald', function()
        p2 = spawnEntrant()

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)

        assert(conflict:getGilOnHerald() == entryFee * 2, 'both fees should be on the Herald')

        conflict:setState(xi.conflictState.ACTIVE)

        local entry1 = p1:getConflictEntry()
        assert(entry1, 'setup: the player should hold an entry')
        entry1:addPetras(3)
        entry1:scorePetras()

        conflict:setState(xi.conflictState.POST_GAME)

        assert(p1:getConflictEntry():leave() == entryFee * 2, 'the winner should take the whole pot')
        assert(p1:getGil() == startGil + entryFee, 'the pot did not reach the winner\'s purse')
        assert(conflict:getGilOnHerald() == 0, 'the Herald should be holding nothing afterwards')
    end)

    -- A best of three banks each round's petras and restarts the count, so the running figure is
    -- the round in hand and the closing cutscene needs the whole match.
    it('keeps the match petra total across a round boundary', function()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            type   = xi.conflictType.BEST_OF_THREE,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.ACTIVE)

        local entry = p1:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        entry:addPetras(4)
        entry:scorePetras()

        assert(entry:getScoredPetras() == 4, 'setup: four petras this round')
        assert(entry:getTotalScoredPetras() == 4, 'setup: and four for the match so far')

        -- Round two.
        conflict:setPhase(2)

        assert(entry:getScoredPetras() == 0, 'the round count restarts')
        assert(entry:getTotalScoredPetras() == 4, 'the match total carries the banked round')

        entry:addPetras(3)
        entry:scorePetras()

        assert(entry:getScoredPetras() == 3, 'the round count follows the new round')
        assert(entry:getTotalScoredPetras() == 7, 'the match total covers both rounds')
    end)

    -- Retail keeps the finished round's score on the board through the break, then clears it.
    it('holds the round score through the break and clears it as the next round starts', function()
        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            type   = xi.conflictType.BEST_OF_THREE,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setPhase(1)

        local entry = p1:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        entry:addPetras(4)
        entry:scorePetras()

        conflict:setPhase(2)
        local breakScore = conflict:getTeamScores()
        assert(breakScore == 4, string.format('the break shows %d, not the finished round score of 4', breakScore))

        conflict:setPhase(3)
        local nextRoundScore = conflict:getTeamScores()
        assert(nextRoundScore == 0, string.format('the next round starts at %d', nextRoundScore))
    end)

    -- Both the periodic announcement and the closing cutscene call this player today's high
    -- scorer and quote a total, so the last round's leader is not the right answer.
    it('names the match high scorer, not the last round leader', function()
        p2 = spawnEntrant()

        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            type   = xi.conflictType.BEST_OF_THREE,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)

        -- p1 takes the first round by a wide margin.
        local entry1 = p1:getConflictEntry()
        assert(entry1, 'setup: the player should hold an entry')
        entry1:addPetras(5)
        entry1:scorePetras()

        conflict:setPhase(2)

        -- p2 edges the second round, but is behind for the match.
        local entry2 = p2:getConflictEntry()
        assert(entry2, 'setup: the player should hold an entry')
        entry2:addPetras(2)
        entry2:scorePetras()

        assert(entry2:getScoredPetras() > entry1:getScoredPetras(), 'setup: p2 leads the round in hand')
        assert(entry1:getTotalScoredPetras() > entry2:getTotalScoredPetras(), 'setup: p1 leads the match')

        assert(conflict:getHighScorer():getName() == p1:getName(), 'the match leader should be named')
    end)

    it('decides a best of three on rounds rather than score', function()
        p2 = spawnEntrant()

        local zone = p1:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            type   = xi.conflictType.BEST_OF_THREE,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)

        -- Team 1 takes two rounds while team 0 holds the higher running score.
        local entry1 = p1:getConflictEntry()
        assert(entry1, 'setup: the player should hold an entry')
        entry1:addPetras(5)
        entry1:scorePetras()

        conflict:addTeamRoundWon(1)
        conflict:addTeamRoundWon(1)
        conflict:addTeamRoundWon(0)

        conflict:setState(xi.conflictState.POST_GAME)

        assert(conflict:getWinningTeam() == 1, 'a best of three is won on rounds, not on score')
    end)
end)
