-----------------------------------
-- Area: Castle Zvahl Keep
--  NPC: Geomagnetic Fount
-- !pos -68.364 0.000 -18.744 162
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
