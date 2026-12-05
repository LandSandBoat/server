-----------------------------------
-- Area: Pashhow Marshlands (109)
--  NPC: Herald
-- !pos 117.104 24.648 156.788 109
-- Runs Conflict (Ballista) sign-up for this zone.
-----------------------------------
require('scripts/globals/conflict/herald')
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.conflict.herald.onTrigger(player, npc)
end

entity.onEventUpdate = function(player, csid, option, npc)
    xi.conflict.herald.onEventUpdate(player, csid, option, npc)
end

entity.onEventFinish = function(player, csid, option, npc)
    xi.conflict.herald.onEventFinish(player, csid, option, npc)
end

return entity
