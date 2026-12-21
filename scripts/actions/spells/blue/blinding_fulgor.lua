-----------------------------------
-- Spell: Blinding Fulgor
-- Deals light damage to enemies within range. Additional effect: Flash.
-- Spell cost: 116 MP
-- Monster Type: Elementals
-- Spell Type: Magical (Light)
-- Blue Magic Points: 8
-- Stat Bonus: HP+40 STR+4 DEX+4 AGI+4
-- Level: 99
-- Casting Time: 6 seconds
-- Recast Time: 60 seconds
-- Magic Bursts on: Transfixion, Fusion, Light
-- Combos: Magic Evasion Bonus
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
