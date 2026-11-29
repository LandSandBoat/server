-----------------------------------
-- ID: 5436
-- name: dusty_scroll_of_reraise
-- effect: grants reraise III for 10m
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    return 0
end

itemObject.onItemUse = function(target)
    local reraise = target:getStatusEffect(xi.effect.RERAISE)
    if reraise and reraise:getPower() > 3 then
        target:messageBasic(xi.msg.basic.NO_EFFECT)
        return
    end

    target:addStatusEffect(xi.effect.RERAISE, { power = 3, duration = 600, origin = target, flag = xi.effectFlag.ON_LEVEL_SYNC })
end

return itemObject
