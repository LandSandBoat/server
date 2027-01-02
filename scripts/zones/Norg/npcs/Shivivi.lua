-----------------------------------
-- Area: Norg
--  NPC: Shivivi
-- !pos 68.729 -6.281 -6.432 252
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 48.345, y = -6.281, z =  2.369, wait = 5700 },
    { x = 52.810, y = -6.281, z =  2.120 },
    { x = 56.340, y = -6.281, z =  1.320 },
    { x = 58.250, y = -6.281, z =  0.410 },
    { x = 73.710, y = -6.281, z = -9.690 },
    { x = 76.157, y = -6.281, z = -9.745, wait = 5700 },
    { x = 73.710, y = -6.281, z = -9.690 },
    { x = 58.250, y = -6.281, z =  0.410 },
    { x = 56.340, y = -6.281, z =  1.320 },
    { x = 52.810, y = -6.281, z =  2.120 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
