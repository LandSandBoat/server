-----------------------------------
-- Area: Norg
--  NPC: Deigoff
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -17.648, y = -0.050, z = 23.175, wait =  5700 },
    { x = -16.670, y = -0.750, z = 27.380 },
    { x = -15.310, y = -1.280, z = 29.670 },
    { x = -12.550, y = -2.000, z = 31.970 },
    { x =  -9.370, y = -2.900, z = 32.750 },
    { x =  -0.834, y = -4.882, z = 33.366, wait = 11700 },
    { x =  -9.370, y = -2.900, z = 32.750 },
    { x = -12.550, y = -2.000, z = 31.970 },
    { x = -15.310, y = -1.280, z = 29.670 },
    { x = -16.670, y = -0.750, z = 27.380 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
