describe('Instances', function()
    it('Waking the Colossus spawns Alexander', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.ALZADAAL_UNDERSEA_RUINS })

        player:createInstance(7702)
        xi.test.world:tick(xi.tick.TIME)

        local instance = player:getInstance()
        assert(instance and instance:getID() == 7702)

        for _, mob in pairs(instance:getMobs()) do
            if mob:getName() == 'Alexander_WTC' then
                return
            end
        end

        assert(false, 'Alexander_WTC not spawned')
    end)

    it('respawns an instanced mob after its timer expires', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.ALZADAAL_UNDERSEA_RUINS })

        player:createInstance(7702)
        xi.test.world:tick(xi.tick.TIME)

        local alexander
        for _, mob in pairs(player:getInstance():getMobs()) do
            if mob:getName() == 'Alexander_WTC' then
                alexander = player.entities:get(mob)
                break
            end
        end

        assert(alexander, 'Alexander_WTC not spawned')

        alexander:setRespawnTime(300)
        alexander:despawn()
        alexander.assert.no:isSpawned()

        xi.test.world:skipTime(305)
        xi.test.world:tick(xi.tick.SPAWN)

        alexander.assert:isSpawned()
    end)

    it('ticks an instance while its player is inside', function()
        -- A player who starts outside the entrance zone is sent into the instance once it is made.
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.AHT_URHGAN_WHITEGATE })

        player:createInstance(7702)

        -- The instance is made on the next time tick, and the player is sent in on the tick after.
        xi.test.world:tick(xi.tick.TIME)
        xi.test.world:tick()
        assert(player:getZoneID() == xi.zone.NYZUL_ISLE, 'the player is not in the instance')

        local alexander
        for _, mob in pairs(player:getInstance():getMobs()) do
            if mob:getName() == 'Alexander_WTC' then
                alexander = player.entities:get(mob)
                break
            end
        end

        assert(alexander, 'Alexander_WTC not spawned')

        -- A debuff, so he can't give himself a longer one.
        alexander:addStatusEffect(xi.effect.ATTACK_DOWN, { power = 1, duration = 1, origin = alexander })
        assert(alexander:hasStatusEffect(xi.effect.ATTACK_DOWN), 'Attack Down did not land')

        for _ = 1, 10 do
            xi.test.world:tick()
        end

        assert(not alexander:hasStatusEffect(xi.effect.ATTACK_DOWN), 'Attack Down never wore off, so the instance did not tick')
    end)
end)
