-----------------------------------
-- Area: Pashhow Marshlands
--  NPC: Geomagnetic Fount
-- !pos 209.581 25.000 148.673 109
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
