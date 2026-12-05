-----------------------------------
-- Conflict (Ballista) field Pursuivant: lends and takes back the Ballista Earring during a match.
-- xi.conflict.pursuivant.field.setup places them at the camps.
-----------------------------------
require('scripts/globals/conflict/pursuivant')
require('scripts/globals/conflict/zoneinfo')
-----------------------------------
xi = xi or {}
xi.conflict = xi.conflict or {}
xi.conflict.pursuivant = xi.conflict.pursuivant or {}
xi.conflict.pursuivant.field = xi.conflict.pursuivant.field or {}

local fieldOption =
{
    BORROW_EARRING = 1,
    RETURN_EARRING = 2,
}

xi.conflict.pursuivant.field.onTrigger = function(player, npc)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo then
        return
    end

    local params = {}
    params[0] = player:getAllegiance()
    params[1] = xi.conflict.getPursuivantIndex(npc)
    params[2] = player:getCurrency('ballista_point')
    params[3] = player:hasKeyItem(xi.keyItem.BALLISTA_EARRING) and 1 or 0

    player:startEvent(zoneInfo.events.PURSUIVANT, params)
end

xi.conflict.pursuivant.field.onEventFinish = function(player, csid, option, npc)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo or csid ~= zoneInfo.events.PURSUIVANT then
        return
    end

    -- The city Pursuivant's gate holds here too, and this one only serves the match.
    if
        not player:getConflictEntry() or
        not xi.conflict.isEnlisted(player)
    then
        return
    end

    if option == fieldOption.BORROW_EARRING then
        npcUtil.giveKeyItem(player, xi.keyItem.BALLISTA_EARRING)
    elseif
        option == fieldOption.RETURN_EARRING and
        player:hasKeyItem(xi.keyItem.BALLISTA_EARRING)
    then
        player:delKeyItem(xi.keyItem.BALLISTA_EARRING)
        player:messageSpecial(zones[player:getZoneID()].text.HAND_OVER_KEYITEM, xi.keyItem.BALLISTA_EARRING)
    end
end
