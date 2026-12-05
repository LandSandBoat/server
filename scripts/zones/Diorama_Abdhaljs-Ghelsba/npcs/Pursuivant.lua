-----------------------------------
-- Area: Diorama Abdhaljs-Ghelsba (43)
--  NPC: Pursuivant
-- !pos -127.200 -20.530 341.006 43
-- Teleports to the Herald's post, or back to Ru'Lude Gardens.
-----------------------------------
require('scripts/globals/conflict/diorama_events')
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.conflict.diorama.pursuivant.onTrigger(player, npc)
end

entity.onEventUpdate = function(player, csid, option, npc)
    xi.conflict.diorama.pursuivant.onEventUpdate(player, csid, option, npc)
end

entity.onEventFinish = function(player, csid, option, npc)
    xi.conflict.diorama.pursuivant.onEventFinish(player, csid, option, npc)
end

return entity
