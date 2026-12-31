-----------------------------------
-- Area: Windurst Waters
--  NPC: Yuli Yaam
-- !pos -61 -4 23 238
-----------------------------------
local ID = zones[xi.zone.WINDURST_WATERS]
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    local hour = VanadielHour()

    -- By day this is only a line in chat.
    if hour >= 6 and hour < 18 then
        player:messageText(npc, ID.text.YULI_YAAM_DAY_DIALOG, true, 2)
    else
        player:startEvent(612)
        npc:setLocalVar('stopped', 1)
    end
end

return entity
