-----------------------------------
-- Spell: Paralyzing Triad
-- Delivers a threefold attack. Additional effect: Paralysis. Damage varies with TP.
-- Spell cost: 33 MP
-- Monster Type: Elementals
-- Spell Type: Physical (Slashing)
-- Blue Magic Points: 6
-- Stat Bonus: HP-10 STR+4 DEX+4
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 15 seconds
-- Skillchain Element(s): Gravitation, Scission
-- Combos: Skillchain Bonus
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
