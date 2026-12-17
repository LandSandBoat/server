describe('Odqan', function()
    ---@type CClientEntityPair
    local player
    local odqanIds = zones[xi.zone.MISAREAUX_COAST].mob.ODQAN

    local function countSpawned()
        local count = 0
        for _, id in ipairs(odqanIds) do
            if player.entities:get(id):isSpawned() then
                count = count + 1
            end
        end

        return count
    end

    before_each(function()
        player = xi.test.world:spawnPlayer()
        player:gotoZone(xi.zone.MISAREAUX_COAST)
        player:setUnkillable(true)

        -- Neither is up and the timer has run out.
        for _, id in ipairs(odqanIds) do
            player.entities:get(id):despawn()
            player.entities:get(id):setRespawnTime(1)
        end
    end)

    it('waits for fog and then only one of the two appears', function()
        xi.test.world:tick(xi.tick.SPAWN)
        assert(countSpawned() == 0, 'Odqan appeared without fog')

        player:setWeather(xi.weather.FOG)
        xi.test.world:tick(xi.tick.SPAWN)
        assert(countSpawned() == 1, string.format('expected one Odqan, got %d', countSpawned()))
    end)

    it('comes back after his timer, only in fog', function()
        player:setWeather(xi.weather.FOG)
        xi.test.world:tick(xi.tick.SPAWN)
        for _, id in ipairs(odqanIds) do
            local odqan = player.entities:get(id)
            if odqan:isSpawned() then
                player:claimAndKillMob(odqan)
            end
        end

        assert(countSpawned() == 0, 'Odqan was still up after the kill')

        -- Just under 2 hours.
        xi.test.world:skipTime(7000)
        xi.test.world:tick(xi.tick.SPAWN)
        assert(countSpawned() == 0, 'Odqan came back before his timer')

        -- Past 5 hours.
        player:setWeather(xi.weather.NONE)
        xi.test.world:skipTime(11100)
        xi.test.world:tick(xi.tick.SPAWN)
        assert(countSpawned() == 0, 'Odqan came back without fog')

        player:setWeather(xi.weather.FOG)
        xi.test.world:tick(xi.tick.SPAWN)
        assert(countSpawned() == 1, string.format('expected one Odqan, got %d', countSpawned()))
    end)

    it('stays for a fight when the fog ends and fades after it', function()
        player:setWeather(xi.weather.FOG)
        local odqan = player.entities:get(odqanIds[1])
        odqan:respawn()
        player.entities:moveTo(odqan)
        odqan:updateEnmity(player)
        xi.test.world:skipTime(1)
        assert(odqan:isEngaged(), 'Odqan never started fighting')

        player:setWeather(xi.weather.NONE)
        for _ = 1, 10 do
            xi.test.world:skipTime(1)
        end

        assert(odqan:isSpawned() and odqan:isEngaged(), 'Odqan left in the middle of the fight')

        odqan:disengage()
        for _ = 1, 10 do
            xi.test.world:skipTime(1)
        end

        odqan.assert.no:isSpawned()
    end)
end)
