-----------------------------------
-- Spell: Silent Storm
-- Deals wind damage to enemies within range. Additional effect: Silence.
-- Spell cost: 116 MP
-- Monster Type: Elementals
-- Spell Type: Magical (Wind)
-- Blue Magic Points: 8
-- Stat Bonus: MP+30 AGI+8
-- Level: 99
-- Casting Time: 6 seconds
-- Recast Time: 60 seconds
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
