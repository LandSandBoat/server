-----------------------------------
-- Area: Heaven's Tower
--  NPC: Chuqui-Chanqui
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -18.800, y = 0.500, z = -7.050 },
    { x = -20.570, y = 0.500, z = -3.510 },
    { x = -21.262, y = 0.500, z = 0.276, wait = 1500 },
    { x = -20.570, y = 0.500, z = -3.510 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
