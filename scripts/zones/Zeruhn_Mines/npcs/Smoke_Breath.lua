-----------------------------------
-- Area: Zeruhn Mines
--  NPC: Smoke Breath
-- !pos -19.214 9.685 -156.468 172
-----------------------------------
---@type TNpcEntity
local entity = {}

local function idle(npc)
    npc:entityAnimationPacket('gos0')

    npc:timer(20000, idle)
end

entity.onSpawn = function(npc)
    idle(npc)
end

return entity
