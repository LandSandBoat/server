-----------------------------------
-- Area: Port Bastok
--  NPC: Hilda
-- !pos -163 -8 13 236
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -155.438, y = -11.378, z = 18.663, wait = 1500 },
    { rotation = 123, wait = 150500 },
    { x = -157.420, y = -11.378, z = 15.405 },
    { x = -160.590, y = -10.178, z = 16.635 },
    { x = -163.535, y = -9.284, z = 14.560 },
    { x = -162.547, y = -8.082, z = 12.438, wait = 1500 },
    { rotation = 217, wait = 30500 },
    { x = -163.535, y = -9.284, z = 14.560 },
    { x = -160.590, y = -10.178, z = 16.635 },
    { x = -157.420, y = -11.378, z = 15.405 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
