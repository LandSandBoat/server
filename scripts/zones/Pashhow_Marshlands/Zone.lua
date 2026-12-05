-----------------------------------
-- Zone: Pashhow_Marshlands (109)
-----------------------------------
local ID = zones[xi.zone.PASHHOW_MARSHLANDS]
require('scripts/missions/amk/helpers')
require('scripts/globals/conflict/core')
require('scripts/globals/conflict/notification')
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
    xi.conquest.setRegionalConquestOverseers(zone:getRegionID())
    xi.voidwalker.zoneOnInit(zone)

    xi.expeditionaryForce.initZone(zone)
end

zoneObject.onZoneIn = function(player, prevZone)
    local cs = -1

    xi.conflict.onZoneIn(player)

    if
        player:getXPos() == 0 and
        player:getYPos() == 0 and
        player:getZPos() == 0
    then
        player:setPos(547.841, 23.192, 696.323, 136)
    end

    -- AMK06/AMK07
    if xi.settings.main.ENABLE_AMK == 1 then
        xi.amk.helpers.tryRandomlyPlaceDiggingLocation(player)
    end

    return cs
end

zoneObject.afterZoneIn = function(player)
    xi.conflict.nextBallistaMatchNotification(player)

    xi.chocoboGame.handleMessage(player)
end

zoneObject.onConquestUpdate = function(zone, updatetype, influence, owner, ranking, isConquestAlliance)
    xi.conquest.onConquestUpdate(zone, updatetype, influence, owner, ranking, isConquestAlliance)
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onZoneWeatherChange = function(weather)
    local toxicTamlyn = GetMobByID(ID.mob.TOXIC_TAMLYN)
    if not toxicTamlyn then
        return
    end

    local currentTime = GetSystemTime()

    if toxicTamlyn:isSpawned() then
        if
            weather ~= xi.weather.RAIN and
            weather ~= xi.weather.SQUALL
        then
            DespawnMob(ID.mob.TOXIC_TAMLYN)
            toxicTamlyn:setLocalVar('spawnTime', currentTime + 3600) -- 1 hour
        end
    else
        if
            (weather == xi.weather.RAIN or weather == xi.weather.SQUALL) and
            toxicTamlyn:getLocalVar('spawnTime') < currentTime
        then
            SpawnMob(ID.mob.TOXIC_TAMLYN)
        end
    end
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
    xi.conflict.onEventUpdate(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
    xi.conflict.onEventFinish(player, csid, option, npc)
end

return zoneObject
