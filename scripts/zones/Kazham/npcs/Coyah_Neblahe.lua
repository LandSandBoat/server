-----------------------------------
-- Area: Kazham
--  NPC: Coyah Neblahe
-- !pos -9.482 -4.000 -21.837 250
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { rotation =  92, wait = 16300 },
    { rotation = 160, wait = 16300 },
    { rotation = 231, wait = 16300 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
