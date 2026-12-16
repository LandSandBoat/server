-----------------------------------
-- Zone: Bibiki_Bay (4)
-----------------------------------
---@type TZone
local zoneObject = {}

-- Dock spot for each Manaclipper boarding area.
local docks =
{
    [1] = {  489.763, -3.003,  708.851, 191 }, -- Sunset Docks
    [2] = { -393.358, -3.000, -387.582, 193 }, -- Purgonorgo Isle
}

zoneObject.onInitialize = function(zone)
    zone:registerCuboidTriggerArea(1,  474, -10,  667,  511, 10,  708) -- Manaclipper while docked at Sunset Docks
    zone:registerCuboidTriggerArea(2, -410, -10, -385, -371, 10, -343) -- Manaclipper while docked at Purgonorgo Isle
end

zoneObject.onZoneIn = function(player, prevZone)
    if
        player:getXPos() == 0 and
        player:getYPos() == 0 and
        player:getZPos() == 0
    then
        local cs = xi.manaclipper.onZoneIn(player, prevZone)

        if cs == -1 then
            player:setPos(669.917, -23.138, 911.655, 111)
        end

        return cs
    end

    -- Logged out on the docked Manaclipper. Move them to the dock.
    -- Capture needed. Assumed the same as the Mhaura capture.
    local zone = player:getZone()
    local pos  = player:getPos()
    for area, dock in pairs(docks) do
        if zone and zone:isPointInTriggerArea(area, pos) then
            player:setPos(dock[1], dock[2], dock[3], dock[4])
            break
        end
    end

    return -1
end

zoneObject.onZoneOut = function(player)
    if player:getStatus() ~= xi.status.SHUTDOWN then
        xi.clamming.removeKit(player)
    end
end

zoneObject.onConquestUpdate = function(zone, updatetype, influence, owner, ranking, isConquestAlliance)
    xi.conquest.onConquestUpdate(zone, updatetype, influence, owner, ranking, isConquestAlliance)
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
    local triggerAreaID = triggerArea:getTriggerAreaID()
    if triggerAreaID <= 2 then
        player:setLocalVar('[manaclipper]aboard', triggerAreaID)
    end
end

zoneObject.onTriggerAreaLeave = function(player, triggerArea)
    player:setLocalVar('[manaclipper]aboard', 0)
end

zoneObject.onTransportEvent = function(player, prevZoneId, transportName)
    xi.manaclipper.onTransportEvent(player, prevZoneId, transportName)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 12 then
        player:startEvent(10, {
            isHidden = true,
            flags    = bit.bor(xi.cutsceneFlag.RESET_CAMERA, xi.cutsceneFlag.NO_PCS),
        }) -- arrive at Sunset Docks CS
    elseif csid == 13 then
        player:startEvent(11, {
            isHidden = true,
            flags    = bit.bor(xi.cutsceneFlag.RESET_CAMERA, xi.cutsceneFlag.NO_PCS),
        }) -- arrive at Purgonorgo Isle CS
    elseif csid == 14 then
        player:setPos(math.randomFloat(16.3, 17.3), -2.999, math.randomFloat(1.5, 2.5), 128, xi.zone.MANACLIPPER)
    elseif csid == 16 then
        player:setPos(math.randomFloat(-17.3, -16.3), -2.999, math.randomFloat(1.5, 2.5), 0, xi.zone.MANACLIPPER)
    end
end

return zoneObject
