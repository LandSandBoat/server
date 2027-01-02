-----------------------------------
-- Area: Norg
--  NPC: Parlemaille
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -19.795, y = 1.097, z = -13.058, wait = 5700 },
    { x = -20.180, y = 1.097, z = -30.110 },
    { x = -21.580, y = 1.097, z = -31.950 },
    { x = -23.670, y = 1.097, z = -33.950 },
    { x = -26.212, y = 1.097, z = -34.709, wait = 8700 },
    { x = -23.670, y = 1.097, z = -33.950 },
    { x = -21.580, y = 1.097, z = -31.950 },
    { x = -20.180, y = 1.097, z = -30.110 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
