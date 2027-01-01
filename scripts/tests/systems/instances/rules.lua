local instances    = require('scripts.tests.helpers.instances')
local packetReader = require('scripts.tests.helpers.packet_reader')
local zoning       = require('scripts.tests.helpers.zoning')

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

    it('ends three minutes after everyone leaves', function()
        local player = enterRequiem()

        local function stayAway(seconds)
            player:setPos(0, 0, 0, 0, xi.zone.CAEDARVA_MIRE)
            xi.test.world:tick()
            player.assert:inZone(xi.zone.CAEDARVA_MIRE)
            xi.test.world:skipTime(2)
            xi.test.world:skipTime(seconds)
            player:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
            xi.test.world:tick()
            xi.test.world:tick()
        end

        stayAway(160)
        player.assert:inZone(xi.zone.PERIQIA)
        xi.test.world:skipTime(2)

        stayAway(190)
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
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
        player:getInstance():setLocalVar('test', 1)
        enterRequiem()

        player.network:drain()
        zoning.zoneOut(player, xi.zone.PERIQIA)
        player.network:zoneIn()
        player.assert:inZone(xi.zone.PERIQIA)
        assert(player:getInstance() and player:getInstance():getLocalVar('test') == 1, 'The player is not back in the instance')
    end)

    it('lets go of a registered player who goes somewhere else', function()
        local instance = assert(enterRequiem():getInstance())
        local player   = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:setInstance(instance)
        assert(player:getInstance() == instance, 'Not registered')

        player:setPos(0, 0, 0, 0, xi.zone.NASHMAU)
        xi.test.world:tick()
        player.assert:inZone(xi.zone.NASHMAU)
        assert(not player:getInstance(), 'Still registered')
    end)

    it('puts a returning player at the start', function()
        local player   = enterRequiem()
        local entryPos = assert(player:getInstance()):getEntryPos()
        assert(player:getXPos() == entryPos.x and player:getZPos() == entryPos.z, 'Did not start at the entrance')

        player:setPos(0, 0, 0, 0, xi.zone.CAEDARVA_MIRE)
        xi.test.world:tick()
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)

        player:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
        instances.arrive(player, xi.zone.PERIQIA)
        assert(player:getXPos() == entryPos.x and player:getZPos() == entryPos.z, string.format('Came back at %f, %f', player:getXPos(), player:getZPos()))
    end)

    it('takes the buffs of a player who enters for the first time', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:addStatusEffect(xi.effect.PROTECT, { power = 20, duration = 1800, origin = player })
        player:addStatusEffect(xi.effect.FOOD, { duration = 1800, origin = player })
        instances.create(player, xi.zone.PERIQIA, 'requiem')
        player:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
        instances.arrive(player, xi.zone.PERIQIA)
        player.assert.no:hasEffect(xi.effect.PROTECT)
        player.assert:hasEffect(xi.effect.FOOD)

        player:addStatusEffect(xi.effect.PROTECT, { power = 20, duration = 1800, origin = player })
        player.network:drain()
        zoning.zoneOut(player, xi.zone.PERIQIA)
        player.network:zoneIn()
        player.assert:inZone(xi.zone.PERIQIA)
        player.assert:hasEffect(xi.effect.PROTECT)
    end)

    it('sends a player who has no instance to the exit', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
        xi.test.world:tick()
        xi.test.world:tick()
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
        assert(player:getPreviousZone() == xi.zone.PERIQIA, 'The player never got to Periqia')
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

    it('sends the client the mob of its own instance', function()
        local guardId = zones[xi.zone.PERIQIA].mob.PUTRID_IMMORTAL_GUARD
        enterRequiem()
        local player  = enterRequiem()
        local guard   = assert(GetMobByID(guardId, player:getInstance()))
        guard:setHP(guard:getMaxHP() / 2)

        player.packets:clear()
        player.actions:requestEntity(guard)

        local hpp
        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == 0x00E and
                packetReader.readU32(packet.data, 0x04) == guardId
            then
                hpp = packet.data[0x1E]
            end
        end

        assert(hpp == guard:getHPP(), string.format('The client sees %s%% HP, not %d%%', tostring(hpp), guard:getHPP()))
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

    it('is gone when it fails before the player enters', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:addAssault(xi.assault.mission.REQUIEM)
        instances.create(player, xi.zone.PERIQIA, 'requiem'):fail()
        xi.test.world:tick()
        assert(not player:getInstance(), 'The player still has the instance')
    end)

    it('of the old kind still ends after a win', function()
        local player   = xi.test.world:spawnPlayer({ zone = xi.zone.ALZADAAL_UNDERSEA_RUINS, level = 75 })
        local instance = instances.create(player, xi.zone.ZHAYOLM_REMNANTS, 'zhayolm_remnants')
        instance:complete()
        instance:fail()
        assert(instance:failed(), 'Players would stay inside')
    end)

    it('sends a player back to where they came from when the run was of the old kind', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.BATALLIA_DOWNS_S, level = 75 })
        player:setPos(0, 0, 0, 0, xi.zone.GHOYUS_REVERIE)
        xi.test.world:tick()
        xi.test.world:tick()
        player.assert:inZone(xi.zone.BATALLIA_DOWNS_S)
        assert(math.abs(player:getXPos() - 332.6) > 1, 'At the exit of another instance')
    end)

    it('stays lost once it is lost', function()
        local instance = assert(enterRequiem():getInstance())
        instance:fail()
        instance:complete()
        assert(instance:failed() and not instance:completed(), 'It was won after all')
    end)

    it('leaves a pet out until its master enters', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:addAssault(xi.assault.mission.REQUIEM)
        instances.create(player, xi.zone.PERIQIA, 'requiem')
        player:spawnPet(xi.petId.CARBUNCLE)
        assert(not player:getPet():getInstance(), 'The pet is in the instance')
    end)

    it('keeps enmity on a player who is about to enter', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        local mob    = player.entities:moveTo('Marsh_Murre')
        player:addAssault(xi.assault.mission.REQUIEM)
        instances.create(player, xi.zone.PERIQIA, 'requiem')
        mob:updateEnmity(player)
        xi.test.world:skipTime(2)
        assert(player:hasEnmity(), 'The mob forgot the player')
    end)

    it('keeps enmity apart from other instances', function()
        local first  = enterRequiem()
        local second = enterRequiem()
        local mob    = first.entities:get(assert(GetMobByID(zones[xi.zone.PERIQIA].mob.PUTRID_IMMORTAL_GUARD, first:getInstance())))
        mob:updateEnmity(first)
        xi.test.world:skipTime(2)
        assert(first:hasEnmity(), 'The guard ignores the player')
        assert(not second:hasEnmity(), 'The guard is after a player of another instance')
    end)

    it('is the zone its players are in', function()
        local other  = enterRequiem()
        local player = enterRequiem()
        local zone   = assert(player:getZone())
        local npc    = zone:insertDynamicEntity({ objtype = xi.objType.NPC, name = 'Rules_NPC' })

        assert(#zone:getMobs() == #player:getInstance():getMobs(), string.format('Found %d mobs', #zone:getMobs()))
        assert(#zone:getPlayers() == 1 and zone:getPlayers()[1]:getID() == player:getID(), 'Found a player of another instance')
        assert(npc and npc:getInstance() == player:getInstance(), 'The NPC is not in the instance of the player')
        assert(#other:getZone():queryEntitiesByName('DE_Rules_NPC') == 0, 'The NPC is in another instance')

        zone:setLocalVar('test', 1)
        assert(other:getZone():getLocalVar('test') == 0, 'The variable is set in another instance')
    end)

    it('can do what a zone can', function()
        local player   = enterRequiem()
        local instance = assert(player:getInstance())
        local npc      = assert(instance:insertDynamicEntity({ objtype = xi.objType.NPC, name = 'Rules_NPC' }))

        assert(instance:queryEntitiesByName('DE_Rules_NPC')[1]:getID() == npc:getID(), 'The NPC was not found')
        assert(instance:getID() == xi.zone.PERIQIA and instance:getName() == 'requiem', string.format('Got %s', instance:getName()))

        player:getZone():setLocalVar('test', 1)
        assert(instance:getLocalVar('test') == 1, 'The instance has its own variables')
        assert(instance == player:getInstance(), 'The same instance is not equal to itself')
    end)

    it('is not found by GetZone', function()
        enterRequiem()
        assert(not GetZone(xi.zone.PERIQIA), 'GetZone cannot know which instance is meant')
    end)

    it('has the trigger areas of its zone', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.ALZADAAL_UNDERSEA_RUINS, level = 75 })
        instances.create(player, xi.zone.ZHAYOLM_REMNANTS, 'zhayolm_remnants')
        player:setPos(0, 0, 0, 0, xi.zone.ZHAYOLM_REMNANTS)
        instances.arrive(player, xi.zone.ZHAYOLM_REMNANTS)
        assert(player:getZone():isPointInTriggerArea(1, { x = 420, y = 0, z = -340 }), 'The first trigger area is missing')
    end)

    it('lets go of a player who moves to another instance', function()
        local player = enterRequiem()
        local first  = assert(player:getInstance())
        local second = assert(enterRequiem():getInstance())

        player:setInstance(second)
        player:setPos(0, 0, 0, 0, xi.zone.PERIQIA)
        instances.arrive(player, xi.zone.PERIQIA)
        assert(player:getInstance() == second and #second:getChars() == 2, 'The player is not in the second instance')
        assert(#first:getChars() == 0, 'The first instance still has the player')
    end)

    it('triggers MAGIC_TAKE on a mob', function()
        enterRequiem()
        local player = enterRequiem()
        local mob    = player.entities:get(assert(GetMobByID(zones[xi.zone.PERIQIA].mob.PUTRID_IMMORTAL_GUARD, player:getInstance())))
        local isHit  = false
        mob:addListener('MAGIC_TAKE', 'TEST_MAGIC_TAKE', function()
            isHit = true
        end)

        player:changeJob(xi.job.BLM)
        player:setLevel(75)
        player:addSpell(xi.magic.spell.STONE)
        player:setPos(mob:getXPos(), mob:getYPos(), mob:getZPos())
        player.actions:useSpell(mob, xi.magic.spell.STONE)
        xi.test.world:skipTime(5)
        assert(isHit, 'The mob did not notice the spell')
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
