-----------------------------------
-- An idle mob left just off the navmesh, but close enough to it not to be despawned, must keep running its roam tick.
-- It used to stop there for good: no resting, no aggro, no roaming and no walk home.
-----------------------------------

describe('Idle mob off the navmesh', function()
    it('walks back to its spawn point', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.YUHTUNGA_JUNGLE })
        local zone   = player:getZone()
        local mob    = player.entities:get('Goblin_Digger')
        assert(zone)
        mob:respawn()
        mob:clearPath()

        local spawn   = mob:getSpawnPos()
        local offMesh = { x = -432.49, y = 0.04, z = -21.57 }
        assert(not zone:isNavigablePoint(offMesh), 'the start point should be off the navmesh')

        mob:setPos(offMesh.x, offMesh.y, offMesh.z)
        mob:disengage()

        local closest = math.huge
        for _ = 1, 240 do
            xi.test.world:skipTime(1)
            xi.test.world:tickEntity(mob)
            closest = math.min(closest, mob:checkDistance(spawn.x, spawn.y, spawn.z))
        end

        mob.assert:isSpawned()
        assert(closest < 5, string.format('mob came no closer than %.1f yalms to its spawn point', closest))
    end)
end)
