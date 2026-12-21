-----------------------------------
-- Spell: Reaving Wind
-- Reduces TP for enemies within range.
-- Spell cost: 84 MP
-- Monster Type: Birds
-- Spell Type: Magical (Wind)
-- Blue Magic Points: 4
-- Stat Bonus: STR+2 AGI+2
-- Level: 90
-- Casting Time: 4 seconds
-- Recast Time: 90 seconds
-- Magic Bursts on: Detonation, Fragmentation, Light
-- Combos: Magic Burst Bonus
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
