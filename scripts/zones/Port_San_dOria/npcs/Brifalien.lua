-----------------------------------
-- Area: Port San d'Oria
--  NPC: Brifalien
-- Involved in Quests: Riding on the Clouds
-- !pos -20 -4 -74 232
-----------------------------------
---@type TNpcEntity
local entity = {}

local function walkCorners(npc)
    npc:pathThrough(
    {
        { x = -19.298, y = -4.000, z = -74.169, rotation = 31,  wait = math.randomInt(0, 3) * 1000 },
        { x = -20.084, y = -4.000, z = -75.214, rotation = 90,  wait = math.randomInt(0, 3) * 1000 },
        { x = -21.324, y = -4.000, z = -74.370, rotation = 152, wait = math.randomInt(0, 3) * 1000 },
        { x = -20.134, y = -4.000, z = -73.353, rotation = 227, wait = math.randomInt(0, 3) * 1000 },
    }, xi.path.flag.PATROL)
end

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(-19.298, -4.000, -74.169)
    walkCorners(npc)
end

-- Re-rolls the waits on each lap.
entity.onPathComplete = function(npc)
    walkCorners(npc)
end

return entity
