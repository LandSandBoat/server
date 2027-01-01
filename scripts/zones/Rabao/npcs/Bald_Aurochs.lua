-----------------------------------
-- Area: Rabao
--  NPC: Bald Aurochs
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x =  9.343, y =  1.220, z = -64.403, wait = 3700 },
    { x = 10.698, y = -1.637, z = -76.171, wait = 3700 },
    { x =  8.973, y = -1.176, z = -82.601, wait = 3700 },
    { x = -1.666, y =  0.000, z = -79.405, wait = 5700 },
    { x = -2.386, y =  0.557, z = -73.129, wait = 3700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
