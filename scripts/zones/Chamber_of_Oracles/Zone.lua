-----------------------------------
-- Zone: Chamber_of_Oracles (168)
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
end

zoneObject.onConquestUpdate = function(zone, updatetype, influence, owner, ranking, isConquestAlliance)
    xi.conquest.onConquestUpdate(zone, updatetype, influence, owner, ranking, isConquestAlliance)
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    if
        player:getXPos() == 0 and
        player:getYPos() == 0 and
        player:getZPos() == 0
    then
        player:setPos(-177.804, -2.765, -37.893, 179)
    end

    return cs
end

zoneObject.afterZoneIn = function(player)
    -- Everyone in the zone gets the set again on each arrival.
    for _, member in pairs(player:getZone():getPlayers()) do
        member:entityVisualPacket('makm', player)
        member:entityVisualPacket('mbkm', player)
        member:entityVisualPacket('mckm', player)
        member:entityVisualPacket('mdkm', player)
        member:entityVisualPacket('makc', player)
        member:entityVisualPacket('crki', player)
    end
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
end

return zoneObject
