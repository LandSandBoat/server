-----------------------------------
-- Hysteric Barrage
-- Family: Lamia
-- Description: Delivers a fivefold attack.
-- Notes: Only used when weapon is broken
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    -- Lamia No.13 uses it once her weapon is broken.
    if mob:getPool() == xi.mobPool.LAMIA_NO13 then
        return mob:getAnimationSub() == 13 and 0 or 1
    end

    if mob:getAnimationSub() == 1 then
        return 0
    else
        return 1
    end
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    local params = {}

    params.baseDamage     = mob:getWeaponDmg()
    params.numHits        = 5
    params.fTP            = { 0.667, 0.667, 0.667 }
    params.attackType     = xi.attackType.PHYSICAL
    params.damageType     = xi.damageType.HAND_TO_HAND
    params.shadowBehavior = xi.mobskills.shadowBehavior.NUMSHADOWS_5
    params.canCrit        = true
    params.criticalChance = { 0.10, 0.20, 0.25 } -- TODO: Capture crit rate

    local info = xi.mobskills.mobPhysicalMove(mob, target, skill, action, params)

    if xi.mobskills.processDamage(mob, target, skill, action, info) then
        target:takeDamage(info.damage, mob, info.attackType, info.damageType)
    end

    return info.damage
end

return mobskillObject
