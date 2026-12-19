-----------------------------------
-- Spell: Gates of Hades
-- Deals fire damage to enemies within range. Additional effect: Burn.
-- Spell cost: 156 MP
-- Monster Type: Beasts
-- Spell Type: Magical (Fire)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 97
-- Casting Time: 3.5 seconds
-- Recast Time: 30 seconds
-- Magic Bursts on: Liquefaction, Fusion, Light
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
