-----------------------------------
-- Spell: Tearing Gust
-- Deals wind damage to enemies within range. Additional effect: Weakens magic defense.
-- Spell cost: 202 MP
-- Monster Type: Elementals
-- Spell Type: Magical (Wind)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 99
-- Casting Time: 3 seconds
-- Recast Time: 30 seconds
-- Magic Bursts on: Detonation, Fragmentation, Light
-- Combos: None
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
