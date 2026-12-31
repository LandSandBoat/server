-----------------------------------
-- Zone: Windurst_Waters (238)
-----------------------------------
local ID = zones[xi.zone.WINDURST_WATERS]
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
    -- Used for Windurst Mission 1-3
    zone:registerCuboidTriggerArea(1, 23, -12, -208, 31, -8, -197)

    xi.events.harvestFestival.applyHalloweenNpcCostumes(zone:getID())
end

zoneObject.onZoneIn = function(player, prevZone)
    return xi.moghouse.onMoghouseZoneEvent(player, prevZone)
end

zoneObject.onConquestUpdate = function(zone, updatetype, influence, owner, ranking, isConquestAlliance)
    xi.conquest.onNonRegionConquestUpdate(zone, updatetype, ranking, isConquestAlliance)
end

-- Jatan-Paratan performs at night, Yuli Yaam performs during the day
-- Talking to either one outside their own shift stops them until the server restarts
-- TODO: Capture needed for a firm answer on what stops them
zoneObject.onGameHour = function(zone)
    local jatanParatan = GetNPCByID(ID.npc.JATAN_PARATAN)
    local yuliYaam     = GetNPCByID(ID.npc.YULI_YAAM)
    if not jatanParatan or not yuliYaam then
        return
    end

    local hour          = VanadielHour()
    local isNight       = hour >= 18 or hour < 6
    local jatanPerforms = isNight and jatanParatan:getLocalVar('stopped') == 0
    local yuliPerforms  = not isNight and yuliYaam:getLocalVar('stopped') == 0

    jatanParatan:setAnimation(jatanPerforms and xi.animation.ANIMATION_34 or xi.animation.NONE)
    yuliYaam:setAnimation(yuliPerforms and xi.animation.ANIMATION_34 or xi.animation.NONE)
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
end

return zoneObject
