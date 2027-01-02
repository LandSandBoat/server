-----------------------------------
-- Area: Palborough Mines
--  NPC: Dock Lever
-- Notes: Sends the raft to Zeruhn Mines
-- !pos 129.681 -30.370 16.208 143
-----------------------------------
local palboroughMinesGlobal = require('scripts/zones/Palborough_Mines/globals')
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    if npc:getAnimation() == xi.animation.CLOSE_DOOR then
        player:startEvent(3)
    else
        player:startEvent(6) -- The lever is stuck.
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    if
        csid == 3 and
        option == 1 and
        npc:getAnimation() == xi.animation.CLOSE_DOOR
    then
        palboroughMinesGlobal.launchRaft(npc, 1)
    end
end

return entity
