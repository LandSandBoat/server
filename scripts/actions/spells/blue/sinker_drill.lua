-----------------------------------
-- Spell: Sinker Drill
-- Delivers a fivefold attack. Damage varies with TP.
-- Spell cost: 91 MP
-- Monster Type: Arcana
-- Spell Type: Physical (Piercing)
-- Blue Magic Points: 6
-- Stat Bonus: STR+4 DEX+4 VIT+4
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 20 seconds
-- Skillchain Element(s): Gravitation, Reverberation
-- Combos: Critical Attack Bonus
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
