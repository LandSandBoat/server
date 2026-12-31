-----------------------------------
-- Area: Windurst Walls
--  NPC: Pakeke
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { rotation = 230, wait = 7900 },
    { rotation = 130, wait = 7900 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
