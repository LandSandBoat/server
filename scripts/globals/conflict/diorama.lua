-----------------------------------
-- Conflict (Ballista) in Diorama Abdhaljs-Ghelsba: private matches run by a Master of Ceremonies
-- (MC). The MC sets the rules at the Herald, opens entries and starts each match. The reservation
-- that opens a session belongs to Tillecoe in Ru'Lude Gardens, and calls openSession.
-----------------------------------
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/core')
require('scripts/globals/conflict/rook')
require('scripts/globals/conflict/utils')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}
xi.conflict.diorama = xi.conflict.diorama or {}

-- The match's team indices, and the index every [Wyverns/Griffons] string takes.
xi.conflict.diorama.team =
{
    WYVERNS  = 0,
    GRIFFONS = 1,
}

-- The Herald's status line: [ /setting/entries/briefing/match/cancelled/ended].
xi.conflict.diorama.phase =
{
    NONE      = 0,
    SETTING   = 1,
    ENTRY     = 2,
    BRIEFING  = 3,
    MATCH     = 4,
    CANCELLED = 5,
    ENDED     = 6,
}

xi.conflict.diorama.entryType =
{
    FREE         = 0,
    OPEN         = 1,
    AUTO_BALANCE = 2,
    SHUFFLE      = 3,
}

-- Rooks A to D, as bits of a mask, in spawn order.
xi.conflict.diorama.rook =
{
    A = 1,
    B = 2,
    C = 4,
    D = 8,
}

xi.conflict.diorama.ruleError =
{
    NONE                  = 0,
    UNKNOWN_VALUE         = 1,
    LOCKED                = 2, -- Rules change only while the MC is setting them.
    MINIMUM_ABOVE_CAP     = 3,
    CALLED_GAME_NEEDS_AON = 4,
}

-- The last match, as the Herald reports it.
xi.conflict.diorama.result =
{
    NONE     = 0,
    WYVERNS  = 1,
    GRIFFONS = 2,
    DRAW     = 3,
}

xi.conflict.diorama.entryResult =
{
    ACCEPTED        = 0,
    MOVED           = 1, -- Open entry put them on the smaller side.
    CLOSED          = 2,
    ALREADY_ENTERED = 3,
    LEVEL_TOO_LOW   = 4,
    SIDE_FULL       = 5,
    REFUSED         = 6,
}

-- Every value each Herald menu offers, in menu order.
xi.conflict.diorama.choices =
{
    entryType            =
    {
        xi.conflict.diorama.entryType.FREE,
        xi.conflict.diorama.entryType.OPEN,
        xi.conflict.diorama.entryType.AUTO_BALANCE,
        xi.conflict.diorama.entryType.SHUFFLE,
    },
    entryCancel          = { false, true },
    midMatchEntry        = { false, true },
    minimumLevel         = { 0, 10, 20, 30, 40, 50, 60, 75 },
    supportJob           = { false, true },
    briefingSeconds      = { 60, 180, 300 },
    matchSeconds         = { 600, 900, 1200, 1800, 2700, 3456, 3600 },
    matchType            = { xi.conflictType.ALL_OR_NOTHING, xi.conflictType.BEST_OF_THREE },
    normalItems          = { false, true },
    tempItemCapacity     = { 10, 15, 20 },
    tempItemSelection    = { false, true },
    tempItemDistribution = { false, true },
    voucherExchange      = { false, true },
    petraSelection       = { false, true },
    fillQuarryHoles      = { true, false },
    scoringLimit         = { 1, 2, 3, 4, 5, 10, 15, 0 },
    calledGame           = { 0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100 },
    heraldSpot           = { 0, 1, 2, 3 },             -- A to D
    wyvernCamp           = { 0, 1, 2, 3, 4, 5, 6, 7 }, -- A to H
    griffonCamp          = { 0, 1, 2, 3, 4, 5, 6, 7 },
    rooks                = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 },
}

-- Each best of three round and the break after it, in seconds, by match length. JP wiki.
local bestOfThreeTimings =
{
    [ 600] = { round =  180, rest = 30 },
    [ 900] = { round =  260, rest = 60 },
    [1200] = { round =  360, rest = 60 },
    [1800] = { round =  540, rest = 90 },
    [2700] = { round =  840, rest = 90 },
    [3456] = { round = 1088, rest = 96 },
    [3600] = { round = 1140, rest = 90 },
}

-- The Herald's menus show no default. These follow the scheduled matches where they can, and pick
-- the stricter choice where they can't.
xi.conflict.diorama.defaultRules = function()
    return
    {
        entryType            = xi.conflict.diorama.entryType.FREE,
        entryCancel          = false,
        midMatchEntry        = false,
        minimumLevel         = 0,
        supportJob           = true,
        briefingSeconds      = 60,
        matchSeconds         = 1200,
        matchType            = xi.conflictType.ALL_OR_NOTHING,
        normalItems          = true,
        tempItemCapacity     = 10,
        tempItemSelection    = false,
        tempItemDistribution = false,
        voucherExchange      = false,
        petraSelection       = false,
        fillQuarryHoles      = false,
        scoringLimit         = 5,
        calledGame           = 0,
        -- The MC's default setting 2. Resetting the rules brings the Herald back to B.
        heraldSpot           = 1,
        wyvernCamp           = 1,
        griffonCamp          = 4,
        rooks                = xi.conflict.diorama.rook.B,
    }
end

xi.conflict.diorama.sessions = xi.conflict.diorama.sessions or {}

-- A reservation block runs two hours.
local reservationSeconds = 2 * 60 * 60

-- The Herald's posts A to D. x and z are the client's map markers, y where a Pursuivant lands you.
xi.conflict.diorama.heraldPosts =
{
    [0] = { x = -129.576, y = -20.128, z =  344.182, rot = 0 },
    [1] = { x = -203.652, y = -10.000, z =  252.509, rot = 3 },
    [2] = { x = -152.441, y =  -9.976, z =   64.558, rot = 0 },
    [3] = { x =    5.207, y =  -0.856, z =  -24.583, rot = 0 },
}

-- The line-up forms on the Herald, wherever the MC has put him.
xi.conflict.diorama.moveHerald = function(zone, spot)
    local post   = xi.conflict.diorama.heraldPosts[spot]
    local herald = xi.conflict.getHeraldEntity(zone)
    if herald then
        herald:setStatus(xi.status.NORMAL)
        herald:setPos(post.x, post.y, post.z, post.rot)
    end

    xi.conflict.getZoneInfo(zone:getID()).herald = { pos = post }
end

-- Called when a reservation starts. levelCap is printed on the redbook at reservation, 0 uncapped.
xi.conflict.diorama.openSession = function(zone, data)
    local session =
    {
        zoneId       = zone:getID(),
        mcId         = data.mcId,
        levelCap     = data.levelCap or 0,
        reservedFrom = data.reservedFrom or GetSystemTime(), -- Unix seconds.
        rules        = xi.conflict.diorama.defaultRules(),
        phase        = xi.conflict.diorama.phase.SETTING,
        roster       = {}, -- Character id to team index. Survives from one match to the next.
    }

    xi.conflict.diorama.sessions[session.zoneId] = session
    xi.conflict.diorama.moveHerald(zone, session.rules.heraldSpot)

    return session
end

-- The zone's session, or nil once its reservation block has run out. An expired session's match is
-- concluded and the session cleared.
xi.conflict.diorama.getSession = function(zoneId)
    local session = xi.conflict.diorama.sessions[zoneId]
    if
        not session or
        GetSystemTime() < session.reservedFrom + reservationSeconds
    then
        return session
    end

    xi.conflict.diorama.sessions[zoneId] = nil

    local zone     = GetZone(zoneId)
    local conflict = zone and zone:getConflict()
    if conflict then
        xi.conflict.diorama.conclude(session, conflict)
    end

    return nil
end

xi.conflict.diorama.setRule = function(session, name, value)
    local ruleError = xi.conflict.diorama.ruleError

    if session.phase ~= xi.conflict.diorama.phase.SETTING then
        return ruleError.LOCKED
    end

    if not utils.contains(value, xi.conflict.diorama.choices[name]) then
        return ruleError.UNKNOWN_VALUE
    end

    local rules = session.rules

    if
        name == 'minimumLevel' and
        session.levelCap ~= 0 and
        value > session.levelCap
    then
        return ruleError.MINIMUM_ABOVE_CAP
    end

    if
        name == 'calledGame' and
        value ~= 0 and
        rules.matchType ~= xi.conflictType.ALL_OR_NOTHING
    then
        return ruleError.CALLED_GAME_NEEDS_AON
    end

    if
        name == 'matchType' and
        value ~= xi.conflictType.ALL_OR_NOTHING and
        rules.calledGame ~= 0
    then
        return ruleError.CALLED_GAME_NEEDS_AON
    end

    rules[name] = value

    return ruleError.NONE
end

-- Seconds from the first round's start to each round's start and end.
xi.conflict.diorama.getRounds = function(rules)
    if rules.matchType ~= xi.conflictType.BEST_OF_THREE then
        return { { start = 0, finish = rules.matchSeconds } }
    end

    local timing = bestOfThreeTimings[rules.matchSeconds]
    local rounds = {}
    for round = 1, 3 do
        local start = (round - 1) * (timing.round + timing.rest)
        rounds[round] = { start = start, finish = start + timing.round }
    end

    return rounds
end

-- Opens entries: the match exists from here, so the engine holds the entries.
xi.conflict.diorama.openEntries = function(session)
    local zone = GetZone(session.zoneId)
    if
        not zone or
        session.phase ~= xi.conflict.diorama.phase.SETTING
    then
        return false
    end

    local rules = session.rules

    local isCreated = zone:initializeConflict({
        team1             = xi.allegiance.WYVERNS,
        team2             = xi.allegiance.GRIFFONS,
        type              = rules.matchType,
        levelCap          = session.levelCap,
        restrictItems     = not rules.normalItems,
        tempItemSize      = rules.tempItemCapacity,
        initialTempItems  = rules.tempItemDistribution,
        maxPetrasPerScore = rules.scoringLimit,
        paysRewards       = false,
        -- Longer than any reservation, so the match is never cleaned up under the MC.
        length            = 2 * xi.conflict.vanaTime.MINUTES_PER_DAY,
    })

    if not isCreated then
        return false
    end

    local conflict = zone:getConflict()
    if not conflict then
        return false
    end

    local isTemporary =
        rules.entryType == xi.conflict.diorama.entryType.AUTO_BALANCE or
        rules.entryType == xi.conflict.diorama.entryType.SHUFFLE

    conflict:setSignupState(isTemporary and xi.conflictSignupState.TEMPORARY or xi.conflictSignupState.NATIONS)

    session.phase = xi.conflict.diorama.phase.ENTRY

    -- Players registered for an earlier match keep their side.
    for charId, teamIdx in pairs(session.roster) do
        local player = GetPlayerByID(charId)
        if
            player and
            player:getZoneID() == session.zoneId
        then
            conflict:addPlayer(player, teamIdx)
        else
            session.roster[charId] = nil
        end
    end

    return true
end

-- side is a team index, or nil for either side.
xi.conflict.diorama.apply = function(session, player, side)
    local result   = xi.conflict.diorama.entryResult
    local phase    = xi.conflict.diorama.phase
    local rules    = session.rules
    local zone     = GetZone(session.zoneId)
    local conflict = zone and zone:getConflict()

    local isOpen =
        session.phase == phase.ENTRY or
        session.phase == phase.MATCH and rules.midMatchEntry

    if
        not conflict or
        not isOpen
    then
        return result.CLOSED
    end

    if player:getConflictEntry() then
        return result.ALREADY_ENTERED
    end

    if player:getMainLvl() < rules.minimumLevel then
        return result.LEVEL_TOO_LOW
    end

    local counts = {}
    counts[0], counts[1] = conflict:getTeamCounts()

    local smallerSide = counts[0] <= counts[1] and 0 or 1
    local teamIdx     = side or smallerSide
    local outcome     = result.ACCEPTED

    if
        side and
        counts[side] > counts[1 - side]
    then
        if rules.entryType == xi.conflict.diorama.entryType.FREE then
            return result.SIDE_FULL
        end

        if rules.entryType == xi.conflict.diorama.entryType.OPEN then
            teamIdx = 1 - side
            outcome = result.MOVED
        end
    end

    if counts[teamIdx] >= xi.conflict.maxTeamMembers then
        return result.SIDE_FULL
    end

    if not conflict:addPlayer(player, teamIdx) then
        return result.REFUSED
    end

    session.roster[player:getID()] = teamIdx

    return outcome
end

xi.conflict.diorama.cancelEntry = function(session, player)
    local entry = player:getConflictEntry()
    if
        not entry or
        not session.rules.entryCancel
    then
        return false
    end

    if not entry:leave() then
        return false
    end

    session.roster[player:getID()] = nil

    return true
end

local function refreshRoster(session, conflict)
    session.roster = {}
    for _, entry in ipairs(conflict:getEntries()) do
        local player = entry:getPlayer()
        if player then
            session.roster[player:getID()] = entry:getTeamIndex()
        end
    end
end

xi.conflict.diorama.autoBalance = function(session)
    local zone     = GetZone(session.zoneId)
    local conflict = zone and zone:getConflict()
    if not conflict then
        return
    end

    xi.conflict.autoBalance(conflict:getEntries())
    refreshRoster(session, conflict)
end

-- Deals the temporary entries out to alternate sides in a random order.
xi.conflict.diorama.shuffle = function(session)
    local zone     = GetZone(session.zoneId)
    local conflict = zone and zone:getConflict()
    if not conflict then
        return
    end

    local entries = {}
    for _, entry in ipairs(conflict:getEntries()) do
        if entry:isTempEntry() then
            table.insert(entries, entry)
        end
    end

    for i = #entries, 2, -1 do
        local j = math.randomInt(1, i)
        entries[i], entries[j] = entries[j], entries[i]
    end

    for i, entry in ipairs(entries) do
        local teamIdx = (i - 1) % 2
        if entry:getTeamIndex() ~= teamIdx then
            entry:changeTeam(teamIdx)
        end
    end

    refreshRoster(session, conflict)
end

-- Lifts what a match put on its players and its zone.
local function clearMatchEffects(conflict)
    xi.conflict.releaseLinedUpPlayers(conflict)

    for _, player in pairs(conflict:getPlayers()) do
        player:delStatusEffect(xi.effect.SJ_RESTRICTION)
    end
end

xi.conflict.diorama.conclude = function(session, conflict)
    if conflict:getState() > xi.conflictState.ACTIVE then
        return
    end

    local zoneInfo = xi.conflict.getZoneInfo(session.zoneId)
    if not zoneInfo then
        return
    end

    conflict:setCombatEnabled(false)
    xi.conflict.setRookVisibility(conflict, false)
    conflict:cleanTimeline()
    clearMatchEffects(conflict)

    local isBestOfThree  = conflict:getType() == xi.conflictType.BEST_OF_THREE
    local score1, score2 = conflict:getTeamScores()
    if
        not isBestOfThree and
        score1 ~= score2
    then
        conflict:addTeamRoundWon(score1 > score2 and 0 or 1)
    end

    -- Match points decide it either way, so a walkover counts. Best of three shows them as the score.
    local rounds1, rounds2 = conflict:getTeamRounds()
    if isBestOfThree then
        score1, score2 = rounds1, rounds2
    end

    local players = {}
    players[0], players[1] = conflict:getTeamPlayers()

    xi.conflict.messageSpecial(conflict, zoneInfo.text.TIME_HAS_EXPIRED)

    if rounds1 == rounds2 then
        session.lastResult = xi.conflict.diorama.result.DRAW
        xi.conflict.messageSpecial(conflict, zoneInfo.text.FINAL_SCORE_DRAW)
    else
        local winner = rounds1 > rounds2 and 0 or 1
        local loser  = 1 - winner

        session.lastResult = winner == 0 and xi.conflict.diorama.result.WYVERNS or xi.conflict.diorama.result.GRIFFONS

        xi.conflict.messageSpecial(conflict, zoneInfo.text.IS_VICTORIOUS_DIO + winner)

        for _, player in pairs(players[winner]) do
            player:messageSpecial(zoneInfo.text.FINAL_SCORE_WIN_DIO, winner, loser, score1, score2)
            player:independentAnimation(player, xi.conflict.playerAnimation.VICTORY, 0)
        end

        for _, player in pairs(players[loser]) do
            player:messageSpecial(zoneInfo.text.FINAL_SCORE_LOSE_DIO, winner, loser, score1, score2)
            player:independentAnimation(player, xi.conflict.playerAnimation.DEFEAT, 0)
        end
    end

    -- The match pays no gil, Ballista Points or titles (paysRewards), so nothing is left to claim.
    conflict:setState(xi.conflictState.POST_GAME)
    session.phase = xi.conflict.diorama.phase.ENDED
end

-- Ends the match early once a called game lead is reached. Runs after every throw.
xi.conflict.diorama.onScore = function(conflict)
    local session = xi.conflict.diorama.getSession(conflict:getZoneID())
    if
        not session or
        session.rules.calledGame == 0
    then
        return
    end

    local score1, score2 = conflict:getTeamScores()
    if math.abs(score1 - score2) >= session.rules.calledGame then
        xi.conflict.diorama.conclude(session, conflict)
    end
end

xi.conflict.hooks[xi.zone.DIORAMA_ABDHALJS_GHELSBA] =
{
    onScore = xi.conflict.diorama.onScore,

    -- The MC can fill every hole. A GM's match here has no session.
    getQuarryMissChance = function(conflict, chance)
        local session = xi.conflict.diorama.getSession(conflict:getZoneID())
        if session and session.rules.fillQuarryHoles then
            return 0
        end

        return chance
    end,

    -- The MC picks the rooks by letter, for the match from its briefing on. 0 leaves the default.
    getRookMask = function(conflict)
        local session = xi.conflict.diorama.sessions[conflict:getZoneID()]
        if
            not session or
            session.phase ~= xi.conflict.diorama.phase.BRIEFING and
            session.phase ~= xi.conflict.diorama.phase.MATCH
        then
            return 0
        end

        return session.rules.rooks
    end,
}

-- Closes entries, runs the briefing, and plays the rounds. False when nobody has entered.
xi.conflict.diorama.startMatch = function(session)
    local zone = GetZone(session.zoneId)
    if not zone then
        return false
    end

    local conflict = zone:getConflict()
    local zoneInfo = xi.conflict.getZoneInfo(session.zoneId)
    local rules    = session.rules

    if
        not conflict or
        not zoneInfo or
        session.phase ~= xi.conflict.diorama.phase.ENTRY or
        #conflict:getEntries() == 0
    then
        return false
    end

    -- The rook mask is read off the phase, so the briefing starts before the rooks are counted.
    session.phase = xi.conflict.diorama.phase.BRIEFING

    local options =
    {
        skipAutoBalance = true,
        minTeamSize     = 0,
        rookCount       = #xi.conflict.getActiveRookIndices(conflict),
    }

    if not xi.conflict.tryConfiguringMatch(conflict, options) then
        session.phase = xi.conflict.diorama.phase.ENTRY
        return false
    end

    session.matchStart = GetSystemTime() + rules.briefingSeconds
    session.matchEnd   = session.matchStart + rules.matchSeconds

    local timeline = conflict:getTimelineAt(xi.conflict.currentVanaTimestamp())

    timeline:addImportantEvent(function()
        xi.conflict.messageSpecial(conflict, zoneInfo.text.LINE_UP)
        conflict:setLevelRestrictionEnabled(true)

        local players1, players2 = conflict:getTeamPlayers()
        for idx, player in ipairs(players1) do
            xi.conflict.lineupPlayer(player, zoneInfo, 0, idx - 1)
        end

        for idx, player in ipairs(players2) do
            xi.conflict.lineupPlayer(player, zoneInfo, 1, idx - 1)
        end

        if not rules.supportJob then
            for _, player in pairs(conflict:getPlayers()) do
                player:addStatusEffect(xi.effect.SJ_RESTRICTION, { duration = rules.briefingSeconds + rules.matchSeconds, origin = player })
            end
        end
    end)

    -- TODO: Capture needed. The field matches let the line-up go about 30 seconds in.
    timeline:offsetSeconds(math.min(30, rules.briefingSeconds)):addEvent(function()
        xi.conflict.releaseLinedUpPlayers(conflict)
    end)

    local rounds        = xi.conflict.diorama.getRounds(rules)
    local isBestOfThree = rules.matchType == xi.conflictType.BEST_OF_THREE
    local roundMessages =
    {
        DRAW       = zoneInfo.text.END_MATCH_SCORE_0P,
        ONE_POINT  = zoneInfo.text.END_MATCH_SCORE_1P_DIO,
        TWO_POINTS = zoneInfo.text.END_MATCH_SCORE_2P_DIO,
    }

    for round, window in ipairs(rounds) do
        timeline:resetOffset():offsetSeconds(rules.briefingSeconds + window.start)
        timeline:addImportantEvent(function()
            session.phase = xi.conflict.diorama.phase.MATCH

            if round == 1 then
                conflict:setState(xi.conflictState.ACTIVE)
                xi.conflict.messageSpecial(conflict, zoneInfo.text.LET_THE_GAMES_BEGIN)
            else
                xi.conflict.messageSpecial(conflict, zoneInfo.text.LET_GAME_X_BEGIN, round)
            end

            if isBestOfThree then
                conflict:setPhase(round * 2 - 1)
            end

            conflict:setCombatEnabled(true)
            xi.conflict.setRookVisibility(conflict, true)
            xi.conflict.forEachRook(conflict, xi.conflict.rook.emerge)
        end)

        timeline:resetOffset():offsetSeconds(rules.briefingSeconds + window.finish)

        if round < #rounds then
            timeline:addImportantEvent(function()
                if conflict:getState() > xi.conflictState.ACTIVE then
                    return
                end

                conflict:setCombatEnabled(false)
                xi.conflict.setRookVisibility(conflict, false)
                xi.conflict.awardRound(conflict, round, roundMessages)
                conflict:setPhase(round * 2)

                local rounds1, rounds2 = conflict:getTeamRounds()
                xi.conflict.messageSpecial(conflict, zoneInfo.text.MATCH_TOTAL_DIO, 0, 1, rounds1, rounds2)
            end)
        else
            timeline:addImportantEvent(function()
                if conflict:getState() > xi.conflictState.ACTIVE then
                    return
                end

                if isBestOfThree then
                    local highScorer = conflict:getHighScorer()
                    xi.conflict.awardRound(conflict, round, roundMessages, highScorer and highScorer:getTeamIndex())
                end

                xi.conflict.diorama.conclude(session, conflict)
            end)
        end
    end

    -- Checked as the first round starts, once mid-briefing discharges have settled.
    timeline:resetOffset():offsetSeconds(rules.briefingSeconds)
    timeline:addImportantEvent(function()
        local counts = {}
        counts[0], counts[1] = conflict:getTeamCounts()
        if counts[0] ~= 0 and counts[1] ~= 0 then
            return
        end

        -- A side with nobody on it loses the match point it can't play for. The lines name the
        -- empty side Griffons first, so they're indexed by the side that scores.
        if counts[0] == 0 and counts[1] == 0 then
            xi.conflict.messageSpecial(conflict, zoneInfo.text.NO_MEMBERS_EITHER_SIDE)
        else
            for teamIdx = 0, 1 do
                if counts[1 - teamIdx] == 0 then
                    xi.conflict.messageSpecial(conflict, zoneInfo.text.NO_MEMBERS_OFFSET + teamIdx)
                    conflict:addTeamRoundWon(teamIdx)
                end
            end
        end

        xi.conflict.diorama.conclude(session, conflict)
    end)

    return true
end

-- Stops the match and tallies it as it stands (Herald: "Stop match").
xi.conflict.diorama.stopMatch = function(session)
    local zone     = GetZone(session.zoneId)
    local conflict = zone and zone:getConflict()
    if
        not conflict or
        session.phase ~= xi.conflict.diorama.phase.MATCH
    then
        return false
    end

    xi.conflict.diorama.conclude(session, conflict)

    return true
end

-- Throws the match away and reopens entries with the same registrations (Herald: "Cancel match").
xi.conflict.diorama.cancelMatch = function(session)
    local phase = xi.conflict.diorama.phase
    if
        session.phase ~= phase.BRIEFING and
        session.phase ~= phase.MATCH
    then
        return false
    end

    local zone = GetZone(session.zoneId)
    if not zone then
        return false
    end

    local conflict = zone:getConflict()
    if not conflict then
        return false
    end

    local previousPhase = session.phase

    -- First, since reopening entries replaces the match and its players.
    clearMatchEffects(conflict)

    session.phase = phase.SETTING
    if not xi.conflict.diorama.openEntries(session) then
        -- A refused create may already have torn the old match down, and this handle with it.
        if zone:getConflict() then
            session.phase = previousPhase
        end

        return false
    end

    return true
end

-- Clears the last match and returns to the rules (Herald: "Prepare for the next match").
xi.conflict.diorama.prepareNextMatch = function(session)
    if session.phase ~= xi.conflict.diorama.phase.ENDED then
        return false
    end

    session.phase = xi.conflict.diorama.phase.SETTING

    return true
end
