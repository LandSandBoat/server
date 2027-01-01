-----------------------------------
-- Area: Rabao
--  NPC: Yabehbeh
-- !pos 19.299, 6.624, -13.748
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 19.299, y = 6.624, z = -13.748, wait = 11900 },
    { x = 20.922, y = 6.480, z = -14.281, wait =  1500 },
    { x = 26.475, y = 6.624, z = -10.882, wait =  4700 },
    { x = 29.758, y = 7.999, z =  -3.327, wait =  9100 },
    { x = 24.072, y = 7.999, z =  -0.058, wait =  2700 },
    { x = 12.959, y = 8.089, z =  -6.366, wait =  5700 },
    { x = 11.901, y = 7.660, z = -14.138, wait =  3700 },
    { x = 15.458, y = 6.897, z = -15.967, wait =  6700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
