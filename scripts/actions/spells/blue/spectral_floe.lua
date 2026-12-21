-----------------------------------
-- Spell: Spectral Floe
-- Deals ice damage to enemies within range. Additional effect: Terror.
-- Spell cost: 116 MP
-- Monster Type: Elementals
-- Spell Type: Magical (Ice)
-- Blue Magic Points: 8
-- Stat Bonus: MP+30 INT+8
-- Level: 99
-- Casting Time: 6 seconds
-- Recast Time: 60 seconds
-- Magic Bursts on: Induration, Distortion, Darkness
-- Combos: Magic Attack Bonus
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
