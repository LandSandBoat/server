-----------------------------------
-- Spell: Thunder Breath
-- Deals thunder breath damage to enemies within a fan-shaped area originating from the caster.
-- Spell cost: 193 MP
-- Monster Type: Dragons
-- Spell Type: Magical (Lightning)
-- Blue Magic Points: 4
-- Stat Bonus: STR+2 DEX+2
-- Level: 97
-- Casting Time: 7 seconds
-- Recast Time: 112 seconds
-- Magic Bursts on: Impaction, Fragmentation, Light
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
