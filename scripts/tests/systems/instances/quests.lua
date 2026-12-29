local instances = require('scripts.tests.helpers.instances')

describe('Light in the Darkness', function()
    ---@type CClientEntityPair
    local player
    local instance

    local function getProgress()
        return xi.quest.getVar(player, xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.LIGHT_IN_THE_DARKNESS, 'Prog')
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.PASHHOW_MARSHLANDS_S, level = 75 })
        player:addKeyItem(xi.keyItem.MINE_SHAFT_KEY)
        player:addQuest(xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.LIGHT_IN_THE_DARKNESS)
        xi.quest.setVar(player, xi.questLog.CRYSTAL_WAR, xi.quest.id.crystalWar.LIGHT_IN_THE_DARKNESS, 'Prog', 4)
        player.entities:gotoAndTrigger('Corroded_Door')
        player.events:update(3, 0)
        instances.awaitCreation(player, xi.zone.RUHOTZ_SILVERMINES, 'light_in_the_darkness')
        player.events:finish(3, 4)
        instance = instances.arrive(player, xi.zone.RUHOTZ_SILVERMINES)
        player.events:expect({ eventId = 4 })
    end)

    it('is complete once seven Quadav are dead', function()
        player.assert.no:hasKI(xi.keyItem.MINE_SHAFT_KEY)
        assert(instances.countAlive(instance) == 10, string.format('%d mobs are alive at the start', instances.countAlive(instance)))

        local killed = 0
        for _, mob in pairs(instance:getMobs()) do
            if killed < 7 then
                player:claimAndKillMob(mob)
                killed = killed + 1
            end
        end

        xi.test.world:skipTime(2)
        assert(instance:completed(), 'Still running after seven kills')
        assert(getProgress() == 5, 'The quest did not go on')
        player.events:expect({ eventId = 10000 })
        player.assert:inZone(xi.zone.PASHHOW_MARSHLANDS_S)
    end)

    it('sends the player back as soon as it fails', function()
        instance:fail()
        xi.test.world:tick()
        player.assert:inZone(xi.zone.PASHHOW_MARSHLANDS_S)
        assert(getProgress() == 7, 'No cheaper key')
    end)
end)

describe('Waking the Colossus', function()
    it('spawns Alexander', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.ALZADAAL_UNDERSEA_RUINS })

        local instance = instances.create(player, xi.zone.NYZUL_ISLE, 'waking_the_colossus')
        for _, mob in pairs(instance:getMobs()) do
            if mob:getName() == 'Alexander_WTC' and mob:isSpawned() then
                return
            end
        end

        assert(false, 'Alexander_WTC not spawned')
    end)
end)
