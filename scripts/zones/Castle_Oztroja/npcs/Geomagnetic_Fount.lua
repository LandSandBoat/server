-----------------------------------
-- Area: Castle Oztroja
--  NPC: Geomagnetic Fount
-- !pos -130.954 0.122 -20.926 151
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
