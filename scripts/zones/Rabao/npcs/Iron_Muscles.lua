-----------------------------------
-- Area: Rabao
--  NPC: Iron Muscles
-- !pos -38.319, 7.999, 93.138
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -37.999, y = 7.999, z = 93.404, wait = 3700 },
    { x = -34.586, y = 7.999, z = 92.395, wait = 3700 },
    { x = -24.117, y = 8.028, z = 98.863, wait = 5700 },
    { x = -25.753, y = 8.000, z = 90.349, wait = 3700 },
    { x = -24.164, y = 7.999, z = 83.717, wait = 3700 },
    { x = -31.508, y = 7.999, z = 83.290, wait = 3700 },
    { x = -42.686, y = 7.999, z = 89.524, wait = 3700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
