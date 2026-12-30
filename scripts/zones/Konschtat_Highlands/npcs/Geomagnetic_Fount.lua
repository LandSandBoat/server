-----------------------------------
-- Area: Konschtat Highlands
--  NPC: Geomagnetic Fount
-- !pos 596.279 24.287 494.432 108
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
