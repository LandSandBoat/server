-----------------------------------
-- Area: Norg
--  NPC: Pirate
-- Nonstandard NPC w/o Nametag
-- !pos -16.922 -7.399 -28.715 252
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = -16.922, y = -7.399, z = -28.715, wait = 5700 },
    { x = -17.732, y = -7.399, z = -28.989, wait = 5700 },
    { x = -18.865, y = -7.399, z = -28.059, wait = 5700 },
    { x = -18.838, y = -7.399, z = -26.681, wait = 5700 },
    { x = -17.028, y = -7.399, z = -25.639, wait = 5700 },
    { x = -18.838, y = -7.399, z = -26.681, wait = 5700 },
    { x = -18.865, y = -7.399, z = -28.059, wait = 5700 },
    { x = -17.732, y = -7.399, z = -28.989, wait = 5700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

return entity
