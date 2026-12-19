-----------------------------------
-- Spell: Thrashing Assault
-- Delivers a fourfold attack. Damage varies with TP.
-- Spell cost: 119 MP
-- Monster Type: Beastmen
-- Spell Type: Physical (Slashing)
-- Blue Magic Points: 7
-- Stat Bonus: HP+20 DEX+8
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 60 seconds
-- Skillchain Element(s): Fusion, Impaction
-- Combos: Double Attack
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
