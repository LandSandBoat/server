local instances = require('scripts.tests.helpers.instances')
local zoning    = require('scripts.tests.helpers.zoning')

describe('Instance rules', function()
    local function enterRequiem()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:addAssault(xi.assault.mission.REQUIEM)
        instances.create(player, xi.zone.PERIQIA, 'requiem')
        player:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
        instances.arrive(player, xi.zone.PERIQIA)

        return player
    end

    it('fails when its time limit is up', function()
        local player   = enterRequiem()
        local instance = assert(player:getInstance())

        xi.test.world:skipTime(29 * 60)
        assert(not instance:failed(), 'Failed before the time limit')
        xi.test.world:skipTime(70)
        assert(instance:failed(), 'Still running after the time limit')
    end)

    it('fails three minutes after everyone in it dies', function()
        local player   = enterRequiem()
        local instance = assert(player:getInstance())

        player:setHP(0)
        xi.test.world:skipTime(2)
        xi.test.world:skipTime(170)
        assert(not instance:failed(), 'Failed before three minutes')
        xi.test.world:skipTime(20)
        assert(instance:failed(), 'Still running three minutes after everyone died')
    end)

    it('keeps two copies of one instance apart', function()
        local ID     = zones[xi.zone.PERIQIA]
        local first  = enterRequiem()
        local second = enterRequiem()

        local guard = assert(GetMobByID(ID.mob.PUTRID_IMMORTAL_GUARD, first:getInstance()))
        local twin  = assert(GetMobByID(ID.mob.PUTRID_IMMORTAL_GUARD, second:getInstance()))
        first:claimAndKillMob(guard)
        assert(guard:isDead() and twin:isAlive(), 'The kill counted in both instances')

        assert(first:getInstance():getProgress() == 1 and second:getInstance():getProgress() == 0, 'Progress changed in both instances')
        assert(#first:getInstance():getChars() == 1, 'Both players are in one instance')

        first:getInstance():fail()
        assert(not second:getInstance():failed(), 'Both instances failed')
    end)

    it('puts a player who logs back in into the same instance', function()
        local player = enterRequiem()
        local other  = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        other:setInstance(assert(player:getInstance()))
        other:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
        xi.test.world:tick()

        player.network:drain()
        zoning.zoneOut(player, xi.zone.PERIQIA)
        player.network:zoneIn()
        player.assert:inZone(xi.zone.PERIQIA)
        assert(player:getInstance() and #player:getInstance():getChars() == 2, 'The player is not back in the instance')
    end)

    it('sends a player who has no instance to the exit', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
        xi.test.world:tick()
        xi.test.world:tick()
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
    end)

    -- Zone.lua handles the end of its exit event, not the instance script.
    it('sends the player out when Extermination fails', function()
        local player   = xi.test.world:spawnPlayer({ zone = xi.zone.ARRAPAGO_REEF, level = 75 })
        local instance = instances.create(player, xi.zone.ILRUSI_ATOLL, 'extermination')
        player:setPos(0, 0, 0, 0, xi.zone.ILRUSI_ATOLL)
        instances.arrive(player, xi.zone.ILRUSI_ATOLL)

        instance:fail()
        player.events:expect({ eventId = 102 })
        player.assert:inZone(xi.zone.ARRAPAGO_REEF)
    end)

    it('respawns a mob once its respawn time is up', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.ALZADAAL_UNDERSEA_RUINS })

        instances.create(player, xi.zone.NYZUL_ISLE, 'waking_the_colossus')

        local alexander
        for _, mob in pairs(player:getInstance():getMobs()) do
            if mob:getName() == 'Alexander_WTC' then
                alexander = player.entities:get(mob)
                break
            end
        end

        assert(alexander, 'Alexander_WTC not spawned')

        -- an empty instance is cleaned up before the timer expires
        player:setPos(0, 0, 0, 0, xi.zone.NYZUL_ISLE)
        xi.test.world:tick()
        player.assert:inZone(xi.zone.NYZUL_ISLE)

        alexander:setRespawnTime(300)
        alexander:despawn()
        alexander.assert.no:isSpawned()

        xi.test.world:skipTime(305)
        xi.test.world:tick(xi.tick.SPAWN)

        alexander.assert:isSpawned()
    end)

    it('creates one instance when the player asks twice', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:addAssault(xi.assault.mission.REQUIEM)
        player:createInstance(xi.zone.PERIQIA, 'requiem')

        local instance = instances.create(player, xi.zone.PERIQIA, 'requiem')
        instance:setLocalVar('test', 1)
        xi.test.world:tick(xi.tick.TIME)
        assert(player:getInstance():getLocalVar('test') == 1, 'A second instance was created')
    end)

    it('ends while its mobs fight each other', function()
        local player   = enterRequiem()
        local instance = assert(player:getInstance())
        local fighters = {}
        for _, mob in pairs(instance:getMobs()) do
            if mob:isAlive() then
                table.insert(fighters, mob)
            end
        end

        for index, mob in ipairs(fighters) do
            mob:addEnmity(fighters[index % #fighters + 1], 100, 100)
        end

        instance:fail()
        player.events:expect({ eventId = 102 })
        xi.test.world:skipTime(5)
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
    end)
end)
