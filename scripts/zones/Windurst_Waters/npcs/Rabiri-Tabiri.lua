-----------------------------------
-- Area: Windurst Waters
--  NPC: Rabiri-Tabiri
-----------------------------------
local ID = zones[xi.zone.WINDURST_WATERS]
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough({ { wait = 3100 } }, xi.path.flag.PATROL)
end

entity.onPathPoint = function(npc)
    local jantaJonta = GetNPCByID(ID.npc.JANTA_JONTA)
    if jantaJonta then
        npc:lookAt(jantaJonta:getPos())
    end
end

-- Runs to where Janta-Jonta is now, always one step behind.
entity.onPathComplete = function(npc)
    local jantaJonta = GetNPCByID(ID.npc.JANTA_JONTA)
    if jantaJonta then
        npc:pathThrough({ jantaJonta:getPos(), { wait = 3100 } }, xi.path.flag.PATROL)
    end
end

return entity
