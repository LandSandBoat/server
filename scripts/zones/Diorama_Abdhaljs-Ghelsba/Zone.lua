-----------------------------------
-- Zone: Diorama_Abdhaljs-Ghelsba
-----------------------------------
require('scripts/globals/conflict/diorama_events')
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    xi.conflict.onZoneIn(player)

    return cs
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
    xi.conflict.onEventUpdate(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    xi.conflict.onEventFinish(player, csid, option, npc)
end

return zoneObject
