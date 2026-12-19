-----------------------------------
-- Spell: Restoral
-- Restores the caster's HP.
-- Spell cost: 127 MP
-- Monster Type: Archaic Machines
-- Spell Type: Magical (Light)
-- Blue Magic Points: 7
-- Stat Bonus: HP+15 MP+15
-- Level: 99
-- Casting Time: 2 seconds
-- Recast Time: 10 seconds
-- Combos: Max HP Boost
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
