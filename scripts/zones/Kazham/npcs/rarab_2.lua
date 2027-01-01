-----------------------------------
-- Area: Kazham
--  NPC: Rarab
-- Nonstandard NPC w/o Nametag
-----------------------------------
---@type TNpcEntity
local entity = {}

local stops =
{
    { { x = 103.182, y = -14.000, z = -102.051, wait = 1500 } },
    { { x = 95.923, y = -14.000, z = -101.755, wait = 1500 } },
    { { x = 101.724, y = -14.000, z = -104.611, wait = 1500 } },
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
