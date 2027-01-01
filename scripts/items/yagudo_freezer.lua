-----------------------------------
-- ID: 17293
-- Item: Yagudo Freezer
-- Additional effect: ice damage vs. Yagudo
-----------------------------------
---@type TItem
local itemObject = {}

itemObject.onItemAdditionalEffect = function(actor, target, baseAttackDamage, item)
    if not target:isMob() or target:getFamily() ~= xi.mobFamily.YAGUDO then
        return 0, 0, 0
    end

    local dStat  = actor:getStat(xi.mod.INT) - target:getStat(xi.mod.INT)
    local pTable =
    {
        chance         = 10 + utils.clamp(dStat * 10 / 54, 0, 10), -- 10% over 54 dINT
        basePower      = math.randomInt(9, 12),
        attackType     = xi.attackType.MAGICAL,
        magicalElement = xi.element.ICE,
        canMAB         = false,
        canResist      = true,
        lowestResist   = 0.5,
    }

    return xi.combat.action.executeAddEffectDamage(actor, target, pTable)
end

return itemObject
