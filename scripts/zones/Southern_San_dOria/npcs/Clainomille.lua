-----------------------------------
-- Area: Southern San d'Oria
--  NPC: Clainomille
-- !pos -72.771 0.999 -6.112 230
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -66.767, y = 2.000, z = -11.673, wait = 300 },
    { rotation = 221, wait = 10700 },
    { x = -74.918, z = -4.125, wait = 300 },
    { rotation = 224, wait = 4700 },
    { x = -76.800, z = 0.300 },
    { x = -75.314, z = 1.616, wait = 300 },
    { rotation = 35, wait = 4900 },
    { x = -76.800, z = 0.300 },
    { x = -74.918, z = -4.125, wait = 300 },
    { rotation = 224, wait = 4700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
