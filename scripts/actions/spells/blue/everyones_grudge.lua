-----------------------------------
-- Spell: Everyone's Grudge
-- Deals dark damage to an enemy.
-- Spell cost: 185 MP
-- Monster Type: Beastmen
-- Spell Type: Magical (Dark)
-- Blue Magic Points: 4
-- Stat Bonus: STR-1 VIT-1 INT+2 MND+2
-- Level: 90
-- Casting Time: 6 seconds
-- Recast Time: 82.5 seconds
-- Magic Bursts on: Compression, Gravitation, Darkness
-- Combos: Gilfinder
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
