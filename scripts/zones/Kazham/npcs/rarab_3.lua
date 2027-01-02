-----------------------------------
-- Area: Kazham
--  NPC: Rarab
-- Nonstandard NPC w/o Nametag
-----------------------------------
---@type TNpcEntity
local entity = {}

local stops =
{
    { { x = 102.717, y = -14.000, z = -102.371, wait = 700 } },
    { { x = 98.460, y = -14.000, z = -102.772, wait = 1500 } },
    { { x = 100.370, y = -14.000, z = -101.878, wait = 1500 } },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npcUtil.walkToRandomStop(npc, stops)
end

entity.onPathComplete = function(npc)
    npcUtil.walkToRandomStop(npc, stops)
end

return entity
