-----------------------------------
-- Area: Port Windurst
--  NPC: Eugie
-- !pos -6.252 -2.999 68.676 240
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -6.238, y = -2.999, z = 65.630 },
    { x = -6.312, y = -2.999, z = 81.380 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
