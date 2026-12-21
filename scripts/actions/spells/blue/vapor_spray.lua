-----------------------------------
-- Spell: Vapor Spray
-- Deals water breath damage to enemies within a fan-shaped area originating from the caster.
-- Spell cost: 172 MP
-- Monster Type: Luminians
-- Spell Type: Magical (Water)
-- Blue Magic Points: 3
-- Stat Bonus: HP+15 VIT+4
-- Level: 96
-- Casting Time: 3 seconds
-- Recast Time: 83 seconds
-- Magic Bursts on: Reverberation, Distortion, Darkness
-- Combos: Max MP Boost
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
