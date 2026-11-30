-----------------------------------
-- Conflict (Ballista) core: team balancing, match configuration, line-up, gate breach and the
-- quarry events.
-----------------------------------
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/quarry')
require('scripts/globals/conflict/utils')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}

-- Three a side, per the JP wiki. Sign-ups stay restricted until both sides reach it.
local minimumTeamSize = 3

-- A match owns its zone from sign-up until play ends.
xi.conflict.isMatchUnderway = function(zone)
    local conflict = zone:getConflict()
    if not conflict then
        return false
    end

    local state = conflict:getState()

    return state >= xi.conflictState.SIGN_UP and state <= xi.conflictState.ACTIVE
end

xi.conflict.onConflictGateBreach = function(entry, timeline, shortGateBreach, alreadyHadGateBreach)
    local zoneInfo = xi.conflict.getZoneInfo(entry:getConflict():getZoneID())
    if not zoneInfo then
        return
    end

    local player = entry:getPlayer()
    if
        player and
        not alreadyHadGateBreach
    then
        player:messageSpecial(zoneInfo.text.GATE_BREACH_WILL_LAST, shortGateBreach and 3 or 7)

        -- Observed on retail: gaining Gate Breach hints at the rook, petras held or not. Only the
        -- earring's wearer gets hints, and the expiry brings none.
        if player:hasKeyItem(xi.keyItem.BALLISTA_EARRING) then
            player:messageSpecial(zoneInfo.text.THROW_PETRAS_INTO_ROOK)
        end
    end

    -- Observed on retail: two tiers, announced to the player as approximately 3 and 7 Earth minutes.
    timeline:addVanaMinutes((shortGateBreach and 1 or 2) * 90)
    timeline:addEvent(function()
        entry:removeGateBreach()
    end)

    -- The offsets accumulate, so these land 10 and then 30 seconds before the expiry above.
    timeline:offsetSeconds(-10):addEvent(function()
        local entrant = entry:getPlayer()
        if entrant then
            entrant:messageSpecial(zoneInfo.text.DISENGAGE_GATE_BREACH_IN_X, 10)
        end
    end)

    timeline:offsetSeconds(-20):addEvent(function()
        local entrant = entry:getPlayer()
        if entrant then
            entrant:messageSpecial(zoneInfo.text.DISENGAGE_GATE_BREACH_IN_X, 30)
        end
    end)
end

-- The replies the quarry find dialog sends. An exchange adds the chosen item's place to its base.
local findOption =
{
    KEEP          = 0,
    USE           = 2,
    EXCHANGE_BASE = 1000,
}

-- The quarry and throw prompts never move the player, so ignore the position the client sends back.
xi.conflict.onEventUpdate = function(player, csid, option, npc)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo then
        return
    end

    if
        csid == zoneInfo.events.ROOK_THROW or
        csid == zoneInfo.events.KEEP_TEMP_ITEM or
        csid == zoneInfo.events.KEEP_FIRST_PETRA
    then
        player:setLocalVar('noPosUpdate', 1)
    end
end

xi.conflict.onEventFinish = function(player, csid, option, npc)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    local entry    = player:getConflictEntry()
    if not zoneInfo or not entry then
        return
    end

    if csid == zoneInfo.events.KEEP_TEMP_ITEM then
        local itemId = player:getLocalVar(xi.conflict.localVar.QUARRY_ITEM_ID)
        player:setLocalVar(xi.conflict.localVar.QUARRY_ITEM_ID, 0)

        if not xi.conflict.canKeepFind(player) then
            return
        end

        if option == findOption.KEEP then
            if player:getFreeSlotsCount(xi.inv.TEMP_ITEMS) == 0 then
                player:messageSpecial(zoneInfo.text.FIND_BUT_THROW, itemId, 1)
            elseif player:hasItem(itemId, xi.inv.TEMP_ITEMS) then
                player:messageSpecial(zoneInfo.text.FIND_BUT_THROW, itemId, 2)
            else
                player:messageSpecial(zoneInfo.text.OBTAIN_TEMP_ITEM, itemId)
                player:addTempItem(itemId)
            end
        elseif option == findOption.USE then
            -- Using it needs a free temporary slot to hold it in first.
            if player:hasItem(itemId, xi.inv.TEMP_ITEMS) then
                player:messageSpecial(zoneInfo.text.FIND_BUT_THROW, itemId, 2)
            elseif player:getFreeSlotsCount(xi.inv.TEMP_ITEMS) > 0 then
                player:addTempItem(itemId)
                player:messageSpecial(zoneInfo.text.FIND_AND_USE, itemId)
                player:useTempItem(itemId)
            else
                player:messageSpecial(zoneInfo.text.FIND_BUT_THROW, itemId, 1)
            end
        elseif
            option >= findOption.EXCHANGE_BASE and
            option < findOption.EXCHANGE_BASE + 0xFFFF
        then
            -- TODO: The exchange stays off until it checks the swap was offered and keeps one of each.
            player:messageSpecial(zoneInfo.text.FIND_BUT_THROW, itemId, 1)
        else
            player:messageSpecial(zoneInfo.text.THROW_AWAY_ITEM, itemId)
        end
    elseif csid == zoneInfo.events.KEEP_FIRST_PETRA then
        -- An auto-raise or a round reset withdraws the offer while the prompt stays open.
        local offered = player:getLocalVar(xi.conflict.localVar.PETRA_OFFER) == 1
        player:setLocalVar(xi.conflict.localVar.PETRA_OFFER, 0)

        if
            not offered or
            not xi.conflict.canKeepFind(player) or
            player:isDead()
        then
            return
        end

        if option == 1 then
            player:messageSpecial(zoneInfo.text.OBTAIN_PETRA, 1, entry:addPetras(1))
        else
            player:messageSpecial(zoneInfo.text.THROW_AWAY_PETRA)
        end
    end
end

xi.conflict.onZoneIn = function(player)
    local entry = player:getConflictEntry()
    if not entry then
        return
    end

    local placeInTeam = entry:getIndex()
    if not placeInTeam then
        return
    end

    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo then
        return
    end

    local herald = xi.conflict.getHeraldEntity(player:getZone())
    if
        not herald or
        herald:getLocalVar(xi.conflict.localVar.GIVING_SPEECH) ~= 1
    then
        return
    end

    xi.conflict.lineupPlayer(player, zoneInfo, entry:getTeamIndex(), placeInTeam)
end

xi.conflict.teamSizeBalance = function(entries)
    local teamCounts  = { [0] = 0, [1] = 0 }
    local tempEntries = { [0] = {}, [1] = {} }
    for _, entry in ipairs(entries) do
        local teamIndex = entry:getTeamIndex()

        teamCounts[teamIndex] = teamCounts[teamIndex] + 1
        if entry:isTempEntry() then
            table.insert(tempEntries[teamIndex], entry)
        end
    end

    local teamSizeDiff = math.abs(teamCounts[0] - teamCounts[1])
    if teamSizeDiff > 1 then
        local biggestTeamIdx   = teamCounts[0] > teamCounts[1] and 0 or 1
        local biggestTeamTemps = tempEntries[biggestTeamIdx]
        for i = 1, teamSizeDiff / 2 do
            local idx = #biggestTeamTemps - i + 1
            if idx < 1 then
                break
            end

            biggestTeamTemps[idx]:changeTeam()
        end
    end
end

-- Secondary auto-balance metric: balance teams around similar jobs and roles.
-- TODO: Capture needed. The job-category balance comes from Eden, not retail.
local jobCategories =
{
    -- Main damage dealers
    { xi.job.WAR, xi.job.MNK, xi.job.DRK, xi.job.BST, xi.job.RNG, xi.job.SAM, xi.job.DRG },
    -- Secondary damage dealers
    { xi.job.THF, xi.job.PLD, xi.job.NIN, xi.job.PUP, xi.job.RUN },
    -- Mages
    { xi.job.RDM, xi.job.SCH, xi.job.BLM, xi.job.BLU },
    -- Support
    { xi.job.WHM, xi.job.BRD, xi.job.SMN, xi.job.COR, xi.job.DNC, xi.job.GEO },
}

local jobCategoryByJob = {}
for categoryId, jobs in ipairs(jobCategories) do
    for _, job in ipairs(jobs) do
        jobCategoryByJob[job] = categoryId
    end
end

xi.conflict.autoBalance = function(entries)
    local jobDiffs      = {}
    local categoryDiffs = {}
    for _, entry in ipairs(entries) do
        local job    = entry:getJob()
        local change = entry:getTeamIndex() == 0 and -1 or 1

        jobDiffs[job] = (jobDiffs[job] or 0) + change

        local category = jobCategoryByJob[job]
        categoryDiffs[category] = (categoryDiffs[category] or 0) + change
    end

    local movablePlayers = {}
    for _, entry in ipairs(entries) do
        if entry:isTempEntry() then
            movablePlayers[entry] =
            {
                team   = entry:getTeamIndex() + 1,
                job    = entry:getJob(),
                player = entry,
            }
        end
    end

    -- Each pass moves two players, so the entry count bounds it.
    for _ = 1, #entries do
        local bestSwaps = { { score = -100 }, { score = -100 } }

        for _, info in pairs(movablePlayers) do
            local scoreSign     = info.team == 1 and -1 or 1
            local jobScore      = math.abs(jobDiffs[info.job]) > 1 and math.floor(scoreSign * jobDiffs[info.job] / 2) * 100 or 0
            local categoryScore = scoreSign * categoryDiffs[jobCategoryByJob[info.job]]
            local score         = jobScore + categoryScore

            if score > bestSwaps[info.team].score then
                bestSwaps[info.team].score = score
                bestSwaps[info.team].info  = info
            end
        end

        if
            bestSwaps[1].score <= 0 or
            bestSwaps[2].score <= 0 or
            bestSwaps[1].score <= 1 and bestSwaps[2].score <= 1
        then
            break
        end

        for _, bestSwap in ipairs(bestSwaps) do
            bestSwap.info.player:changeTeam()
            bestSwap.info.team = 3 - bestSwap.info.team

            local change = bestSwap.info.team == 1 and -2 or 2
            jobDiffs[bestSwap.info.job] = jobDiffs[bestSwap.info.job] + change

            local category = jobCategoryByJob[bestSwap.info.job]
            categoryDiffs[category] = categoryDiffs[category] + change

            movablePlayers[bestSwap.info.player] = nil
        end
    end
end

xi.conflict.tryConfiguringMatch = function(conflict, options)
    -- A restart replays the line-up, which must not revive a match already called off.
    if conflict:getState() > xi.conflictState.ACTIVE then
        return false
    end

    if conflict:getMaxTeamSize() ~= 0 then
        return true
    end

    options = options or {}
    local rookCount = options.rookCount or conflict:getRookCount()

    if not options.skipAutoBalance then
        local entries = conflict:getEntries()
        xi.conflict.teamSizeBalance(entries)
        xi.conflict.autoBalance(entries)
    end

    local teamSize1, teamSize2 = conflict:getTeamCounts()

    local minTeamSize = options.minTeamSize or minimumTeamSize
    if teamSize1 < minTeamSize or teamSize2 < minTeamSize then
        conflict:setState(xi.conflictState.CANCELLED)
        return false
    end

    if rookCount == 0 then
        -- TODO: Capture needed. FFXIclopedia gives more rooks and moved camps from 41 players in total.
        rookCount = 1
    end

    conflict:configureGameSetup(math.max(teamSize1, teamSize2), rookCount)

    conflict:setState(xi.conflictState.PREPARING)
    return true
end

xi.conflict.cleanupConflict = function(conflict)
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if not zoneInfo then
        return
    end

    conflict:setCombatEnabled(false)

    local zone = conflict:getZone()

    local herald = xi.conflict.getHeraldEntity(zone)
    if herald then
        -- A speech cut short, or skipped by a recovery replay, leaves him off his post.
        local heraldPos = zoneInfo.herald.pos
        herald:clearPath()
        herald:setPos(heraldPos.x, heraldPos.y, heraldPos.z, heraldPos.rot)

        if not zoneInfo.keepsHerald then
            herald:setStatus(xi.status.DISAPPEAR)
            herald:resetLocalVars()
        end
    end

    for _, rook in ipairs(xi.conflict.getRookEntities(zone)) do
        rook:setStatus(xi.status.DISAPPEAR)
    end
end

xi.conflict.showGameHint = function(player)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    local entry    = player:getConflictEntry()
    if not zoneInfo or not entry then
        return
    end

    local msgId = zoneInfo.text.USE_QUARRY_FOR_PETRA
    if entry:getHeldPetras() > 0 then
        if entry:hasGateBreach() then
            msgId = zoneInfo.text.THROW_PETRAS_INTO_ROOK
        else
            msgId = zoneInfo.text.GET_GATE_BREACH
        end
    end

    player:messageSpecial(msgId)
end

xi.conflict.offsetPos = function(pos, distance, direction)
    local radians = direction * math.pi / 128
    return
    {
        x = pos.x + distance * math.cos(radians),
        y = pos.y,
        z = pos.z - distance * math.sin(radians),
    }
end

-- Ends the line-up cutscene for everyone it is still holding.
xi.conflict.releaseLinedUpPlayers = function(conflict)
    for _, player in pairs(conflict:getPlayers()) do
        if player:getLocalVar(xi.conflict.localVar.IN_EVENT) == 1 then
            player:release()
            player:setLocalVar(xi.conflict.localVar.IN_EVENT, 0)
        end
    end
end

-- Awards a best of three round to the side ahead and announces the score. messages holds the
-- DRAW, ONE_POINT and TWO_POINTS lines. bonusSide, set for the final round only, is the high
-- scorer's side as the lines name it, which takes two points if it wins.
xi.conflict.awardRound = function(conflict, round, messages, bonusSide)
    local score1, score2 = conflict:getTeamScores()
    if score1 == score2 then
        xi.conflict.messageSpecial(conflict, messages.DRAW, round, score1, score2)
        return
    end

    local winningTeam = score1 > score2 and 0 or 1
    local winningSide = winningTeam
    if xi.conflict.hasNationTeams(conflict) then
        local nation1, nation2 = conflict:getTeamNations()
        winningSide = winningTeam == 0 and nation1 or nation2
    end

    if winningSide == bonusSide then
        xi.conflict.messageSpecial(conflict, messages.TWO_POINTS, round, score1, score2, winningSide)
        conflict:addTeamRoundWon(winningTeam, 2)
    else
        xi.conflict.messageSpecial(conflict, messages.ONE_POINT, round, score1, score2, winningSide)
        conflict:addTeamRoundWon(winningTeam)
    end
end

-- playerIndex is zero-based. The first in line stands one step out from the Herald and one step along.
-- results is set at the closing line-up only: { highScorer = the high scorer's entry, or nil }.
xi.conflict.lineupPlayer = function(player, zoneInfo, teamIndex, playerIndex, results)
    if player:isInEvent() or player:isDead() then
        return
    end

    -- TODO: Capture needed. The line-up spacing, and petraParam -1 before the match.
    local heraldPos = zoneInfo.herald.pos
    local teamRot   = heraldPos.rot + (teamIndex == 0 and -64 or 64)
    local teamZero  = xi.conflict.offsetPos(heraldPos, 1.5 * math.floor(playerIndex / 10 + 1), teamRot)
    local playerPos = xi.conflict.offsetPos(teamZero, 1.5 * (playerIndex % 10 + 1), heraldPos.rot)

    local petraParam  = -1
    local pointsParam = 0
    if results then
        local entry = player:getConflictEntry()
        if entry then
            petraParam  = entry:getTotalScoredPetras()
            pointsParam = entry:getPoints()
        end
    end

    local highScorer       = results and results.highScorer
    local highScorerName   = '???'
    local highScorerNation = 0
    local highScorerPetra  = 0
    if highScorer then
        highScorerName   = highScorer:getName()
        highScorerNation = xi.conflict.hasNationTeams(highScorer:getConflict()) and highScorer:getTeamNation() or highScorer:getTeamIndex()
        highScorerPetra  = highScorer:getTotalScoredPetras()
    end

    player:setLocalVar(xi.conflict.localVar.IN_EVENT, 1)

    -- The line-up involves no NPC, so the event would otherwise go to the last NPC talked to.
    player:prepareEventForZone()

    -- The spot in thousandths of a yalm, then the facing turned back to the Herald, in 4096 steps.
    player:startCutscene(
        zoneInfo.events.LINE_UP,
        highScorerName,
        '???',
        '???',
        '???',
        math.floor(playerPos.x * 1000),
        math.floor(playerPos.z * 1000),
        math.floor(playerPos.y * 1000),
        (128 + teamRot) * 16,
        petraParam,
        pointsParam,
        highScorerNation,
        highScorerPetra)
end

-- Sign-ups close on the fuller side once it leads by this much.
-- TODO: Capture needed. The 2004 notes say 1 and the JP wiki 4, so this takes the harder value.
local maxMemberDifference = 1

xi.conflict.entryAllowance =
{
    ALLOWED          = 0,
    FULL             = 1,
    RESTRICTED_START = 2,
    RESTRICTED_DIFF  = 3,
}

xi.conflict.getTeamEntryAllowances = function(conflict)
    local members = {}
    members[0], members[1] = conflict:getTeamCounts()

    local allowances =
    {
        [0] = xi.conflict.entryAllowance.ALLOWED,
        [1] = xi.conflict.entryAllowance.ALLOWED,
    }

    if members[0] < minimumTeamSize or members[1] < minimumTeamSize then
        for i = 0, 1 do
            if members[i] >= minimumTeamSize then
                allowances[i] = xi.conflict.entryAllowance.RESTRICTED_START
            end
        end

        return allowances
    end

    local oneIsFull = false
    for i = 0, 1 do
        if members[i] >= xi.conflict.maxTeamMembers then
            allowances[i] = xi.conflict.entryAllowance.FULL
            oneIsFull = true
        end
    end

    if oneIsFull then
        return allowances
    end

    if math.abs(members[0] - members[1]) >= maxMemberDifference then
        if members[0] > members[1] then
            allowances[0] = xi.conflict.entryAllowance.RESTRICTED_DIFF
        else
            allowances[1] = xi.conflict.entryAllowance.RESTRICTED_DIFF
        end
    end

    return allowances
end
