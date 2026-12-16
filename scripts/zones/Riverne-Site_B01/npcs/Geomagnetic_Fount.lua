-----------------------------------
-- Area: Riverne - Site #B01
--  NPC: Geomagnetic Fount
-- !pos -827.142 -45.357 140.238 29
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
