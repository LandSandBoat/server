-----------------------------------
-- Zone: Nashmau (53)
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
    zone:registerCuboidTriggerArea(1, 0, 0.0, -50, 20, 0.0, -35) -- In front of boat customs
    zone:registerCuboidTriggerArea(571, -8.9, -3.2, -122.2, 13.6, 3.5, -104.0) -- Whitegate boat boarding area
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = { }

    if
        player:getXPos() == 0 and
        player:getYPos() == 0 and
        player:getZPos() == 0
    then
        if
            player:hasKeyItem(xi.keyItem.SILVER_SEA_FERRY_TICKET) and
            prevZone == xi.zone.SILVER_SEA_ROUTE_TO_NASHMAU
        then
            cs = { 201, -1, bit.bor(xi.cutsceneFlag.RESET_CAMERA, xi.cutsceneFlag.NO_PCS) }
            player:setPos(11, 2, -102, 128)
        else
            player:setPos(40.658, -7.527, -24.001, 128)
        end
    end

    -- Logged out on the docked boat. Move them to the dock.
    -- Capture needed. Assumed the same as the Mhaura capture.
    local zone = player:getZone()
    if zone and zone:isPointInTriggerArea(571, player:getPos()) then
        player:setPos(11.999, 1.999, -101.645, 194)
    end

    return cs
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onTriggerAreaLeave = function(player, triggerArea)
end

zoneObject.onTransportEvent = function(player, prevZoneId, transportName)
    if prevZoneId == xi.zone.SILVER_SEA_ROUTE_TO_AL_ZAHBI then
        if player:hasKeyItem(xi.keyItem.SILVER_SEA_FERRY_TICKET) then
            player:startEvent(200, {
                isHidden = true,
                flags    = bit.bor(
                    xi.cutsceneFlag.RESET_CAMERA,
                    xi.cutsceneFlag.NO_PCS,
                    xi.cutsceneFlag.NO_IDLE_WAIT
                ),
            })
        else
            player:setPos(11, 2, -102, 128)
        end
    end
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 200 then
        player:setPos(0, -2, 0, 0, xi.zone.SILVER_SEA_ROUTE_TO_AL_ZAHBI)
    end
end

return zoneObject
