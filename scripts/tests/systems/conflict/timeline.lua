-----------------------------------
-- Conflict (Ballista): the scheduled match timeline.
--
-- A scheduled match runs itself. Sign-ups open twelve Vana'diel hours before the start, the teams
-- are configured and lined up at 22:00, and combat is enabled at 00:00. Nothing here waits on a
-- player, so the whole flow is driven by advancing the clock.
--
-- Timeline events are scheduled against the steady clock, so only skipTime advances them.
-- setVanaTime moves the Vana'diel offset without ticking and would desynchronise the two.
--
-- A scheduled match is kept in the database and recovered by its start time, so every case
-- starts its match at a time no other case uses.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

describe('Conflict (Ballista) scheduled timeline', function()
    ---@type CClientEntityPair
    local player

    -- One Vana'diel minute is 2.4 Earth seconds.
    local realSecondsPerVanaMinute = 2.4

    local function vanaMinutesInSeconds(vanaMinutes)
        return math.ceil(vanaMinutes * realSecondsPerVanaMinute)
    end

    local minutesPerDay = xi.conflict.vanaTime.MINUTES_PER_DAY

    -- Sign-ups open twelve Vana'diel hours before the match starts, and the line-up runs two
    -- hours before it.
    local signupLeadVanaMinutes = 12 * 60
    local lineupLeadVanaMinutes = 2 * 60

    local function startScheduledMatch(startTime)
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1       = xi.allegiance.SAN_DORIA,
            team2       = xi.allegiance.BASTOK,
            isScheduled = true,
            startTime   = startTime,
            length      = minutesPerDay,
            levelCap    = 50,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the scheduled match was not created')

        return conflict
    end

    local function startAdHocMatch(startTime, length)
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1     = xi.allegiance.SAN_DORIA,
            team2     = xi.allegiance.BASTOK,
            startTime = startTime,
            length    = length,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        return conflict
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({
            zone  = xi.zone.JUGNER_FOREST,
            job   = xi.job.WAR,
            level = 75,
        })
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('opens sign-ups once the sign-up time is reached', function()
        local conflict = startScheduledMatch(xi.conflict.currentVanaTimestamp() + signupLeadVanaMinutes + 60)

        xi.test.world:tick(xi.tick.ZONE)
        assert(conflict:getState() == xi.conflictState.SETUP, 'setup: sign-ups should still be an hour away')

        xi.test.world:skipTime(vanaMinutesInSeconds(60) + 5)
        xi.test.world:tick(xi.tick.ZONE)

        assert(conflict:getState() == xi.conflictState.SIGN_UP, 'sign-ups should have opened')
    end)

    it('opens guest entry at 16:00 and temporary entry at 18:00', function()
        local conflict = startScheduledMatch(xi.conflict.currentVanaTimestamp() + 8 * 60 + 2)

        xi.test.world:tick(xi.tick.ZONE)
        assert(conflict:getSignupState() == xi.conflictSignupState.NATIONS, 'setup: guest entry should still be a minute or two away')

        xi.test.world:skipTime(6)
        xi.test.world:tick(xi.tick.ZONE)
        assert(conflict:getSignupState() == xi.conflictSignupState.GUEST, 'guest entry should open at 16:00')

        xi.test.world:skipTime(vanaMinutesInSeconds(2 * 60))
        xi.test.world:tick(xi.tick.ZONE)
        assert(conflict:getSignupState() == xi.conflictSignupState.TEMPORARY, 'temporary entry should open at 18:00')
    end)

    -- Its start time is earlier than the cancelled line-up's below, so the two can't collide.
    it('prepares a full match at 22:00 and releases the line-up once the Herald is done', function()
        local players = { player }
        for i = 2, 6 do
            players[i] = xi.test.world:spawnPlayer({
                zone  = xi.zone.JUGNER_FOREST,
                job   = xi.job.WAR,
                level = 75,
            })
        end

        local conflict = startScheduledMatch(xi.conflict.currentVanaTimestamp() + lineupLeadVanaMinutes + 2)

        for i = 1, 6 do
            conflict:addPlayer(players[i], i <= 3 and 0 or 1)
        end

        xi.test.world:skipTime(vanaMinutesInSeconds(2) + 1)
        xi.test.world:tick(xi.tick.ZONE)

        assert(conflict:getState() == xi.conflictState.PREPARING, 'a full match should be preparing after the line-up check')

        -- The Herald lines everyone up five seconds into the speech.
        xi.test.world:skipTime(10)
        xi.test.world:tick(xi.tick.ZONE)

        for i = 1, 6 do
            assert(players[i]:getLocalVar('[Conflict]InEvent') == 1, string.format('player %d was not lined up', i))
        end

        xi.test.world:skipTime(120)
        xi.test.world:tick(xi.tick.ZONE)

        for i = 1, 6 do
            assert(players[i]:getLocalVar('[Conflict]InEvent') == 0, string.format('player %d is still held in the line-up', i))
            assert(not players[i]:isInEvent(), string.format('player %d is still in the line-up cutscene', i))
            assert(players[i]:hasStatusEffect(xi.effect.LEVEL_RESTRICTION), string.format('player %d was not level restricted', i))
        end
    end)

    it('calls off a short match at the 22:00 line-up', function()
        local conflict      = startScheduledMatch(xi.conflict.currentVanaTimestamp() + lineupLeadVanaMinutes + 10)
        local announcements = spy('xi.conflict.zoneAnnouncement')
        local zoneInfo      = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        -- The sign-up is past due and replays at once.
        xi.test.world:skipTime(1)
        xi.test.world:tick(xi.tick.ZONE)
        assert(conflict:getState() == xi.conflictState.SIGN_UP, 'setup: sign-ups should be open before the line-up')

        xi.test.world:skipTime(vanaMinutesInSeconds(10) + 5)
        xi.test.world:tick(xi.tick.ZONE)

        assert(conflict:getState() == xi.conflictState.CANCELLED, 'an empty match should be called off at the line-up')

        -- The unnamed NPC listed just before the Herald calls it off.
        local herald = xi.conflict.getHeraldEntity(player:getZone())
        assert(herald, 'setup: Jugner Forest should spawn a Herald')

        local cancelled = 0
        for _, call in ipairs(announcements.calls) do
            if call.args[3] == zoneInfo.text.MATCH_CANCELLED then
                assert(call.args[2], 'the announcer should exist')
                assert(call.args[2]:getID() == herald:getID() - 1, 'the announcer, not the Herald, should call the match off')
                cancelled = cancelled + 1
            end
        end

        assert(cancelled == 1, string.format('the cancellation was announced %d times', cancelled))
    end)

    it('starts combat at the match start and stops it at the match end', function()
        local length   = 30
        local conflict = startAdHocMatch(xi.conflict.currentVanaTimestamp() + 5, length)

        conflict:addPlayer(player, 0)
        xi.conflict.setupAllOrNothingTimeline(conflict)

        xi.test.world:tick(xi.tick.ZONE)
        assert(not conflict:isCombatEnabled(), 'setup: combat should wait for the start')

        xi.test.world:skipTime(vanaMinutesInSeconds(5) + 5)
        xi.test.world:tick(xi.tick.ZONE)

        assert(conflict:getState() == xi.conflictState.ACTIVE, 'the match should be live at its start')
        assert(conflict:isCombatEnabled(), 'combat should be on at the start')

        xi.test.world:skipTime(vanaMinutesInSeconds(length) + 5)
        xi.test.world:tick(xi.tick.ZONE)

        -- The conclusion is queued after skipTime has moved the timer past the wall clock, so it can't
        -- come due here. PostGame and the payout are covered in conclusion.lua.
        assert(not conflict:isCombatEnabled(), 'combat should be off at the end')
    end)

    it('announces the end every 2 hours, then every 30 minutes for the last 8', function()
        local length   = 13 * 60
        local conflict = startAdHocMatch(xi.conflict.currentVanaTimestamp(), length)
        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        local messages = spy('xi.conflict.messageSpecial')

        xi.conflict.setupAllOrNothingTimeline(conflict)

        -- Under one 30-minute interval a step, since a late repeat fires once for the whole gap.
        for _ = 1, math.ceil(vanaMinutesInSeconds(length) / 30) do
            xi.test.world:skipTime(30)
            xi.test.world:tick(xi.tick.ZONE)
        end

        local announced = 0
        for _, call in ipairs(messages.calls) do
            if call.args[2] == zoneInfo.text.MATCH_ENDS_AT then
                announced = announced + 1
            end
        end

        -- Three in the first 5 hours, then sixteen from 8 hours out.
        assert(announced == 19, string.format('announced %d times', announced))
    end)

    -- The reap itself runs on the time server only where a Ballista zone loads at start-up, which
    -- the lazily loaded test zones never do, so this covers what it does to the zone.
    it('hides the Herald and the rooks when a match is torn down', function()
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        local conflict = startAdHocMatch(xi.conflict.currentVanaTimestamp(), 60)
        xi.conflict.startSignup(conflict)

        local herald = xi.conflict.getHeraldEntity(zone)
        assert(herald, 'setup: Jugner Forest should spawn a Herald')
        assert(herald:getStatus() == xi.status.NORMAL, 'setup: the Herald should be posted')

        local rooks = xi.conflict.getRookEntities(zone)
        for _, rook in ipairs(rooks) do
            rook:setStatus(xi.status.NORMAL)
        end

        -- An ad-hoc replacement posts nothing of its own.
        startAdHocMatch(xi.conflict.currentVanaTimestamp(), 60)

        assert(herald:getStatus() == xi.status.DISAPPEAR, 'the Herald should be hidden')
        for _, rook in ipairs(rooks) do
            assert(rook:getStatus() == xi.status.DISAPPEAR, 'the rooks should be hidden')
        end
    end)

    it('leaves an ad-hoc match alone', function()
        local conflict = startAdHocMatch(xi.conflict.currentVanaTimestamp(), minutesPerDay)

        xi.test.world:skipTime(vanaMinutesInSeconds(60) + 5)
        xi.test.world:tick(xi.tick.ZONE)

        -- No sign-up timeline was scheduled, so nothing moved the state on its own.
        assert(conflict:getState() == xi.conflictState.SETUP, 'an ad-hoc match should not run the sign-up flow')
    end)

    -- The line-up places each player with the cutscene, in thousandths of a yalm.
    it('lines each side up beside the Herald, apart from the other side', function()
        local p2 = xi.test.world:spawnPlayer({
            zone  = xi.zone.JUGNER_FOREST,
            job   = xi.job.WAR,
            level = 75,
        })

        local conflict = startAdHocMatch(xi.conflict.currentVanaTimestamp(), minutesPerDay)
        conflict:addPlayer(player, 0)
        conflict:addPlayer(p2, 1)

        local heraldPos = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).herald.pos

        player.packets:clear()
        p2.packets:clear()

        xi.conflict.setupLineupTimeline(conflict, xi.conflict.currentVanaTimestamp())
        xi.test.world:skipTime(6)
        xi.test.world:tick(xi.tick.ZONE)

        local spots = {}
        for idx, entrant in ipairs({ player, p2 }) do
            local params = packetReader.lastEventStart(entrant).params
            local x      = params[0] >= 0x80000000 and params[0] - 0x100000000 or params[0]
            local z      = params[1] >= 0x80000000 and params[1] - 0x100000000 or params[1]

            spots[idx] = { x = x / 1000, z = z / 1000 }

            local fromHerald = math.sqrt((spots[idx].x - heraldPos.x) ^ 2 + (spots[idx].z - heraldPos.z) ^ 2)
            assert(fromHerald < 4, string.format('player %d was lined up %.1f yalms from the Herald', idx, fromHerald))
        end

        local apart = math.sqrt((spots[1].x - spots[2].x) ^ 2 + (spots[1].z - spots[2].z) ^ 2)
        assert(apart > 2, string.format('the two sides were lined up %.1f yalms apart', apart))

        xi.conflict.releaseLinedUpPlayers(conflict)
    end)
end)
