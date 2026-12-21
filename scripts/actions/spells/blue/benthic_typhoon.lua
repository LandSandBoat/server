-----------------------------------
-- Spell: Benthic Typhoon
-- Delivers an area attack that lowers enemies' defense and magic defense. Damage varies with TP.
-- Spell cost: 43 MP
-- Monster Type: Vorageans
-- Spell Type: Physical (Piercing)
-- Blue Magic Points: 4
-- Stat Bonus: STR+2 DEX-1 VIT+2 AGI-1
-- Level: 83
-- Casting Time: 0.5 seconds
-- Recast Time: 51 seconds
-- Skillchain Element(s): Gravitation, Transfixion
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
