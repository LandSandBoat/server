-----------------------------------
-- Area: Bostaunieux Obliette
--  NPC: Novalmauge
-- Starts and Finishes Quest: The Rumor, Souls in Shadow
-- Involved in Quest: The Holy Crest, Trouble at the Sluice
-- !pos 70 -24 21 167
-----------------------------------
---@type TNpcEntity
local entity = {}

local pathNodes =
{
    { x = 21.080, y = -24.010, z = 19.790 },
    { x = 75.480, y = -24.080, z = 20.110 },
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:setPos(xi.path.first(pathNodes))
    npc:pathThrough(pathNodes, xi.path.flag.PATROL)
end

entity.onTrigger = function(player, npc)
    local theHolyCrestStat = player:getCharVar('TheHolyCrest_Event')

    -- THE HOLY CREST
    if theHolyCrestStat == 1 then
        player:startEvent(6)
    elseif
        theHolyCrestStat == 2 and
        player:getCharVar('theHolyCrestCheck') == 0
    then
        player:startEvent(7)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    if csid == 6 then
        player:setCharVar('TheHolyCrest_Event', 2)
    elseif csid == 7 then
        player:setCharVar('theHolyCrestCheck', 1)
    end
end

return entity
