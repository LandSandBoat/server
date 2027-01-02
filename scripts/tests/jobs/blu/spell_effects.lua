describe('Blue magic effects', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    local function cast(target, spellId)
        player:addSpell(spellId)
        player.actions:setBlueSpells({ spellId })
        player:resetRecasts()
        player.actions:useSpell(target, spellId)
        xi.test.world:skipTime(10)
    end

    local function assertDuration(entity, effectId, seconds)
        local effect = entity:getStatusEffect(effectId)
        assert(effect, string.format('Expected effect %d', effectId))
        assert(effect:getDuration() == seconds * 1000, string.format('Effect %d: expected %d ms, got %d ms', effectId, seconds * 1000, effect:getDuration()))
    end

    -- Fixes the duration roll only, so other rolls in the cast stay random
    local function stubDurationRoll(low, high, roll)
        local randomInt = math.randomInt
        stub('math.randomInt', function(min, max)
            if min == low and max == high then
                return roll
            end

            return randomInt(min, max)
        end)
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.BLU, level = 99 })
        mob    = player.entities:moveTo('Wild_Rabbit')
        mob:respawn()
        mob:setAutoAttackEnabled(false)
    end)

    after_each(function()
        mob:setAutoAttackEnabled(true)
    end)

    describe('self buffs', function()
        it('gives Metallic Body 15 minutes', function()
            cast(player, xi.magic.spell.METALLIC_BODY)
            assertDuration(player, xi.effect.STONESKIN, 900)
        end)

        it('gives Diamondhide 15 minutes', function()
            cast(player, xi.magic.spell.DIAMONDHIDE)
            assertDuration(player, xi.effect.STONESKIN, 900)
        end)

        it('gives Zephyr Mantle 15 minutes', function()
            cast(player, xi.magic.spell.ZEPHYR_MANTLE)
            assertDuration(player, xi.effect.BLINK, 900)
        end)

        it('gives Plasma Charge 75 percent of 15 minutes on its lowest roll', function()
            stubDurationRoll(75, 100, 75)
            cast(player, xi.magic.spell.PLASMA_CHARGE)
            assertDuration(player, xi.effect.SHOCK_SPIKES, 675)
        end)

        it('gives Plasma Charge 15 minutes on its highest roll', function()
            stubDurationRoll(75, 100, 100)
            cast(player, xi.magic.spell.PLASMA_CHARGE)
            assertDuration(player, xi.effect.SHOCK_SPIKES, 900)
        end)

        it('gives Reactor Cool 3 minutes', function()
            cast(player, xi.magic.spell.REACTOR_COOL)
            assertDuration(player, xi.effect.DEFENSE_BOOST, 180)
            assertDuration(player, xi.effect.ICE_SPIKES, 180)
        end)

        it('gives Triumphant Roar 90 seconds', function()
            cast(player, xi.magic.spell.TRIUMPHANT_ROAR)
            assertDuration(player, xi.effect.ATTACK_BOOST, 90)
        end)
    end)

    describe('unresisted enfeebles', function()
        before_each(function()
            stub('xi.combat.magicHitRate.calculateResistRate', 1)
            stub('xi.data.statusEffect.isTargetResistant', false)
            stub('xi.spells.blue.useMagicalSpell', 1)
            stub('xi.spells.blue.useBreathSpell', 1)
        end)

        it('gives Sandspin Accuracy Down for 3 minutes', function()
            cast(mob, xi.magic.spell.SANDSPIN)
            assertDuration(mob, xi.effect.ACCURACY_DOWN, 180)
        end)

        it('gives Sound Blast INT Down for 90 seconds', function()
            cast(mob, xi.magic.spell.SOUND_BLAST)
            assertDuration(mob, xi.effect.INT_DOWN, 90)
        end)

        it('gives Frost Breath Paralysis for 3 minutes', function()
            cast(mob, xi.magic.spell.FROST_BREATH)
            assertDuration(mob, xi.effect.PARALYSIS, 180)
        end)

        it('gives Radiant Breath Slow and Silence for 90 seconds', function()
            cast(mob, xi.magic.spell.RADIANT_BREATH)
            assertDuration(mob, xi.effect.SLOW, 90)
            assertDuration(mob, xi.effect.SILENCE, 90)
        end)

        it('gives Cold Wave Frost for 30 seconds', function()
            cast(mob, xi.magic.spell.COLD_WAVE)
            assertDuration(mob, xi.effect.FROST, 30)
        end)

        it('gives Feather Storm Poison for 90 seconds at 1 HP per tick', function()
            stub('xi.spells.blue.usePhysicalSpell', function(caster, target, spell, params, action)
                params.hitsLanded = 1
                return 1
            end)

            cast(mob, xi.magic.spell.FEATHER_STORM)
            assertDuration(mob, xi.effect.POISON, 90)
            local poison = mob:getStatusEffect(xi.effect.POISON)
            local power  = poison and poison:getPower() or 0
            assert(power == 1, string.format('Expected Poison power 1, got %d', power))
        end)

        it('gives Hecatomb Wave Blindness 90 seconds on its lowest roll', function()
            stubDurationRoll(50, 100, 50)
            cast(mob, xi.magic.spell.HECATOMB_WAVE)
            assertDuration(mob, xi.effect.BLINDNESS, 90)
        end)

        it('gives Hecatomb Wave Blindness 3 minutes on its highest roll', function()
            stubDurationRoll(50, 100, 100)
            cast(mob, xi.magic.spell.HECATOMB_WAVE)
            assertDuration(mob, xi.effect.BLINDNESS, 180)
        end)

        it('gives Radiant Breath a 20 percent Slow', function()
            cast(mob, xi.magic.spell.RADIANT_BREATH)
            local slow  = mob:getStatusEffect(xi.effect.SLOW)
            local power = slow and slow:getPower() or 0
            assert(power == 2000, string.format('Expected Slow power 2000, got %d', power))
        end)
    end)
end)
