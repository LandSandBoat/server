-----------------------------------
-- ID: 5905
-- Item: Undying Moiety
-- Item Effect: Removes Antaeus's Received Damage Cap mod
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    local result = xi.msg.basic.ITEM_UNABLE_TO_USE

    if
        target:getName() == 'Antaeus' and
        target:getMod(xi.mod.RECEIVED_DAMAGE_CAP) > 0
    then
        result = 0
    elseif target:checkDistance(caster) > 10 then
        result = xi.msg.basic.TOO_FAR_AWAY
    end

    return result
end

itemObject.onItemUse = function(target)
    target:setMod(xi.mod.RECEIVED_DAMAGE_CAP, 0)
end

return itemObject
