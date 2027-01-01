-----------------------------------
-- Area: Port San d'Oria
--  NPC: Artinien
-----------------------------------
---@type TNpcEntity
local entity = {}

local function walkCorners(npc)
    npc:pathThrough(
    {
        { x = -17.037, y = -4.000, z = -74.698, rotation = 38,  wait = math.randomInt(0, 3) * 1000 },
        { x = -20.721, y = -4.000, z = -76.425, rotation = 110, wait = math.randomInt(0, 3) * 1000 },
        { x = -22.984, y = -4.000, z = -73.555, rotation = 164, wait = math.randomInt(0, 3) * 1000 },
        { x = -19.337, y = -4.000, z = -71.472, rotation = 234, wait = math.randomInt(0, 3) * 1000 },
    }, xi.path.flag.PATROL)
end

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(-17.037, -4.000, -74.698)
    walkCorners(npc)
end

-- Re-rolls the waits on each lap.
entity.onPathComplete = function(npc)
    walkCorners(npc)
end

return entity
