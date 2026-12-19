-----------------------------------
-- Spell: Mortal Ray
-- Inflicts Doom upon an enemy.
-- Spell cost: 267 MP
-- Monster Type: Demons
-- Spell Type: Magical (Dark)
-- Blue Magic Points: 4
-- Stat Bonus: STR+2 MND+2
-- Level: 91
-- Casting Time: 8.5 seconds
-- Recast Time: 150 seconds
-- Magic Bursts on: Compression, Gravitation, Darkness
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
