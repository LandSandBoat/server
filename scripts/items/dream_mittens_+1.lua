-----------------------------------
-- ID: 10383
-- Item: Dream Mittens +1
-- Enchantment: Invisible
-- Duration: 3 Mins 20 Secs
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemCheck = function(target, item, caster)
    return 0
end

itemObject.onItemUse = function(target, user)
    if not target:hasStatusEffect(xi.effect.INVISIBLE) then
        target:addStatusEffect(xi.effect.INVISIBLE,
        {
            -- TODO: Captures needed. Update the duration to match retail behavior (similar to https://github.com/landsandboat/server/commit/6cbae852a62f250e972998c4937390ebed57389f)
            duration        = math.floor(200 * xi.settings.main.SNEAK_INVIS_DURATION_MULTIPLIER),
            origin          = user,
            tick            = 10,
            sourceType      = xi.effectSourceType.USED_ITEM,
            sourceTypeParam = xi.item.DREAM_MITTENS_P1,
        })
    end
end

return itemObject
