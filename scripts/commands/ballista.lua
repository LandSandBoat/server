-----------------------------------
-- func: ballista <subcommand> [args]
-- desc: Drives an ad-hoc Conflict (Ballista) match in the current zone, for testing.
-----------------------------------
---@type TCommand
local commandObj = {}

commandObj.cmdprops =
{
    permission = 4,
    parameters = 'ss',
}

-- The targeted player, if one is selected, otherwise the caster.
local function getTargetPlayer(player)
    local target = player:getCursorTarget()
    if
        target and
        target:isPC() and
        target:getID() ~= player:getID()
    then
        return target
    end

    return player
end

-- The bindings below take uint8 and int32, so a typo or a huge value must not reach them.
local function boundedNumber(arg, default, lowest, highest)
    local value = tonumber(arg)
    if not value then
        return default
    end

    return utils.clamp(math.floor(value), lowest, highest)
end

-- Each subcommand, in the order the usage lists them. A needsMatch run gets the zone's match in
-- place of the zone, and a needsEntry run also gets the target's entry.
local subcommands =
{
    {
        name = 'start',
        help = 'start [aon|bo3]: create an ad-hoc match here, with you on team 0 and your target on team 1',
        run  = function(player, zone, arg)
            -- Outside the Conflict zones there is no zone data, and the match would do nothing.
            if not xi.conflict.getZoneInfo(zone:getID()) then
                player:printToPlayer('Ballista: this is not a Conflict zone. Use Jugner Forest, Pashhow Marshlands, or Meriphataud Mountains.')
                return
            end

            -- Replacing a scheduled match would lose its entry fees and unclaimed rewards.
            local current = zone:getConflict()
            if current and current:isScheduled() then
                player:printToPlayer('Ballista: this zone holds the scheduled match.')
                return
            end

            local conflictType = arg == 'bo3' and xi.conflictType.BEST_OF_THREE or xi.conflictType.ALL_OR_NOTHING

            -- A test match pays no gil, Ballista Points or titles.
            zone:initializeConflict({
                team1       = xi.allegiance.SAN_DORIA,
                team2       = xi.allegiance.BASTOK,
                type        = conflictType,
                paysRewards = false,
                length      = xi.conflict.vanaTime.MINUTES_PER_DAY,
            })

            local conflict = zone:getConflict()
            if not conflict then
                player:printToPlayer('Ballista: failed to create a match in this zone.')
                return
            end

            conflict:addPlayer(player, 0)

            local target = getTargetPlayer(player)
            if target:getID() ~= player:getID() then
                conflict:addPlayer(target, 1)
                player:printToPlayer(string.format('Ballista: added %s to team 1.', target:getName()))
            end

            -- An ad-hoc match has no timeline to drive its state, and the rewards read the state.
            conflict:setState(xi.conflictState.ACTIVE)
            conflict:setCombatEnabled(true)

            local typeName = conflictType == xi.conflictType.BEST_OF_THREE and 'best-of-three' or 'all-or-nothing'
            player:printToPlayer(string.format('Ballista: %s match started in this zone, combat enabled.', typeName))
        end,
    },
    {
        name       = 'join',
        help       = 'join [0|1]: add you, or your target, to a team',
        needsMatch = true,
        run        = function(player, conflict, arg)
            local teamIdx = boundedNumber(arg, 0, 0, 1)
            local target  = getTargetPlayer(player)
            if conflict:addPlayer(target, teamIdx) then
                player:printToPlayer(string.format('Ballista: %s joined team %d.', target:getName(), teamIdx))
            else
                player:printToPlayer(string.format('Ballista: %s could not join team %d.', target:getName(), teamIdx))
            end
        end,
    },
    {
        name       = 'combat',
        help       = 'combat [on|off]: toggle combat for the match',
        needsMatch = true,
        run        = function(player, conflict, arg)
            local isOn = arg ~= 'off'
            conflict:setCombatEnabled(isOn)
            player:printToPlayer(string.format('Ballista: combat %s.', isOn and 'enabled' or 'disabled'))
        end,
    },
    {
        name       = 'petra',
        help       = 'petra [n]: give you, or your target, n petras (default 1)',
        needsMatch = true,
        needsEntry = true,
        run        = function(player, conflict, arg, entry)
            local count = boundedNumber(arg, 1, 1, 100)
            entry:addPetras(count)
            player:printToPlayer(string.format('Ballista: granted %d petra(s), now holding %d.', count, entry:getHeldPetras()))
        end,
    },
    {
        name       = 'score',
        help       = 'score: score the petras you, or your target, hold',
        needsMatch = true,
        needsEntry = true,
        run        = function(player, conflict, arg, entry)
            entry:scorePetras()
            local score1, score2 = conflict:getTeamScores()
            player:printToPlayer(string.format('Ballista: scored petras. Team scores: %d/%d.', score1, score2))
        end,
    },
    {
        name       = 'round',
        help       = 'round [teamIdx]: award a round to a team (default your team)',
        needsMatch = true,
        run        = function(player, conflict, arg)
            local entry   = getTargetPlayer(player):getConflictEntry()
            local teamIdx = boundedNumber(arg, entry and entry:getTeamIndex() or 0, 0, 1)
            conflict:addTeamRoundWon(teamIdx, 1)

            local rounds1, rounds2 = conflict:getTeamRounds()
            player:printToPlayer(string.format('Ballista: awarded a round to team %d. Rounds: %d/%d.', teamIdx, rounds1, rounds2))
        end,
    },
    {
        name       = 'rooks',
        help       = 'rooks [n]: place n rooks (default 1), which an ad-hoc match needs before a throw',
        needsMatch = true,
        run        = function(player, conflict, arg)
            local count              = boundedNumber(arg, 1, 1, 6)
            local members1, members2 = conflict:getTeamCounts()

            conflict:configureGameSetup(math.max(members1, members2, 1), count)
            xi.conflict.rook.setup(conflict)
            player:printToPlayer(string.format('Ballista: placed %d rook(s).', conflict:getRookCount()))
        end,
    },
    {
        name       = 'info',
        help       = 'info: print the next scheduled match and the state of this one',
        needsMatch = true,
        run        = function(player, conflict, arg)
            local nextMatch = xi.conflict.getNextBallistaInfo()
            if nextMatch.zoneId ~= 0 then
                player:printToPlayer(string.format('Next scheduled: zone %d, nations %d vs %d, cap %d, fee %d, start %d.',
                    nextMatch.zoneId, nextMatch.nation1, nextMatch.nation2, nextMatch.levelCap, nextMatch.signupFee, nextMatch.startTime))
            end

            local score1, score2     = conflict:getTeamScores()
            local members1, members2 = conflict:getTeamCounts()
            local rounds1, rounds2   = conflict:getTeamRounds()
            player:printToPlayer(string.format('This zone: state %d, scores %d/%d, counts %d/%d, rounds %d/%d.',
                conflict:getState(), score1, score2, members1, members2, rounds1, rounds2))
        end,
    },
    {
        name       = 'end',
        help       = 'end: end the ad-hoc match and open the reward window',
        needsMatch = true,
        run        = function(player, conflict, arg)
            -- The scheduled match and one already over run their own conclusion.
            if conflict:isScheduled() then
                player:printToPlayer('Ballista: the scheduled match ends on its own timeline.')
                return
            end

            if conflict:getState() > xi.conflictState.ACTIVE then
                player:printToPlayer('Ballista: this match is already over.')
                return
            end

            -- Disabling combat reverts everyone's allegiance and look, and clears the scoreboard.
            conflict:setCombatEnabled(false)

            -- The rooks go with the match, the same way the scheduled conclusion takes them.
            xi.conflict.setRookVisibility(conflict, false)

            -- Post-game, not finished, which would forfeit every reward the Herald still offers.
            conflict:setState(xi.conflictState.POST_GAME)
            player:printToPlayer('Ballista: match ended (combat disabled, players reverted, rooks gone).')
        end,
    },
}

local subcommandByName = {}
for _, subcommand in ipairs(subcommands) do
    subcommandByName[subcommand.name] = subcommand
end

local function error(player, msg)
    if msg then
        player:printToPlayer(msg)
    end

    player:printToPlayer('!ballista <subcommand> [arg]')
    for _, subcommand in ipairs(subcommands) do
        player:printToPlayer(string.format('  %s', subcommand.help))
    end
end

commandObj.onTrigger = function(player, name, arg)
    if not name then
        error(player)
        return
    end

    local subcommand = subcommandByName[string.lower(name)]
    if not subcommand then
        error(player, string.format('Ballista: unknown subcommand "%s".', name))
        return
    end

    local zone = player:getZone()
    if not zone then
        return
    end

    if not subcommand.needsMatch then
        subcommand.run(player, zone, arg)
        return
    end

    local conflict = zone:getConflict()
    if not conflict then
        error(player, 'Ballista: no match in this zone. Use "!ballista start" first.')
        return
    end

    if not subcommand.needsEntry then
        subcommand.run(player, conflict, arg)
        return
    end

    local entry = getTargetPlayer(player):getConflictEntry()
    if not entry then
        error(player, 'Ballista: that player is not in the match.')
        return
    end

    subcommand.run(player, conflict, arg, entry)
end

return commandObj
