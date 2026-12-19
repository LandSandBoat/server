-----------------------------------
-- Spell: Water Bomb
-- Deals water damage to enemies within area of effect. Additional effect: Silence.
-- Spell cost: 67 MP
-- Monster Type: Beastmen
-- Spell Type: Magical (Water)
-- Blue Magic Points: 2
-- Stat Bonus: MP+20 STR-3 VIT-3 INT+4 MND+2
-- Level: 92
-- Casting Time: 2.5 seconds
-- Recast Time: 32.25 seconds
-- Magic Bursts on: Reverberation, Distortion, Darkness
-- Combos: Conserve MP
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
