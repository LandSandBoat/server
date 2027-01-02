-----------------------------------
--  Optic Induration (Charge)
--
--  Description: Charges up a powerful, calcifying beam directed at targets in a fan-shaped area of effect. Additional effect: Petrification & enmity reset
--  Type: Magical
--  Utsusemi/Blink absorb: Ignores shadows
--  Range: Unknown cone
--  Notes: Charges up (three times) before actually being used (Jailer of Temperance charges once and fires twice). The petrification lasts a very long time.
-----------------------------------
---@type TMobSkill
local mobskillObject = {}

mobskillObject.onMobSkillCheck = function(target, mob, skill)
    return 0
end

mobskillObject.onMobWeaponSkill = function(mob, target, skill, action)
    -- All logic is handled in Zdei mixin
    skill:setMsg(xi.msg.basic.NONE)

    return 0
end

return mobskillObject
