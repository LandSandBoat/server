-----------------------------------
-- Conflict (Ballista): sign-up, balancing and match start with a full roster.
--
-- Retail wants three per side. Sign-ups funnel early entries onto the thinner team, and once both
-- sides are viable the balancer shuffles only the entries that were taken on a temporary ticket,
-- never the ones that paid to fight for a particular nation.
--
-- The Herald's conversation is driven only where the client dumps pin the option values down.
-----------------------------------

describe('Conflict (Ballista) sign-up', function()
    ---@type CClientEntityPair[]
    local players = {}

    -- Jobs are stacked per side so the job-role balancer has a positive-scoring candidate on each.
    local roster =
    {
        xi.job.WAR, xi.job.WAR, xi.job.WHM,
        xi.job.WHM, xi.job.WHM, xi.job.WAR,
        xi.job.WAR,
    }

    local retailMinimum = { minTeamSize = 3 }

    local function startMatch(options)
        options = options or {}

        local zone = players[1]:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1     = xi.allegiance.SAN_DORIA,
            team2     = xi.allegiance.BASTOK,
            levelCap  = options.levelCap or 0,
            signupFee = options.signupFee or 0,
            length    = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        -- Posts the Herald, which the last match's cleanup hid.
        xi.conflict.startSignup(conflict)
        conflict:setSignupState(xi.conflictSignupState.NATIONS)

        return conflict
    end

    -- Each case spawns only the players it seats.
    local function spawnPlayers(count)
        for i = 1, count do
            players[i] = xi.test.world:spawnPlayer({
                zone  = xi.zone.JUGNER_FOREST,
                job   = roster[i],
                level = 75,
            })

            players[i]:addKeyItem(xi.keyItem.BALLISTA_LICENSE)
        end
    end

    -- The client picks the option it sends back, so the update is where the Herald's gates hold.
    local function applyAtHerald(player, updateOption)
        local heraldEvent = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).events.HERALD

        player.entities:gotoAndTrigger('Herald', { eventId = heraldEvent, updates = { updateOption } })
    end

    before_each(function()
        players = {}
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('funnels entries onto the thinner side until both are viable', function()
        spawnPlayers(3)

        local conflict = startMatch()

        local allowances = xi.conflict.getTeamEntryAllowances(conflict)
        assert(allowances[0] == xi.conflict.entryAllowance.ALLOWED, 'both sides should be open while empty')
        assert(allowances[1] == xi.conflict.entryAllowance.ALLOWED, 'both sides should be open while empty')

        for i = 1, 3 do
            conflict:addPlayer(players[i], 0)
        end

        -- Team 0 has reached the minimum and team 1 has not, so team 0 is closed until team 1
        -- catches up.
        allowances = xi.conflict.getTeamEntryAllowances(conflict)
        assert(allowances[0] == xi.conflict.entryAllowance.RESTRICTED_START, 'the viable side should be closed')
        assert(allowances[1] == xi.conflict.entryAllowance.ALLOWED, 'the thin side should stay open')
    end)

    it('closes the fuller side once it leads by one', function()
        spawnPlayers(7)

        local conflict = startMatch()

        for i = 1, 3 do
            conflict:addPlayer(players[i], 0)
        end

        for i = 4, 6 do
            conflict:addPlayer(players[i], 1)
        end

        local allowances = xi.conflict.getTeamEntryAllowances(conflict)
        assert(allowances[0] == xi.conflict.entryAllowance.ALLOWED, 'level sides should both be open')
        assert(allowances[1] == xi.conflict.entryAllowance.ALLOWED, 'level sides should both be open')

        conflict:addPlayer(players[7], 0)

        allowances = xi.conflict.getTeamEntryAllowances(conflict)
        assert(allowances[0] == xi.conflict.entryAllowance.RESTRICTED_DIFF, 'a side one ahead should be closed')
        assert(allowances[1] == xi.conflict.entryAllowance.ALLOWED, 'the side behind should stay open')
    end)

    it('takes the entry fee and locks a nation entry', function()
        spawnPlayers(1)

        local conflict = startMatch({ signupFee = 2000 })

        -- A freshly spawned character carries no gil, and the fee is only taken from someone who
        -- can afford it.
        players[1]:addGil(10000)

        local before = players[1]:getGil()

        conflict:addPlayer(players[1], 0)

        assert(players[1]:getGil() == before - 2000, 'the entry fee was not taken')

        local entry = players[1]:getConflictEntry()
        assert(entry, 'no entry was created')
        assert(not entry:isTempEntry(), 'a nation entry should be locked, not temporary')
    end)

    -- Options 14 and 15 name a side, and stay off until that side is checked against the nation.
    it('refuses a request for a named nation while that path is disabled', function()
        spawnPlayers(1)

        local conflict = startMatch()

        applyAtHerald(players[1], xi.conflict.herald.option.SIGN_UP_NAMED_LAST)

        assert(not players[1]:getConflictEntry(), 'a named request should not seat anyone')

        local counts1, counts2 = conflict:getTeamCounts()
        assert(counts1 == 0 and counts2 == 0, 'a named request should not fill either side')
    end)

    -- Priority entry is for those who sat out the previous match, two Vana'diel days before.
    it('keeps a player from the previous match out of priority entry', function()
        spawnPlayers(1)

        local conflict = startMatch()

        players[1]:setCharVar('[Conflict]LastMatch', conflict:getStartTime() - 2 * xi.conflict.vanaTime.MINUTES_PER_DAY)

        applyAtHerald(players[1], xi.conflict.herald.option.SIGN_UP)

        assert(not players[1]:getConflictEntry(), 'a player from the previous match got priority entry')

        conflict:setSignupState(xi.conflictSignupState.GUEST)
        applyAtHerald(players[1], xi.conflict.herald.option.SIGN_UP)

        assert(players[1]:getConflictEntry(), 'priority entry should not bar them once it is over')
    end)

    it('admits a player whose last match was before the previous one', function()
        spawnPlayers(1)

        local conflict = startMatch()

        players[1]:setCharVar('[Conflict]LastMatch', conflict:getStartTime() - 3 * xi.conflict.vanaTime.MINUTES_PER_DAY)

        applyAtHerald(players[1], xi.conflict.herald.option.SIGN_UP)

        assert(players[1]:getConflictEntry(), 'an older match should not bar priority entry')
    end)

    it('refuses a player without a Ballista License', function()
        spawnPlayers(1)

        startMatch()

        players[1]:delKeyItem(xi.keyItem.BALLISTA_LICENSE)

        applyAtHerald(players[1], xi.conflict.herald.option.SIGN_UP)

        assert(not players[1]:getConflictEntry(), 'an unlicensed player was seated')
    end)

    it('refuses a player under the level bracket', function()
        spawnPlayers(1)

        startMatch({ levelCap = 60 })

        players[1]:setLevel(20)

        applyAtHerald(players[1], xi.conflict.herald.option.SIGN_UP)

        assert(not players[1]:getConflictEntry(), 'a player under the bracket minimum was seated')
    end)

    it('seats a licensed player of the right level', function()
        spawnPlayers(1)

        startMatch({ levelCap = 60 })

        applyAtHerald(players[1], xi.conflict.herald.option.SIGN_UP)

        assert(players[1]:getConflictEntry(), 'a licensed player of the right level was refused')
    end)

    it('refuses a player who cannot afford the fee', function()
        spawnPlayers(1)

        local conflict = startMatch({ signupFee = 2000 })

        assert(players[1]:getGil() < 2000, 'setup: the player should not be able to afford the fee')

        players[1]:addTempItem(xi.item.POTION)

        -- Seating them would let them draw on a pot they never paid into, and a drawn match
        -- refunds the full fee to everyone.
        assert(not conflict:addPlayer(players[1], 0), 'a player who cannot pay should be refused')

        assert(not players[1]:getConflictEntry(), 'no entry should have been created')
        assert(players[1]:getGil() == 0, 'no gil should have been taken')

        -- A refusal has to leave the character as it found them. Clearing the temporary bag is
        -- the match letting a player go, and this player was never seated.
        assert(players[1]:hasItem(xi.item.POTION, xi.inv.TEMP_ITEMS), 'a refused entry emptied the temporary bag')
    end)

    it('takes later entries as temporary so they can be balanced', function()
        spawnPlayers(2)

        local conflict = startMatch()

        conflict:addPlayer(players[1], 0)
        conflict:setSignupState(xi.conflictSignupState.TEMPORARY)
        conflict:addPlayer(players[2], 0)

        assert(not players[1]:getConflictEntry():isTempEntry(), 'the nation entry should stay locked')
        assert(players[2]:getConflictEntry():isTempEntry(), 'a late entry should be temporary')
    end)

    it('evens out lopsided sides by moving temporary entries', function()
        spawnPlayers(4)

        local conflict = startMatch()

        conflict:setSignupState(xi.conflictSignupState.TEMPORARY)

        for i = 1, 3 do
            conflict:addPlayer(players[i], 0)
        end

        conflict:addPlayer(players[4], 1)

        local before1, before2 = conflict:getTeamCounts()
        assert(before1 == 3 and before2 == 1, 'setup: teams should start 3v1')

        xi.conflict.teamSizeBalance(conflict:getEntries())

        local after1, after2 = conflict:getTeamCounts()
        assert(after1 == 2 and after2 == 2, string.format('the sides should have been evened out, got %dv%d', after1, after2))
    end)

    it('never moves an entry that paid for a nation', function()
        spawnPlayers(4)

        local conflict = startMatch()

        -- Every entry is locked, so the balancer has nothing it is allowed to move.
        for i = 1, 3 do
            conflict:addPlayer(players[i], 0)
        end

        conflict:addPlayer(players[4], 1)

        xi.conflict.teamSizeBalance(conflict:getEntries())

        local after1, after2 = conflict:getTeamCounts()
        assert(after1 == 3 and after2 == 1, 'locked entries must not be moved by balancing')
    end)

    it('will not start a match that is short on players', function()
        spawnPlayers(5)

        local conflict = startMatch()

        for i = 1, 3 do
            conflict:addPlayer(players[i], 0)
        end

        conflict:addPlayer(players[4], 1)
        conflict:addPlayer(players[5], 1)

        assert(not xi.conflict.tryConfiguringMatch(conflict, retailMinimum), 'a 3v2 should not start')
        assert(conflict:getState() == xi.conflictState.CANCELLED, 'a short match should be cancelled')
    end)

    -- The scheduled line-up calls this with no options at all.
    it('configures a full match with no options given', function()
        spawnPlayers(6)

        local conflict = startMatch()

        for i = 1, 3 do
            conflict:addPlayer(players[i], 0)
        end

        for i = 4, 6 do
            conflict:addPlayer(players[i], 1)
        end

        assert(xi.conflict.tryConfiguringMatch(conflict), 'a 3v3 should start on the defaults')
        assert(conflict:getState() == xi.conflictState.PREPARING, 'the match should be preparing')
    end)

    it('holds a short match back on the default minimum', function()
        spawnPlayers(2)

        local conflict = startMatch()

        conflict:addPlayer(players[1], 0)
        conflict:addPlayer(players[2], 1)

        assert(not xi.conflict.tryConfiguringMatch(conflict), 'a 1v1 should not start on the defaults')
        assert(conflict:getState() == xi.conflictState.CANCELLED, 'a short match should be cancelled')
    end)

    it('configures and starts a full match', function()
        spawnPlayers(6)

        local conflict = startMatch({ levelCap = 60 })

        for i = 1, 3 do
            conflict:addPlayer(players[i], 0)
        end

        for i = 4, 6 do
            conflict:addPlayer(players[i], 1)
        end

        assert(xi.conflict.tryConfiguringMatch(conflict, retailMinimum), 'a 3v3 should start')
        assert(conflict:getState() == xi.conflictState.PREPARING, 'the match should be preparing')
        assert(conflict:getMaxTeamSize() == 3, 'max team size should match the roster')

        -- A small match runs one Rook, not the two the Herald's rulebook implies.
        assert(conflict:getRookCount() == 1, 'a small match should use one rook')

        conflict:setLevelRestrictionEnabled(true)
        assert(players[1]:hasStatusEffect(xi.effect.LEVEL_RESTRICTION), 'the level cap was not applied')

        xi.conflict.giveInvisibleSneak(conflict)
        assert(players[1]:hasStatusEffect(xi.effect.INVISIBLE), 'players should be hidden before the start')
        assert(players[1]:hasStatusEffect(xi.effect.SNEAK), 'players should be hidden before the start')

        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)
        xi.conflict.removeInvisibleSneak(conflict)
        xi.test.world:tick(xi.tick.ZONE)

        assert(players[1]:getAllegiance() == xi.allegiance.SAN_DORIA, 'team 0 should be fighting for San d\'Oria')
        assert(players[4]:getAllegiance() == xi.allegiance.BASTOK, 'team 1 should be fighting for Bastok')
        assert(players[1]:isInConflict(), 'players should be in conflict once combat starts')
        assert(not players[1]:hasStatusEffect(xi.effect.INVISIBLE), 'the covering Invisible should be gone')
        assert(not conflict:areRooksOpen(), 'rooks should be contested with both sides present')
    end)

    it('seats a returning player back into the entry they already hold', function()
        spawnPlayers(1)

        local conflict = startMatch()

        conflict:addPlayer(players[1], 0)

        local entry = players[1]:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        -- Asking again must find the existing entry rather than opening a second one, which is
        -- what happens when a player zones out of a live match and comes back.
        conflict:addPlayer(players[1], 1)

        local count1, count2 = conflict:getTeamCounts()
        assert(count1 == 1, 'the player should still be counted once')
        assert(count2 == 0, 'a rejoin must not seat the player on the other side')
        assert(players[1]:getConflictEntry():getTeamIndex() == 0, 'the original team should be kept')
    end)

    -- Reattaching on zone-in must not restore anything. The teardown path that runs when a match
    -- lets a player go raises the dead and refills HP and MP, and reusing it here would make every
    -- zone line in a Ballista zone a free cure for anyone holding an entry.
    it('does not heal a player who zones back into their match', function()
        spawnPlayers(1)

        local conflict = startMatch({ levelCap = 60 })
        conflict:addPlayer(players[1], 0)

        assert(players[1]:getConflictEntry(), 'setup: the player should hold an entry')
        assert(not conflict:isCombatEnabled(), 'setup: combat should be off during sign-up')

        players[1]:setHP(math.floor(players[1]:getMaxHP() / 4))
        local wounded = players[1]:getHP()

        players[1]:gotoZone(xi.zone.BATALLIA_DOWNS)
        players[1]:gotoZone(xi.zone.JUGNER_FOREST)
        xi.test.world:tick(xi.tick.ZONE)

        -- Equality, not "no higher": a full heal followed by the level cap clamping HP back down
        -- could otherwise land under the wounded value and pass.
        assert(players[1]:getHP() == wounded,
            string.format('zoning back in should not change HP: %d vs %d', players[1]:getHP(), wounded))
    end)

    -- Two Warriors facing two White Mages trade one each, so both sides get one of each.
    it('swaps temporary entries to even out the jobs on each side', function()
        spawnPlayers(4)
        players[1]:changeJob(xi.job.WAR)
        players[2]:changeJob(xi.job.WAR)
        players[3]:changeJob(xi.job.WHM)
        players[4]:changeJob(xi.job.WHM)

        local conflict = startMatch()
        conflict:setSignupState(xi.conflictSignupState.TEMPORARY)

        conflict:addPlayer(players[1], 0)
        conflict:addPlayer(players[2], 0)
        conflict:addPlayer(players[3], 1)
        conflict:addPlayer(players[4], 1)

        xi.conflict.autoBalance(conflict:getEntries())

        local warriorsOnFirstSide = 0
        for i = 1, 4 do
            local entry = players[i]:getConflictEntry()
            assert(entry, 'setup: the player should hold an entry')

            if entry:getJob() == xi.job.WAR and entry:getTeamIndex() == 0 then
                warriorsOnFirstSide = warriorsOnFirstSide + 1
            end
        end

        assert(warriorsOnFirstSide == 1, string.format('the first side kept %d Warriors', warriorsOnFirstSide))

        local count1, count2 = conflict:getTeamCounts()
        assert(count1 == 2 and count2 == 2, string.format('the swap changed the side sizes to %dv%d', count1, count2))
    end)
end)
