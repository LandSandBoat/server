-----------------------------------
-- Conflict (Ballista) in Diorama Abdhaljs-Ghelsba: the Herald's events, the MC's menus and the
-- Pursuivants. Every layout here is decoded from the client's event bytecode.
-----------------------------------
require('scripts/globals/conflict/diorama')
require('scripts/globals/npc_util')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}
xi.conflict.diorama = xi.conflict.diorama or {}
xi.conflict.diorama.herald = xi.conflict.diorama.herald or {}
xi.conflict.diorama.pursuivant = xi.conflict.diorama.pursuivant or {}

local diorama = xi.conflict.diorama

xi.conflict.diorama.event =
{
    APPLY             = 2,
    TALK              = 7,
    MC_MENU           = 8,
    PURSUIVANT_OFFSET = 11, -- One per Herald post, A to D.
}

-- The Herald asks for the rules block with this option, mid-event.
local refreshOption = 0xFFFFFFFF

-- The value the client sends and shows for a scoring limit of none, which the rules keep as 0.
local noScoringLimit = 255

-- Where a Pursuivant sets you down beside each post.
local pursuivantArrivals =
{
    [0] = { -125.516, -20.128,  342.423 },
    [1] = { -205.353,  -9.917,  249.210 },
    [2] = { -153.581,  -9.976,   68.091 },
    [3] = {    8.930,  -0.856,  -22.844 },
}

-- The MC's default settings 1 to 4: Herald, Wyvern camp, Griffon camp, and one rook.
local locationPresets =
{
    [0] = { heraldSpot = 0, wyvernCamp = 0, griffonCamp = 2, rooks = xi.conflict.diorama.rook.A },
    [1] = { heraldSpot = 1, wyvernCamp = 1, griffonCamp = 4, rooks = xi.conflict.diorama.rook.B },
    [2] = { heraldSpot = 2, wyvernCamp = 3, griffonCamp = 5, rooks = xi.conflict.diorama.rook.C },
    [3] = { heraldSpot = 3, wyvernCamp = 6, griffonCamp = 7, rooks = xi.conflict.diorama.rook.D },
}

local matchStyle =
{
    [xi.conflictType.ALL_OR_NOTHING] = 1,
    [xi.conflictType.BEST_OF_THREE]  = 3,
}

-- How the client sends each setting: the value itself, 1 for yes, or 1 for a prohibition.
local valueKind =
{
    VALUE      = 0,
    ALLOW      = 1,
    PROHIBIT   = 2,
    MATCH_TYPE = 3,
    LIMIT      = 4, -- noScoringLimit is no limit.
}

-- The MC's settings, by the code the client sends with them.
xi.conflict.diorama.setting =
{
    ENTRY_TYPE             = 2,
    ENTRY_CANCEL           = 3,
    MID_MATCH_ENTRY        = 4,
    MINIMUM_LEVEL          = 5,
    SUPPORT_JOB            = 6,
    WYVERN_CAMP            = 8,
    GRIFFON_CAMP           = 9,
    ROOKS                  = 10,
    BRIEFING_LENGTH        = 12,
    MATCH_LENGTH           = 13,
    MATCH_TYPE             = 14,
    NORMAL_ITEMS           = 21,
    TEMP_ITEM_CAPACITY     = 22,
    TEMP_ITEM_SELECTION    = 23,
    TEMP_ITEM_DISTRIBUTION = 24,
    VOUCHER_EXCHANGE       = 25,
    PETRA_SELECTION        = 26,
    FILL_QUARRY_HOLES      = 27,
    SCORING_LIMIT          = 28,
    CALLED_GAME            = 29,
}

local setting = xi.conflict.diorama.setting

local settingByCode =
{
    [setting.ENTRY_TYPE            ] = { rule = 'entryType',            kind = valueKind.VALUE      },
    [setting.ENTRY_CANCEL          ] = { rule = 'entryCancel',          kind = valueKind.ALLOW      },
    [setting.MID_MATCH_ENTRY       ] = { rule = 'midMatchEntry',        kind = valueKind.ALLOW      },
    [setting.MINIMUM_LEVEL         ] = { rule = 'minimumLevel',         kind = valueKind.VALUE      },
    [setting.SUPPORT_JOB           ] = { rule = 'supportJob',           kind = valueKind.PROHIBIT   },
    [setting.WYVERN_CAMP           ] = { rule = 'wyvernCamp',           kind = valueKind.VALUE      },
    [setting.GRIFFON_CAMP          ] = { rule = 'griffonCamp',          kind = valueKind.VALUE      },
    [setting.ROOKS                 ] = { rule = 'rooks',                kind = valueKind.VALUE      },
    [setting.BRIEFING_LENGTH       ] = { rule = 'briefingSeconds',      kind = valueKind.VALUE      },
    [setting.MATCH_LENGTH          ] = { rule = 'matchSeconds',         kind = valueKind.VALUE      },
    [setting.MATCH_TYPE            ] = { rule = 'matchType',            kind = valueKind.MATCH_TYPE },
    [setting.NORMAL_ITEMS          ] = { rule = 'normalItems',          kind = valueKind.PROHIBIT   },
    [setting.TEMP_ITEM_CAPACITY    ] = { rule = 'tempItemCapacity',     kind = valueKind.VALUE      },
    [setting.TEMP_ITEM_SELECTION   ] = { rule = 'tempItemSelection',    kind = valueKind.ALLOW      },
    [setting.TEMP_ITEM_DISTRIBUTION] = { rule = 'tempItemDistribution', kind = valueKind.ALLOW      },
    [setting.VOUCHER_EXCHANGE      ] = { rule = 'voucherExchange',      kind = valueKind.ALLOW      },
    [setting.PETRA_SELECTION       ] = { rule = 'petraSelection',       kind = valueKind.ALLOW      },
    [setting.FILL_QUARRY_HOLES     ] = { rule = 'fillQuarryHoles',      kind = valueKind.PROHIBIT   },
    [setting.SCORING_LIMIT         ] = { rule = 'scoringLimit',         kind = valueKind.LIMIT      },
    [setting.CALLED_GAME           ] = { rule = 'calledGame',           kind = valueKind.VALUE      },
}

-- The MC's commands, by the code the client sends with them.
xi.conflict.diorama.command =
{
    BALLISTA_ROYALE   = 1,
    MOVE_HERALD       = 7,
    LOCATION_PRESET   = 11,
    CLEAR_ENTRIES     = 30,
    RESET_RULES       = 31,
    OPEN_ENTRIES      = 32,
    START_MATCH       = 41,
    CLOSE_ENTRIES     = 42,
    CANCEL_OWN_ENTRY  = 43,
    AUTO_BALANCE      = 44,
    SHUFFLE           = 45,
    STOP_MATCH        = 51,
    CANCEL_MATCH      = 52,
    CANCEL_IN_MATCH   = 53,
    NEXT_MATCH        = 61,
}

-- The rules block every Herald refresh and setting change is answered with, as p0 to p7.
xi.conflict.diorama.getRulesBlock = function(session, errorFlag)
    local rules = session.rules

    return
    {
        session.phase +
            bit.lshift(matchStyle[rules.matchType], 8) +
            bit.lshift(rules.entryType, 16) +
            bit.lshift(rules.entryCancel and 1 or 0, 24),
        (rules.scoringLimit == 0 and noScoringLimit or rules.scoringLimit) +
            bit.lshift(rules.normalItems and 0 or 1, 8) +
            bit.lshift(rules.tempItemCapacity, 16),
        session.levelCap +
            bit.lshift(rules.minimumLevel, 8) +
            bit.lshift(rules.supportJob and 0 or 1, 16) +
            bit.lshift(rules.fillQuarryHoles and 0 or 1, 24),
        rules.calledGame +
            bit.lshift(rules.midMatchEntry and 1 or 0, 10) +
            bit.lshift(rules.petraSelection and 1 or 0, 11) +
            bit.lshift(rules.tempItemSelection and 1 or 0, 12) +
            bit.lshift(rules.voucherExchange and 1 or 0, 13) +
            bit.lshift(rules.tempItemDistribution and 1 or 0, 14),
        session.reservedFrom - xi.time.VANADIEL_EPOCH,
        rules.heraldSpot +
            bit.lshift(rules.wyvernCamp, 8) +
            bit.lshift(rules.griffonCamp, 16) +
            bit.lshift(rules.rooks, 24),
        errorFlag,
        rules.matchSeconds + bit.lshift(rules.briefingSeconds, 16),
    }
end

-- The start params of the Herald's talk and MC menu events, and the MC's name for the first.
xi.conflict.diorama.getHeraldParams = function(session, player)
    local entry    = player:getConflictEntry()
    local conflict = player:getZone():getConflict()
    local rules    = session.rules

    local members1 = 0
    local members2 = 0
    local score1   = 0
    local score2   = 0
    if conflict then
        members1, members2 = conflict:getTeamCounts()
        score1, score2     = conflict:getTeamScores()
    end

    local mc        = GetPlayerByID(session.mcId)
    local mcPresent = mc and mc:getZoneID() == session.zoneId

    local flags =
        (entry and 1 or 0) +
        bit.lshift(entry and entry:getTeamIndex() or 0, 1) +
        bit.lshift(mcPresent and 1 or 0, 3) +
        bit.lshift(player:getLocalVar(xi.conflict.localVar.DIORAMA_GREETED), 5) +
        bit.lshift(session.lastResult or 0, 6) +
        bit.lshift(rules.entryCancel and 1 or 0, 8) +
        bit.lshift(rules.midMatchEntry and 1 or 0, 9)

    local params =
    {
        [0] = flags,
        [1] = members1 + bit.lshift(members2, 8),
        [2] = score1 + bit.lshift(score2, 16),
        [3] = session.phase + bit.lshift(rules.entryType, 8),
        [4] = session.reservedFrom - xi.time.VANADIEL_EPOCH,
        [5] = session.matchStart and session.matchStart - xi.time.VANADIEL_EPOCH or 0,
        [6] = session.matchEnd and session.matchEnd - xi.time.VANADIEL_EPOCH or 0,
    }

    if mc and mcPresent then
        params.strings = { [0] = mc:getName() }
    end

    return params
end

-- Kept out of onMenuOption, which luacheck already finds too complex with it inlined.
local function decodeSetting(settingInfo, value)
    if settingInfo.kind == valueKind.ALLOW then
        return value == 1
    elseif settingInfo.kind == valueKind.PROHIBIT then
        return value == 0
    elseif settingInfo.kind == valueKind.MATCH_TYPE then
        return value == matchStyle[xi.conflictType.BEST_OF_THREE] and xi.conflictType.BEST_OF_THREE or xi.conflictType.ALL_OR_NOTHING
    elseif settingInfo.kind == valueKind.LIMIT then
        return value == noScoringLimit and 0 or value
    end

    return value
end

-- Applies one MC menu choice. True when it was refused.
xi.conflict.diorama.onMenuOption = function(session, player, code, value)
    local command = diorama.command
    local phase   = diorama.phase

    local settingInfo = settingByCode[code]
    if settingInfo then
        return diorama.setRule(session, settingInfo.rule, decodeSetting(settingInfo, value)) ~= diorama.ruleError.NONE
    end

    if code == command.MOVE_HERALD then
        if diorama.setRule(session, 'heraldSpot', value) ~= diorama.ruleError.NONE then
            return true
        end

        diorama.moveHerald(player:getZone(), value)
    elseif code == command.LOCATION_PRESET then
        local preset = locationPresets[value]
        if
            not preset or
            session.phase ~= phase.SETTING
        then
            return true
        end

        for rule, presetValue in pairs(preset) do
            session.rules[rule] = presetValue
        end

        diorama.moveHerald(player:getZone(), preset.heraldSpot)
    elseif code == command.CLEAR_ENTRIES then
        if session.phase ~= phase.SETTING then
            return true
        end

        session.roster = {}
    elseif code == command.RESET_RULES then
        if session.phase ~= phase.SETTING then
            return true
        end

        session.rules = diorama.defaultRules()
        diorama.moveHerald(player:getZone(), session.rules.heraldSpot)
    elseif code == command.OPEN_ENTRIES then
        return not diorama.openEntries(session)
    elseif code == command.START_MATCH then
        return not diorama.startMatch(session)
    elseif code == command.CLOSE_ENTRIES then
        if session.phase ~= phase.ENTRY then
            return true
        end

        session.phase = phase.SETTING
    elseif
        code == command.CANCEL_OWN_ENTRY or
        code == command.CANCEL_IN_MATCH
    then
        return not diorama.cancelEntry(session, player)
    elseif
        code == command.AUTO_BALANCE or
        code == command.SHUFFLE
    then
        local conflict = player:getZone():getConflict()
        if
            session.phase ~= phase.ENTRY or
            not conflict or
            #conflict:getEntries() < 2
        then
            return true
        end

        if code == command.AUTO_BALANCE then
            diorama.autoBalance(session)
        else
            diorama.shuffle(session)
        end
    elseif code == command.STOP_MATCH then
        return not diorama.stopMatch(session)
    elseif code == command.CANCEL_MATCH then
        return not diorama.cancelMatch(session)
    elseif code == command.NEXT_MATCH then
        return not diorama.prepareNextMatch(session)
    else
        -- TODO: Ballista Royale rules, whose tournament presets were never captured, land here.
        return true
    end

    return false
end

xi.conflict.diorama.herald.onTrigger = function(player, npc)
    local session = diorama.getSession(player:getZoneID())

    -- Without a reservation the Herald only greets.
    if not session then
        player:startEvent(diorama.event.TALK)
        return
    end

    local eventId = session.mcId == player:getID() and diorama.event.MC_MENU or diorama.event.TALK
    player:startEvent(eventId, diorama.getHeraldParams(session, player))
    player:setLocalVar(xi.conflict.localVar.DIORAMA_GREETED, 1)
end

-- An entry application opens by showing the Herald a page from the reservation's book.
xi.conflict.diorama.herald.onTrade = function(player, npc, trade)
    local zoneId  = player:getZoneID()
    local session = diorama.getSession(zoneId)

    -- TODO: Capture needed. Refuse a page from another or an expired reservation, with their own lines.
    if
        not npcUtil.tradeHasOnly(trade, xi.item.PAGE_OF_THE_BALLISTA_REDBOOK) and
        not npcUtil.tradeHasOnly(trade, xi.item.PAGE_OF_THE_BALLISTA_WHITEBOOK)
    then
        return
    end

    local ID = zones[zoneId]
    if
        not session or
        session.phase < diorama.phase.ENTRY or
        session.phase > diorama.phase.MATCH
    then
        player:showText(npc, ID.text.NOT_ACCEPTING_ENTRIES)
        return
    end

    local entry = player:getConflictEntry()
    player:startEvent(diorama.event.APPLY,
    {
        [0] = entry and 1 or 0,
        [1] = entry and entry:getTeamIndex() or 0,
        [2] = session.rules.entryType,
        [3] = session.phase,
    })
end

-- Event 2's reply in p7.
local applyReply =
{
    ACCEPTED    = 0,
    NOT_TAKING  = 1,
    BOTH_FULL   = 2,
    SIDE_DENIED = 3, -- Names the side in p0 and asks again.
    SILENT      = 4,
}

local function onApplication(session, player, npc, option)
    local result  = diorama.entryResult
    local ID      = zones[player:getZoneID()]

    local pickedSide =
        session.rules.entryType == diorama.entryType.FREE or
        session.rules.entryType == diorama.entryType.OPEN

    -- The side is the player's only where the client offers the choice. The MC sorts the rest.
    local side
    if pickedSide then
        side = option == 1 and diorama.team.GRIFFONS or diorama.team.WYVERNS
    end

    local outcome = diorama.apply(session, player, side)

    local reply = applyReply.SILENT
    if
        outcome == result.ACCEPTED or
        outcome == result.MOVED
    then
        reply = applyReply.ACCEPTED
    elseif outcome == result.CLOSED then
        reply = applyReply.NOT_TAKING
    elseif outcome == result.SIDE_FULL then
        reply = side and applyReply.SIDE_DENIED or applyReply.BOTH_FULL
    elseif outcome == result.LEVEL_TOO_LOW then
        player:showText(npc, ID.text.MINIMUM_LEVEL_DENIED, session.rules.minimumLevel)
    end

    -- Retail sends the acceptance line before the reply.
    local entry = player:getConflictEntry()
    if entry and reply == applyReply.ACCEPTED then
        player:messageSpecial(ID.text.ENTRY_ACCEPTED, entry:isTempEntry() and 1 or 0, entry:getTeamIndex(), session.rules.entryType, session.phase)
    end

    player:updateEvent({ [0] = side, [7] = reply })
end

xi.conflict.diorama.herald.onEventUpdate = function(player, csid, option, npc)
    -- A menu never moves the player, so ignore the position the client sends back.
    player:setLocalVar('noPosUpdate', 1)

    local session = diorama.getSession(player:getZoneID())
    if not session then
        return
    end

    if csid == diorama.event.APPLY then
        onApplication(session, player, npc, option)
        return
    end

    if option == refreshOption then
        player:updateEvent(unpack(diorama.getRulesBlock(session, 0)))
        return
    end

    -- Only the MC's menu changes anything. The client sends a setting only when its value changes.
    if
        csid ~= diorama.event.MC_MENU or
        session.mcId ~= player:getID()
    then
        return
    end

    local isRefused = diorama.onMenuOption(session, player, bit.band(option, 0xFFFF), bit.rshift(option, 16))
    player:updateEvent(unpack(diorama.getRulesBlock(session, isRefused and 1 or 0)))
end

-- The MC's menu acts on the update, and its finish repeats the last choice, so only a discharge
-- from the talk event is left to act on here.
xi.conflict.diorama.herald.onEventFinish = function(player, csid, option, npc)
    local session = diorama.getSession(player:getZoneID())
    local entry   = player:getConflictEntry()

    if
        not session or
        csid ~= diorama.event.TALK or
        option ~= 1 or
        not entry
    then
        return
    end

    local ID      = zones[player:getZoneID()]
    local teamIdx = entry:getTeamIndex()
    if diorama.cancelEntry(session, player) then
        player:showText(npc, ID.text.NO_LONGER_MEMBER, teamIdx)
    else
        player:showText(npc, ID.text.DISCHARGE_DENIED)
    end
end

-- Pursuivants stand at the Herald's posts, in spawn order, and each has its own event.
local function getPursuivantPost(npc)
    local pursuivants = npc:getZone():queryEntitiesByName('Pursuivant')
    for post, pursuivant in ipairs(pursuivants) do
        if pursuivant:getID() == npc:getID() then
            return post - 1
        end
    end

    return 0
end

xi.conflict.diorama.pursuivantChoice =
{
    TO_HERALD = 1,
    TO_JEUNO  = 2,
}

xi.conflict.diorama.pursuivant.onTrigger = function(player, npc)
    local session = diorama.getSession(player:getZoneID())
    local rules   = session and session.rules or diorama.defaultRules()
    local post    = getPursuivantPost(npc)

    player:startEvent(diorama.event.PURSUIVANT_OFFSET + post,
    {
        [0] = rules.heraldSpot,
        [1] = post,
        [2] = session and session.phase or diorama.phase.NONE,
    })
end

-- Both teleports ask first. Neither has a refusal the client shows, so both are allowed.
xi.conflict.diorama.pursuivant.onEventUpdate = function(player, csid, option, npc)
    -- A menu never moves the player, so ignore the position the client sends back.
    player:setLocalVar('noPosUpdate', 1)

    player:updateEvent(1)
end

xi.conflict.diorama.pursuivant.onEventFinish = function(player, csid, option, npc)
    local post = getPursuivantPost(npc)
    if csid ~= diorama.event.PURSUIVANT_OFFSET + post then
        return
    end

    local choice = diorama.pursuivantChoice
    if option == choice.TO_JEUNO then
        -- TODO: Capture needed. Where retail sets you down. This is beside Tillecoe.
        player:setPos(36.000, 0.000, -6.400, 128, xi.zone.RULUDE_GARDENS)
        return
    end

    local session = diorama.getSession(player:getZoneID())
    local rules   = session and session.rules or diorama.defaultRules()

    -- The client offers the Herald neither mid-match nor at his own post, so a crafted choice is refused.
    if
        option ~= choice.TO_HERALD or
        session and session.phase == diorama.phase.MATCH or
        post == rules.heraldSpot
    then
        return
    end

    local arrival = pursuivantArrivals[rules.heraldSpot]
    player:setPos(arrival[1], arrival[2], arrival[3])
end
