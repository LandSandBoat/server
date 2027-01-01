-----------------------------------
-- Area: Norg
--  NPC: Laisrean
-- !pos -3.547 0.000 21.651 252
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -3.547, y = 0.000, z = 21.651, wait = 14700 },
    { x =  0.000, y = 0.000, z = 21.389, wait =  3700 },
    { x = -0.379, y = 0.000, z = 20.052, wait = 11700 },
    { x = -2.251, y = 0.000, z = 21.654, wait =  6700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
