-----------------------------------
-- Area: Temple of Uggalepih
--  NPC: Geomagnetic Fount
-- !pos -103.000 0.000 -16.000 159
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
