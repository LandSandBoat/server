-----------------------------------
-- Area: West Ronfaure
--  NPC: Geomagnetic Fount
-- !pos -704.875 -39.455 22.311 100
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
