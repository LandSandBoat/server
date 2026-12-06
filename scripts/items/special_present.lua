-----------------------------------
-- ID: 5269
-- Item: Special Present
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    if target:hasItem(xi.item.DREAM_HAT_P1) then
        return xi.msg.basic.ITEM_UNABLE_TO_USE
    end

    return xi.itemUtils.itemBoxOnItemCheck(target)
end

itemObject.onItemUse = function(target)
    npcUtil.giveItem(target, xi.item.DREAM_HAT_P1)
end

return itemObject
