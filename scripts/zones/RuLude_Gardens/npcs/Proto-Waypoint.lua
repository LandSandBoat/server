-----------------------------------
-- Area: Ru'Lude Gardens
--  NPC: Proto-Waypoint
-- !pos -37.819 0.000 -39.911 243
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
