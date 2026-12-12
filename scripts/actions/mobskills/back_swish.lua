-----------------------------------
-- Back Swish
-- Family: Tauri
-- Description: Inflicts damage in a frontal area of effect. Additional Effect: Knockback.
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    return 0
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    local params = {}

    local mobH2HPenalty = 1
    if mob:getCurrentRegion() <= xi.region.LIMBUS then
        mobH2HPenalty = 0.425
    else
        mobH2HPenalty = 0.65
    end

    params.baseDamage     = mob:getWeaponDmg() * mobH2HPenalty
    params.numHits        = 1
    params.fTP            = { 2, 3, 4 }
    params.attackType     = xi.attackType.PHYSICAL
    params.damageType     = xi.damageType.BLUNT
    params.shadowBehavior = xi.mobskills.shadowBehavior.NUMSHADOWS_3 -- TODO: Capture shadowBehavior

    local info = xi.mobskills.mobPhysicalMove(mob, target, skill, action, params)

    if xi.mobskills.processDamage(mob, target, skill, action, info) then
        target:takeDamage(info.damage, mob, info.attackType, info.damageType)
    end

    return info.damage
end

return mobskillObject
