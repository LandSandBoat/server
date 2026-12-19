-----------------------------------
-- Spell: Pyric Bulwark
-- Resists physical damage.
-- Spell cost: 50 MP
-- Monster Type: Lizards
-- Spell Type: Magical (Light)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 98
-- Casting Time: 1.5 seconds
-- Recast Time: 30 seconds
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
