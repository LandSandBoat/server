-----------------------------------
-- Spell: Orcish Counterstance
-- Increases the caster's chance of countering.
-- Spell cost: 18 MP
-- Monster Type: Beastmen
-- Spell Type: Magical (Fire)
-- Blue Magic Points: 5
-- Stat Bonus: HP+10 STR+3 DEX-2 VIT+3 AGI-2
-- Level: 98
-- Casting Time: 4 seconds
-- Recast Time: 75 seconds
-- Combos: Counter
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
