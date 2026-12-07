-----------------------------------
-- Conflict (Ballista) city Pursuivant: lends the Ballista key items and teleports to the next
-- match. The field Pursuivants appear at the match camps.
-----------------------------------
require('scripts/globals/conflict/constants')
require('scripts/globals/conflict/utils')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}
xi.conflict.pursuivant = xi.conflict.pursuivant or {}
xi.conflict.pursuivant.field = xi.conflict.pursuivant.field or {}

local eventByZone =
{
    [xi.zone.RULUDE_GARDENS      ] =  69,
    [xi.zone.PORT_BASTOK         ] = 304,
    [xi.zone.WINDURST_WATERS     ] = 870,
    [xi.zone.NORTHERN_SAN_DORIA  ] = 760,
    [xi.zone.AHT_URHGAN_WHITEGATE] = 773,
}

-- The client's menu lines. The rest are client-side calendar lines, or Brenner, which we don't run.
local menu =
{
    TELEPORT       = 3,
    BORROW_EARRING = 5,
    BORROW_SHOVEL  = 6,
    BORROW_BAND    = 7,
}

local loanByOption =
{
    [menu.BORROW_EARRING] = xi.keyItem.BALLISTA_EARRING,
    [menu.BORROW_SHOVEL]  = xi.keyItem.PETRA_SHOVEL,
    [menu.BORROW_BAND]    = xi.keyItem.BALLISTA_BAND,
}

-- The client picks the line it sends back, so every handler checks this again.
xi.conflict.isEnlisted = function(player)
    return player:getRank(player:getNation()) >= xi.conflict.minimumRank and
        player:hasKeyItem(xi.keyItem.BALLISTA_LICENSE)
end

xi.conflict.pursuivant.onTrigger = function(player, npc)
    local eventId = eventByZone[player:getZoneID()]
    if not eventId then
        return
    end

    -- Bits 0-1 nation, 2-5 rank, 6 licence, 9-11 loaned key items out, 14 the Brenner half.
    local nation = player:getNation()
    local flags  = nation + bit.lshift(math.min(player:getRank(nation), 15), 2)

    if player:hasKeyItem(xi.keyItem.BALLISTA_LICENSE) then
        flags = flags + 0x40
    end

    if player:hasKeyItem(xi.keyItem.PETRA_SHOVEL) then
        flags = flags + 0x200
    end

    if player:hasKeyItem(xi.keyItem.BALLISTA_EARRING) then
        flags = flags + 0x400
    end

    if player:hasKeyItem(xi.keyItem.BALLISTA_BAND) then
        flags = flags + 0x800
    end

    player:startEvent(eventId, flags)
end

xi.conflict.pursuivant.onEventUpdate = function(player, csid, option, npc)
    -- A menu never moves the player, so ignore the position the client sends back.
    player:setLocalVar('noPosUpdate', 1)

    if
        csid ~= eventByZone[player:getZoneID()] or
        bit.band(option, 0xFFFF) ~= menu.TELEPORT
    then
        return
    end

    local nextMatch = xi.conflict.getNextBallistaInfo()
    local hasFare   = player:hasKeyItem(xi.keyItem.BALLISTA_INSTAPORT) or
        player:getCurrency('ballista_point') >= xi.conflict.teleportCost

    -- Reply 1 is "I am sorry, but I cannot teleport you at this time". The client waits for one.
    -- An Instaport cannot be spent from inside a match.
    -- TODO: Capture needed. Event 69 also refuses below the level requirement.
    -- TODO: Capture needed. Event 69 also refuses with under twenty-four hours left before the next match.
    if
        nextMatch.zoneId == 0 or
        not hasFare or
        player:getConflictEntry() or
        not xi.conflict.isEnlisted(player) or
        player:getLocalVar(xi.conflict.localVar.TELEPORTING) == 1
    then
        player:updateEvent(1)
        return
    end

    -- The fare is spent once the trip is under way, and the client can repeat the update before then.
    player:setLocalVar(xi.conflict.localVar.TELEPORTING, 1)
    player:updateEvent(0)

    -- Long enough for the client to finish the event it is still playing out.
    player:timer(2000, function(timedPlayer)
        timedPlayer:setLocalVar(xi.conflict.localVar.TELEPORTING, 0)
        xi.conflict.teleportToZone(timedPlayer, nextMatch.zoneId)
    end)
end

xi.conflict.pursuivant.onEventFinish = function(player, csid, option, npc)
    if
        csid ~= eventByZone[player:getZoneID()] or
        not xi.conflict.isEnlisted(player)
    then
        return
    end

    local keyItem = loanByOption[option]
    if not keyItem then
        return
    end

    if player:hasKeyItem(keyItem) then
        player:delKeyItem(keyItem)
        player:messageSpecial(zones[player:getZoneID()].text.HAND_OVER_KEYITEM, keyItem)
    else
        npcUtil.giveKeyItem(player, keyItem)
    end
end

xi.conflict.pursuivant.field.setup = function(conflict)
    -- An ad-hoc match can be started outside a Ballista zone, where there is no camp to stand in.
    local zoneInfo = xi.conflict.getZoneInfo(conflict:getZoneID())
    if not zoneInfo then
        return
    end

    local nations = {}
    nations[1], nations[2] = conflict:getTeamNations()

    local zone        = conflict:getZone()
    local pursuivants = {}
    for team = 1, 2 do
        pursuivants[team] = xi.conflict.getPursuivantEntity(zone, nations[team])
    end

    conflict:getTimelineAt(conflict:getStartTime()):addEvent(function()
        for team, pursuivant in pairs(pursuivants) do
            local pos = zoneInfo.pursuivants.pos[team]
            pursuivant:setPos(pos[1], pos[2], pos[3], pos[4])
            pursuivant:setStatus(xi.status.NORMAL)
        end
    end)

    conflict:getTimelineAt(conflict:getEndTime()):addEvent(function()
        for _, pursuivant in pairs(pursuivants) do
            pursuivant:setStatus(xi.status.DISAPPEAR)
        end
    end)
end
