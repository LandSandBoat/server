-----------------------------------
-- Spell: Entomb
-- Deals earth damage to enemies within range. Additional effect: Petrification.
-- Spell cost: 116 MP
-- Monster Type: Elementals
-- Spell Type: Magical (Earth)
-- Blue Magic Points: 8
-- Stat Bonus: MP+30 VIT+8
-- Level: 99
-- Casting Time: 6 seconds
-- Recast Time: 60 seconds
-- Magic Bursts on: Scission, Gravitation, Darkness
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
