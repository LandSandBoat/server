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
xi.conflict.pursuivant.battle = xi.conflict.pursuivant.battle or {}

xi.conflict.pursuivant.battle.onTrigger = function(player, npc)
    local zoneInfo = xi.conflict.getZoneInfo(player:getZoneID())
    if not zoneInfo then
        return
    end

    local params = {}
    params[0] = player:getAllegiance()
    params[1] = xi.conflict.getPursuivantIndex(zoneInfo, npc)
    params[2] = player:getCurrency('ballista_point')
    params[3] = player:hasKeyItem(xi.keyItem.BALLISTA_EARRING) and 1 or 0

    player:startEvent(zoneInfo.events.PURSUIVANT, params)
end

xi.conflict.pursuivant.battle.onEventFinish = function(player, csid, option, npc)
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

    if option == 1 then
        npcUtil.giveKeyItem(player, xi.keyItem.BALLISTA_EARRING)
    elseif option == 2 then
        player:delKeyItem(xi.keyItem.BALLISTA_EARRING)
        player:messageSpecial(zones[player:getZoneID()].text.HAND_OVER_KEYITEM, xi.keyItem.BALLISTA_EARRING)
    end
end
