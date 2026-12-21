-----------------------------------
-- Spell: Embalming Earth
-- Deals earth damage to enemies within range. Additional effect: Slow.
-- Spell cost: 57 MP
-- Monster Type: Lizards
-- Spell Type: Magical (Earth)
-- Blue Magic Points: 6
-- Stat Bonus: STR+6
-- Level: 99
-- Casting Time: 3 seconds
-- Recast Time: 24 seconds
-- Magic Bursts on: Scission, Gravitation, Darkness
-- Combos: Attack Bonus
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
