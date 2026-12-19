-----------------------------------
-- Spell: Bloodrake
-- Delivers a threefold attack. Damage varies with TP. Additional effect: HP Drain.
-- Spell cost: 99 MP
-- Monster Type: Undead
-- Spell Type: Physical (Slashing)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 99
-- Casting Time: 0.5 seconds
-- Recast Time: 30 seconds
-- Skillchain Element(s): Darkness, Distortion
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
