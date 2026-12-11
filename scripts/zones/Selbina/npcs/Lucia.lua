-----------------------------------
-- Area: Selbina
--  NPC: Lucia
-- !pos 30.552 -2.558 -30.023 248
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    -- Outside dock zone.
    if player:getZPos() >= -28.750 then
        player:startEvent(221, player:getGil(), 100)

    -- Inside dock zone.
    else
        player:startEvent(235)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    -- Past this line they have crossed. Option returned is always 0.
    if
        csid ~= 221 or
        player:getZPos() >= -28.750
    then
        return
    end

    if not player:delGil(100) then
        return
    end

    player:addKeyItem(xi.keyItem.FERRY_TICKET)
end

return entity
