-----------------------------------
-- Area: Mhaura
--  NPC: Felisa
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    -- Outside dock zone.
    if player:getZPos() >= 39 then
        player:startEvent(221, player:getGil(), 100)

    -- Inside dock zone.
    else
        player:startEvent(235)
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    if
        csid ~= 221 or
        option ~= 333
    then
        return
    end

    if not player:delGil(100) then
        return
    end

    player:addKeyItem(xi.keyItem.FERRY_TICKET)
end

return entity
