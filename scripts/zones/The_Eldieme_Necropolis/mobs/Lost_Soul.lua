-----------------------------------
-- Area: The Eldieme Necropolis
--  Mob: Lost Soul
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.NO_STANDBACK, 1)

    if mob:getMainJob() == xi.job.BLM then
        mob:setMobMod(xi.mobMod.ADD_EFFECT, 1)
    end
end

entity.onAdditionalEffect = function(mob, target, damage)
    local pTable =
    {
        chance         = 5,
        effectId       = xi.effect.BANE,
        magicalElement = xi.element.DARK,
        power          = 25,
        duration       = 7200,
    }

    return xi.combat.action.executeAddEffectEnfeeblement(mob, target, pTable)
end

entity.onMobDeath = function(mob, player, optParams)
    xi.regime.checkRegime(player, mob, 671, 1, xi.regime.type.GROUNDS)
    xi.regime.checkRegime(player, mob, 675, 2, xi.regime.type.GROUNDS)
end

return entity
