-----------------------------------
-- ID: 5904
-- Item: Perforated Wing
-- Item Effect: Removes Antaeus's Mighty Strikes
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    local result = xi.msg.basic.ITEM_UNABLE_TO_USE

    if
        target:getName() == 'Antaeus' and
        target:hasStatusEffect(xi.effect.MIGHTY_STRIKES)
    then
        result = 0
    elseif target:checkDistance(caster) > 10 then
        result = xi.msg.basic.TOO_FAR_AWAY
    end

    return result
end

itemObject.onItemUse = function(target)
    target:delStatusEffect(xi.effect.MIGHTY_STRIKES)
end

return itemObject
