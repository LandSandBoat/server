describe('Lottery placeholders', function()
    ---@type CClientEntityPair
    local player

    -- Biast pops on a 5, the other rolls pass on their lowest number.
    local function winEveryRoll(low, high)
        if low == 1 and high == 20 then
            return 5
        end

        return low
    end

    local pirateRides =
    {
        { xi.zone.SHIP_BOUND_FOR_SELBINA_PIRATES, 'BLACKBEARD', 'Blackbeard' },
        { xi.zone.SHIP_BOUND_FOR_MHAURA_PIRATES,  'SILVERHOOK', 'Silverhook' },
    }

    before_each(function()
        player = xi.test.world:spawnPlayer()
    end)

    it('rolls Biast only when the Shadow Dragon is killed', function()
        player:gotoZone(xi.zone.XARCABARD)
        local dragon = player.entities:get('Shadow_Dragon')
        local biast  = player.entities:get('Biast')
        SetServerVariable('[POP]Biast', 0)
        stub('math.randomInt', winEveryRoll)

        DespawnMob(dragon:getID())
        xi.test.world:skipTime(5)
        dragon.assert.no:isSpawned()
        biast.assert.no:isSpawned()

        dragon:respawn()
        player:claimAndKillMob(dragon, { waitForDespawn = true })
        biast.assert:isSpawned()

        DespawnMob(biast:getID())
        xi.test.world:skipTime(5)
    end)

    it('rolls Despot only when a Groundskeeper is killed', function()
        player:gotoZone(xi.zone.RUAUN_GARDENS)
        local despotId      = zones[xi.zone.RUAUN_GARDENS].mob.DESPOT
        local despot        = player.entities:get(despotId)
        local groundskeeper = player.entities:get(despotId - 1)
        groundskeeper.assert:isSpawned()
        stub('math.randomInt', winEveryRoll)

        DespawnMob(groundskeeper:getID())
        xi.test.world:skipTime(5)
        groundskeeper.assert.no:isSpawned()
        despot.assert.no:isSpawned()

        groundskeeper:respawn()
        player:claimAndKillMob(groundskeeper, { waitForDespawn = true })
        despot.assert:isSpawned()

        DespawnMob(despotId)
        xi.test.world:skipTime(5)
    end)

    it('pops King Arthro only once all 10 Knight Crabs are down from kills', function()
        player:gotoZone(xi.zone.JUGNER_FOREST)
        local kingArthroId = zones[xi.zone.JUGNER_FOREST].mob.KING_ARTHRO
        local kingArthro   = player.entities:get(kingArthroId)
        local crabs        = {}
        for offset = 1, 10 do
            crabs[offset] = player.entities:get(kingArthroId - offset)
            SpawnMob(crabs[offset]:getID())
        end

        for offset = 1, 9 do
            player:claimAndKillMob(crabs[offset], { waitForDespawn = true })
        end

        kingArthro.assert.no:isSpawned()

        -- A crab that despawns without being killed does not count.
        DespawnMob(crabs[10]:getID())
        xi.test.world:skipTime(5)
        crabs[10].assert.no:isSpawned()
        kingArthro.assert.no:isSpawned()

        -- A killed crab that is back up no longer counts.
        SpawnMob(crabs[10]:getID())
        SpawnMob(crabs[1]:getID())
        player:claimAndKillMob(crabs[10], { waitForDespawn = true })
        kingArthro.assert.no:isSpawned()

        player:claimAndKillMob(crabs[1], { waitForDespawn = true })
        kingArthro.assert:isSpawned()

        -- His despawn puts the crabs on a 21 hour timer, so bring them back up for later tests.
        DespawnMob(kingArthroId)
        xi.test.world:skipTime(5)
        for _, crab in ipairs(crabs) do
            SpawnMob(crab:getID())
        end
    end)

    it('calls Ix\'Aern (DRG) only when its placeholder is killed', function()
        player:gotoZone(xi.zone.THE_GARDEN_OF_RUHMET)
        local ID        = zones[xi.zone.THE_GARDEN_OF_RUHMET]
        local ixaernDrg = player.entities:get(ID.mob.IXAERN_DRG)
        local awaern    = player.entities:get(ID.mob.AWAERN_DRG_GROUPS[1])
        local zone      = player:getZone()
        assert(zone)
        awaern.assert:isSpawned()
        ixaernDrg.assert.no:isSpawned()
        zone:setLocalVar('[SEA]IxAernDRG_PH', awaern:getID())

        DespawnMob(awaern:getID())
        xi.test.world:skipTime(5)
        awaern.assert.no:isSpawned()
        ixaernDrg.assert.no:isSpawned()

        awaern:respawn()
        player:claimAndKillMob(awaern, { waitForDespawn = true })
        ixaernDrg.assert:isSpawned()

        DespawnMob(ID.mob.IXAERN_DRG)
        xi.test.world:skipTime(5)
    end)

    for _, ride in ipairs(pirateRides) do
        it(string.format('calls %s only when the Ship Wight is killed', ride[3]), function()
            player:gotoZone(ride[1])
            local ID    = zones[ride[1]]
            local wight = player.entities:get(ID.mob.SHIP_WIGHT)
            local nm    = player.entities:get(ID.mob[ride[2]])
            local zone  = player:getZone()
            assert(zone)
            SpawnMob(wight:getID())
            wight.assert:isSpawned()
            zone:setLocalVar('nmCanSpawn', 1)
            stub('math.randomInt', winEveryRoll)

            DespawnMob(wight:getID())
            xi.test.world:skipTime(5)
            wight.assert.no:isSpawned()
            xi.test.world:tick(xi.tick.SPAWN)
            nm.assert.no:isSpawned()

            SpawnMob(wight:getID())
            player:claimAndKillMob(wight, { waitForDespawn = true })
            xi.test.world:tick(xi.tick.SPAWN)
            nm.assert:isSpawned()

            -- Keep the NM down for later tests.
            DespawnMob(nm:getID())
            xi.test.world:skipTime(5)
            nm:setRespawnTime(0)
        end)
    end
end)
