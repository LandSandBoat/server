-----------------------------------
-- Spell: Acrid Stream
-- Deals water damage to enemies within a fan-shaped area originating from the caster. Additional effect: Lowers target's magic defense.
-- Spell cost: 89 MP
-- Monster Type: Vorageans
-- Spell Type: Magical (Water)
-- Blue Magic Points: 3
-- Stat Bonus: DEX+2 MND+2
-- Level: 77
-- Casting Time: 3 seconds
-- Recast Time: 23 seconds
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
