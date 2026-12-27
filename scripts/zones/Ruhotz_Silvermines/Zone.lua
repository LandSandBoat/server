-----------------------------------
-- Zone: Ruhotz_Silvermines
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 10000 then
        player:setPos(-385.602, 21.970, 456.359, 0, 90)
    end
end

zoneObject.onInstanceLoadFailed = function()
    -- NOTE: This instance has several connection points, and once
    -- utilized should send the the appropriate area on load fail.
end

return zoneObject
