-----------------------------------
-- Zone: San_dOria-Jeuno_Airship
-----------------------------------
---@type TZone
local zoneObject = {}

-- Where players who log in after the airship docked get off.
local berths =
{
    [xi.zone.PORT_SAN_DORIA] = {  -0.879, -0.436,  44.354, 128 },
    [xi.zone.PORT_JEUNO    ] = { -87.247, 11.999, 115.978, 128 },
}

zoneObject.onInitialize = function(zone)
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    if player:getXPos() == 0 or player:getYPos() == 0 or player:getZPos() == 0 then
        player:setPos(math.randomFloat(-4, 4), 1.062, math.randomFloat(-22, -12))
    end

    -- No flight under way. This player logged in after it docked.
    if GetVoyageDeparture(xi.zone.SAN_DORIA_JEUNO_AIRSHIP) == 0 then
        player:setLocalVar('[airship]docked', 1)
    end

    return cs
end

zoneObject.onTransportEvent = function(player, prevZoneId, transportName)
    -- Riders get off where the flight landed.
    local port = transportName == 'jeuno_sandoria_airship' and xi.zone.PORT_SAN_DORIA or xi.zone.PORT_JEUNO

    player:setLocalVar('[airship]port', port)
    player:startEvent(100)
end

zoneObject.onGameHour = function(zone)
    local qmObj        = zone:queryEntitiesByName('qm1')[1]
    local vanadielHour = VanadielHour()

    if
        (getVanadielMoonCycle() == xi.moonCycle.FULL_MOON) and
        (vanadielHour >= 18 or
        vanadielHour < 6)
    then
        qmObj:setStatus(xi.status.NORMAL)
    else
        qmObj:setStatus(xi.status.DISAPPEAR)
    end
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
