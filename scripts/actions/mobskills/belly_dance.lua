-----------------------------------
-- Belly Dance
--
-- Description: Charms all targets in an area of effect.
-- Type: Enfeebling
-- Utsusemi/Blink absorb: Ignores shadows
-- Range: 12' radial for 1762, 15' radial for 1950
-- Notes: Used only by Lamia NM's, particularly in Besieged.
-- Lamia No.13 uses 1950 on players and on her own freed adds.
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    return 0
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    local power = 0

    -- Mobs stay charmed until the charm is dispelled.
    if target:isMob() then
        local landed = target:addStatusEffect(xi.effect.CHARM_II, { duration = 3600, origin = mob, flag = xi.effectFlag.DISPELABLE })
        skill:setMsg(landed and xi.msg.basic.SKILL_ENFEEB_IS or xi.msg.basic.SKILL_NO_EFFECT)

        return xi.effect.CHARM_II
    end

    if not target:isPC() then
        skill:setMsg(xi.msg.basic.SKILL_MISS)
        return xi.effect.CHARM_II
    end

    local msg = xi.mobskills.mobStatusEffectMove(mob, target, xi.effect.CHARM_II, power, 3, 90)
    if msg == xi.msg.basic.SKILL_ENFEEB_IS then
        mob:charm(target)
    end

    skill:setMsg(msg)

    return xi.effect.CHARM_II
end

return mobskillObject
