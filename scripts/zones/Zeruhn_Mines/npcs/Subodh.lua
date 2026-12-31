-----------------------------------
-- Area: Zeruhn Mines
--  NPC: Subodh
-- !pos 19.110 6.402 -158.396 172
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 19.110, y = 6.402, z = -158.396, rotation = 1, wait = 30500 },
    { x = 19.888, y = 6.270, z = -153.640 },
    { x = 19.960, y = 6.670, z = -145.260 },
    { x = 15.971, y = 6.578, z = -137.205, wait = 3500 },
    { rotation = 235, wait = 4000 },
    { x = 19.960, y = 6.670, z = -145.260 },
    { x = 19.888, y = 6.270, z = -153.640 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
