-----------------------------------
-- Area: Port San d'Oria
--  NPC: Auvare
-----------------------------------
require('scripts/quests/flyers_for_regine')
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { rotation = 218, wait = 300 },
    { rotation = 231, wait = 700 },
    { rotation = 243, wait = 300 },
    { rotation = 231, wait = 4700 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

entity.onTrade = function(player, npc, trade)
    quests.ffr.onTrade(player, npc, trade, 4) -- FLYERS FOR REGINE
end

return entity
