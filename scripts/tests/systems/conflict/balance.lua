-----------------------------------
-- Conflict (Ballista): gate breach, the rook gates as sides arrive and leave, and moving entries.
--
-- The job and side-size balancers themselves are covered with sign-up.
-----------------------------------

describe('Conflict (Ballista) balancing', function()
    ---@type CClientEntityPair
    local p1
    ---@type CClientEntityPair
    local p2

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

    it('a gate breach lets a player score, and scoring consumes it', function()
        p2 = xi.test.world:spawnPlayer(playerConfig)

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:setCombatEnabled(true)

        local entry = p1:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        -- With both teams present the rooks are contested, so a breach is the only way to score.
        conflict:addPlayer(p2, 1)
        assert(not entry:canScore(), 'a contested rook should not be scoreable without a gate breach')

        entry:addGateBreach()
        assert(entry:hasGateBreach(), 'the gate breach was not applied')
        assert(entry:canScore(), 'a gate breach should allow scoring')

        entry:addPetras(1)
        entry:scorePetras()

        assert(not entry:hasGateBreach(), 'scoring should consume the gate breach')
    end)

    it('announces a gate breach being gained and lost', function()
        p2 = xi.test.world:spawnPlayer(playerConfig)

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setCombatEnabled(true)

        local entry = p1:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        local function sawMessage(packetType, offset, messageId)
            for _, packet in ipairs(p1.packets:getIncoming()) do
                if packet.type == packetType then
                    local seen = packet.data[offset] + packet.data[offset + 1] * 256
                    if seen == messageId then
                        return true
                    end
                end
            end

            return false
        end

        p1.packets:clear()
        entry:addGateBreach()

        assert(sawMessage(0x029, 0x18, xi.msg.basic.ACTOR_ACHIEVES_GATE_BREACH_STATUS),
            'gaining a gate breach should be announced')

        p1.packets:clear()
        entry:addPetras(1)
        entry:scorePetras()

        assert(sawMessage(0x053, 0x0C, xi.msg.system.GATE_BREACH_DISENGAGED),
            'losing a gate breach should be announced')
    end)

    -- 90 Vana'diel minutes for the side ahead and 180 otherwise, which the player is told as about
    -- 3 and 7 minutes.
    local gateBreachTiers =
    {
        { leading = true,  seconds = 216, when = 'its short time for the side ahead' },
        { leading = false, seconds = 432, when = 'its long time for a side not ahead' },
    }

    for _, tier in ipairs(gateBreachTiers) do
        it(string.format('wears a gate breach off after %s', tier.when), function()
            p2 = xi.test.world:spawnPlayer(playerConfig)

            local conflict = startMatch()

            conflict:addPlayer(p1, 0)
            conflict:addPlayer(p2, 1)
            conflict:setCombatEnabled(true)

            local entry = p1:getConflictEntry()
            assert(entry, 'setup: the player should hold an entry')

            if tier.leading then
                entry:addPetras(1)
                entry:scorePetras()
            end

            entry:addGateBreach()

            xi.test.world:skipTime(tier.seconds - 15)
            xi.test.world:tick(xi.tick.ZONE)
            assert(entry:hasGateBreach(), 'the gate breach wore off early')

            xi.test.world:skipTime(20)
            xi.test.world:tick(xi.tick.ZONE)
            assert(not entry:hasGateBreach(), 'the gate breach should have worn off')
        end)
    end

    it('keeps the rooks shut while the score is level', function()
        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:setCombatEnabled(true)

        -- The open-rook state is only recomputed once the match goes live.
        conflict:setState(xi.conflictState.ACTIVE)

        assert(not conflict:areRooksOpen(), 'level scores should leave the rooks shut, however few are present')
        assert(not p1:getConflictEntry():canScore(), 'a shut rook needs a gate breach')
    end)

    it('closes the rooks once both sides are present', function()
        p2 = xi.test.world:spawnPlayer(playerConfig)

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 1)
        conflict:setCombatEnabled(true)
        conflict:setState(xi.conflictState.ACTIVE)

        assert(not conflict:areRooksOpen(), 'rooks should be contested with both teams present')
    end)

    -- Four on one side tells two thirds apart from a half: two away is half, three is past two thirds.
    -- The gates open for the side behind, once the side ahead has thinned out.
    it('opens the rooks once two thirds of the side ahead has left', function()
        local conflict = startMatch()

        local side = { p1 }
        for i = 2, 4 do
            side[i] = xi.test.world:spawnPlayer(playerConfig)
        end

        p2 = xi.test.world:spawnPlayer(playerConfig)

        for _, player in ipairs(side) do
            conflict:addPlayer(player, 0)
        end

        conflict:addPlayer(p2, 1)
        conflict:setCombatEnabled(true)
        conflict:setState(xi.conflictState.ACTIVE)

        local scorer = p1:getConflictEntry()
        assert(scorer, 'setup: the player should hold an entry')
        scorer:addPetras(1)
        scorer:scorePetras()

        assert(not conflict:areRooksOpen(), 'setup: rooks should be contested with both sides present')

        side[3]:gotoZone(xi.zone.BATALLIA_DOWNS)
        side[4]:gotoZone(xi.zone.BATALLIA_DOWNS)

        assert(not conflict:areRooksOpen(), 'half a side away should leave the rooks contested')

        side[2]:gotoZone(xi.zone.BATALLIA_DOWNS)

        assert(conflict:areRooksOpen(), 'three of four away should open the rooks')
    end)

    it('keeps the rooks shut when the side behind thins out', function()
        local conflict = startMatch()

        local side = { p1 }
        for i = 2, 4 do
            side[i] = xi.test.world:spawnPlayer(playerConfig)
        end

        p2 = xi.test.world:spawnPlayer(playerConfig)

        for _, player in ipairs(side) do
            conflict:addPlayer(player, 0)
        end

        conflict:addPlayer(p2, 1)
        conflict:setCombatEnabled(true)
        conflict:setState(xi.conflictState.ACTIVE)

        local scorer = p2:getConflictEntry()
        assert(scorer, 'setup: the player should hold an entry')
        scorer:addPetras(1)
        scorer:scorePetras()

        for i = 2, 4 do
            side[i]:gotoZone(xi.zone.BATALLIA_DOWNS)
        end

        assert(not conflict:areRooksOpen(), 'the side ahead keeps its gates shut when the side behind leaves')
    end)

    it('reports the entry types that balancing is allowed to move', function()
        p2 = xi.test.world:spawnPlayer(playerConfig)

        local conflict = startMatch()

        conflict:addPlayer(p1, 0)
        conflict:addPlayer(p2, 0)

        -- Both joined during nation sign-up, so both are locked to the side they paid for.
        assert(not p1:getConflictEntry():isTempEntry(), 'a nation entry should not be temporary')
        assert(not p2:getConflictEntry():isTempEntry(), 'a nation entry should not be temporary')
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
