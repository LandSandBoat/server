-----------------------------------
-- A fight that leaves a region mob off its region's surface sends it home
-----------------------------------

describe('Mob dragged off the surface of its region', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob
    local home

    -- The canyon floor, 20 yalms below the plateau the manticore roams and still inside the outline of its region.
    local canyon = { x = -313.46, y = 26.88, z = -101.66 }

    -- Pulls the manticore into a fight, leaves it at the spot, then has it lose interest there.
    local function fightAndLeave(spot)
        mob:updateEnmity(player)
        xi.test.world:tickEntity(mob)
        assert(mob:isEngaged(), 'setup: the manticore never engaged')

        mob:setPos(spot.x, spot.y, spot.z)

        -- Far enough away that it does not aggro again.
        player.actions:move(canyon.x + 150, canyon.y, canyon.z)
        mob:disengage()
        xi.test.world:tickEntity(mob)
        assert(not mob:isEngaged(), 'setup: the manticore never disengaged')
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.EASTERN_ALTEPA_DESERT })

        -- A Lesser Manticore that roams the plateau.
        mob = player.entities:get(17244504)
        mob:respawn()
        home = mob:getSpawnPos()

        -- Off the navmesh the manticore would despawn for that alone.
        assert(player:getZone():isNavigablePoint(canyon), 'setup: the canyon spot should be on the navmesh')
    end)

    -- A respawn in tests keeps the spawn point, so a case that moves it has to put it back.
    after_each(function()
        mob:setSpawn(home.x, home.y, home.z, home.rot)
    end)

    it('despawns once it loses interest down in the canyon', function()
        fightAndLeave(canyon)

        local seconds = 0
        while mob:isSpawned() and seconds < 60 do
            xi.test.world:skipTime(1)
            seconds = seconds + 1
        end

        assert(not mob:isSpawned(), string.format('the manticore is still in the canyon at y %.2f', mob:getYPos()))
    end)

    it('walks back up out of the canyon when it cannot despawn', function()
        mob:setMobMod(xi.mobMod.NO_DESPAWN, 1)
        fightAndLeave(canyon)

        -- The plateau is around y 6 and the canyon floor around y 27, so by y 12 it is nearly back up. The walk takes about 50 seconds.
        local seconds = 0
        while mob:getYPos() > 12 and seconds < 90 do
            xi.test.world:skipTime(1)
            seconds = seconds + 1
        end

        mob.assert:isAlive()
        assert(mob:getYPos() < 12, string.format('the manticore never left the canyon, still at y %.2f', mob:getYPos()))
    end)

    it('keeps roaming when the spot it spawned on is off the surface too', function()
        mob:setMobMod(xi.mobMod.NO_DESPAWN, 1)
        mob:setSpawn(canyon.x, canyon.y, canyon.z)
        fightAndLeave(canyon)

        -- It moves off about 10 seconds after the fight.
        local seconds = 0
        while mob:checkDistance(canyon) < 2 and seconds < 30 do
            xi.test.world:skipTime(1)
            seconds = seconds + 1
        end

        assert(mob:checkDistance(canyon) >= 2, 'the manticore never roamed again after the fight')
    end)

    it('stays when it loses interest on the surface of its region', function()
        fightAndLeave({ x = mob:getXPos(), y = mob:getYPos(), z = mob:getZPos() })

        for _ = 1, 30 do
            xi.test.world:skipTime(1)
        end

        assert(mob:isSpawned(), 'the manticore despawned on the surface of its region')
    end)

    it('is left alone in the canyon when it has not fought since it spawned', function()
        -- A fight before its last respawn does not count.
        fightAndLeave({ x = mob:getXPos(), y = mob:getYPos(), z = mob:getZPos() })
        mob:respawn()
        mob:setPos(canyon.x, canyon.y, canyon.z)

        -- Without this it walks its old roam path straight back out of the canyon.
        mob:clearPath()

        -- Long enough for an idle decision, which comes at least once every roam cooldown.
        -- Checked every second, since a despawned mob is back a minute later.
        for _ = 1, mob:getMobMod(xi.mobMod.ROAM_COOL) + 15 do
            xi.test.world:skipTime(1)
            assert(mob:isSpawned(), 'the manticore despawned in the canyon without a fight')
        end
    end)
end)
