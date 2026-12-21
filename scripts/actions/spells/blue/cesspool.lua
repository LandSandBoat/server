-----------------------------------
-- Spell: Cesspool
-- Deals water damage to enemies within range. Additional effect: Plague.
-- Spell cost: 166 MP
-- Monster Type: Amorphs
-- Spell Type: Magical (Water)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 99
-- Casting Time: 3 seconds
-- Recast Time: 30 seconds
-- Magic Bursts on: Reverberation, Distortion, Darkness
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
