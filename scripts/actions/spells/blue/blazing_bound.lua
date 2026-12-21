-----------------------------------
-- Spell: Blazing Bound
-- Deals fire damage to an enemy.
-- Spell cost: 113 MP
-- Monster Type: Vorageans
-- Spell Type: Magical (Fire)
-- Blue Magic Points: 3
-- Stat Bonus: VIT+2 AGI+1
-- Level: 80
-- Casting Time: 4 seconds
-- Recast Time: 45 seconds
-- Magic Bursts on: Liquefaction, Fusion, Light
-- Combos: Dual Wield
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
