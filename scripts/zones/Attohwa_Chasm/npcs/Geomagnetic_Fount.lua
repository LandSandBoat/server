-----------------------------------
-- Area: Attohwa Chasm
--  NPC: Geomagnetic Fount
-- !pos 288.633 -21.752 25.448 7
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
