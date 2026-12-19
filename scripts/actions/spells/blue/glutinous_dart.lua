-----------------------------------
-- Spell: Glutinous Dart
-- Damage varies with TP.
-- Spell cost: 16 MP
-- Monster Type: Beastmen
-- Spell Type: Physical (Piercing)
-- Blue Magic Points: 2
-- Stat Bonus: HP+15 STR+3 DEX+3 INT-3
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 6 seconds
-- Skillchain Element(s): Fragmentation, Transfixion
-- Combos: Max HP Boost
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
