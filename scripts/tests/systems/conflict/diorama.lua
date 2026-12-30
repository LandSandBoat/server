-----------------------------------
-- Conflict (Ballista) in Diorama Abdhaljs-Ghelsba: the Master of Ceremonies' rules, entries and
-- the match they run.
--
-- The rule values and the best of three round lengths are the JP wiki's, from the version update
-- that added the Diorama. The event layouts are decoded from the client's event bytecode.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

describe('Conflict (Ballista) Diorama', function()
    ---@type CClientEntityPair
    local mc

    local diorama   = xi.conflict.diorama
    local ruleError = diorama.ruleError
    local result    = diorama.entryResult
    local phase     = diorama.phase
    local team      = diorama.team

    local playerConfig =
    {
        zone  = xi.zone.DIORAMA_ABDHALJS_GHELSBA,
        job   = xi.job.WAR,
        level = 75,
    }

    -- A best of three's phases: odd while a round is played, even in the break after it.
    local bestOfThreePhase =
    {
        ROUND_1 = 1,
        BREAK_1 = 2,
        ROUND_2 = 3,
    }

    ---@return CClientEntityPair
    local function spawnPlayer()
        return xi.test.world:spawnPlayer(playerConfig)
    end

    local function openSession(levelCap)
        return diorama.openSession(mc:getZone(), { mcId = mc:getID(), levelCap = levelCap or 0 })
    end

    local function openEntries(rules)
        local session = openSession()
        for name, value in pairs(rules or {}) do
            session.rules[name] = value
        end

        assert(diorama.openEntries(session), 'setup: entries should open')

        return session, mc:getZone():getConflict()
    end

    -- The MC on the Wyverns, anyone else on the Griffons, and the briefing under way.
    local function startMatch(rules, griffons)
        local session = openEntries(rules)

        assert(diorama.apply(session, mc, team.WYVERNS) == result.ACCEPTED, 'setup: the MC should enter')
        for _, player in ipairs(griffons or {}) do
            assert(diorama.apply(session, player, team.GRIFFONS) == result.ACCEPTED, 'setup: a Griffon should enter')
        end

        assert(diorama.startMatch(session), 'setup: the match should start')

        return session, mc:getZone():getConflict()
    end

    -- Past the briefing, into the first round.
    local function skipBriefing(session)
        xi.test.world:skipTime(session.rules.briefingSeconds + 1)
    end

    before_each(function()
        mc = spawnPlayer()
    end)

    after_each(function()
        diorama.sessions[xi.zone.DIORAMA_ABDHALJS_GHELSBA] = nil

        local zone = mc:getZone()
        assert(zone, 'teardown: the MC should be in a zone')

        zone:setLocalVar('[Diorama]Rooks', 0)
        diorama.moveHerald(zone, diorama.defaultRules().heraldSpot)

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        assert(zone:initializeConflict({ team1 = xi.allegiance.WYVERNS, team2 = xi.allegiance.GRIFFONS }), 'teardown: the match should be replaced')
    end)

    describe('rules', function()
        it('starts in the setting phase on the default rules', function()
            local session = openSession()

            assert(session.phase == phase.SETTING, 'a new session should be setting its rules')
            assert(session.mcId == mc:getID(), 'the reserving player should be the MC')
            assert(session.rules.matchType == xi.conflictType.ALL_OR_NOTHING, 'the default match should be all or nothing')
        end)

        it('accepts every value a menu offers and nothing else', function()
            local session = openSession()

            for name, values in pairs(diorama.choices) do
                for _, value in ipairs(values) do
                    -- Called game and best of three exclude each other, so start each pair clean.
                    session.rules = diorama.defaultRules()
                    local err = diorama.setRule(session, name, value)
                    assert(err == ruleError.NONE, string.format('%s = %s was refused (%d)', name, tostring(value), err))
                end
            end

            assert(diorama.setRule(session, 'matchSeconds', 1000) == ruleError.UNKNOWN_VALUE, 'a length off the menu was accepted')
            assert(diorama.setRule(session, 'noSuchRule', 1) == ruleError.UNKNOWN_VALUE, 'an unknown rule was accepted')
        end)

        it('keeps the level minimum at or under the reservation cap', function()
            local session = openSession(50)

            assert(diorama.setRule(session, 'minimumLevel', 50) == ruleError.NONE, 'the cap itself should be allowed')
            assert(diorama.setRule(session, 'minimumLevel', 60) == ruleError.MINIMUM_ABOVE_CAP, 'a minimum over the cap was accepted')
        end)

        it('allows any level minimum when the match is uncapped', function()
            local session = openSession(0)

            assert(diorama.setRule(session, 'minimumLevel', 75) == ruleError.NONE, 'an uncapped match should take any minimum')
        end)

        it('keeps called games to all or nothing', function()
            local session = openSession()

            assert(diorama.setRule(session, 'calledGame', 30) == ruleError.NONE, 'setup: a called game should be allowed')
            assert(diorama.setRule(session, 'matchType', xi.conflictType.BEST_OF_THREE) == ruleError.CALLED_GAME_NEEDS_AON,
                'best of three was allowed alongside a called game')

            assert(diorama.setRule(session, 'calledGame', 0) == ruleError.NONE, 'setup: the called game should clear')
            assert(diorama.setRule(session, 'matchType', xi.conflictType.BEST_OF_THREE) == ruleError.NONE, 'setup: best of three should be allowed')
            assert(diorama.setRule(session, 'calledGame', 30) == ruleError.CALLED_GAME_NEEDS_AON, 'a called game was allowed in best of three')
        end)

        it('locks the rules once entries open', function()
            local session = openEntries()

            assert(diorama.setRule(session, 'matchSeconds', 600) == ruleError.LOCKED, 'a rule changed during entries')
        end)

        it('plays all or nothing as one round of the full length', function()
            local session = openSession()
            local rounds  = diorama.getRounds(session.rules)

            assert(#rounds == 1, 'all or nothing should be one round')
            assert(rounds[1].start == 0 and rounds[1].finish == session.rules.matchSeconds, 'the round should fill the match')
        end)

        -- Three rounds and two breaks fill the chosen length exactly, at every length.
        it('splits best of three on the JP wiki timings', function()
            local expected =
            {
                [ 600] = { 180, 30 },
                [ 900] = { 260, 60 },
                [1200] = { 360, 60 },
                [1800] = { 540, 90 },
                [2700] = { 840, 90 },
                [3456] = { 1088, 96 },
                [3600] = { 1140, 90 },
            }

            for matchSeconds, timing in pairs(expected) do
                local rules = diorama.defaultRules()
                rules.matchType    = xi.conflictType.BEST_OF_THREE
                rules.matchSeconds = matchSeconds

                local rounds = diorama.getRounds(rules)
                assert(#rounds == 3, 'best of three should be three rounds')
                assert(rounds[1].finish - rounds[1].start == timing[1], string.format('%d s: round length %d', matchSeconds, rounds[1].finish))
                assert(rounds[2].start - rounds[1].finish == timing[2], string.format('%d s: break length', matchSeconds))
                assert(rounds[3].finish == matchSeconds, string.format('%d s: the rounds end at %d', matchSeconds, rounds[3].finish))
            end
        end)
    end)

    describe('entries', function()
        it('opens a match of Wyverns against Griffons', function()
            local session, conflict = openEntries()

            assert(session.phase == phase.ENTRY, 'entries should be open')

            local team1, team2 = conflict:getTeamAllegiances()
            assert(team1 == xi.allegiance.WYVERNS and team2 == xi.allegiance.GRIFFONS,
                string.format('the sides are %d and %d', team1, team2))
        end)

        it('takes no entries while the rules are being set', function()
            local session = openSession()

            assert(diorama.apply(session, spawnPlayer(), team.WYVERNS) == result.CLOSED, 'an entry was taken before entries opened')
        end)

        it('puts an entry for either side on the smaller one', function()
            local session = openEntries()
            local player  = spawnPlayer()

            assert(diorama.apply(session, mc, team.WYVERNS) == result.ACCEPTED, 'setup: the first entry should be taken')
            assert(diorama.apply(session, player, nil) == result.ACCEPTED, 'the second entry was refused')
            assert(player:getConflictEntry():getTeamIndex() == team.GRIFFONS, 'either side should mean the smaller side')
        end)

        it('denies the larger side on free entry', function()
            local session = openEntries({ entryType = diorama.entryType.FREE })
            local player  = spawnPlayer()

            assert(diorama.apply(session, mc, team.WYVERNS) == result.ACCEPTED, 'setup: the first entry should be taken')
            assert(diorama.apply(session, player, team.WYVERNS) == result.SIDE_FULL, 'the larger side took another entry')
            assert(not player:getConflictEntry(), 'the denied player was seated anyway')
        end)

        it('moves an entry for the larger side across on open entry', function()
            local session = openEntries({ entryType = diorama.entryType.OPEN })
            local player  = spawnPlayer()

            assert(diorama.apply(session, mc, team.WYVERNS) == result.ACCEPTED, 'setup: the first entry should be taken')
            assert(diorama.apply(session, player, team.WYVERNS) == result.MOVED, 'open entry should move the player')
            assert(player:getConflictEntry():getTeamIndex() == team.GRIFFONS, 'the entry is on the wrong side')
        end)

        it('takes auto-balance entries as temporary', function()
            local session = openEntries({ entryType = diorama.entryType.AUTO_BALANCE })

            assert(diorama.apply(session, mc, team.WYVERNS) == result.ACCEPTED, 'setup: the entry should be taken')
            assert(mc:getConflictEntry():isTempEntry(), 'an auto-balance entry should be temporary')
        end)

        it('takes free entries as final', function()
            local session = openEntries({ entryType = diorama.entryType.FREE })

            assert(diorama.apply(session, mc, team.WYVERNS) == result.ACCEPTED, 'setup: the entry should be taken')
            assert(not mc:getConflictEntry():isTempEntry(), 'a free entry should not be temporary')
        end)

        it('shuffles temporary entries onto alternate sides', function()
            local session, conflict = openEntries({ entryType = diorama.entryType.SHUFFLE })
            local p2 = spawnPlayer()
            local p3 = spawnPlayer()

            for _, player in ipairs({ mc, p2, p3 }) do
                assert(diorama.apply(session, player, team.WYVERNS) == result.ACCEPTED, 'setup: the entry should be taken')
            end

            diorama.shuffle(session)

            local count1, count2 = conflict:getTeamCounts()
            assert(count1 == 2 and count2 == 1, string.format('the sides are %d and %d after a shuffle', count1, count2))
            assert(session.roster[p3:getID()] == p3:getConflictEntry():getTeamIndex(), 'the roster missed the shuffle')
        end)

        it('refuses players under the level minimum', function()
            local session = openEntries({ minimumLevel = 75 })
            local low     = xi.test.world:spawnPlayer({ zone = playerConfig.zone, job = xi.job.WAR, level = 74 })

            assert(diorama.apply(session, low, team.WYVERNS) == result.LEVEL_TOO_LOW, 'a player under the minimum was seated')
        end)

        it('refuses a second entry from the same player', function()
            local session = openEntries()

            assert(diorama.apply(session, mc, team.WYVERNS) == result.ACCEPTED, 'setup: the entry should be taken')
            assert(diorama.apply(session, mc, team.GRIFFONS) == result.ALREADY_ENTERED, 'a player entered twice')
        end)

        it('cancels an entry only when the MC allows it', function()
            local session = openEntries()
            assert(diorama.apply(session, mc, team.WYVERNS) == result.ACCEPTED, 'setup: the entry should be taken')

            assert(not diorama.cancelEntry(session, mc), 'an entry was cancelled against the rules')
            assert(mc:getConflictEntry(), 'the refused cancel removed the entry')

            session.rules.entryCancel = true
            assert(diorama.cancelEntry(session, mc), 'an allowed cancel was refused')
            assert(not mc:getConflictEntry(), 'the cancelled entry is still seated')
            assert(not session.roster[mc:getID()], 'the cancelled player is still on the roster')
        end)
    end)

    describe('match', function()
        it('will not start with nobody entered', function()
            local session = openEntries()

            assert(not diorama.startMatch(session), 'a match started with no entries')
            assert(session.phase == phase.ENTRY, 'entries should stay open')
        end)

        it('briefs, then plays once the briefing time is up', function()
            local session, conflict = startMatch(nil, { spawnPlayer() })

            assert(session.phase == phase.BRIEFING, 'the match should open with the briefing')
            assert(not conflict:isCombatEnabled(), 'combat is on during the briefing')

            skipBriefing(session)

            assert(session.phase == phase.MATCH, 'the match did not start after the briefing')
            assert(conflict:getState() == xi.conflictState.ACTIVE, 'the match is not active')
            assert(conflict:isCombatEnabled(), 'combat is off during the match')
        end)

        -- Retail puts the first in line one step out from the Herald and one step along, then a step apart.
        it('lines the first entrant up one step from the Herald', function()
            local zoneInfo = xi.conflict.getZoneInfo(xi.zone.DIORAMA_ABDHALJS_GHELSBA)
            assert(zoneInfo, 'setup: the Diorama should carry Conflict zone data')

            mc.packets:clear()
            startMatch(nil, { spawnPlayer() })
            xi.test.world:tick(xi.tick.ZONE)

            local herald   = zoneInfo.herald.pos
            local teamZero = xi.conflict.offsetPos(herald, 1.5, herald.rot - 64)
            local first    = xi.conflict.offsetPos(teamZero, 1.5, herald.rot)
            local start    = packetReader.lastEventStart(mc)

            assert(start.eventId == zoneInfo.events.LINE_UP, 'the MC was not lined up')
            assert(start.params[0] == math.floor(first.x * 1000) % 0x100000000, 'the MC is not first in line')
            assert(start.params[1] == math.floor(first.z * 1000) % 0x100000000, 'the MC is not first in line')
        end)

        it('raises only the rooks the MC picked', function()
            local session, conflict = startMatch({ rooks = diorama.rook.A + diorama.rook.C }, { spawnPlayer() })

            skipBriefing(session)

            local rooks = xi.conflict.getRookEntities(conflict:getZone())
            assert(rooks[1]:getStatus() == xi.status.NORMAL, 'Rook A is not up')
            assert(rooks[2]:getStatus() ~= xi.status.NORMAL, 'Rook B is up but was not picked')
            assert(rooks[3]:getStatus() == xi.status.NORMAL, 'Rook C is not up')

            local ids = xi.conflict.getRookIds(conflict, 4)
            assert(#ids == 2 and ids[1] == rooks[1]:getID() and ids[2] == rooks[3]:getID(), 'the engine was told about the wrong rooks')
        end)

        it('ends all or nothing when the time is up', function()
            local session, conflict = startMatch({ matchSeconds = 600 }, { spawnPlayer() })

            skipBriefing(session)
            mc:getConflictEntry():addPetras(1)
            mc:getConflictEntry():scorePetras()

            xi.test.world:skipTime(session.rules.matchSeconds)

            assert(session.phase == phase.ENDED, 'the match did not end')
            assert(conflict:getState() == xi.conflictState.POST_GAME, 'the match is not over')
            assert(conflict:getWinningTeam() == team.WYVERNS, 'the side ahead did not win')
            assert(session.lastResult == diorama.result.WYVERNS, 'the Herald will not report the Wyverns\' win')
        end)

        -- The Diorama is for practice: no gil, Ballista Points, or bar from the next scheduled match.
        it('pays nothing at the end', function()
            local session = startMatch({ matchSeconds = 600 }, { spawnPlayer() })

            skipBriefing(session)
            mc:getConflictEntry():addPetras(5)
            mc:getConflictEntry():scorePetras()

            xi.test.world:skipTime(session.rules.matchSeconds)

            assert(session.phase == phase.ENDED, 'setup: the match should be over')
            assert(mc:getCurrency('ballista_point') == 0, string.format('the Diorama paid %d Ballista Points', mc:getCurrency('ballista_point')))
            assert(mc:getCharVar('[Conflict]LastMatch') == 0, 'the Diorama counted as the last scheduled match')
        end)

        it('calls the game once a throw takes the lead to the limit', function()
            local zoneInfo = xi.conflict.getZoneInfo(xi.zone.DIORAMA_ABDHALJS_GHELSBA)
            assert(zoneInfo, 'setup: the Diorama should carry Conflict zone data')

            local session = startMatch({ calledGame = 10, scoringLimit = 0 }, { spawnPlayer() })

            skipBriefing(session)

            local entry = mc:getConflictEntry()
            assert(entry, 'setup: the MC should hold an entry')

            entry:addPetras(10)
            entry:addGateBreach()

            local rookB = xi.conflict.getRookEntities(mc:getZone())[2]
            mc.entities:gotoAndTrigger(rookB, { eventId = zoneInfo.events.ROOK_THROW, finishOption = 0 })

            assert(session.phase == phase.ENDED, 'a 10 point lead did not end a called game')
        end)

        it('scores no more petras a throw than the limit', function()
            local session, conflict = startMatch({ scoringLimit = 2 }, { spawnPlayer() })

            skipBriefing(session)

            local entry = mc:getConflictEntry()
            assert(entry, 'setup: the MC should hold an entry')

            entry:addPetras(5)

            assert(entry:scorePetras() == 2, 'the throw ignored the scoring limit')
            assert(entry:getHeldPetras() == 3, 'the petras over the limit were lost')

            local score1 = conflict:getTeamScores()
            assert(score1 == 2, 'the side scored the wrong amount')
        end)

        it('scores every petra held when there is no limit', function()
            local session = startMatch({ scoringLimit = 0 }, { spawnPlayer() })

            skipBriefing(session)

            local entry = mc:getConflictEntry()
            assert(entry, 'setup: the MC should hold an entry')

            entry:addPetras(12)

            assert(entry:scorePetras() == 12, 'an unlimited throw was capped')
        end)

        -- Every roll at its lowest finds nothing, unless the MC filled the holes.
        it('finds something in every hole when the MC fills them', function()
            -- Stubbed once: a second stub of the same function restores the first on revert.
            stub('math.randomInt', function(low)
                return low
            end)

            for _, fillQuarryHoles in ipairs({ false, true }) do
                local session = startMatch({ fillQuarryHoles = fillQuarryHoles }, { spawnPlayer() })

                skipBriefing(session)

                mc.actions:quarry()
                xi.test.world:skipTime(4)

                local held = mc:getConflictEntry():getHeldPetras()
                if fillQuarryHoles then
                    assert(held == 1, string.format('a filled hole turned up %d petras', held))
                else
                    assert(held == 0, 'the lowest roll should find nothing in an unfilled hole')
                end

                -- The second pass needs a fresh match and a released player.
                mc:release()
                diorama.sessions[xi.zone.DIORAMA_ABDHALJS_GHELSBA] = nil
                assert(mc:getZone():initializeConflict({ team1 = xi.allegiance.WYVERNS, team2 = xi.allegiance.GRIFFONS }), 'setup: the match should be replaced')
            end
        end)

        it('gives the match point to the only side with players', function()
            local session, conflict = startMatch()

            skipBriefing(session)

            local rounds1, rounds2 = conflict:getTeamRounds()
            assert(rounds1 == 1 and rounds2 == 0, string.format('the walkover gave %d to %d', rounds1, rounds2))
            assert(session.phase == phase.ENDED, 'a walkover should end the match')
        end)

        it('plays three rounds with breaks in best of three', function()
            local session, conflict = startMatch({ matchType = xi.conflictType.BEST_OF_THREE, matchSeconds = 600 }, { spawnPlayer() })

            skipBriefing(session)
            assert(conflict:getPhase() == bestOfThreePhase.ROUND_1, 'round 1 has not started')

            mc:getConflictEntry():addPetras(1)
            mc:getConflictEntry():scorePetras()

            -- Round 1 lasts 180 s, then a 30 s break.
            xi.test.world:skipTime(180)
            assert(conflict:getPhase() == bestOfThreePhase.BREAK_1, 'the first break has not started')
            assert(not conflict:isCombatEnabled(), 'combat is on during the break')

            local rounds1 = conflict:getTeamRounds()
            assert(rounds1 == 1, 'the round winner did not get a match point')

            xi.test.world:skipTime(30)
            assert(conflict:getPhase() == bestOfThreePhase.ROUND_2, 'round 2 did not follow the 30 s break')

            xi.test.world:skipTime(400)
            assert(session.phase == phase.ENDED, 'the series did not end on time')
        end)

        it('takes entries mid-match only when the MC allows it', function()
            for _, midMatchEntry in ipairs({ false, true }) do
                local session = startMatch({ midMatchEntry = midMatchEntry }, { spawnPlayer() })

                skipBriefing(session)

                local expected = midMatchEntry and result.ACCEPTED or result.CLOSED
                assert(diorama.apply(session, spawnPlayer(), team.GRIFFONS) == expected,
                    string.format('mid-match entry %s was not honoured', tostring(midMatchEntry)))

                diorama.sessions[xi.zone.DIORAMA_ABDHALJS_GHELSBA] = nil
                assert(mc:getZone():initializeConflict({ team1 = xi.allegiance.WYVERNS, team2 = xi.allegiance.GRIFFONS }), 'setup: the match should be replaced')
            end
        end)

        it('lifts the support job restriction when the match ends early', function()
            local session = startMatch({ supportJob = false }, { spawnPlayer() })

            skipBriefing(session)
            assert(mc:hasStatusEffect(xi.effect.SJ_RESTRICTION), 'setup: support jobs should be off for the match')

            assert(diorama.stopMatch(session), 'the stop was refused')
            assert(not mc:hasStatusEffect(xi.effect.SJ_RESTRICTION), 'support jobs stayed off after the match')
        end)

        it('stops the match on the MC\'s order', function()
            local session = startMatch(nil, { spawnPlayer() })

            skipBriefing(session)

            assert(diorama.stopMatch(session), 'the stop was refused')
            assert(session.phase == phase.ENDED, 'the match is still running')
        end)

        it('reopens entries with the same sides when the MC cancels the match', function()
            local griffon = spawnPlayer()
            local session = startMatch(nil, { griffon })

            skipBriefing(session)

            assert(diorama.cancelMatch(session), 'the cancel was refused')
            assert(session.phase == phase.ENTRY, 'entries did not reopen')

            local entry = griffon:getConflictEntry()
            assert(entry and entry:getTeamIndex() == team.GRIFFONS, 'the registration did not carry over')
        end)

        it('returns to the rules for the next match and keeps the registrations', function()
            local griffon = spawnPlayer()
            local session = startMatch(nil, { griffon })

            skipBriefing(session)
            diorama.stopMatch(session)

            assert(diorama.prepareNextMatch(session), 'the next match could not be prepared')
            assert(session.phase == phase.SETTING, 'the next match should start at the rules')

            assert(diorama.openEntries(session), 'setup: entries should reopen')
            local entry = griffon:getConflictEntry()
            assert(entry and entry:getTeamIndex() == team.GRIFFONS, 'the registration did not carry over')
        end)
    end)

    describe('events', function()
        local event   = diorama.event
        local setting = diorama.setting

        -- A mid-event MC menu choice: the setting's code, and its value above it.
        local function menuOption(code, value)
            return code + bit.lshift(value, 16)
        end

        local function useMenu(player, option)
            player.packets:clear()
            player.entities:gotoAndTrigger('Herald', { eventId = event.MC_MENU, updates = { option }, finishOption = option })

            return packetReader.lastEventUpdate(player)
        end

        it('opens the MC menu for the MC and the talk event for anyone else', function()
            local player = spawnPlayer()
            openSession()

            mc.packets:clear()
            mc.entities:gotoAndTrigger('Herald', { eventId = event.MC_MENU })
            assert(packetReader.lastEventStart(mc).eventId == event.MC_MENU, 'the MC did not get the MC menu')

            player.packets:clear()
            player.entities:gotoAndTrigger('Herald', { eventId = event.TALK })

            local start = packetReader.lastEventStart(player)
            assert(start.eventId == event.TALK, 'a player who is not the MC got the MC menu')
            assert(bit.band(start.params[0], 8) ~= 0, 'the talk event does not say an MC is present')
            assert(start.strings[0] == mc:getName(), string.format('the talk event named %s as MC', tostring(start.strings[0])))
        end)

        it('answers a refresh with the rules block', function()
            local session = openSession(50)
            local rules   = session.rules

            local block = useMenu(mc, 0xFFFFFFFF)

            -- Rules being set, all or nothing (1), the default entry type.
            assert(block[0] == phase.SETTING + bit.lshift(1, 8) + bit.lshift(rules.entryType, 16), string.format('p0 was %d', block[0]))
            assert(block[1] == rules.scoringLimit + bit.lshift(rules.tempItemCapacity, 16), string.format('p1 was %d', block[1]))
            -- The level cap, and some holes empty.
            assert(block[2] == 50 + bit.lshift(1, 24), string.format('p2 was %d', block[2]))
            assert(block[5] == rules.heraldSpot + bit.lshift(rules.wyvernCamp, 8) + bit.lshift(rules.griffonCamp, 16) + bit.lshift(rules.rooks, 24),
                string.format('p5 was %d', block[5]))
            assert(block[6] == 0, 'a refresh was flagged as refused')
            assert(block[7] == rules.matchSeconds + bit.lshift(rules.briefingSeconds, 16), string.format('p7 was %d', block[7]))
        end)

        it('changes a rule from the MC menu', function()
            local session = openSession()

            local block = useMenu(mc, menuOption(setting.ENTRY_TYPE, diorama.entryType.AUTO_BALANCE))

            assert(session.rules.entryType == diorama.entryType.AUTO_BALANCE, 'the entry type did not change')
            assert(bit.band(bit.rshift(block[0], 16), 0xFF) == diorama.entryType.AUTO_BALANCE, 'the rules block missed the change')
            assert(block[6] == 0, 'an allowed change was flagged as refused')
        end)

        it('ignores menu choices from anyone but the MC', function()
            local session = openSession()
            local player  = spawnPlayer()

            player.entities:gotoAndTrigger('Herald', { eventId = event.TALK, updates = { menuOption(setting.ENTRY_TYPE, diorama.entryType.SHUFFLE) } })

            assert(session.rules.entryType == diorama.entryType.FREE, 'a player who is not the MC changed the rules')
        end)

        it('reads a prohibition and no limit the way the client sends them', function()
            local session = openSession()

            useMenu(mc, menuOption(setting.NORMAL_ITEMS, 1))
            useMenu(mc, menuOption(setting.SCORING_LIMIT, 255))

            assert(not session.rules.normalItems, '1 for item usage should prohibit items')
            assert(session.rules.scoringLimit == 0, '255 should mean no scoring limit')
        end)

        it('refuses a level minimum over the reservation cap', function()
            local session = openSession(50)

            local block = useMenu(mc, menuOption(setting.MINIMUM_LEVEL, 60))

            assert(block[6] == 1, 'the refusal was not flagged')
            assert(session.rules.minimumLevel == 0, 'the refused minimum was kept')
        end)

        it('moves the Herald to the post the MC picks', function()
            openSession()

            useMenu(mc, menuOption(diorama.command.MOVE_HERALD, 2))

            local post   = diorama.heraldPosts[2]
            local herald = xi.conflict.getHeraldEntity(mc:getZone())
            assert(herald, 'setup: the Diorama should have a Herald')

            assert(math.abs(herald:getXPos() - post.x) < 0.01, 'the Herald did not move to post C')
            assert(math.abs(herald:getYPos() - post.y) < 0.01, 'the Herald is at the wrong height')
            assert(math.abs(herald:getZPos() - post.z) < 0.01, 'the Herald did not move to post C')
        end)

        it('opens entries on the MC\'s word', function()
            local session = openSession()

            useMenu(mc, menuOption(diorama.command.OPEN_ENTRIES, 1))

            assert(session.phase == phase.ENTRY, 'entries did not open')
            assert(mc:getZone():getConflict(), 'no match was created')
        end)

        it('enters a player who shows a page', function()
            local session = openEntries()
            local player  = spawnPlayer()

            player:addItem(xi.item.PAGE_OF_THE_BALLISTA_WHITEBOOK)
            player.packets:clear()
            player.actions:tradeNpc('Herald', { xi.item.PAGE_OF_THE_BALLISTA_WHITEBOOK }, { eventId = event.APPLY, updates = { 1 } })

            local entry = player:getConflictEntry()
            assert(entry and entry:getTeamIndex() == team.GRIFFONS, 'the player did not join the Griffons')
            assert(packetReader.lastEventUpdate(player)[7] == 0, 'the application was not answered as accepted')
            assert(session.roster[player:getID()] == team.GRIFFONS, 'the roster missed the entry')
            player.assert:hasItem(xi.item.PAGE_OF_THE_BALLISTA_WHITEBOOK)
        end)

        -- The client hides the sides when the MC sorts the entries, so a side sent anyway is ignored.
        it('picks no side for the player when the MC sorts the entries', function()
            openEntries({ entryType = diorama.entryType.AUTO_BALANCE })
            local player = spawnPlayer()

            assert(diorama.apply(diorama.sessions[xi.zone.DIORAMA_ABDHALJS_GHELSBA], mc, team.GRIFFONS) == result.ACCEPTED, 'setup: the MC should enter')

            player:addItem(xi.item.PAGE_OF_THE_BALLISTA_WHITEBOOK)
            player.actions:tradeNpc('Herald', { xi.item.PAGE_OF_THE_BALLISTA_WHITEBOOK }, { eventId = event.APPLY, updates = { 1 } })

            assert(player:getConflictEntry():getTeamIndex() == team.WYVERNS, 'the player chose the larger side')
        end)

        it('turns a page away while the rules are being set', function()
            openSession()
            local player = spawnPlayer()

            player:addItem(xi.item.PAGE_OF_THE_BALLISTA_WHITEBOOK)
            player.actions:tradeNpc('Herald', { xi.item.PAGE_OF_THE_BALLISTA_WHITEBOOK })

            player.events:expectNotInEvent()
            assert(not player:getConflictEntry(), 'a player entered before entries opened')
        end)

        -- The throw event plays only for the rook whose index it carries.
        it('sends a rook its own index', function()
            local zoneInfo = xi.conflict.getZoneInfo(xi.zone.DIORAMA_ABDHALJS_GHELSBA)
            assert(zoneInfo, 'setup: the Diorama should carry Conflict zone data')

            local session = startMatch({ rooks = diorama.rook.B }, { spawnPlayer() })

            skipBriefing(session)

            local entry = mc:getConflictEntry()
            assert(entry, 'setup: the MC should hold an entry')

            entry:addPetras(1)
            entry:addGateBreach()

            local rookB = xi.conflict.getRookEntities(mc:getZone())[2]
            mc.packets:clear()
            mc.entities:gotoAndTrigger(rookB, { eventId = zoneInfo.events.ROOK_THROW })

            assert(packetReader.lastEventStart(mc).params[0] == 1, 'Rook B was not sent index 1')
        end)

        -- The Pursuivants follow the Herald wherever the MC puts him.
        it('teleports to the Herald\'s post', function()
            openSession()
            useMenu(mc, menuOption(diorama.command.MOVE_HERALD, 2))

            local pursuivantA = mc:getZone():queryEntitiesByName('Pursuivant')[1]
            mc.entities:gotoAndTrigger(pursuivantA, { eventId = event.PURSUIVANT_OFFSET, updates = { 0 }, finishOption = diorama.pursuivantChoice.TO_HERALD })

            local post = diorama.heraldPosts[2]
            assert(mc:checkDistance(post.x, post.y, post.z) < 5, string.format('the player landed at %.3f, %.3f', mc:getXPos(), mc:getZPos()))
        end)

        it('refuses a teleport to the Herald mid-match', function()
            local session = startMatch(nil, { spawnPlayer() })

            skipBriefing(session)

            local pursuivantA = mc:getZone():queryEntitiesByName('Pursuivant')[1]
            mc.entities:gotoAndTrigger(pursuivantA, { eventId = event.PURSUIVANT_OFFSET, updates = { 0 }, finishOption = diorama.pursuivantChoice.TO_HERALD })

            local post = diorama.heraldPosts[session.rules.heraldSpot]
            assert(mc:checkDistance(post.x, post.y, post.z) > 20, 'the player was teleported mid-match')
        end)
    end)
end)
