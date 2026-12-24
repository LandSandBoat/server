-----------------------------------
-- Area: Tahrongi Canyon
--  NPC: Geomagnetic Fount
-- !pos 128.307 -10.104 -177.120 117
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onFountTrigger(player, npc)
end

return entity
