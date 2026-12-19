-----------------------------------
-- Spell: Palling Salvo
-- Deals darkness damage to enemies within range. Additional effect: Bio.
-- Spell cost: 175 MP
-- Monster Type: Vermin
-- Spell Type: Magical (Dark)
-- Blue Magic Points: 7
-- Stat Bonus: DEX+6 AGI+6
-- Level: 99
-- Casting Time: 3 seconds
-- Recast Time: 45 seconds
-- Magic Bursts on: Compression, Gravitation, Darkness
-- Combos: Tenacity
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
