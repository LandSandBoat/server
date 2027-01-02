-----------------------------------
-- Area: Port Windurst
--  NPC: Machichi
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -106.567, y = -4.999, z = 169.822, wait = 500 },
    { rotation = 110, wait = 2900 },
    { x = -109.540, y = -5.000, z = 174.530 },
    { x = -113.700, y = -5.124, z = 178.268, wait = 3200 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
