-----------------------------------
-- Area: Bastok Mines
--  NPC: Nangst
-- !pos -44.255 -3.492 16.595 234
-----------------------------------
---@type TNpcEntity
local entity = {}

local function idle(npc)
    npc:entityAnimationPacket('gos0')

    npc:timer(10000, idle)
end

entity.onSpawn = function(npc)
    idle(npc)
end

return entity
