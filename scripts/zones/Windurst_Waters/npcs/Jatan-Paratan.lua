-----------------------------------
-- Area: Windurst Waters
--  NPC: Jatan-Paratan
-- !pos -59 -4 22 238
-----------------------------------
local ID = zones[xi.zone.WINDURST_WATERS]
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    local hour = VanadielHour()

    -- At night he only says a line in chat, even if he is not playing.
    if hour >= 18 or hour < 6 then
        player:messageText(npc, ID.text.JATAN_PARATAN_NIGHT_DIALOG, true, 2)
    else
        player:startEvent(610)
        npc:setLocalVar('stopped', 1)
    end
end

return entity
