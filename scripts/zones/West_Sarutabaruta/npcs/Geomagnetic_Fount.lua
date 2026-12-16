-----------------------------------
-- Area: West Sarutabaruta
--  NPC: Geomagnetic Fount
-- !pos -267.979 -18.967 660.177 115
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
