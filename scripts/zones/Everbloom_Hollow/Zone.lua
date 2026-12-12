-----------------------------------
-- Zone: Everbloom_Hollow
-- !zone 86
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
end

zoneObject.onInstanceZoneIn = function(player, instance)
    -- TODO: Every exit assumes the Underpass Hatch, the only entrance implemented so far.
    if player:getInstance() == nil then
        player:setPos(302.747, -1, -174.367, 31, xi.zone.BATALLIA_DOWNS_S)
        return
    end

    local pos = player:getPos()
    if pos.x == 0 and pos.y == 0 and pos.z == 0 then
        local entrypos = instance:getEntryPos()
        player:setPos(entrypos.x, entrypos.y, entrypos.z, entrypos.rot)
    end
end

zoneObject.onZoneOut = function(player)
    if player:getCharVar('ANOTB_LentMap') == 1 then
        player:delKeyItem(xi.keyItem.MAP_OF_EVERBLOOM_HOLLOW)
        player:setCharVar('ANOTB_LentMap', 0)
    end
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 10000 then
        player:setPos(302.747, -1, -174.367, 31, xi.zone.BATALLIA_DOWNS_S)
    end
end

zoneObject.onInstanceLoadFailed = function()
    -- NOTE: This instance zone has multiple connection points, and once
    -- utilized needs to return the appropriate exit on load fail.
    return xi.zone.BATALLIA_DOWNS_S
end

return zoneObject
