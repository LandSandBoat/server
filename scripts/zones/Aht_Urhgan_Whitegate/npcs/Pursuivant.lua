-----------------------------------
-- Area: Aht Urhgan Whitegate (50)
--  NPC: Pursuivant
-- Type: Conflict (Ballista) staff
-- !setrank <name> 3
-- !addkeyitem BALLISTA_LICENSE
-- !pos -77.686 -5.999 -82.523 50
-----------------------------------
require('scripts/globals/conflict/pursuivant')
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.conflict.pursuivant.onTrigger(player, npc)
end

entity.onEventUpdate = function(player, csid, option, npc)
    xi.conflict.pursuivant.onEventUpdate(player, csid, option, npc)
end

entity.onEventFinish = function(player, csid, option, npc)
    xi.conflict.pursuivant.onEventFinish(player, csid, option, npc)
end

return entity
