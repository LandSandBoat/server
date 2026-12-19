-----------------------------------
-- Spell: Erratic Flutter
-- Increases attack speed.
-- Spell cost: 92 MP
-- Monster Type: Vermin
-- Spell Type: Magical (Wind)
-- Blue Magic Points: 6
-- Stat Bonus: HP+15 MP+15 AGI+5 CHR+5
-- Level: 99
-- Casting Time: 2 seconds
-- Recast Time: 45 seconds
-- Combos: Fast Cast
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
