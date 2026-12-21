-----------------------------------
-- Spell: Saurian Slide
-- Damage varies with TP. Additional effect: Decreases attack.
-- Spell cost: 109 MP
-- Monster Type: Beastmen
-- Spell Type: Physical (Slashing)
-- Blue Magic Points: 7
-- Stat Bonus: HP+50 VIT+6 INT-3
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 35 seconds
-- Skillchain Element(s): Fragmentation, Distortion
-- Combos: Inquartata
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
