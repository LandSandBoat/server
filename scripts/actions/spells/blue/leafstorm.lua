-----------------------------------
-- Spell: Leafstorm
-- Deals wind damage to enemies within range.
-- Spell cost: 132 MP
-- Monster Type: Plantoids
-- Spell Type: Magical (Wind)
-- Blue Magic Points: 4
-- Stat Bonus: MP+3 MND+1 CHR+1
-- Level: 77
-- Casting Time: 6 seconds
-- Recast Time: 65 seconds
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
