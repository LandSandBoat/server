-----------------------------------
-- Area: Windurst Woods
--  NPC: Dhakih
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -4.010, y = 0.000, z = 79.261, wait = 4700 },
    { rotation = 143, wait = 4600 },
    { x = 3.596, y = 0.000, z = 78.553, wait = 6300 },
    { rotation = 248, wait = 11400 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, bit.bor(xi.path.flag.PATROL, xi.path.flag.RUN))
end

return entity
