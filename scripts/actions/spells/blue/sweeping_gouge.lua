-----------------------------------
-- Spell: Sweeping Gouge
-- Delivers a twofold attack. Additional effect: Decreases defense. Additional effect duration varies with TP.
-- Spell cost: 29 MP
-- Monster Type: Beasts
-- Spell Type: Physical (Blunt)
-- Blue Magic Points: 6
-- Stat Bonus: HP+25 VIT+5
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 120 seconds
-- Skillchain Element(s): Fragmentation, Scission
-- Combos: Lizard Killer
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
