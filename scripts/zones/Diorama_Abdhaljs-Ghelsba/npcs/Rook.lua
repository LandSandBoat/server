-----------------------------------
-- Area: Diorama Abdhaljs-Ghelsba (43)
--  NPC: Rook
-- !pos -161.964 -10.000 260.400 43
-- Petras are thrown into these to score during a Diorama Ballista match.
-----------------------------------
require('scripts/globals/conflict/rook')
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.conflict.rook.onTrigger(player, npc)
end

entity.onEventFinish = function(player, csid, option, npc)
    xi.conflict.rook.onEventFinish(player, csid, option, npc)
end

return entity
