-----------------------------------
-- Spell: Winds of Promyvion
-- Removes one detrimental magic effect for party members within range.
-- Spell cost: 36 MP
-- Monster Type: Empty
-- Spell Type: Magical (Light)
-- Blue Magic Points: 5
-- Stat Bonus: MND+3 CHR-2
-- Level: 89
-- Casting Time: 2.5 seconds
-- Recast Time: 17.5 seconds
-- Combos: Auto Refresh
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
