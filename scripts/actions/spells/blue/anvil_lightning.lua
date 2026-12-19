-----------------------------------
-- Spell: Anvil Lightning
-- Deals lightning damage to enemies within range. Additional effect: Stun.
-- Spell cost: 116 MP
-- Monster Type: Elementals
-- Spell Type: Magical (Lightning)
-- Blue Magic Points: 8
-- Stat Bonus: MP+30 DEX+8
-- Level: 99
-- Casting Time: 6 seconds
-- Recast Time: 60 seconds
-- Magic Bursts on: Impaction, Fragmentation, Light
-- Combos: Accuracy Bonus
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
