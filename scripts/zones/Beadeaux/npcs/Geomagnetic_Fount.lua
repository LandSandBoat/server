-----------------------------------
-- Area: Beadeaux
--  NPC: Geomagnetic Fount
-- !pos -101.002 23.615 111.017 147
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
