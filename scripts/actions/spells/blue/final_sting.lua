-----------------------------------
-- Spell: Final Sting
-- Deals damage proportional to HP. Reduces HP to 1 after use. Damage varies with TP.
-- Spell cost: 88 MP
-- Monster Type: Vermin
-- Spell Type: Physical (Piercing)
-- Blue Magic Points: 1
-- Stat Bonus: HP-20 AGI+5
-- Level: 81
-- Casting Time: 5 seconds
-- Recast Time: 75 seconds
-- Skillchain Element(s): Fusion
-- Combos: Zanshin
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
