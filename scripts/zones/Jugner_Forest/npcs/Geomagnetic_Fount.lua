-----------------------------------
-- Area: Jugner Forest
--  NPC: Geomagnetic Fount
-- !pos -178.000 -4.206 502.233 104
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
