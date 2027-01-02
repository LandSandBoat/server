-----------------------------------
-- Area: Port Windurst
--  NPC: Satata
-- !pos -105.823 -3.000 79.586 240
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onSpawn = function(npc)
    npcUtil.castingAnimation(npc, xi.magic.spellGroup.BLACK, 12)
end

return entity
