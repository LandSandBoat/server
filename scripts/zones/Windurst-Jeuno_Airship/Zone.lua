-----------------------------------
-- Zone: Windurst-Jeuno_Airship
-----------------------------------
---@type TZone
local zoneObject = {}

-- Where players who log in after the airship docked get off.
local berths =
{
    [xi.zone.PORT_WINDURST] = { 228.964, -2.523,   74.623, 159 },
    [xi.zone.PORT_JEUNO   ] = {  14.198, 11.999, -116.658,   0 },
}

zoneObject.onInitialize = function(zone)
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    if player:getXPos() == 0 or player:getYPos() == 0 or player:getZPos() == 0 then
        player:setPos(math.randomFloat(-4, 4), 1.062, math.randomFloat(-22, -12))
    end

    -- No flight under way. This player logged in after it docked.
    if GetVoyageDeparture(xi.zone.WINDURST_JEUNO_AIRSHIP) == 0 then
        player:setLocalVar('[airship]docked', 1)
    end

    return cs
end

zoneObject.onTransportEvent = function(player, prevZoneId, transportName)
    -- Riders get off where the flight landed.
    local port = transportName == 'jeuno_windurst_airship' and xi.zone.PORT_WINDURST or xi.zone.PORT_JEUNO

    player:setLocalVar('[airship]port', port)
    player:startEvent(100)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 100 then
        local port = player:getLocalVar('[airship]port')

        if player:getLocalVar('[airship]docked') == 1 then
            local berth = berths[port]

            player:setPos(berth[1], berth[2], berth[3], berth[4], port)
        else
            player:setPos(0, 0, 0, 0, port)
        end
    end
end

return zoneObject
