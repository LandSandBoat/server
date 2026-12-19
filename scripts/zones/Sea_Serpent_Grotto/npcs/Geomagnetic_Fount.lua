-----------------------------------
-- Area: Sea Serpent Grotto
--  NPC: Geomagnetic Fount
-- !pos -59.830 18.805 92.782 176
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
