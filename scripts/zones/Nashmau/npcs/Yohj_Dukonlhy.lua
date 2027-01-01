-----------------------------------
-- Area: Nashmau
--  NPC: Yohj Dukonlhy
-- !pos 10.05 2 -103.45 53
-----------------------------------
local ID = zones[xi.zone.NASHMAU]
-----------------------------------
---@type TNpcEntity
local entity = {}

local messages =
{
    [xi.transport.trigger.nashmau.FERRY_ARRIVING_FROM_ALZAHBI] = ID.text.FERRY_ARRIVING,
    [xi.transport.trigger.nashmau.FERRY_DEPARTING_TO_ALZAHBI]  = ID.text.FERRY_DEPARTING,
}

entity.onSpawn = function(npc)
    npc:initNpcAi()
    npc:addPeriodicTrigger(xi.transport.trigger.nashmau.FERRY_ARRIVING_FROM_ALZAHBI,
        xi.transport.interval.nashmau.FROM_TO_ALZAHBI,
        xi.transport.offset.nashmau.FERRY_ARRIVING_FROM_ALZAHBI)
    npc:addPeriodicTrigger(xi.transport.trigger.nashmau.FERRY_DEPARTING_TO_ALZAHBI,
        xi.transport.interval.nashmau.FROM_TO_ALZAHBI,
        xi.transport.offset.nashmau.FERRY_DEPARTING_TO_ALZAHBI)
end

entity.onTimeTrigger = function(npc, triggerID)
    xi.transport.dockMessage(npc, triggerID, messages)
end

entity.onTrigger = function(player, npc)
    xi.transport.onDockTimekeeperTrigger(player, npc)
end

return entity
