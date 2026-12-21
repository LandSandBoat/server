-----------------------------------
-- Spell: Foul Waters
-- Deals water damage to enemies in a fan-shaped area originating from caster. Additional effect: Drown.
-- Spell cost: 76 MP
-- Monster Type: Amorphs
-- Spell Type: Magical (Water)
-- Blue Magic Points: 4
-- Stat Bonus: HP+10 VIT+4
-- Level: 99
-- Casting Time: 3.5 seconds
-- Recast Time: 60 seconds
-- Magic Bursts on: Reverberation, Distortion, Darkness
-- Combos: Resist Silence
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
