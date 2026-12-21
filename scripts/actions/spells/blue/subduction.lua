-----------------------------------
-- Spell: Subduction
-- Deals wind damage to enemies within range. Additional effect: Weight.
-- Spell cost: 27 MP
-- Monster Type: Arcana
-- Spell Type: Magical (Wind)
-- Blue Magic Points: 6
-- Stat Bonus: MP+25 VIT+6 INT+6
-- Level: 99
-- Casting Time: 1 second
-- Recast Time: 5 seconds
-- Magic Bursts on: Detonation, Fragmentation, Light
-- Combos: Magic Attack Bonus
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
