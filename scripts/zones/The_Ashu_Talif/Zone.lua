-----------------------------------
-- Zone: The_Ashu_Talif (60)
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
end

zoneObject.onInstanceZoneIn = function(player, instance)
    player:addTempItem(5349)
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 102 then
        player:setPos(0, 0, 0, 0, 54)
    end
end

zoneObject.onInstanceLoadFailed = function()
    return xi.zone.ARRAPAGO_REEF
end

return zoneObject
