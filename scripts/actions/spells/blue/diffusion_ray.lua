-----------------------------------
-- Spell: Diffusion Ray
-- Deals light damage to enemies within a fan-shaped area originating from the caster.
-- Spell cost: 238 MP
-- Monster Type: Archaic Machines
-- Spell Type: Magical (Light)
-- Blue Magic Points: 6
-- Stat Bonus: STR+5 VIT+7
-- Level: 99
-- Casting Time: 4 seconds
-- Recast Time: 45 seconds
-- Magic Bursts on: Transfixion, Fusion, Light
-- Combos: Store TP
-----------------------------------
---@type TSpell
local spellObject = {}

spellObject.onMagicCastingCheck = function(caster, target, spell)
    return xi.msg.basic.CANNOT_CAST_SPELL
end

spellObject.onSpellCast = function(caster, target, spell, action)
    -- TODO: Implement me
end

return spellObject
