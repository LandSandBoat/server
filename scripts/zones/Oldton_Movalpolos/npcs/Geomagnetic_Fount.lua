-----------------------------------
-- Area: Oldton Movalpolos
--  NPC: Geomagnetic Fount
-- !pos 177.549 7.378 -97.327 11
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
