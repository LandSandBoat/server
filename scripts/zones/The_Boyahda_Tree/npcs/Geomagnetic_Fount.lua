-----------------------------------
-- Area: The Boyahda Tree
--  NPC: Geomagnetic Fount
-- !pos 25.111 5.771 131.153 153
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
