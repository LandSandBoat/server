-----------------------------------
-- Zone: Walk_of_Echoes_P2
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    return cs
end

zoneObject.afterZoneIn = function(player)
    player:entityVisualPacket('sta1')
    player:entityVisualPacket('sta2')
    player:entityVisualPacket('sta3')
    player:entityVisualPacket('sta4')
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
end

return zoneObject
