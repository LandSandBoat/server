-----------------------------------
-- Salvation Scythe
-- Used by D. Shantotto in ASA-13 "Project: Shantottofication".
-- Observed on retail: hits the whole party, with no status line, and each effect rolls on its own.
-- Observed on retail: Slow, which the JP wiki lists, never landed.
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    return 0
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    local params = {}

    -- Observed on retail: one use was absorbed, and a level 99 target took a flat 87 five times.
    -- TODO: Capture needed, the element. Dark follows the JP wiki's dark-family effects.
    params.element        = xi.element.DARK
    params.attackType     = xi.attackType.MAGICAL
    params.damageType     = xi.damageType.DARK
    params.shadowBehavior = xi.mobskills.shadowBehavior.IGNORE_SHADOWS

    local info = xi.mobskills.mobMagicalMove(mob, target, skill, action, params)

    if xi.mobskills.processDamage(mob, target, skill, action, info) then
        target:takeDamage(info.damage, mob, info.attackType, info.damageType)

        -- TODO: Capture needed, the powers. Bio 180 was also seen, so 90 may be a half resist.
        local effectTable =
        {
            [1] = { effectId = xi.effect.BIO,       power = 8,  duration = 90,  subPower = 15, tier = 0 },
            [2] = { effectId = xi.effect.POISON,    power = 20, duration = 90,                 tier = 0 },
            [3] = { effectId = xi.effect.PARALYSIS, power = 20, duration = 150,                tier = 0 },
        }

        xi.combat.action.executeMobskillStatusEffect(mob, target, skill, effectTable, { messageBypass = true })
    end

    return info.damage
end

return mobskillObject
