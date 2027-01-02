-----------------------------------
-- Bad Breath
-- Family: Morbol
-- Description: Deals Earth damage that inflicts multiple status ailments on enemies within a fan-shaped area originating from the caster.
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    return 0
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    local params = {}

    params.percentMultipier = 0.12
    params.damageCap        = 500 -- TODO: Capture cap
    params.bonusDamage      = 0
    -- TODO: Sources say this skill has a low magic accuracy.
    params.mAccuracyBonus   = { 0, 0, 0 }
    params.resistStat       = xi.mod.INT
    params.element          = xi.element.EARTH
    params.attackType       = xi.attackType.BREATH
    params.damageType       = xi.damageType.EARTH
    params.shadowBehavior   = xi.mobskills.shadowBehavior.IGNORE_SHADOWS

    local info = xi.mobskills.mobBreathMove(mob, target, skill, action, params)

    if xi.mobskills.processDamage(mob, target, skill, action, info) then
        target:takeDamage(info.damage, mob, info.attackType, info.damageType, { breakBind = false })

        -- TODO: Capture power of Blindness.
        xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.SLOW, 2500, 0, math.randomInt(90, 180))
        xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.POISON, 1, 3, math.randomInt(90, 300))
        xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.SILENCE, 1, 0, math.randomInt(30, 60))
        xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.PARALYSIS, 30, 0, math.randomInt(90, 180))
        xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.BIND, 1, 0, math.randomInt(30, 60))
        xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.BLINDNESS, 15, 0, math.randomInt(90, 180))
        xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.WEIGHT, 50, 0, math.randomInt(90, 180))
    end

    return info.damage
end

return mobskillObject
