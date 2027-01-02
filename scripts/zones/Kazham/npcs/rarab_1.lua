-----------------------------------
-- Area: Kazham
--  NPC: Rarab
-- Nonstandard NPC w/o Nametag
-----------------------------------
---@type TNpcEntity
local entity = {}

local stops =
{
    { { x = 99.602, y = -14.000, z = -102.022, wait = 1500 } },
    { { x = 96.452, y = -14.000, z = -100.231, wait = 700 } },
    { { x = 102.684, y = -14.000, z = -100.433, wait = 1500 } },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npcUtil.walkToRandomStop(npc, stops)
end

entity.onPathComplete = function(npc)
    npcUtil.walkToRandomStop(npc, stops)
end

return entity
