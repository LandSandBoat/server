-----------------------------------
-- Area: Quicksand Caves
--  NPC: Geomagnetic Fount
-- !pos -896.722 -1.698 -375.598 208
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
