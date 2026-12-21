-----------------------------------
-- Spell: Nectarous Deluge
-- Deals water elemental damage to enemies within range. Additional effect: Poison.
-- Spell cost: 97 MP
-- Monster Type: Plantoids
-- Spell Type: Magical (Water)
-- Blue Magic Points: 6
-- Stat Bonus: MND+8
-- Level: 99
-- Casting Time: 3 seconds
-- Recast Time: 45 seconds
-- Magic Bursts on: Reverberation, Distortion, Darkness
-- Combos: Beast Killer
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
