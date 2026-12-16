-----------------------------------
-- Area: Rabao
--  NPC: Proto-Waypoint
-- !pos 15.927 7.999 11.150 247
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrade = function(player, npc, trade)
    xi.protoWaypoint.onTrade(player, npc, trade)
end

entity.onTrigger = function(player, npc)
    xi.protoWaypoint.onTrigger(player, npc)
end

entity.onEventUpdate = function(player, csid, option, npc)
    xi.protoWaypoint.onEventUpdate(player, csid, option, npc)
end

entity.onEventFinish = function(player, csid, option, npc)
    xi.protoWaypoint.onEventFinish(player, csid, option, npc)
end

return entity
