-----------------------------------
-- Spell: Thunderbolt
-- Deals lightning damage to enemies within range. Additional effect: Stun.
-- Spell cost: 138 MP
-- Monster Type: Beasts
-- Spell Type: Magical (Lightning)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 95
-- Casting Time: 3.5 seconds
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
