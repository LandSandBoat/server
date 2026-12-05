-----------------------------------
-- The Conflict (Ballista) match schedule: what happens, and when.
-----------------------------------
require('scripts/globals/pathfind')
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/core')
require('scripts/globals/conflict/pursuivant')
require('scripts/globals/conflict/rook')
require('scripts/globals/conflict/utils')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

local function walkHerald(herald, pos)
    herald:setBaseSpeed(13)
    herald:pathTo(pos.x, pos.y, pos.z, bit.bor(xi.path.flag.SCRIPT, xi.path.flag.SLIDE))
end

-- Ends the line-up cutscene for everyone it is still holding.
local function releaseLinedUpPlayers(conflict)
    for _, player in pairs(conflict:getPlayers()) do
        if player:getLocalVar('[Conflict]InEvent') == 1 then
            player:release()
            player:setLocalVar('[Conflict]InEvent', 0)
        end
    end
end

-- Awards a round to the side ahead and announces the score. bonusNation, set for the final round
-- only, is the high scorer's nation, which takes two points if it wins.
local function awardRound(conflict, zoneInfo, round, bonusNation)
    local nation1, nation2 = conflict:getTeamNations()
    local score1, score2   = conflict:getTeamScores()
    if score1 == score2 then
        xi.conflict.messageSpecial(conflict, zoneInfo.text.END_MATCH_SCORE_0P, round, score1, score2)
        return
    end

    local winningTeam   = score1 > score2 and 0 or 1
    local winningNation = score1 > score2 and nation1 or nation2
    if winningNation == bonusNation then
        xi.conflict.messageSpecial(conflict, zoneInfo.text.END_MATCH_SCORE_2P, round, score1, score2, winningNation)
        conflict:addTeamRoundWon(winningTeam, 2)
    else
        xi.conflict.messageSpecial(conflict, zoneInfo.text.END_MATCH_SCORE_1P, round, score1, score2, winningNation)
        conflict:addTeamRoundWon(winningTeam)
    end
end

xi.conflict.startSignup = function(conflict)
    -- An ad-hoc match can be started outside a Ballista zone, where there is no Herald to post.
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    local herald   = xi.conflict.getHeraldEntity(conflict:getZone())

    if zoneInfo and herald then
        local heraldPos = zoneInfo.herald.pos

        herald:setPos(heraldPos.x, heraldPos.y, heraldPos.z, heraldPos.rot)
        herald:setStatus(xi.status.NORMAL)
    end

    conflict:setState(xi.conflictState.SIGN_UP)
end

-- The lines the Herald calls out while sign-ups are open: one per nation, plus the guest line
-- once guest entry opens.
local function getHeraldMessages(conflict, zoneInfo)
    local signupState = conflict:getSignupState()
    if signupState == xi.conflictSignupState.TEMPORARY then
        return { zoneInfo.text.NOW_ACCEPTING_TEMP }
    end

    local nations = {}
    nations[0], nations[1] = conflict:getTeamNations()

    local allowances = xi.conflict.getTeamEntryAllowances(conflict)
    local messages   = {}

    for i = 0, 1 do
        if
            allowances[i] == xi.conflict.entryAllowance.RESTRICTED_START or
            allowances[i] == xi.conflict.entryAllowance.RESTRICTED_DIFF
        then
            messages[#messages + 1] = zoneInfo.text.ENTRY_INFLUX_OFFSET + nations[i]
        elseif allowances[i] == xi.conflict.entryAllowance.FULL then
            messages[#messages + 1] = zoneInfo.text.MAX_ENTRIES_OFFSET + nations[i]
        else
            messages[#messages + 1] = zoneInfo.text.NOW_ACCEPTING_OFFSET + nations[i]
        end
    end

    if signupState == xi.conflictSignupState.GUEST then
        -- The three nations are 0, 1 and 2, so the one not competing is what is left of their sum.
        local guestNation = 3 - nations[0] - nations[1]
        messages[#messages + 1] = zoneInfo.text.NOW_ACCEPTING_GUEST_OFFSET + guestNation
    end

    return messages
end

-- An ad-hoc match, the kind a script or a GM command starts, skips straight to play and schedules
-- nothing. A scheduled one runs the full Herald sign-up.
xi.conflict.setupConflict = function(conflict, isScheduled)
    if not isScheduled then
        return
    end

    local zone     = conflict:getZone()
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    local herald   = xi.conflict.getHeraldEntity(zone)

    -- Every event below is the Herald speaking, up to twelve Vana'diel hours from now.
    if not zone or not zoneInfo or not herald then
        return
    end

    local timeline = conflict:getTimelineAt(conflict:getStartTime())

    -- Sign-up starts 12 hours before start
    timeline:addVanaTime(-12, 0)
    timeline:addImportantEvent(function()
        xi.conflict.startSignup(conflict)
        conflict:setSignupState(xi.conflictSignupState.NATIONS)
    end)

    local nation1, nation2 = conflict:getTeamNations()

    -- A zone-wide Herald announcement every 2 Vana'diel hours until the match is prepared.
    local teamsOffset = xi.conflict.teamsOffsetLookup[nation1 + nation2]
    timeline:addRepeatingEvent({ vanaHours = 2 }, function()
        if conflict:getState() >= xi.conflictState.PREPARING then
            return true
        end

        xi.conflict.zoneAnnouncement(zone, herald, zoneInfo.text.BALLISTA_ANNOUNCEMENT)
        xi.conflict.zoneAnnouncement(zone, herald, zoneInfo.text.BALLISTA_ANNOUNCEMENT + teamsOffset)
    end)

    -- The Herald calls out the entry state every 30 Vana'diel minutes until the match is prepared.
    timeline:addRepeatingEvent({ vanaMinutes = 30 }, function()
        if conflict:getState() >= xi.conflictState.PREPARING then
            return true
        end

        local messages = getHeraldMessages(conflict, zoneInfo)
        for i = 1, #messages do
            herald:messageText(herald, messages[i])
        end
    end)

    -- Guests can enter at 16:00 in-game time
    timeline:addVanaTime(4, 0):addImportantEvent(function()
        conflict:setSignupState(xi.conflictSignupState.GUEST)
    end)

    -- Temporary entry starts at 18:00 in-game time
    timeline:addVanaTime(2, 0):addImportantEvent(function()
        conflict:setSignupState(xi.conflictSignupState.TEMPORARY)
    end)

    -- Line-up starts at 22:00 in-game time
    timeline:addVanaTime(4, 0)

    -- Warn of entry closing from 60 seconds before, every 15 seconds.
    timeline:offsetSeconds(-60):addRepeatingEvent({ seconds = 15, times = 4 }, function()
        herald:messageText(herald, zoneInfo.text.ENTRY_PERIOD_ENDS_SOON)
    end)

    -- Just before the line-up, check whether the match can start.
    timeline:resetOffset()
    local lineupTime = timeline:getTimestamp()
    timeline:addImportantEvent(function()
        if xi.conflict.tryConfiguringMatch(conflict) then
            xi.conflict.setupActiveBallistaTimeline(conflict, lineupTime)
        else
            xi.conflict.zoneAnnouncement(zone, xi.conflict.getAnnouncerEntity(zone), zoneInfo.text.MATCH_CANCELLED)
            xi.conflict.messageText(conflict, herald, zoneInfo.text.PARTING_GIFT_CANCELLED, { showName = true })
        end
    end)
end

xi.conflict.setupActiveBallistaTimeline = function(conflict, lineupTimestamp)
    conflict:setSignupState(xi.conflictSignupState.FILL)
    conflict:cleanTimeline()

    xi.conflict.setupLineupTimeline(conflict, lineupTimestamp)
    xi.conflict.setupBallistaMatchTimeline(conflict)
    xi.conflict.rook.setup(conflict)
    xi.conflict.pursuivant.field.setup(conflict)
end

xi.conflict.setupLineupTimeline = function(conflict, timestamp)
    local zone     = conflict:getZone()
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    local herald   = xi.conflict.getHeraldEntity(zone)

    -- The Herald walks out, speaks, and closes the match, so the whole ceremony needs one.
    if not zone or not zoneInfo or not herald then
        return
    end

    local timeline  = conflict:getTimelineAt(timestamp)
    local heraldPos = zoneInfo.herald.pos
    local speechPos = xi.conflict.offsetPos(heraldPos, 3, heraldPos.rot)

    -- Start line-up speech
    timeline:addImportantEvent(function()
        herald:setLocalVar('GivingSpeech', 1)
        herald:initNpcAi()
        walkHerald(herald, speechPos)
    end)

    timeline:offsetSeconds(4):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.LINE_UP)
    end)

    timeline:offsetSeconds(1):addEvent(function()
        local players1, players2 = conflict:getTeamPlayers()
        for idx, player in ipairs(players1) do
            xi.conflict.lineupPlayer(player, zoneInfo, 0, idx - 1)
        end

        for idx, player in ipairs(players2) do
            xi.conflict.lineupPlayer(player, zoneInfo, 1, idx - 1)
        end
    end)

    timeline:offsetSeconds(5):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.I_WILL_BE_SERVING)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        herald:setRotation((heraldPos.rot - 48) % 256)
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.LEVEL_RESTRICTION, conflict:getLevelCap() / 10)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.ALL_LINKSHELLS_UNEQUIPPED)
    end)

    local nation1, nation2 = conflict:getTeamNations()
    timeline:offsetSeconds(5):addEvent(function()
        herald:setRotation((heraldPos.rot + 48) % 256)
        local members1, members2 = conflict:getTeamCounts()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.TODAYS_MATCH_WILL_PIT, nation1, nation2, members1, members2)
        local winnings1, winnings2 = conflict:getTeamWinnings()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.IF_IS_VICTORIOUS, nation1, nation2, winnings1, winnings2)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.RULES_OF_BALLISTA)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.DO_NOT_FORGET, conflict:getRookCount())
    end)

    timeline:offsetSeconds(5):addEvent(function()
        herald:setRotation((heraldPos.rot - 64) % 256)
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.OATH_OF_FAIR_PLAY, nation1)
    end)

    timeline:offsetSeconds(20):addEvent(function()
        herald:setRotation((heraldPos.rot + 64) % 256)
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.READ_NATION_OATH, nation2)
    end)

    timeline:offsetSeconds(20):addEvent(function()
        walkHerald(herald, heraldPos)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        herald:setPos(heraldPos.x, heraldPos.y, heraldPos.z, heraldPos.rot)
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.REMEMBER_BALLISTA_EXERCISE)
    end)

    timeline:offsetSeconds(15):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.MAY_THE_BEST_SIDE_WIN)
    end)

    timeline:offsetSeconds(10):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.WE_HAVE_GATHERED)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        herald:setLocalVar('GivingSpeech', 0)
        releaseLinedUpPlayers(conflict)
        conflict:setLevelRestrictionEnabled(true)
    end)
end

xi.conflict.setupBallistaMatchTimeline = function(conflict)
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if not zoneInfo then
        return
    end

    local timeline = conflict:getTimelineAt(conflict:getStartTime())

    for _, secondsLeft in ipairs({ 240, 180, 120, 60, 30, 15 }) do
        timeline:resetOffset():offsetSeconds(-secondsLeft):addSkippableEvent(function()
            xi.conflict.messageSpecial(conflict, zoneInfo.text.SECONDS_UNTIL_START, secondsLeft)
        end)
    end

    timeline:resetOffset()
    timeline:addVanaMinutes(-45):addSkippableEvent(function()
        xi.conflict.messageSpecial(conflict, zoneInfo.text.PLAYER_INVISIBLE_SNEAK)
    end)

    timeline:offsetSeconds(10):addEvent(function()
        xi.conflict.giveInvisibleSneak(conflict)
    end)

    if conflict:getType() == xi.conflictType.BEST_OF_THREE then
        xi.conflict.setupBestOfThreeTimeline(conflict)
    else
        xi.conflict.setupAllOrNothingTimeline(conflict)
    end
end

xi.conflict.setupAllOrNothingTimeline = function(conflict)
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if not zoneInfo then
        return
    end

    local announcer = xi.conflict.getAnnouncerEntity(conflict:getZone())
    local startTime = conflict:getStartTime()
    local timeline  = conflict:getTimelineAt(startTime)

    timeline:addImportantEvent(function()
        conflict:setState(xi.conflictState.ACTIVE)
        xi.conflict.zoneAnnouncement(conflict:getZone(), announcer, zoneInfo.text.LET_THE_GAMES_BEGIN)
        xi.conflict.animation(conflict, xi.conflict.playerAnimation.MATCH_START, 0)
        conflict:setCombatEnabled(true)
        xi.conflict.removeInvisibleSneak(conflict)
    end)

    local endTime      = conflict:getEndTime()
    local endTimeEpoch = xi.conflict.toGameEpoch(endTime)

    local function announceEnd()
        if conflict:getState() > xi.conflictState.ACTIVE then
            return true
        end

        xi.conflict.messageSpecial(conflict, zoneInfo.text.MATCH_ENDS_AT, endTimeEpoch)
        local highScorer = conflict:getHighScorer()
        if highScorer then
            xi.conflict.messageSpecial(conflict, zoneInfo.text.HIGHSCORER, highScorer:getTeamNation(), highScorer:getTotalScoredPetras())
        end
    end

    -- The end and the high scorer are announced at a slower cadence until the final stretch.
    local finalStretch  = math.max(startTime, endTime - 8 * 60)
    local earlyAnnounce = math.ceil((finalStretch - startTime) / 120)

    if earlyAnnounce > 0 then
        timeline:addRepeatingEvent({ vanaHours = 2, times = earlyAnnounce }, announceEnd)
    end

    timeline:setTimestamp(finalStretch):addRepeatingEvent({ vanaMinutes = 30, times = math.floor((endTime - finalStretch) / 30) }, announceEnd)

    timeline:setTimestamp(endTime):addEvent(function()
        -- A recovered match replays a past-due end, so the state guards the award and the conclusion.
        if conflict:getState() > xi.conflictState.ACTIVE then
            return
        end

        local score1, score2 = conflict:getTeamScores()
        if score1 ~= score2 then
            conflict:addTeamRoundWon(score1 > score2 and 0 or 1)
        end

        conflict:setCombatEnabled(false)
        xi.conflict.setRookVisibility(conflict, false)
        xi.conflict.setupConclusionTimeline(conflict)
    end)
end

xi.conflict.setupBestOfThreeTimeline = function(conflict)
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if not zoneInfo then
        return
    end

    local announcer = xi.conflict.getAnnouncerEntity(conflict:getZone())
    local startTime = conflict:getStartTime()
    local timeline  = conflict:getTimelineAt(startTime)

    timeline:addImportantEvent(function()
        conflict:setState(xi.conflictState.ACTIVE)
        xi.conflict.zoneAnnouncement(conflict:getZone(), announcer, zoneInfo.text.LET_THE_GAMES_BEGIN)
    end)

    -- Three rounds with a pause between each fill the match window.
    local pauseMinutes = 40
    local endTime      = conflict:getEndTime()
    local gameLength   = endTime - startTime

    -- Whole minutes, since these become uint32 timestamps and a fraction would drift the rounds.
    local matchLength = math.floor((gameLength - 2 * pauseMinutes) / 3)

    for currentMatch = 1, 3 do
        local currentMatchEnd      = endTime - matchLength * (3 - currentMatch) - pauseMinutes * (3 - currentMatch)
        local currentMatchStart    = currentMatchEnd - matchLength
        local currentMatchEndEpoch = xi.conflict.toGameEpoch(currentMatchEnd)

        timeline:setTimestamp(currentMatchStart)

        -- Announce the next round during a break.
        if currentMatch > 1 then
            local startEpoch = xi.conflict.toGameEpoch(currentMatchStart)
            for _ = 1, 2 do
                timeline:offsetSeconds(-16)
                timeline:addSkippableEvent(function()
                    xi.conflict.messageSpecial(conflict, zoneInfo.text.MATCH_X_BEGINS_AT, currentMatch, startEpoch)
                end)
            end

            timeline:resetOffset()
        end

        timeline:addEvent(function()
            xi.conflict.messageSpecial(conflict, zoneInfo.text.LET_GAME_X_BEGIN, currentMatch)
            xi.conflict.animation(conflict, xi.conflict.playerAnimation.MATCH_START, 0)
            conflict:setPhase(currentMatch * 2 - 1)
            conflict:setCombatEnabled(true)
            xi.conflict.setRookVisibility(conflict, true)
            xi.conflict.removeInvisibleSneak(conflict)
        end)

        -- The round's end and the high scorer every 30 Vana'diel minutes, the first with the start.
        timeline:addRepeatingEvent({ vanaMinutes = 30, times = 1 + math.floor((currentMatchEnd - currentMatchStart) / 30) }, function()
            xi.conflict.messageSpecial(conflict, zoneInfo.text.MATCH_X_ENDS_AT, currentMatch, currentMatchEndEpoch)
            local highScorer = conflict:getHighScorer()
            if highScorer then
                xi.conflict.messageSpecial(conflict, zoneInfo.text.HIGHSCORER, highScorer:getTeamNation(), highScorer:getTotalScoredPetras())
            end
        end)

        timeline:setTimestamp(currentMatchEnd)
        timeline:addImportantEvent(function()
            conflict:setCombatEnabled(false)
            xi.conflict.setRookVisibility(conflict, false)
        end)

        if currentMatch < 3 then
            timeline:addEvent(function()
                -- A recovered match replays a past-due round end, and only the award would repeat.
                if conflict:getPhase() >= currentMatch * 2 then
                    return
                end

                awardRound(conflict, zoneInfo, currentMatch)
                conflict:setPhase(currentMatch * 2)

                local nation1, nation2 = conflict:getTeamNations()
                local rounds1, rounds2 = conflict:getTeamRounds()
                xi.conflict.messageSpecial(conflict, zoneInfo.text.MATCH_TOTAL, nation1, nation2, rounds1, rounds2)
                xi.conflict.giveInvisibleSneak(conflict)
            end)
        else
            timeline:addEvent(function()
                -- The final round sets no phase, so the state guards a replay: the conclusion raises it.
                if conflict:getState() > xi.conflictState.ACTIVE then
                    return
                end

                local highScorer = conflict:getHighScorer()
                awardRound(conflict, zoneInfo, currentMatch, highScorer and highScorer:getTeamNation())
                xi.conflict.setupConclusionTimeline(conflict)
            end)
        end
    end
end

xi.conflict.setupConclusionTimeline = function(conflict)
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if not zoneInfo then
        return
    end

    local zone   = conflict:getZone()
    local herald = xi.conflict.getHeraldEntity(zone)

    -- The match still ends and pays out without its Herald, just with no ceremony.
    if not herald then
        conflict:setState(xi.conflictState.POST_GAME)
        return
    end

    local announcer = xi.conflict.getAnnouncerEntity(zone)

    local heraldPos = zoneInfo.herald.pos
    local speechPos = xi.conflict.offsetPos(heraldPos, 3, heraldPos.rot)

    local timeline = conflict:getTimelineAt(conflict:getEndTime())

    local isBestOfThree    = conflict:getType() == xi.conflictType.BEST_OF_THREE
    local nation1, nation2 = conflict:getTeamNations()

    local winningNation      = -1
    local losingNation       = -1
    local partingGiftMessage = zoneInfo.text.PARTING_GIFT_WIN

    timeline:addImportantEvent(function()
        local score1, score2 = conflict:getTeamScores()
        if isBestOfThree then
            score1, score2 = conflict:getTeamRounds()
        end

        local players1, players2 = conflict:getTeamPlayers()

        local winners = {}
        local losers  = {}
        if score1 > score2 then
            winningNation = nation1
            losingNation  = nation2
            winners       = players1
            losers        = players2
        elseif score2 > score1 then
            winningNation = nation2
            losingNation  = nation1
            winners       = players2
            losers        = players1
        end

        for _, player in pairs(winners) do
            player:messageSpecial(zoneInfo.text.FINAL_SCORE_WIN, winningNation, losingNation, score1, score2)
            player:independentAnimation(player, xi.conflict.playerAnimation.VICTORY, 0)
        end

        for _, player in pairs(losers) do
            player:messageSpecial(zoneInfo.text.FINAL_SCORE_LOSE, winningNation, losingNation, score1, score2)
            player:independentAnimation(player, xi.conflict.playerAnimation.DEFEAT, 0)
        end

        xi.conflict.zoneAnnouncement(zone, announcer, zoneInfo.text.TIME_HAS_EXPIRED)
        if winningNation ~= -1 then
            xi.conflict.zoneAnnouncement(zone, announcer, zoneInfo.text.IS_VICTORIOUS_OFFSET + winningNation)
        else
            partingGiftMessage = zoneInfo.text.PARTING_GIFT_DRAW
            -- TODO: Capture needed. The announcer may call a draw too.
            xi.conflict.zoneAnnouncement(zone, herald, zoneInfo.text.FINAL_SCORE_DRAW)
        end

        -- Update state and start Herald ending sequence
        conflict:setState(xi.conflictState.POST_GAME)

        herald:setLocalVar('GivingSpeech', 1)
        herald:initNpcAi()
        walkHerald(herald, speechPos)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        local players1, players2 = conflict:getTeamPlayers()
        local results            = { highScorer = conflict:getHighScorer() }
        for idx, player in ipairs(players1) do
            xi.conflict.lineupPlayer(player, zoneInfo, 0, idx - 1, results)
        end

        for idx, player in ipairs(players2) do
            xi.conflict.lineupPlayer(player, zoneInfo, 1, idx - 1, results)
        end
    end)

    timeline:offsetSeconds(4):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.MEMBERS_LINE_UP)
    end)

    timeline:offsetSeconds(10):addEvent(function()
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.SALUTE)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        herald:sendEmote(herald, xi.emote.BOW, xi.emoteMode.MOTION)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        local rotationSign = winningNation == nation2 and 1 or -1
        herald:setRotation((heraldPos.rot + 48 * rotationSign) % 256)
        if winningNation ~= -1 then
            xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.VICTORY_CRY, winningNation)
        else
            xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.NO_VICTOR)
        end
    end)

    timeline:offsetSeconds(10):addEvent(function()
        local rotationSign = losingNation == nation1 and -1 or 1
        herald:setRotation((heraldPos.rot + 48 * rotationSign) % 256)
        if losingNation ~= -1 then
            xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.PONDER_DEFEAT, losingNation)
        else
            xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.REFLECT_STRATEGY)
        end
    end)

    timeline:offsetSeconds(10):addEvent(function()
        herald:setRotation(heraldPos.rot)
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.BRING_US_TOGETHER)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        herald:sendEmote(herald, xi.emote.CLAP, xi.emoteMode.MOTION)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        walkHerald(herald, heraldPos)
    end)

    timeline:offsetSeconds(5):addEvent(function()
        herald:setPos(heraldPos.x, heraldPos.y, heraldPos.z, heraldPos.rot)
        xi.conflict.entityMessageSpecial(conflict, herald, zoneInfo.text.DISMISSED)
        xi.conflict.messageText(conflict, herald, partingGiftMessage, { showName = true })

        herald:setLocalVar('GivingSpeech', 0)
        releaseLinedUpPlayers(conflict)
    end)

    -- Remind everyone to collect a reward, until every entry is finalised.
    timeline:resetOffset():offsetSeconds(2 * 60)
    timeline:addRepeatingEvent({ minutes = 2 }, function()
        if #conflict:getEntries() == 0 then
            return true
        end

        xi.conflict.messageText(conflict, herald, partingGiftMessage, { showName = true, alwaysShow = false })
    end)
end
