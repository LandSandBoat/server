-----------------------------------
-- Zone: Mamool_Ja_Training_Grounds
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
    if csid == 102 then
        local instance = player:getInstance()
        if not instance then
            return
        end

        local chars = instance:getChars()
        for _, entity in pairs(chars) do
            entity:setPos(0, 0, 0, 0, xi.zone.BHAFLAU_THICKETS)
        end
    end
end

zoneObject.onInstanceLoadFailed = function()
    return xi.zone.BHAFLAU_THICKETS
end

return zoneObject
