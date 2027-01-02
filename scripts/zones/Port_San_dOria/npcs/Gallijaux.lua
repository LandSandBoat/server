-----------------------------------
-- Area: Port San d'Oria
-- NPC: Gallijaux
-- !pos -14 -2 -45 232
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onSpawn = function(npc)
    npcUtil.fishingAnimation(npc, 2, { castMin = 30, castMax = 40, catchChance = 17 })
end

return entity
