-----------------------------------
-- Area: Windurst Waters
--  NPC: Bulolo
-- !pos -85.139 -4.999 85.505 238
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { rotation = 97, wait = 4600 },
    { rotation = 250, wait = 4700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
