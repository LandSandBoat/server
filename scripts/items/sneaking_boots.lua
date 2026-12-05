-----------------------------------
--  ID: 15698
--  Sneaking Boots
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    return 0
end

itemObject.onItemUse = function(target, user)
    target:delStatusEffect(xi.effect.SNEAK)
    target:addStatusEffect(xi.effect.SNEAK,
    {
        power           = 1,
        duration        = math.floor(180 * xi.settings.main.SNEAK_INVIS_DURATION_MULTIPLIER),
        origin          = user,
        sourceType      = xi.effectSourceType.USED_ITEM,
        sourceTypeParam = xi.item.SNEAKING_BOOTS,
    })
end

return itemObject
