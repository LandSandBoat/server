-----------------------------------
-- Spell: Nature's Meditation
-- Enhances attack.
-- Spell cost: 38 MP
-- Monster Type: Vermin
-- Spell Type: Magical (Fire)
-- Blue Magic Points: 6
-- Stat Bonus: DEX+6
-- Level: 99
-- Casting Time: 1 second
-- Recast Time: 60 seconds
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
