-----------------------------------
-- Area: Diorama Abdhaljs-Ghelsba (43)
--  NPC: Herald
-- !pos -203.652 -10.000 252.509 43
-- Runs a private Ballista match for the Master of Ceremonies.
-----------------------------------
require('scripts/globals/conflict/diorama_events')
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrade = function(player, npc, trade)
    xi.conflict.diorama.herald.onTrade(player, npc, trade)
end

entity.onTrigger = function(player, npc)
    xi.conflict.diorama.herald.onTrigger(player, npc)
end

entity.onEventUpdate = function(player, csid, option, npc)
    xi.conflict.diorama.herald.onEventUpdate(player, csid, option, npc)
end

entity.onEventFinish = function(player, csid, option, npc)
    xi.conflict.diorama.herald.onEventFinish(player, csid, option, npc)
end

return entity
