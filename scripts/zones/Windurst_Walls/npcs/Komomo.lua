-----------------------------------
-- Area: Windurst Walls
--  NPC: Komomo
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -186.102, y = -2.593, z = 151.227, wait = 4700 },
    { x = -185.790, y = -2.560, z = 149.930 },
    { x = -187.160, y = -2.540, z = 149.540 },
    { x = -188.750, y = -2.650, z = 150.680 },
    { x = -188.660, y = -2.660, z = 151.690 },
    { x = -188.070, y = -2.550, z = 152.290 },
    { x = -185.540, y = -2.630, z = 151.680 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
