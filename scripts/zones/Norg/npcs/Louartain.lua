-----------------------------------
-- Area: Norg
--  NPC: Louartain
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 42.095, y = -6.282, z =  9.847, wait = 14700 },
    { x = 42.105, y = -6.282, z = 17.735, wait =  3700 },
    { x = 42.129, y = -6.282, z = 14.679, wait = 11700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
