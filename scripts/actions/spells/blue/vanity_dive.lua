-----------------------------------
-- Spell: Vanity Dive
-- Damage varies with TP.
-- Spell cost: 58 MP
-- Monster Type: Empty
-- Spell Type: Physical (Slashing)
-- Blue Magic Points: 2
-- Stat Bonus: AGI+3 CHR-2
-- Level: 82
-- Casting Time: 0.5 seconds
-- Recast Time: 42.25 seconds
-- Skillchain Element(s): Scission, Transfixion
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
