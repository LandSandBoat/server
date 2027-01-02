-----------------------------------
-- Area: Bibiki Bay
--  Mob: Viscous Clot
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.ADD_EFFECT, 1)
end

entity.onAdditionalEffect = function(mob, target, damage)
    local pTable =
    {
        chance         = 15,
        attackType     = xi.attackType.MAGICAL,
        magicalElement = xi.element.DARK,
        animation      = xi.subEffect.HP_DRAIN,
        basePower      = mob:getMainLvl() + mob:getStat(xi.mod.INT) - target:getStat(xi.mod.INT),
        canResist      = true,
        lowestResist   = 0.5,
        drainHP        = true,
    }

    return xi.combat.action.executeAddEffectDamage(mob, target, pTable)
end

return entity
