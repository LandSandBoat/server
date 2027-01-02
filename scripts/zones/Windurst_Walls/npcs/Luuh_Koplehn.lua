-----------------------------------
-- Area: Windurst Walls
--  NPC: Luuh Koplehn
-- !pos -93.910 -5.097 130.064 239
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { rotation = 137, wait = 2800 },
    { rotation = 119, wait = 4700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
