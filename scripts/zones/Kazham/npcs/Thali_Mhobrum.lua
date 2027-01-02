-----------------------------------
-- Area: Kazham
--  NPC: Thali Mhobrum
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 47.224, y = -11.000, z = -44.392, wait = 2700 },
    { x = 53.530, y = -11.000, z = -44.170 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

entity.onTrigger = function(player, npc)
    if player:getCharVar('BathedInScent') == 1 then
        player:startEvent(163) -- scent from Blue Rafflesias
    end
end

return entity
