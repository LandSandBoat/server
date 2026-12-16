-----------------------------------
-- Area: Davoi
--  NPC: Geomagnetic Fount
-- !pos 111.277 -5.014 -107.439 149
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
