-----------------------------------
-- Spell: Absolute Terror
-- Freezes target in fear.
-- Spell cost: 29 MP
-- Monster Type: Dragons
-- Spell Type: Magical (Dark)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 96
-- Casting Time: 0.5 seconds
-- Recast Time: 30 seconds
-- Magic Bursts on: Compression, Gravitation, Darkness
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
