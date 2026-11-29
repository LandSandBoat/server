-----------------------------------
-- ID: 4165
-- Silent oil
-- This lubricant cuts down 99.99% of all friction
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    return 0
end

itemObject.onItemUse = function(target, user)
    if not target:hasStatusEffect(xi.effect.SNEAK) then
        target:addStatusEffect(xi.effect.SNEAK,
        {
            power           = 1,
            duration        = math.floor(600 * xi.settings.main.SNEAK_INVIS_DURATION_MULTIPLIER),
            origin          = user,
            tick            = 10,
            sourceType      = xi.effectSourceType.USED_ITEM,
            sourceTypeParam = xi.item.POT_OF_SILENT_OIL,
        })
    end
end

return itemObject
