-----------------------------------
-- Zone: Kazham-Jeuno_Airship
-----------------------------------
---@type TZone
local zoneObject = {}

-- Where players who log in after the airship docked get off.
local berths =
{
    [xi.zone.KAZHAM    ] = {  -0.708, -3.999,  -3.811,  64 },
    [xi.zone.PORT_JEUNO] = { -23.985, 11.999, 116.329, 128 }, -- Capture needed. Assumed the same as the other airship captures.
}

zoneObject.onInitialize = function(zone)
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    if player:getXPos() == 0 or player:getYPos() == 0 or player:getZPos() == 0 then
        player:setPos(math.randomFloat(-4, 4), 1.062, math.randomFloat(-22, -12))
    end

    -- No flight under way. This player logged in after it docked.
    if GetVoyageDeparture(xi.zone.KAZHAM_JEUNO_AIRSHIP) == 0 then
        player:setLocalVar('[airship]docked', 1)
    end

    return cs
end

zoneObject.onTransportEvent = function(player, prevZoneId, transportName)
    -- Riders get off where the flight landed.
    local port = transportName == 'jeuno_kazham_airship' and xi.zone.KAZHAM or xi.zone.PORT_JEUNO

    player:setLocalVar('[airship]port', port)
    player:startEvent(10)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 10 then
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
