-----------------------------------
-- Area: Heaven's Tower
--  NPC: Kinono
-- !pos 12.996 -25.999 -6.213 242
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 9.220, y = -26.000, z = -11.300 },
    { x = 12.290, y = -26.000, z = -7.880 },
    { x = 13.140, y = -26.000, z = -5.880 },
    { x = 12.290, y = -26.000, z = -7.880 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
