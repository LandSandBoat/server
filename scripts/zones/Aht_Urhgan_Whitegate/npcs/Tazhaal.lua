-----------------------------------
-- Area: Aht Urhgan Whitegate
--  NPC: Tazhaal
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    player:startEvent(221, player:getGil(), 100)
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
