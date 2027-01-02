-----------------------------------
-- Module: Blue Magic Durations (Seekers of Adoulin era)
-- Desc: Reverts the Oct 7, 2014 duration increase of Metallic Body, Diamondhide and Zephyr Mantle
--       from 15 minutes back to 5 minutes, Plasma Charge from 15 minutes back to 45 to 60 seconds,
--       Reactor Cool from 3 minutes back to 90 to 120 seconds per effect, and Triumphant Roar
--       from 90 seconds back to 60 seconds
-- Source: https://forum.square-enix.com/ffxi/threads/44592
-----------------------------------
require('modules/module_utils')
-----------------------------------
local m = Module:new('soa_blue_magic_durations', xi.pre(xi.expansion.SOA))

m:addOverride('xi.actions.spells.blue.metallic_body.onSpellCast', function(caster, target, spell, action)
    local blueSkill = utils.clamp(caster:getSkillLevel(xi.skill.BLUE_MAGIC), 0, 500)
    local power     = utils.clamp(0.375 * blueSkill + 12.5, 0, 150)
    local duration  = xi.spells.blue.calculateDurationWithDiffusion(caster, 300)

    if not target:addStatusEffect(xi.effect.STONESKIN, { power = power, duration = duration, origin = caster, tier = 2 }) then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
    end

    return xi.effect.STONESKIN
end)

m:addOverride('xi.actions.spells.blue.diamondhide.onSpellCast', function(caster, target, spell, action)
    local blueSkill = utils.clamp(caster:getSkillLevel(xi.skill.BLUE_MAGIC), 0, 500)
    local power     = (blueSkill / 3) * 2
    local duration  = xi.spells.blue.calculateDurationWithDiffusion(caster, 300)

    if not target:addStatusEffect(xi.effect.STONESKIN, { power = power, duration = duration, origin = caster, tier = 2 }) then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
    end

    return xi.effect.STONESKIN
end)

m:addOverride('xi.actions.spells.blue.zephyr_mantle.onSpellCast', function(caster, target, spell, action)
    local duration = xi.spells.blue.calculateDurationWithDiffusion(caster, 300)

    if not target:addStatusEffect(xi.effect.BLINK, { power = 4, duration = duration, origin = caster, tick = 0 }) then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
    end

    return xi.effect.BLINK
end)

m:addOverride('xi.actions.spells.blue.plasma_charge.onSpellCast', function(caster, target, spell, action)
    local duration = xi.spells.blue.calculateDurationWithDiffusion(caster, 60 * math.randomInt(75, 100) / 100)

    if not target:addStatusEffect(xi.effect.SHOCK_SPIKES, { power = 5, duration = duration, origin = caster }) then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
    end

    return xi.effect.SHOCK_SPIKES
end)

m:addOverride('xi.actions.spells.blue.reactor_cool.onSpellCast', function(caster, target, spell, action)
    -- Each effect rolls its own duration. Diffusion is consumed on the first call, so take its scale once.
    local diffusionScale  = xi.spells.blue.calculateDurationWithDiffusion(caster, 1)
    local defenseDuration = 120 * math.randomInt(75, 100) / 100 * diffusionScale
    local spikesDuration  = 120 * math.randomInt(75, 100) / 100 * diffusionScale

    target:delStatusEffectSilent(xi.effect.DEFENSE_BOOST)
    target:delStatusEffectSilent(xi.effect.ICE_SPIKES)
    target:addStatusEffect(xi.effect.DEFENSE_BOOST, { power = 12, duration = defenseDuration, origin = caster })
    target:addStatusEffect(xi.effect.ICE_SPIKES, { power = 5, duration = spikesDuration, origin = caster })
    spell:setMsg(xi.msg.basic.MAGIC_GAIN_EFFECT)

    return xi.effect.DEFENSE_BOOST
end)

m:addOverride('xi.actions.spells.blue.triumphant_roar.onSpellCast', function(caster, target, spell, action)
    local duration = xi.spells.blue.calculateDurationWithDiffusion(caster, 60)

    if not target:addStatusEffect(xi.effect.ATTACK_BOOST, { power = 15, duration = duration, origin = caster }) then
        spell:setMsg(xi.msg.basic.MAGIC_NO_EFFECT)
    end

    return xi.effect.ATTACK_BOOST
end)
