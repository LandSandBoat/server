-----------------------------------
-- ID: 5903
-- Item: Vial of Sea Monk Venom
-- Item Effect: Removes Antaeus's Regen mod
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    local result = xi.msg.basic.ITEM_UNABLE_TO_USE

    if
        target:getName() == 'Antaeus' and
        target:getMod(xi.mod.REGEN) > 0
    then
        result = 0
    elseif target:checkDistance(caster) > 10 then
        result = xi.msg.basic.TOO_FAR_AWAY
    end

    return result
end

itemObject.onItemUse = function(target)
    target:setMod(xi.mod.REGEN, 0)
end

return itemObject
