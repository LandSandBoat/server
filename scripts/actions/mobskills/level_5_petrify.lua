-----------------------------------
-- Level 5 Petrify
-- Description: AOE Petrify and on multiples of 5.
-- Type: Physical
-- Utsusemi/Blink absorb: Ignore
-- Range: 15' radial
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    return 0
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    -- Level 5 Petrify checks the original level during Level Sync.
    -- https://www.playonline.com/pcd/verup/ff11/detail/3654/detail.html
    -- https://www.playonline.com/pcd/verup/ff11us/detail/3661/detail.html
    local level = target:hasStatusEffect(xi.effect.LEVEL_SYNC) and target:getJobLevel(target:getMainJob()) or target:getMainLvl()

    if level % 5 == 0 then
        local duration = xi.mobskills.calculateDuration(skill:getTP(), 15, 105)

        skill:setMsg(xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.PETRIFICATION, 1, 0, duration))
    else
        skill:setMsg(xi.msg.basic.SKILL_NO_EFFECT) -- no effect
    end

    return xi.effect.PETRIFICATION
end

return mobskillObject
