-----------------------------------
-- Area: Bastok Mines
--  NPC: Black Mud
-- Starts & Finishes Quest: Drachenfall
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 35.243, y = 7.000, z = -1.829, wait = 9500 },
    { x = 89.659, y = 7.000, z = -0.181, wait = 9500 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
