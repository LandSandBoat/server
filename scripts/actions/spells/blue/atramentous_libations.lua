-----------------------------------
-- Spell: Atramentous Libations
-- Steals HP from enemies within range. Ineffective against undead.
-- Spell cost: 164 MP
-- Monster Type: Undead
-- Spell Type: Magical (Dark)
-- Blue Magic Points: 6
-- Stat Bonus: VIT+8
-- Level: 99
-- Casting Time: 4 seconds
-- Recast Time: 180 seconds
-- Magic Bursts on: Compression, Gravitation, Darkness
-- Combos: Defense Bonus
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
