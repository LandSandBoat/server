-----------------------------------
-- Spell: Uproot
-- Deals light damage to enemies within range. Also removes status ailments from caster.
-- Spell cost: 88 MP
-- Monster Type: Plantoids
-- Spell Type: Magical (Light)
-- Blue Magic Points: None (Unbridled Learning)
-- Stat Bonus: None
-- Level: 99
-- Casting Time: 1.5 seconds
-- Recast Time: 30 seconds
-- Magic Bursts on: Transfixion, Fusion, Light
-- Combos: None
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
