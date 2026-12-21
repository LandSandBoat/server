-----------------------------------
-- Spell: Molting Plumage
-- Deals wind elemental damage in a fan-shaped area originating from caster.
-- Spell cost: 146 MP
-- Monster Type: Birds
-- Spell Type: Magical (Wind)
-- Blue Magic Points: 6
-- Stat Bonus: AGI+8
-- Level: 99
-- Casting Time: 1 second
-- Recast Time: 25 seconds
-- Magic Bursts on: Detonation, Fragmentation, Light
-- Combos: Dual Wield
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
