-----------------------------------
-- Area: Port Windurst
--  NPC: Mosusu
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { rotation = 129, wait = 2900 },
    { rotation = 46, wait = 2900 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
