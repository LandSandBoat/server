-----------------------------------
-- Divine Malison
-- Used by Shantotto in ASA-13 "Project: Shantottofication".
-- Observed on retail: hits the whole party, with no status line, and each effect rolls on its own.
-- Observed on retail: Plague, which the JP wiki lists, never landed.
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    return 0
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    local params = {}

    -- Observed on retail: small, repeated values that look like flat magic damage.
    -- TODO: Capture needed, the element. Light follows the name and the JP wiki's light-family effects.
    params.element        = xi.element.LIGHT
    params.attackType     = xi.attackType.MAGICAL
    params.damageType     = xi.damageType.LIGHT
    params.shadowBehavior = xi.mobskills.shadowBehavior.IGNORE_SHADOWS

    local info = xi.mobskills.mobMagicalMove(mob, target, skill, action, params)

    if xi.mobskills.processDamage(mob, target, skill, action, info) then
        target:takeDamage(info.damage, mob, info.attackType, info.damageType)

        -- TODO: Capture needed, the powers. Stun was seen lasting 3 to 8 seconds.
        local effectTable =
        {
            [1] = { effectId = xi.effect.STUN,    power = 1, duration = 8,                  tier = 0 },
            [2] = { effectId = xi.effect.SILENCE, power = 1, duration = 150,                tier = 0 },
            [3] = { effectId = xi.effect.DIA,     power = 2, duration = 90,  subPower = 15, tier = 0 },
        }

        xi.combat.action.executeMobskillStatusEffect(mob, target, skill, effectTable, { messageBypass = true })
    end

    return info.damage
end

return mobskillObject
