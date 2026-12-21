-----------------------------------
-- Spell: Tenebral Crush
-- Deals darkness damage to enemies within range. Additional effect: Decreases defense.
-- Spell cost: 116 MP
-- Monster Type: Elementals
-- Spell Type: Magical (Dark)
-- Blue Magic Points: 8
-- Stat Bonus: MP+30 VIT+4 INT+4 MND+4
-- Level: 99
-- Casting Time: 6 seconds
-- Recast Time: 60 seconds
-- Magic Bursts on: Compression, Gravitation, Darkness
-- Combos: Magic Accuracy Bonus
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
