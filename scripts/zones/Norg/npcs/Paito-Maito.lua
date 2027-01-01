-----------------------------------
-- Area: Norg
--  NPC: Paito-Maito
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -69.042, y = -9.414, z = 73.076, wait = 8700 },
    { x = -70.640, y = -9.410, z = 73.060 },
    { x = -72.320, y = -9.320, z = 72.520 },
    { x = -76.106, y = -9.015, z = 69.945, wait = 5700 },
    { x = -78.010, y = -9.060, z = 71.640 },
    { x = -80.902, y = -9.133, z = 72.279, wait = 2700 },
    { x = -79.530, y = -9.290, z = 73.020 },
    { x = -78.080, y = -9.330, z = 74.690 },
    { x = -75.080, y = -9.330, z = 75.020 },
    { x = -72.950, y = -9.410, z = 74.680 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
