-----------------------------------
-- Spell: Demoralizing Roar
-- Weakens the attack of enemies within range.
-- Spell cost: 46 MP
-- Monster Type: Lizards
-- Spell Type: Magical (Water)
-- Blue Magic Points: 4
-- Stat Bonus: STR-2 VIT+3
-- Level: 80
-- Casting Time: 2.75 seconds
-- Recast Time: 25 seconds
-- Magic Bursts on: Reverberation, Distortion, Darkness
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
