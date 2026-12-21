-----------------------------------
-- Spell: Harden Shell
-- Enhances defense.
-- Spell cost: 20 MP
-- Monster Type: Lizards
-- Spell Type: Magical (Earth)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 95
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
