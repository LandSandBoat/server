-----------------------------------
-- Zone: Open_sea_route_to_Al_Zahbi (46)
-----------------------------------
local ID = zones[xi.zone.OPEN_SEA_ROUTE_TO_AL_ZAHBI]
-----------------------------------
---@type TZone
local zoneObject = {}

-- Deck mob slots.
local slots =
{
    { id = ID.mob.GUGRU_CRAB[1] },
    { id = ID.mob.GUGRU_CRAB[2] },
    { id = ID.mob.OCEAN_JAGIL[1] },
    { id = ID.mob.OCEAN_JAGIL[2] },
    { id = ID.mob.OCEAN_KRAKEN },
    { id = ID.mob.REVENANT, night = true },
    { id = ID.mob.THUNDER_ELEMENTAL, weather = { xi.weather.THUNDER, xi.weather.THUNDERSTORMS } },
    { id = ID.mob.WATER_ELEMENTAL, weather = { xi.weather.RAIN, xi.weather.SQUALL } },
}

zoneObject.onInitialize = function(zone)
end

zoneObject.onZoneTick = function(zone)
    xi.ferry.onZoneTick(zone, slots)
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    -- Put ashore anyone who logs in after their voyage ended.
    -- A player with no saved leg never finished boarding and stays.
    local departure = GetVoyageDeparture(xi.zone.OPEN_SEA_ROUTE_TO_AL_ZAHBI)
    local boarded   = player:getCharVar('[transport]departure')
    if departure and boarded ~= 0 and departure ~= boarded then
        return { 1027, -1, bit.bor(xi.cutsceneFlag.RESET_CAMERA, xi.cutsceneFlag.NO_PCS) }
    end

    if
        player:getXPos() == 0 and
        player:getYPos() == 0 and
        player:getZPos() == 0
    then
        local position = math.randomInt(-2, 2) + 0.150
        player:setPos(position, -2.100, 3.250, 64)
    end

    return cs
end

zoneObject.onTransportEvent = function(player, prevZoneId, transportName)
    player:startEvent(1028)
    player:messageSpecial(ID.text.DOCKING_IN_AL_ZAHBI)
end

zoneObject.onTransportVoyageEnd = function(zone)
    xi.ferry.onTransportVoyageEnd(zone)
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onZoneWeatherChange = function(weather)
    xi.ferry.onWeatherChange(weather, slots)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    if csid == 1028 then
        player:setPos(0, 0, 0, 0, xi.zone.AHT_URHGAN_WHITEGATE)

    -- Put ashore at login. No arrival cutscene.
    elseif csid == 1027 then
        player:setPos(-11.974, 1.999, -142.464, 80, xi.zone.AHT_URHGAN_WHITEGATE)
    end
end

return zoneObject
