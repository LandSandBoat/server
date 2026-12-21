-----------------------------------
-- Spell: Retinal Glare
-- Deals light damage to enemies in a fan-shaped area originating from caster. Additional effect: Flash.
-- Spell cost: 26 MP
-- Monster Type: Plantoids
-- Spell Type: Magical (Light)
-- Blue Magic Points: 5
-- Stat Bonus: MP+15 INT+3
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 45 seconds
-- Magic Bursts on: Transfixion, Fusion, Light
-- Combos: Conserve MP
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
