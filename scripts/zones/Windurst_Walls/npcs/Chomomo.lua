-----------------------------------
-- Area: Windurst Walls
--  NPC: Chomomo
-- !pos -1.262 -11 290.224 239
-----------------------------------
local ID = zones[xi.zone.WINDURST_WALLS]
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough({ { wait = 700 } }, xi.path.flag.PATROL)
end

-- Keeps watching Juna Moshal walk past.
entity.onPathPoint = function(npc)
    local junaMoshal = GetNPCByID(ID.npc.JUNA_MOSHAL)
    if junaMoshal then
        npc:lookAt(junaMoshal:getPos())
    end
end

entity.onTrigger = function(player, npc)
    player:startEvent(325)
end

return entity
