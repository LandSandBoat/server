-----------------------------------
-- Area: Port Bastok
--  NPC: Drawbridge
-----------------------------------
---@type TNpcEntity
local entity = {}

-- Retail sends this cutscene before the bridge rises, and the cutscene raises it itself
local clearBridge = function(npc)
    for _, player in pairs(npc:getZone():getPlayers()) do
        if
            player:isPlayerInTriggerArea(2) and
            not player:isInEvent()
        then
            player:startEvent(70, {
                flags = bit.bor(
                    xi.cutsceneFlag.SEND_POSITION,
                    xi.cutsceneFlag.NO_IDLE_WAIT
                ),
            })
        end
    end
end

entity.onSpawn = function(npc)
    --Triggers to open the drawbridge
    npc:addPeriodicTrigger(0, 360, 4)
    npc:addPeriodicTrigger(2, 360, 80)

    --Triggers to close the drawbridge
    npc:addPeriodicTrigger(1, 360, 9)
    npc:addPeriodicTrigger(3, 360, 85)

    --Triggers to re-open the walkway
    npc:addPeriodicTrigger(4, 360, 13)
    npc:addPeriodicTrigger(5, 360, 89)

    --Triggers to clear the bridge a minute before it opens
    npc:addPeriodicTrigger(6, 360, 3)
    npc:addPeriodicTrigger(7, 360, 79)
end

entity.onTimeTrigger = function(npc, triggerID)
--npc is the moghouse-side door to the bridge
    local upperDoor = GetNPCByID(npc:getID() - 1)
    local bridge = GetNPCByID(npc:getID() - 2)

    if npc == nil or upperDoor == nil or bridge == nil then
        error('Drawbridge NPC failure')
        return
    end

    if triggerID == 6 or triggerID == 7 then
        clearBridge(npc)

    elseif triggerID == 0 or triggerID == 2 then
        --drawbridge needs to open
        --Anyone who stepped on after the warning still has to be moved off
        clearBridge(npc)

        bridge:updateToEntireZone(xi.status.NORMAL, xi.animation.CLOSE_DOOR, true)
        upperDoor:setAnimation(xi.animation.CLOSE_DOOR)
        npc:setAnimation(xi.animation.CLOSE_DOOR)

    elseif triggerID == 1 or triggerID == 3 then
        --drawbridge needs to close
        bridge:updateToEntireZone(xi.status.NORMAL, xi.animation.OPEN_DOOR, true)

    elseif triggerID == 4 or triggerID == 5 then
        --drawbridge has finished closing, reopen entry to walkers
        upperDoor:setAnimation(xi.animation.OPEN_DOOR)
        npc:setAnimation(xi.animation.OPEN_DOOR)
    end
end

return entity
