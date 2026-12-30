-----------------------------------
-- Area: Meriphataud Mountains
--  NPC: Geomagnetic Fount
-- !pos 42.448 5.239 50.973 119
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
