-----------------------------------
-- Spell: Rail Cannon
-- Deals light damage to an enemy.
-- Spell cost: 200 MP
-- Monster Type: Archaic Machines
-- Spell Type: Magical (Light)
-- Blue Magic Points: 6
-- Stat Bonus: INT+6 MND+6
-- Level: 99
-- Casting Time: 2.5 seconds
-- Recast Time: 180 seconds
-- Magic Bursts on: Transfixion, Fusion, Light
-- Combos: Magic Burst Bonus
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
