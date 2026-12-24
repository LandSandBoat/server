-----------------------------------
-- Area: North Gustaberg
--  NPC: Geomagnetic Fount
-- !pos -676.965 98.500 356.421 106
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
