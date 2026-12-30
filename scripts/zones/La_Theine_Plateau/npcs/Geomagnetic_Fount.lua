-----------------------------------
-- Area: La Theine Plateau
--  NPC: Geomagnetic Fount
-- !pos -10.523 51.987 -362.174 102
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
