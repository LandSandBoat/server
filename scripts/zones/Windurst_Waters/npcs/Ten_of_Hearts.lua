-----------------------------------
-- Area: Windurst Waters
--  NPC: Ten of Hearts
-- !pos -49.441 -4.909 226.524 238
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { rotation = 107, wait = 6200 },
    { rotation = 47, wait = 6400 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
