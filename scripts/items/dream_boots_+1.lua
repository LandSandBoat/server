-----------------------------------
-- ID: 15753
-- Item: Dream Boots +1
-- Enchantment: Sneak
-- Duration: 90 to 360 seconds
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
            -- Capture needed. Rounded out from 8 retail uses that lasted 92 to 349 seconds.
            duration        = math.floor(math.randomInt(90, 360) * xi.settings.main.SNEAK_INVIS_DURATION_MULTIPLIER),
            origin          = user,
            tick            = 10,
            sourceType      = xi.effectSourceType.USED_ITEM,
            sourceTypeParam = xi.item.DREAM_BOOTS_P1,
        })
    end
end

return itemObject
