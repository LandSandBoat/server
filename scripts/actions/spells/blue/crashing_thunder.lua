-----------------------------------
-- Spell: Crashing Thunder
-- Deals lightning damage to enemies within range.
-- Spell cost: 172 MP
-- Monster Type: Birds
-- Spell Type: Magical (Lightning)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 99
-- Casting Time: 1 second
-- Recast Time: 30 seconds
-- Magic Bursts on: Impaction, Fragmentation, Light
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
