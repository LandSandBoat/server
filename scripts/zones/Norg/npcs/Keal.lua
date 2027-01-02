-----------------------------------
-- Area: Norg
--  NPC: Keal
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -10.726, y =  0.456, z =  -7.600, wait = 14700 },
    { x =  -6.880, y =  0.332, z = -14.200 },
    { x =  -4.340, y = -0.045, z = -18.520 },
    { x =  -5.540, y =  0.060, z = -20.810 },
    { x =  -6.013, y =  0.236, z = -22.997, wait =  8700 },
    { x =  -5.540, y =  0.060, z = -20.810 },
    { x =  -4.340, y = -0.045, z = -18.520 },
    { x =  -6.880, y =  0.332, z = -14.200 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
