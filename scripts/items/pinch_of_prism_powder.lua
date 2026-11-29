-----------------------------------
-- ID: 4164
-- Prism Powder
-- When applied, it makes things invisible.
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    return 0
end

itemObject.onItemUse = function(target, user)
    if target:hasStatusEffect(xi.effect.INVISIBLE) then
        target:delStatusEffect(xi.effect.INVISIBLE)
    end

    target:addStatusEffect(xi.effect.INVISIBLE,
    {
        power           = 1,
        duration        = math.floor(600 * xi.settings.main.SNEAK_INVIS_DURATION_MULTIPLIER),
        origin          = user,
        tick            = 10,
        sourceType      = xi.effectSourceType.USED_ITEM,
        sourceTypeParam = xi.item.PINCH_OF_PRISM_POWDER,
    })
end

return itemObject
