-----------------------------------
-- Area: Norg
--  NPC: Oruga
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 23.568, y = -4.843, z = -13.450, wait = 17700 },
    { x = 23.620, y = -4.820, z = -21.700 },
    { x = 23.160, y = -4.730, z = -24.800 },
    { x = 20.530, y = -4.180, z = -28.930 },
    { x = 16.600, y = -3.510, z = -30.390 },
    { x =  8.810, y = -3.010, z = -31.120 },
    { x =  5.630, y = -2.470, z = -30.830 },
    { x = -2.536, y = -1.049, z = -30.651, wait =  8700 },
    { x =  5.630, y = -2.470, z = -30.830 },
    { x =  8.810, y = -3.010, z = -31.120 },
    { x = 16.600, y = -3.510, z = -30.390 },
    { x = 20.530, y = -4.180, z = -28.930 },
    { x = 23.160, y = -4.730, z = -24.800 },
    { x = 23.620, y = -4.820, z = -21.700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
