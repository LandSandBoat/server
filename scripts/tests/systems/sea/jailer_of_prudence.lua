describe('Jailer of Prudence', function()
    ---@type CClientEntityPair
    local player
    local prudence
    local twin
    local uses

    local function waitTicks(count)
        for _ = 1, count do
            xi.test.world:tick()
        end
    end

    -- How often both have used Perfect Dodge, after this many more seconds at this much HP.
    local function expectUses(seconds, hpp, count, twinCount)
        xi.test.world:skipTime(seconds)
        prudence:setHP(math.ceil(prudence:getMaxHP() * hpp / 100))
        waitTicks(5)
        local used     = uses[prudence:getID()]
        local twinUsed = uses[twin:getID()]
        assert(used == count and twinUsed == twinCount, string.format('%d seconds later at %d percent: used %d and %d, expected %d and %d', seconds, hpp, used, twinUsed, count, twinCount))
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        player:gotoZone(xi.zone.ALTAIEU, { x = 706.114, y = -1.021, z = 24.110 })
        player:setUnkillable(true)

        -- Makes skipTime() move it too.
        local clockOffset = GetSystemTime() - xi.test.world:getSteadyTime()
        stub('GetSystemTime', function()
            return math.floor(clockOffset + xi.test.world:getSteadyTime())
        end)

        local prudenceId = zones[xi.zone.ALTAIEU].mob.JAILER_OF_PRUDENCE
        prudence = player.entities:get(prudenceId)
        twin     = player.entities:get(prudenceId + 1)
        uses     = {}
        for _, mob in ipairs({ prudence, twin }) do
            SpawnMob(mob:getID())
            mob:setMobAbilityEnabled(false)
            uses[mob:getID()] = 0
            mob:addListener('EFFECT_GAIN', 'TEST_PERFECT_DODGE', function(mobArg, effect)
                if effect:getEffectType() == xi.effect.PERFECT_DODGE then
                    uses[mobArg:getID()] = uses[mobArg:getID()] + 1
                end
            end)
        end
    end)

    after_each(function()
        for _, mob in ipairs({ prudence, twin }) do
            mob:removeListener('TEST_PERFECT_DODGE')
            mob:setMobAbilityEnabled(true)
            DespawnMob(mob:getID())
        end

        waitTicks(15)
    end)

    it('loses its defense bonus when its twin dies, whoever killed it', function()
        local defense = prudence:getStat(xi.mod.DEF)
        twin:setHP(0)
        waitTicks(10)
        prudence.assert:hasModifier(xi.mod.DEFP, 0)
        assert(prudence:getStat(xi.mod.DEF) < defense, 'its defense did not drop')
    end)

    it('uses a Perfect Dodge for each 20 percent of HP lost, one after another, and its twin copies it', function()
        prudence:updateEnmity(player)
        twin:updateEnmity(player)
        expectUses(0, 86, 0, 0)
        expectUses(0, 85, 1, 1)
        -- Two more are earned at once, and wait for each other.
        expectUses(0, 45, 1, 1)
        expectUses(31, 45, 2, 2)
        expectUses(31, 45, 3, 3)
        expectUses(31, 45, 3, 3)
        -- The twin keeps its own steps.
        twin:setHP(math.floor(twin:getMaxHP() * 0.8))
        expectUses(0, 45, 4, 4)
    end)

    it('uses a Perfect Dodge 169 seconds after it appears, and then 200 seconds after the last one', function()
        prudence:updateEnmity(player)
        twin:updateEnmity(player)
        expectUses(160, 100, 0, 0)
        expectUses(10, 100, 1, 1)
        expectUses(190, 100, 1, 1)
        expectUses(10, 100, 2, 2)
    end)

    it('chases faster only while Perfect Dodge is up', function()
        prudence:updateEnmity(player)
        waitTicks(3)

        -- Ends back in melee range, since it teleports to a distant target when Perfect Dodge starts.
        local function expectChaseSpeed(x, expected)
            player.actions:move(x, -1.021, 24.110)
            local speed = 0
            for _ = 1, 10 do
                waitTicks(1)
                speed = math.max(speed, prudence:getSpeed())
            end

            assert(speed == expected, string.format('chased at %d, expected %d', speed, expected))
            player.actions:move(prudence:getXPos(), prudence:getYPos(), prudence:getZPos())
            waitTicks(3)
        end

        expectChaseSpeed(676, 100)

        prudence:setHP(math.floor(prudence:getMaxHP() * 0.8))
        waitTicks(10)
        prudence.assert:hasEffect(xi.effect.PERFECT_DODGE)
        assert(prudence:getSpeed() == 40, string.format('stood at speed %d during Perfect Dodge', prudence:getSpeed()))
        expectChaseSpeed(706, 148)

        xi.test.world:skipTime(30)
        waitTicks(3)
        prudence.assert.no:hasEffect(xi.effect.PERFECT_DODGE)
        expectChaseSpeed(676, 100)
    end)
end)
