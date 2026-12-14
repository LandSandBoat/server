-----------------------------------
-- Zone: Carpenters_Landing (2)
-----------------------------------
local func = require('scripts/zones/Carpenters_Landing/globals')
-----------------------------------
---@type TZone
local zoneObject = {}

-- Dock spot for each barge boarding area.
local docks =
{
    [1] = { -302.415, -1.982,  505.614,  96 }, -- North landing
    [2] = {  230.785, -1.986, -530.009, 129 }, -- South landing
    [3] = { -136.983, -2.000,   60.653,  96 }, -- Central landing
}

zoneObject.onInitialize = function(zone)
    zone:registerCuboidTriggerArea(1, -313.76, -15.0,  503.71, -270.63, 2.2,  531.71, -0.7854) -- Barge at north landing
    zone:registerCuboidTriggerArea(2,  232.38, -15.0, -552.54,  260.38, 2.2, -509.42)          -- Barge at south landing
    zone:registerCuboidTriggerArea(3, -145.76, -15.0,   57.95, -102.64, 2.2,   85.95, -0.7854) -- Barge at central landing

    xi.helm.initZone(zone, xi.helmType.LOGGING)
    func.herculesTreeOnGameHour()
end

zoneObject.onZoneTick = function(zone)
    xi.barge.onZoneTick(zone)
end

zoneObject.onZoneIn = function(player, prevZone)
    if
        player:getXPos() == 0 and
        player:getYPos() == 0 and
        player:getZPos() == 0
    then
        if prevZone == xi.zone.PHANAUET_CHANNEL then
            return xi.barge.onZoneIn(player, prevZone)
        end

        player:setPos(6.509, -9.163, -819.333, 239)
    end

    -- Logged out on the docked barge. Move them to the landing.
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

zoneObject.onConquestUpdate = function(zone, updatetype, influence, owner, ranking, isConquestAlliance)
    xi.conquest.onConquestUpdate(zone, updatetype, influence, owner, ranking, isConquestAlliance)
end

zoneObject.onGameHour = function(zone)
    local hour = VanadielHour()

    if hour == 7 or hour == 22 then
        func.herculesTreeOnGameHour()
    end
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
    local triggerAreaID = triggerArea:getTriggerAreaID()
    if triggerAreaID <= 3 then
        -- entered one of the Barges
        player:setLocalVar('[barge]aboard', triggerAreaID)
    end
end

zoneObject.onTriggerAreaLeave = function(player, triggerArea)
    player:setLocalVar('[barge]aboard', 0)
end

zoneObject.onTransportEvent = function(player, prevZoneId, transportName)
    xi.barge.onTransportEvent(player, prevZoneId, transportName)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 14 or csid == 40 then
        player:setPos(math.randomFloat(-10.3, -9.38), -2, math.randomFloat(-0.35, 0.6), 0, xi.zone.PHANAUET_CHANNEL)
    elseif csid == 16 then
        player:setPos(math.randomFloat(9.3, 10.05), -2, math.randomFloat(0.42, 0.6), 128, xi.zone.PHANAUET_CHANNEL)
    end
end

zoneObject.onZoneOut = function(player)
    xi.helm.onZoneOut(player)
end

return zoneObject
