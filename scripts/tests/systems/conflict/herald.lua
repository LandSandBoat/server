-----------------------------------
-- Conflict (Ballista): discharges and pot claims at the Herald, driven through his event.
-----------------------------------

describe('Conflict (Ballista) Herald', function()
    ---@type CClientEntityPair
    local p1

    local entryFee = 2000
    local startGil = 10000

    -- Finish options of the Herald event.
    local option =
    {
        DISCHARGE_MID_GAME = 3,
        DISCHARGE_PRE_GAME = 4,
        CLAIM_REWARD       = 6,
    }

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

    local function talkToHerald(player, finishOption)
        local heraldEvent = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).events.HERALD

        player.entities:gotoAndTrigger('Herald', { eventId = heraldEvent, finishOption = finishOption })
    end

    -- Seats p1 and p2 on opposite sides and closes the match with p1's side ahead.
    local function finishMatchWonByP1(p2)
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)

        local entry1 = p1:getConflictEntry()
        assert(entry1, 'setup: the player should hold an entry')
        entry1:addPetras(3)
        entry1:scorePetras()

        conflict:setState(xi.conflictState.POST_GAME)
        assert(conflict:getWinningTeam() == 0, 'setup: team 0 scored and should have won')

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

    it('ignores the position a client sends back from the menu', function()
        startMatch()

        local heraldEvent = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).events.HERALD
        p1.entities:gotoAndTrigger('Herald')

        local _, moved = p1.events:updateWithPosition(heraldEvent, 0, { x = p1:getXPos() + 200, y = p1:getYPos(), z = p1:getZPos() })
        p1.events:finish(heraldEvent, 0)

        assert(not moved, 'the Herald menu let the client move itself')
    end)

    -- A 0x05B menu update leaves noPosUpdate set, and only a 0x05C reads it.
    it('lets a later event move the player after a menu update', function()
        startMatch()

        local heraldEvent = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).events.HERALD
        p1.entities:gotoAndTrigger('Herald')
        p1.events:update(heraldEvent, 0)
        p1.events:finish(heraldEvent, 0)

        assert(p1:getLocalVar('noPosUpdate') == 1, 'setup: the menu update should have set the flag')

        -- An update handler that says nothing about position, so the 0x05C decides.
        stub('xi.conflict.herald.onEventUpdate', function()
        end)

        p1.entities:gotoAndTrigger('Herald')
        local _, moved = p1.events:updateWithPosition(heraldEvent, 0, { x = p1:getXPos() + 1, y = p1:getYPos(), z = p1:getZPos() })
        p1.events:finish(heraldEvent, 0)

        assert(moved, 'a flag left by an earlier menu blocked the position update')
    end)

    -- Retail reads the still-seated pair under way and the joined pair when calling a match off.
    it('counts a mid-match discharge as joined but no longer seated', function()
        local conflict = startMatch()
        local p2       = spawnEntrant()
        local p3       = spawnEntrant()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:addPlayer(p3, 1)

        -- Left before the start, refunded, so never joined.
        assert(p3:getConflictEntry():leave(), 'setup: the sign-up discharge should go through')

        conflict:setState(xi.conflictState.ACTIVE)
        assert(p2:getConflictEntry():leave(), 'setup: the mid-match discharge should go through')

        local seated1, seated2   = conflict:getTeamCounts()
        local joined1, joined2   = conflict:getTeamEntrantCounts()

        assert(seated1 == 1 and seated2 == 0, string.format('seated %d and %d', seated1, seated2))
        assert(joined1 == 1 and joined2 == 1, string.format('joined %d and %d', joined1, joined2))
    end)

    it('refunds the fee to a player discharged before the match', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        assert(p1:getGil() == startGil - entryFee, 'setup: the fee should have been taken')

        talkToHerald(p1, option.DISCHARGE_PRE_GAME)

        assert(not p1:getConflictEntry(), 'the discharge should end the entry')
        assert(p1:getGil() == startGil, string.format('the fee should come back, purse holds %d', p1:getGil()))
        assert(conflict:getGilOnHerald() == 0, 'the Herald should no longer hold the fee')
    end)

    it('keeps the fee of a player discharged mid-match', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.ACTIVE)

        talkToHerald(p1, option.DISCHARGE_MID_GAME)

        assert(not p1:getConflictEntry(), 'the discharge should end the entry')
        assert(p1:getGil() == startGil - entryFee, string.format('a mid-match discharge should forfeit the fee, purse holds %d', p1:getGil()))
        assert(conflict:getGilOnHerald() == entryFee, 'the forfeited fee should stay on the Herald')
    end)

    it('refuses a discharge once the match has ended', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setState(xi.conflictState.POST_GAME)

        talkToHerald(p1, option.DISCHARGE_MID_GAME)

        assert(p1:getConflictEntry(), 'the entry should stand until the reward is claimed')
        assert(p1:getGil() == startGil - entryFee, 'a refused discharge should move no gil')
    end)

    it('pays the winner the pot and the loser nothing', function()
        local p2       = spawnEntrant()
        local conflict = finishMatchWonByP1(p2)

        local rewards = spy('npcUtil.giveReward')

        talkToHerald(p1, option.CLAIM_REWARD)
        talkToHerald(p2, option.CLAIM_REWARD)

        assert(rewards.calls[1].args[2].exp == nil, 'no experience until a capture shows who retail pays')
        assert(not p1:getConflictEntry(), 'the winner\'s claim should end the entry')
        assert(not p2:getConflictEntry(), 'the loser\'s claim should end the entry')
        assert(p1:getGil() == startGil + entryFee, string.format('the winner should take both fees, purse holds %d', p1:getGil()))
        assert(p2:getGil() == startGil - entryFee, string.format('the loser should be paid nothing, purse holds %d', p2:getGil()))
        assert(conflict:getGilOnHerald() == 0, 'the Herald should be holding nothing afterwards')
    end)

    it('refunds both sides on a draw', function()
        local p2       = spawnEntrant()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setState(xi.conflictState.POST_GAME)
        assert(not conflict:getWinningTeam(), 'setup: a level score should have no winner')

        talkToHerald(p1, option.CLAIM_REWARD)
        talkToHerald(p2, option.CLAIM_REWARD)

        assert(p1:getGil() == startGil, string.format('a draw should refund team 0, purse holds %d', p1:getGil()))
        assert(p2:getGil() == startGil, string.format('a draw should refund team 1, purse holds %d', p2:getGil()))
    end)

    it('pays nothing for a claim made before the match ends', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:setState(xi.conflictState.ACTIVE)

        talkToHerald(p1, option.CLAIM_REWARD)

        assert(p1:getConflictEntry(), 'a claim mid-match should leave the entry alone')
        assert(p1:getGil() == startGil - entryFee, 'a claim mid-match should pay nothing')
    end)

    it('gives the winner and the loser their reward', function()
        local p2 = spawnEntrant()
        finishMatchWonByP1(p2)

        talkToHerald(p1, option.CLAIM_REWARD)
        talkToHerald(p2, option.CLAIM_REWARD)

        assert(p1:hasKeyItem(xi.keyItem.BALLISTA_INSTAWARP), 'the winner got no Instawarp')
        assert(p2:hasKeyItem(xi.keyItem.BALLISTA_INSTAWARP), 'the loser got no Instawarp')
        assert(p1:hasKeyItem(xi.keyItem.BALLISTA_INSTAPORT), 'the winner got no Instaport')
        assert(p2:hasKeyItem(xi.keyItem.BALLISTA_INSTAPORT), 'the loser got no Instaport')
    end)

    it('pays nothing for a second claim', function()
        local p2 = spawnEntrant()
        finishMatchWonByP1(p2)

        talkToHerald(p1, option.CLAIM_REWARD)
        assert(p1:getGil() == startGil + entryFee, 'setup: the first claim should pay the pot')

        local rewards = spy('npcUtil.giveReward')

        talkToHerald(p1, option.CLAIM_REWARD)

        rewards:called(0)
        assert(p1:getGil() == startGil + entryFee, string.format('a second claim paid out, purse holds %d', p1:getGil()))
    end)

    it('still pays a claim after zoning out and back once the match has ended', function()
        local p2 = spawnEntrant()
        finishMatchWonByP1(p2)

        p1:gotoZone(xi.zone.BATALLIA_DOWNS)
        p1:gotoZone(xi.zone.JUGNER_FOREST)

        talkToHerald(p1, option.CLAIM_REWARD)

        assert(not p1:getConflictEntry(), 'the claim should end the entry')
        assert(p1:getGil() == startGil + entryFee, string.format('the winner should take both fees, purse holds %d', p1:getGil()))
        assert(p1:hasKeyItem(xi.keyItem.BALLISTA_INSTAWARP), 'the winner got no Instawarp')
    end)
end)
