-----------------------------------
-- Spell: Bilgestorm
-- Delivers an area attack. Additional effect duration varies with TP. Additional effect: Lowers attack, defense, and accuracy.
-- Spell cost: 122 MP
-- Monster Type: Demons
-- Spell Type: Physical (Blunt)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 99
-- Casting Time: 1 second
-- Recast Time: 30 seconds
-- Skillchain Element(s): Darkness, Gravitation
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
