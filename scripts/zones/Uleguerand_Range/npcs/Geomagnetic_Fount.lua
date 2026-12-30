-----------------------------------
-- Area: Uleguerand Range
--  NPC: Geomagnetic Fount
-- !pos 58.442 -199.381 177.396 5
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
