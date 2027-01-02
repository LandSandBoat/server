-----------------------------------
-- Spider Web
-- Entangles all targets in an area of effect.
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    return 0
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    local dMND  = mob:getStat(xi.mod.MND) - target:getStat(xi.mod.MND)
    local power = utils.clamp(2950 + dMND * 100, 977, 5000)

    local effectTable =
    {
        [1] = { effectId = xi.effect.SLOW, power = power, duration = 90, tier = 8 },
    }

    return xi.combat.action.executeMobskillStatusEffect(mob, target, skill, effectTable, {})
end

return mobskillObject
