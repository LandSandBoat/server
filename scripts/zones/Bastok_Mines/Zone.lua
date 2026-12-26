-----------------------------------
-- Zone: Bastok_Mines (234)
-----------------------------------
local ID = zones[xi.zone.BASTOK_MINES]
-----------------------------------
---@type TZone
local zoneObject = {}

zoneObject.onInitialize = function(zone)
    xi.events.starlightCelebration.onZoneInitialize(zone)
    xi.server.setExplorerMoogles(ID.npc.EXPLORER_MOOGLE)

    xi.events.harvestFestival.applyHalloweenNpcCostumes(zone:getID())
    xi.rentalChocobo.initZone(zone)
    xi.chocoboGame.clearRecord(zone)
end

zoneObject.onZoneIn = function(player, prevZone)
    return xi.moghouse.onMoghouseZoneEvent(player, prevZone)
end

zoneObject.onConquestUpdate = function(zone, updatetype, influence, owner, ranking, isConquestAlliance)
    xi.conquest.onNonRegionConquestUpdate(zone, updatetype, ranking, isConquestAlliance)
end

zoneObject.onTriggerAreaEnter = function(player, triggerArea)
end

zoneObject.onEventUpdate = function(player, csid, option, npc)
end

zoneObject.onEventFinish = function(player, csid, option, npc)
end

return zoneObject
