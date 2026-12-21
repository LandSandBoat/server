-----------------------------------
-- Spell: Dark Orb
-- Deals dark damage to an enemy.
-- Spell cost: 124 MP
-- Monster Type: Demons
-- Spell Type: Magical (Dark)
-- Blue Magic Points: 3
-- Stat Bonus: AGI+2 MND+2
-- Level: 93
-- Casting Time: 7 seconds
-- Recast Time: 72 seconds
-- Magic Bursts on: Compression, Gravitation, Darkness
-- Combos: Counter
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
