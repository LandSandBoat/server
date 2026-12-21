describe('Spawn Handler', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE })
    end)

    describe('basic respawns', function()
        it('respawns a killed mob after its timer expires', function()
            local mob = player.entities:moveTo('Forest_Funguar')
            player:claimAndKillMob(mob)
            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert:isSpawned()
        end)

        it('does not inherit queued actions from its previous life', function()
            local mob = player.entities:moveTo('Forest_Funguar')

            -- deadline well past the despawn, so the only way it can leave the queue is the respawn dropping it
            mob:queue(60000, function()
            end)

            assert(not mob:actionQueueEmpty(), 'precondition: the action is queued')

            mob:respawn()

            assert(mob:actionQueueEmpty(), 'a queued action outlived the respawn')
        end)

        it('does not respawn a mob before its timer expires', function()
            local mob = player.entities:moveTo('Forest_Funguar')
            player:claimAndKillMob(mob)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert.no:isSpawned()
        end)

        it('respawns after deaggro with 60 second timer', function()
            local far = player:getPos()
            local mob = player.entities:moveTo('River_Crab')
            mob:setPos(far.x, far.y, far.z)
            mob:clearPath()
            mob:disengage()

            for _ = 1, 10 do
                xi.test.world:skipTime(5)
                xi.test.world:tickEntity(mob)
            end

            mob.assert.no:isSpawned()

            xi.test.world:skipTime(65)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert:isSpawned()
        end)
    end)

    describe('spawn slots', function()
        it('spawns exactly one mob from a slot', function()
            player:gotoZone(xi.zone.GHELSBA_OUTPOST)
            local mobs = xi.test.world:getSpawnSlot(xi.zone.GHELSBA_OUTPOST, 1)
            local mob1 = mobs[1]
            local mob2 = mobs[2]

            mob1:despawn()
            mob2:despawn()
            mob1:setRespawnTime(1)
            mob2:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)

            assert(mob1:isSpawned() ~= mob2:isSpawned(), 'expected only one mob to be spawned from slot')
        end)

        it('respawns same mob after deaggro', function()
            player:gotoZone(xi.zone.GHELSBA_OUTPOST)
            local far   = { x = 99.0, y = 0.0, z = -34.0 }
            local mobs  = xi.test.world:getSpawnSlot(xi.zone.GHELSBA_OUTPOST, 1)
            local mob1  = mobs[1]
            local mob2  = mobs[2]

            local mob   = mob1:isSpawned() and mob1 or mob2
            local other = mob == mob1 and mob2 or mob1

            player.entities:moveTo(mob)

            for _ = 1, 5 do
                mob:setPos(far.x, far.y, far.z)
                mob:clearPath()
                mob:disengage()

                for _ = 1, 10 do
                    xi.test.world:skipTime(5)
                    xi.test.world:tickEntity(mob)
                end

                mob.assert.no:isSpawned()

                xi.test.world:skipTime(65)
                xi.test.world:tick(xi.tick.SPAWN)
                mob.assert:isSpawned()
                other.assert.no:isSpawned()
            end
        end)
    end)

    -- Each needs a zone no earlier test has loaded. The mobs are outside spawn slots, which spawn on their own at load.
    describe('first zone load', function()
        it('spawns night mobs without waiting for a spawn tick', function()
            assert(GetZone(xi.zone.NORTH_GUSTABERG) == nil, 'precondition: North Gustaberg is not loaded yet')
            xi.test.world:setVanaTime(22, 0)

            player:gotoZone(xi.zone.NORTH_GUSTABERG)

            player.entities:get(17211792).assert:isSpawned() -- Black_Wolf
        end)

        it('holds night mobs back on a daytime load', function()
            assert(GetZone(xi.zone.MERIPHATAUD_MOUNTAINS) == nil, 'precondition: Meriphataud Mountains is not loaded yet')
            xi.test.world:setVanaTime(12, 0)

            player:gotoZone(xi.zone.MERIPHATAUD_MOUNTAINS)

            player.entities:get(17264681).assert.no:isSpawned() -- Bogy
        end)
    end)

    describe('time-based spawns', function()
        it('spawns night mobs during night', function()
            player:gotoZone(xi.zone.ATTOHWA_CHASM)
            xi.test.world:setVanaTime(22, 0)

            local mob = player.entities:moveTo('Arch_Corse')
            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert:isSpawned()
        end)

        it('blocks night mobs during day', function()
            player:gotoZone(xi.zone.ATTOHWA_CHASM)
            xi.test.world:setVanaTime(12, 0)

            local mob = player.entities:moveTo('Arch_Corse')
            mob:despawn()
            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert.no:isSpawned()
        end)

        it('spawns evening mobs during evening', function()
            player:gotoZone(xi.zone.EAST_RONFAURE_S)
            xi.test.world:setVanaTime(18, 0)

            local mob = player.entities:moveTo('Ding_Bats')
            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert:isSpawned()
        end)

        it('blocks evening mobs during day', function()
            player:gotoZone(xi.zone.EAST_RONFAURE_S)
            xi.test.world:setVanaTime(12, 0)

            local mob = player.entities:moveTo('Ding_Bats')
            mob:despawn()
            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert.no:isSpawned()
        end)
    end)

    describe('weather-based spawns', function()
        it('spawns elementals when weather matches', function()
            player:gotoZone(xi.zone.CARPENTERS_LANDING)
            player:setWeather(xi.weather.THUNDER)

            local mob = player.entities:moveTo('Thunder_Elemental')
            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert:isSpawned()
        end)

        it('blocks elementals when weather does not match', function()
            player:gotoZone(xi.zone.CARPENTERS_LANDING)
            player:setWeather(xi.weather.NONE)

            local mob = player.entities:moveTo('Thunder_Elemental')
            for _ = 1, 10 do
                xi.test.world:skipTime(5)
                xi.test.world:tickEntity(mob)
            end

            mob.assert.no:isSpawned()

            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert.no:isSpawned()
        end)

        it('spawns fog mobs during fog', function()
            player:setWeather(xi.weather.FOG)

            local mob = player.entities:moveTo('Bomb')
            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert:isSpawned()
        end)

        it('blocks fog mobs without fog', function()
            player:setWeather(xi.weather.NONE)

            local mob = player.entities:moveTo('Bomb')
            for _ = 1, 10 do
                xi.test.world:skipTime(5)
                xi.test.world:tickEntity(mob)
            end

            mob.assert.no:isSpawned()

            mob:setRespawnTime(1)
            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert.no:isSpawned()
        end)
    end)

    describe('weather change despawns', function()
        it('despawns elementals when weather changes', function()
            player:gotoZone(xi.zone.CARPENTERS_LANDING)
            player:setWeather(xi.weather.THUNDER)

            local mob = player.entities:moveTo('Thunder_Elemental')
            mob:respawn()
            xi.test.world:tick()

            player:setWeather(xi.weather.NONE)
            for _ = 1, 10 do
                xi.test.world:skipTime(5)
                xi.test.world:tickEntity(mob)
            end

            mob.assert.no:isSpawned()
        end)

        it('despawns fog mobs when fog ends', function()
            player:setWeather(xi.weather.FOG)

            local mob = player.entities:moveTo('Bomb')
            mob:respawn()
            xi.test.world:tick()

            player:setWeather(xi.weather.NONE)
            for _ = 1, 10 do
                xi.test.world:skipTime(5)
                xi.test.world:tickEntity(mob)
            end

            mob.assert.no:isSpawned()
        end)
    end)

    describe('spawn wave window', function()
        it('only spawns mobs within the 15 second window', function()
            local mob = player.entities:moveTo('Forest_Funguar')
            mob:setRespawnTime(50)
            mob:despawn()

            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert.no:isSpawned()

            xi.test.world:tick(xi.tick.SPAWN)
            mob.assert:isSpawned()
        end)
    end)

    -- Xolotl in Attohwa Chasm: night spawn with 21-24 hour respawn timer
    describe('timed night spawns', function()
        it('does not respawn killed Xolotl on next night', function()
            player:gotoZone(xi.zone.ATTOHWA_CHASM)
            xi.test.world:setVanaTime(22, 0)

            local ID = zones[xi.zone.ATTOHWA_CHASM]
            local xolotl = player.entities:get(ID.mob.XOLOTL)
            xolotl:respawn()
            xi.test.world:tick()

            player:claimAndKillMob(xolotl)

            -- Skip to next night (about 24 vana hours)
            xi.test.world:setVanaTime(22, 0)
            xi.test.world:tick(xi.tick.SPAWN)

            xolotl.assert.no:isSpawned()
        end)

        it('respawns Xolotl after natural despawn at dawn', function()
            player:gotoZone(xi.zone.ATTOHWA_CHASM)
            xi.test.world:setVanaTime(22, 0)

            local ID = zones[xi.zone.ATTOHWA_CHASM]
            local xolotl = player.entities:get(ID.mob.XOLOTL)
            xolotl:respawn()
            xi.test.world:tick()

            xolotl.assert:isSpawned()

            -- Advance hour by hour until the window closes and the natural despawn fires.
            local despawned = false
            for _ = 1, 24 do
                xi.test.world:tick(xi.tick.VANA_HOUR)
                xi.test.world:skipTime(1)
                xi.test.world:tickEntity(xolotl)
                if not xolotl:isSpawned() then
                    despawned = true
                    break
                end
            end

            assert(despawned, 'Xolotl did not despawn after its window closed')

            -- Next night it should spawn
            xi.test.world:setVanaTime(22, 0)
            xi.test.world:tick(xi.tick.SPAWN)

            xolotl.assert:isSpawned()
        end)
    end)

    describe('scripted spawns', function()
        it('respawns Simurgh after kill within respawn window', function()
            player:gotoZone(xi.zone.ROLANBERRY_FIELDS)
            local ID = zones[xi.zone.ROLANBERRY_FIELDS]
            local simurgh = player.entities:get(ID.mob.SIMURGH)

            -- Initial spawn
            xi.test.world:skipTime(7200)
            xi.test.world:tick(xi.tick.SPAWN)
            simurgh.assert:isSpawned()

            player:claimAndKillMob(simurgh)

            -- Skip 2 hours again for respawn
            xi.test.world:skipTime(7200)
            xi.test.world:tick(xi.tick.SPAWN)

            simurgh.assert:isSpawned()
        end)

        it('King Arthro spawns when all Knight Crabs killed and blocks their respawn', function()
            player:gotoZone(xi.zone.JUGNER_FOREST)
            local ID = zones[xi.zone.JUGNER_FOREST]
            local kingArthro = player.entities:get(ID.mob.KING_ARTHRO)

            -- Gather all 10 Knight Crabs and wait for initial spawn
            local knightCrabs = {}
            for offset = 1, 10 do
                knightCrabs[offset] = player.entities:get(ID.mob.KING_ARTHRO - offset)
            end

            xi.test.world:skipTime(12000)
            xi.test.world:tick(xi.tick.SPAWN)

            for _, crab in ipairs(knightCrabs) do
                crab.assert:isSpawned()
            end

            -- Kill all 10 Knight Crabs
            for _, crab in ipairs(knightCrabs) do
                player:claimAndKillMob(crab)
            end

            -- King Arthro should spawn
            xi.test.world:tick()
            kingArthro.assert:isSpawned()

            -- Let KA roam for some time - Knight Crabs should NOT respawn
            xi.test.world:skipTime(3600)
            xi.test.world:tick(xi.tick.SPAWN)
            for _, crab in ipairs(knightCrabs) do
                crab.assert.no:isSpawned()
            end

            -- Kill King Arthro
            player:claimAndKillMob(kingArthro)

            -- Skip past max respawn window (24h 10m)
            xi.test.world:skipTime(87000)
            xi.test.world:tick(xi.tick.SPAWN)

            -- Knight Crabs should now be respawned
            for _, crab in ipairs(knightCrabs) do
                crab.assert:isSpawned()
            end
        end)

        it('does not revive Rose Garden during its despawn fade', function()
            player:gotoZone(xi.zone.YUHTUNGA_JUNGLE)
            local ID = zones[xi.zone.YUHTUNGA_JUNGLE]
            local roseGarden = player.entities:get(ID.mob.ROSE_GARDEN)

            DisallowRespawn(ID.mob.ROSE_GARDEN, false)
            SpawnMob(ID.mob.ROSE_GARDEN)

            -- The spawn wave lands before onMobDespawn blocks the respawn
            DespawnMob(ID.mob.ROSE_GARDEN)
            xi.test.world:tick(xi.tick.SPAWN)
            xi.test.world:tickEntity(roseGarden)

            roseGarden.assert.no:isSpawned()
        end)

        it('does not reset a live Rose Garden from its previous death', function()
            player:gotoZone(xi.zone.YUHTUNGA_JUNGLE)
            local ID = zones[xi.zone.YUHTUNGA_JUNGLE]
            local roseGarden = player.entities:get(ID.mob.ROSE_GARDEN)

            DisallowRespawn(ID.mob.ROSE_GARDEN, false)
            SpawnMob(ID.mob.ROSE_GARDEN)
            player:claimAndKillMob(roseGarden)

            -- The placeholder grows back into Rose Garden
            DisallowRespawn(ID.mob.ROSE_GARDEN, false)
            SpawnMob(ID.mob.ROSE_GARDEN)
            roseGarden:setHP(1000)

            xi.test.world:tick(xi.tick.SPAWN)

            assert(roseGarden:getHP() == 1000, 'the live Rose Garden was respawned at full HP')
        end)
    end)

    -- Per-mob spawn windows: spawnHour/despawnHour on mob_spawn_points.
    describe('per-mob spawn windows', function()
        -- Carpenters' Landing slot 3: two Bulldog Bats, 20:00-06:00, nothing else in the slot.
        local batSlot = 3
        -- West Ronfaure slot 3: Ding Bats (18:00-04:00) sharing with a Wild Rabbit that has no window.
        local sharedSlot = 3

        local function isBat(mob)
            return string.find(mob:getName(), 'Bat') ~= nil
        end

        local function anyBatUp(slot)
            for _, mob in ipairs(slot) do
                if isBat(mob) and mob:isSpawned() then
                    return true
                end
            end

            return false
        end

        -- Despawn the slot and let the wave re-roll it under the current time.
        local function reroll(slot)
            for _, mob in ipairs(slot) do
                mob:despawn()
            end

            for _ = 1, 20 do
                xi.test.world:tick(xi.tick.SPAWN)
            end
        end

        it('spawns a bat inside its window', function()
            player:gotoZone(xi.zone.CARPENTERS_LANDING)
            xi.test.world:setVanaTime(22, 0)

            local slot = xi.test.world:getSpawnSlot(xi.zone.CARPENTERS_LANDING, batSlot)
            reroll(slot)

            assert(anyBatUp(slot), 'no bat spawned in window')
        end)

        it('does not spawn a bat outside its window', function()
            player:gotoZone(xi.zone.CARPENTERS_LANDING)
            xi.test.world:setVanaTime(12, 0)

            local slot = xi.test.world:getSpawnSlot(xi.zone.CARPENTERS_LANDING, batSlot)
            reroll(slot)

            assert(not anyBatUp(slot), 'bat spawned outside its window')
        end)

        it('handles a window that wraps past midnight', function()
            player:gotoZone(xi.zone.CARPENTERS_LANDING)
            xi.test.world:setVanaTime(2, 0) -- inside 20:00-06:00

            local slot = xi.test.world:getSpawnSlot(xi.zone.CARPENTERS_LANDING, batSlot)
            reroll(slot)

            assert(anyBatUp(slot), 'bat did not spawn after midnight')
        end)

        it('despawns a bat when its window closes', function()
            player:gotoZone(xi.zone.CARPENTERS_LANDING)
            xi.test.world:setVanaTime(22, 0)

            local slot = xi.test.world:getSpawnSlot(xi.zone.CARPENTERS_LANDING, batSlot)
            reroll(slot)
            assert(anyBatUp(slot), 'no bat up before closing the window')

            -- Advance hour by hour; onGameHour despawns the bat once its window closes.
            local despawned = false
            for _ = 1, 24 do
                xi.test.world:tick(xi.tick.VANA_HOUR)
                xi.test.world:skipTime(1)
                for _, mob in ipairs(slot) do
                    xi.test.world:tickEntity(mob)
                end

                if not anyBatUp(slot) then
                    despawned = true
                    break
                end
            end

            assert(despawned, 'bat still up after its window closed')
        end)

        it('blocks the bat but keeps its slot-mate during the day', function()
            xi.test.world:setVanaTime(12, 0)

            local slot = xi.test.world:getSpawnSlot(xi.zone.WEST_RONFAURE, sharedSlot)
            reroll(slot)

            local mateUp = false
            for _, mob in ipairs(slot) do
                if isBat(mob) then
                    assert(not mob:isSpawned(), 'bat spawned during the day')
                else
                    mateUp = mateUp or mob:isSpawned()
                end
            end

            assert(mateUp, 'slot sat empty during the day')
        end)

        it('lets the bat win its shared slot at night', function()
            xi.test.world:setVanaTime(22, 0)

            local slot = xi.test.world:getSpawnSlot(xi.zone.WEST_RONFAURE, sharedSlot)

            -- Bat and slot-mate are both eligible at night, so re-roll until the bat wins.
            local won = false
            for _ = 1, 30 do
                reroll(slot)
                if anyBatUp(slot) then
                    won = true
                    break
                end
            end

            assert(won, 'bat never won its shared slot at night')
        end)
    end)

    describe('dynamic entities', function()
        local function insertDe(name, respawn)
            local anchor = player.entities:moveTo('Forest_Funguar')
            local zone   = GetZone(xi.zone.WEST_RONFAURE)
            assert(zone, 'West Ronfaure not loaded')

            local de = zone:insertDynamicEntity({
                objtype              = xi.objType.MOB,
                name                 = name,
                x                    = anchor:getXPos(),
                y                    = anchor:getYPos(),
                z                    = anchor:getZPos(),
                rotation             = anchor:getRotPos(),
                template             = 'Wild_Rabbit',
                minLevel             = 1,
                maxLevel             = 1,
                respawn              = respawn,
                releaseIdOnDisappear = false,
            })

            assert(de, 'failed to insert dynamic entity ' .. name)

            local mob = player.entities:moveTo(de:getID())
            mob:setSpawn(anchor:getXPos(), anchor:getYPos(), anchor:getZPos(), anchor:getRotPos())
            mob:spawn()
            xi.test.world:tick()
            mob.assert:isSpawned()

            return mob
        end

        it('takes its level and allegiance from the template', function()
            local volker = assert(GetZone(xi.zone.WEST_RONFAURE):insertDynamicEntity({
                objtype              = xi.objType.MOB,
                x                    = 0,
                y                    = 0,
                z                    = 0,
                rotation             = 0,
                template             = 'Volker',
                templateZone         = xi.zone.THRONE_ROOM,
                releaseIdOnDisappear = true,
            }))
            volker:spawn()

            assert(volker:getMainLvl() == 75, string.format('Level %d', volker:getMainLvl()))
            assert(volker:getAllegiance() == xi.allegiance.PLAYER, string.format('Allegiance %d', volker:getAllegiance()))
        end)

        it('is not inserted when the zone has no such template', function()
            local mob = GetZone(xi.zone.WEST_RONFAURE):insertDynamicEntity({
                objtype  = xi.objType.MOB,
                template = 'No_Such_Template',
            })
            assert(not mob, 'A mob was inserted')
        end)

        it('drops nothing from the Fafnir of the GM command', function()
            require('scripts/commands/fafnir').onTrigger(player)

            local fafnir = player:getZone():queryEntitiesByName('DE_Fafnir')[1]
            assert(fafnir and fafnir:isAlive(), 'Fafnir did not spawn')

            local freeSlots = player:getFreeSlotsCount()
            player:claimAndKillMob(fafnir)
            xi.test.world:skipTime(5)
            assert(player:getFreeSlotsCount() == freeSlots, 'Fafnir dropped something')
        end)

        it('respawns a killed dynamic entity after its timer expires', function()
            local mob = insertDe('Respawning_DE', 300)
            player:claimAndKillMob(mob)

            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)

            mob.assert:isSpawned()
        end)

        it('does not respawn a dynamic entity before its timer expires', function()
            local mob = insertDe('Early_DE', 300)
            player:claimAndKillMob(mob)

            xi.test.world:tick(xi.tick.SPAWN)

            mob.assert.no:isSpawned()
        end)

        it('never respawns a dynamic entity created without a respawn time', function()
            local mob = insertDe('Oneshot_DE', 0)
            player:claimAndKillMob(mob)

            xi.test.world:skipTime(3600)
            xi.test.world:tick(xi.tick.SPAWN)

            mob.assert.no:isSpawned()
        end)
    end)

    -- Nunyenunc NM and Carrion Crow PH in West Sarutabaruta
    describe('placeholder to NM', function()
        it('spawns NM when lottery succeeds', function()
            player:gotoZone(xi.zone.WEST_SARUTABARUTA)
            local ID = zones[xi.zone.WEST_SARUTABARUTA]
            local nm = player.entities:get(ID.mob.NUNYENUNC)
            local ph = player.entities:get(ID.mob.NUNYENUNC - 1)

            xi.test.world:setSlotChance(nm, 100)

            if not nm:isSpawned() then
                player:claimAndKillMob(ph)
                xi.test.world:skipTime(305)
                xi.test.world:tick(xi.tick.SPAWN)
            end

            nm.assert:isSpawned()
        end)

        it('respawns placeholder when NM dies', function()
            player:gotoZone(xi.zone.WEST_SARUTABARUTA)
            local ID = zones[xi.zone.WEST_SARUTABARUTA]
            local nm = player.entities:get(ID.mob.NUNYENUNC)
            local ph = player.entities:get(ID.mob.NUNYENUNC - 1)

            xi.test.world:setSlotChance(nm, 100)

            if not nm:isSpawned() then
                player:claimAndKillMob(ph)
                xi.test.world:skipTime(305)
                xi.test.world:tick(xi.tick.SPAWN)
            end

            player:claimAndKillMob(nm)
            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)
            ph.assert:isSpawned()
        end)
    end)

    -- Valkurm Emperor and Golden Bat each share a spawn slot with their placeholder
    describe('lottery slot', function()
        ---@type CTestEntity
        local nm
        ---@type CTestEntity
        local ph

        local function killAndRespawn(mob)
            player:claimAndKillMob(mob)
            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)
        end

        before_each(function()
            player:gotoZone(xi.zone.VALKURM_DUNES)
            local ID = zones[xi.zone.VALKURM_DUNES]
            nm = player.entities:get(ID.mob.VALKURM_EMPEROR)
            ph = player.entities:get(ID.mob.VALKURM_EMPEROR - 4)

            xi.test.world:setSlotChance(nm, 100)

            if nm:isSpawned() then
                nm:despawn()
                SpawnMob(ph:getID())
            end
        end)

        it('rolls the NM in place of its placeholder', function()
            killAndRespawn(ph)

            nm.assert:isSpawned()
            ph.assert.no:isSpawned()
        end)

        it('brings the same NM back after it deaggros', function()
            killAndRespawn(ph)
            nm.assert:isSpawned()

            -- notorious mobs walk home instead of despawning, and a Hill Lizard across the zone marks walkable ground far outside the NM's region
            nm:setMobMod(xi.mobMod.NO_DESPAWN, 0)
            local far = player.entities:get(17199263):getPos()
            nm:setPos(far.x, far.y, far.z)
            nm:clearPath()

            for _ = 1, 10 do
                xi.test.world:skipTime(5)
                xi.test.world:tickEntity(nm)
            end

            nm.assert.no:isSpawned()

            xi.test.world:skipTime(65)
            xi.test.world:tick(xi.tick.SPAWN)
            nm.assert:isSpawned()
            ph.assert.no:isSpawned()
        end)

        it('keeps the NM out of the roll until its cooldown ends', function()
            local ID    = zones[xi.zone.VALKURM_DUNES]
            local bat   = player.entities:get(ID.mob.GOLDEN_BAT)
            local batPh = player.entities:get(ID.mob.GOLDEN_BAT - 2)
            xi.test.world:setSlotChance(bat, 100)

            killAndRespawn(batPh)
            bat.assert:isSpawned()

            -- the slot rolls again on the NM's own respawn timer
            player:claimAndKillMob(bat)
            xi.test.world:tick(xi.tick.SPAWN)
            batPh.assert.no:isSpawned()

            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)
            batPh.assert:isSpawned()

            killAndRespawn(batPh)
            batPh.assert:isSpawned()
            bat.assert.no:isSpawned()

            xi.test.world:skipTime(3600)
            killAndRespawn(batPh)
            bat.assert:isSpawned()
        end)

        it('starts the cooldown on a kill only', function()
            local ID    = zones[xi.zone.VALKURM_DUNES]
            local bat   = player.entities:get(ID.mob.GOLDEN_BAT)
            local batPh = player.entities:get(ID.mob.GOLDEN_BAT - 2)
            xi.test.world:setSlotChance(bat, 100)

            if not bat:isSpawned() then
                killAndRespawn(batPh)
            end

            bat.assert:isSpawned()

            -- a despawn the NM survives, like the end of a spawn window
            DespawnMob(bat:getID())
            for _ = 1, 3 do
                xi.test.world:skipTime(5)
                xi.test.world:tickEntity(bat)
            end

            bat.assert.no:isSpawned()

            -- nothing was killed, so the placeholder comes back first
            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)
            batPh.assert:isSpawned()

            killAndRespawn(batPh)
            bat.assert:isSpawned()
        end)
    end)

    -- Nussknacker shares a slot with a Sand Lizard and its script only lets it spawn in a sandstorm
    describe('weather lottery slot', function()
        ---@type CTestEntity
        local nm
        ---@type CTestEntity
        local ph

        local function killAndRespawn(mob)
            player:claimAndKillMob(mob)
            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)
        end

        before_each(function()
            player:gotoZone(xi.zone.QUICKSAND_CAVES)
            local ID = zones[xi.zone.QUICKSAND_CAVES]
            nm = player.entities:get(ID.mob.NUSSKNACKER)
            ph = player.entities:get(ID.mob.NUSSKNACKER - 6)

            xi.test.world:setSlotChance(nm, 100)

            -- every case starts in clear weather with the placeholder up and the NM off cooldown
            xi.test.world:skipTime(3600)
            xi.test.world:tick(xi.tick.SPAWN)
            if nm:isSpawned() then
                DespawnMob(nm:getID())
                for _ = 1, 3 do
                    xi.test.world:skipTime(5)
                    xi.test.world:tickEntity(nm)
                end
            end

            if not ph:isSpawned() then
                SpawnMob(ph:getID())
            end
        end)

        it('brings the placeholder back in clear weather', function()
            killAndRespawn(ph)

            ph.assert:isSpawned()
            nm.assert.no:isSpawned()
        end)

        it('rolls the NM in a sandstorm', function()
            player:setWeather(xi.weather.SAND_STORM)
            killAndRespawn(ph)

            nm.assert:isSpawned()
            ph.assert.no:isSpawned()
        end)

        it('does not roll the NM in a dust storm', function()
            player:setWeather(xi.weather.DUST_STORM)
            killAndRespawn(ph)

            ph.assert:isSpawned()
            nm.assert.no:isSpawned()
        end)

        it('leaves the NM up when the sandstorm ends', function()
            player:setWeather(xi.weather.SAND_STORM)
            killAndRespawn(ph)
            nm.assert:isSpawned()

            player:setWeather(xi.weather.NONE)
            xi.test.world:skipTime(5)
            xi.test.world:tickEntity(nm)
            nm.assert:isSpawned()
        end)
    end)

    -- Citipati shares a slot with its placeholder Corse, and both only spawn from 20:00 to 04:00
    describe('night lottery slot', function()
        ---@type CTestEntity
        local nm
        ---@type CTestEntity
        local ph

        local function killAndRespawn(mob)
            player:claimAndKillMob(mob)
            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)
        end

        -- a despawn the mob survives
        local function leaveAlive(mob)
            DespawnMob(mob:getID())
            for _ = 1, 3 do
                xi.test.world:skipTime(5)
                xi.test.world:tickEntity(mob)
            end
        end

        -- hour by hour until the spawn window closes and the engine sends the mob home
        local function waitForDawn(mob)
            for _ = 1, 24 do
                xi.test.world:tick(xi.tick.VANA_HOUR)
                xi.test.world:skipTime(1)
                xi.test.world:tickEntity(mob)
                if not mob:isSpawned() then
                    return
                end
            end
        end

        local function nextDusk()
            xi.test.world:setVanaTime(22, 0)
            xi.test.world:skipTime(305)
            xi.test.world:tick(xi.tick.SPAWN)
        end

        before_each(function()
            player:gotoZone(xi.zone.ATTOHWA_CHASM)
            local ID = zones[xi.zone.ATTOHWA_CHASM]
            nm = player.entities:get(ID.mob.CITIPATI)
            ph = player.entities:get(ID.mob.CITIPATI - 1)

            xi.test.world:setVanaTime(22, 0)
            xi.test.world:setSlotChance(nm, 100)

            -- every case starts at night with the placeholder up, the NM off cooldown and no roll left over
            xi.test.world:skipTime(10800)
            xi.test.world:tick(xi.tick.SPAWN)
            if nm:isSpawned() then
                leaveAlive(nm)
            end

            if not ph:isSpawned() then
                SpawnMob(ph:getID())
            end
        end)

        it('rolls the NM in place of its placeholder at night', function()
            killAndRespawn(ph)

            nm.assert:isSpawned()
            ph.assert.no:isSpawned()
        end)

        it('leaves the slot empty during the day', function()
            xi.test.world:setVanaTime(12, 0)
            killAndRespawn(ph)

            nm.assert.no:isSpawned()
            ph.assert.no:isSpawned()
        end)

        it('brings the placeholder back at dusk, not the NM', function()
            waitForDawn(ph)
            ph.assert.no:isSpawned()

            nextDusk()
            ph.assert:isSpawned()
            nm.assert.no:isSpawned()
        end)

        it('keeps the NM off cooldown when it leaves at dawn', function()
            killAndRespawn(ph)
            nm.assert:isSpawned()

            waitForDawn(nm)
            nm.assert.no:isSpawned()

            -- the placeholder opens the next night, and its first kill can roll the NM again
            nextDusk()
            ph.assert:isSpawned()

            killAndRespawn(ph)
            nm.assert:isSpawned()
        end)

        it('keeps a killed NM out of the roll until its cooldown ends', function()
            killAndRespawn(ph)
            nm.assert:isSpawned()

            killAndRespawn(nm)
            ph.assert:isSpawned()

            killAndRespawn(ph)
            ph.assert:isSpawned()
            nm.assert.no:isSpawned()

            xi.test.world:skipTime(10800)
            killAndRespawn(ph)
            nm.assert:isSpawned()
        end)
    end)
end)
