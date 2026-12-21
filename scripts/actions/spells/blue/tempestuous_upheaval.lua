-----------------------------------
-- Spell: Tempestuous Upheaval
-- Deals wind damage to enemies within range.
-- Spell cost: 133 MP
-- Monster Type: Vermin
-- Spell Type: Magical (Wind)
-- Blue Magic Points: 6
-- Stat Bonus: AGI+6
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 12 seconds
-- Magic Bursts on: Detonation, Fragmentation, Light
-- Combos: Evasion Bonus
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
