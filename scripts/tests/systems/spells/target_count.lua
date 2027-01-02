describe('Area spell damage by target count', function()
    local mob

    local function spawnPlayer(zone)
        local player = xi.test.world:spawnPlayer({ zone = zone, job = xi.job.WAR, level = 99 })
        player:setGMLevel(3)
        player:setVisibleGMLevel(3)
        player:addMod(xi.mod.HP, 10000)
        player:updateHealth()

        return player
    end

    local function castOn(players, spell)
        mob:clearPath()

        for _, player in ipairs(players) do
            player:setHP(player:getMaxHP())
            player.entities:moveTo(mob:getID())
        end

        mob:castSpell(spell, players[1])

        for _ = 1, 15 do
            xi.test.world:skipTime(1)
            xi.test.world:tickEntity(mob)
        end
    end

    before_each(function()
        stub('xi.spells.damage.calculateDayAndWeather', 1)
        stub('xi.combat.magicHitRate.calculateResistRate', 1)
    end)

    after_each(function()
        if mob then
            mob:setMobMod(xi.mobMod.NO_SPELL_COST, 0)
            mob:setMagicCastingEnabled(true)
            mob:despawn()
            mob = nil
        end
    end)

    local casters =
    {
        { mob = 'King_Behemoth', zone = xi.zone.BEHEMOTHS_DOMINION, spell = xi.magic.spell.METEOR       },
        { mob = 'Jormungand',    zone = xi.zone.ULEGUERAND_RANGE,   spell = xi.magic.spell.BLIZZAGA_III },
    }

    local cases =
    {
        { targets = 2,  multiplier = 0.80 },
        { targets = 3,  multiplier = 0.75 },
        { targets = 6,  multiplier = 0.60 },
        { targets = 10, multiplier = 0.40 },
        { targets = 12, multiplier = 0.40 },
    }

    for _, caster in ipairs(casters) do
        for _, case in ipairs(cases) do
            it(string.format('%s deals %d%% to each of %d players', caster.mob, case.multiplier * 100, case.targets), function()
                local players = { spawnPlayer(caster.zone) }

                mob = players[1].entities:get(caster.mob)
                mob:respawn()
                mob:setMobMod(xi.mobMod.NO_SPELL_COST, 1)
                mob:setMagicCastingEnabled(false)

                castOn(players, caster.spell)
                local damageAlone = players[1]:getMaxHP() - players[1]:getHP()
                assert(damageAlone > 0, 'precondition: the spell hit a lone player')

                for i = 2, case.targets do
                    players[i] = spawnPlayer(caster.zone)
                end

                castOn(players, caster.spell)
                assert(not mob:isEngaged(), 'precondition: the mob only cast the spell')

                for i, player in ipairs(players) do
                    local ratio = (player:getMaxHP() - player:getHP()) / damageAlone
                    assert(math.abs(ratio - case.multiplier) < 0.01,
                        string.format('player %d: expected %.2f of the damage taken alone, took %.3f', i, case.multiplier, ratio))
                end
            end)
        end
    end
end)
