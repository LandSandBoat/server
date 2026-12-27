local instances = require('scripts.tests.helpers.instances')

describe('Requiem', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE, level = 75 })
        player:addAssault(xi.assault.mission.REQUIEM)
        player:addKeyItem(xi.keyItem.PERIQIA_ASSAULT_ORDERS)
        player:addKeyItem(xi.keyItem.ASSAULT_ARMBAND)
        GetCachedInstanceScript(xi.zone.PERIQIA, 'requiem') -- the entrance needs the script, and tests load a zone only on first use
        xi.test.world:setSetting('main.ASSAULT_MINIMUM', 1)
    end)

    -- The two lowest bits of the option choose the level cap.
    local function enter(capIndex)
        player.entities:gotoAndTrigger('_273')
        player.events:update(143, capIndex)
        instances.awaitCreation(player, xi.zone.PERIQIA, 'requiem')
        player.events:finish(143, 4)

        return instances.arrive(player, xi.zone.PERIQIA)
    end

    it('turns away a player without an armband', function()
        player:delKeyItem(xi.keyItem.ASSAULT_ARMBAND)
        player.entities:gotoAndTrigger('_273')
        player.events:expectNotInEvent()
    end)

    it('takes the armband and pays the entry points', function()
        enter(0)
        player.assert.no:hasKI(xi.keyItem.ASSAULT_ARMBAND)
        assert(player:getCharVar('assaultEntered') == xi.assault.mission.REQUIEM)
        assert(player:getAssaultPoint(xi.assault.assaultArea.PERIQIA) == 100)
    end)

    it('lowers the mobs with the level cap', function()
        local ID       = zones[xi.zone.PERIQIA]
        local instance = enter(1)
        assert(instance:getLevelCap() == 70, string.format('The cap is %d', instance:getLevelCap()))

        local level = GetMobByID(ID.mob.PUTRID_IMMORTAL_GUARD, instance):getMainLvl()
        assert(level <= 75, string.format('The guard is level %d', level))

        -- The level restriction of the zone is applied four seconds after the zone-in.
        xi.test.world:skipTime(5)
        assert(player:getMainLvl() == 70, string.format('The player is level %d', player:getMainLvl()))
    end)

    it('lets the player leave through the Rune of Release after eighteen kills', function()
        local ID       = zones[xi.zone.PERIQIA]
        local instance = enter(0)
        local rune     = assert(GetNPCByID(ID.npc.RUNE_OF_RELEASE, instance))
        assert(rune:getStatus() ~= xi.status.NORMAL, 'The rune is visible at the start')

        instance:setProgress(18)
        assert(instance:completed(), 'Still running after eighteen kills')
        assert(rune:getStatus() == xi.status.NORMAL, 'The rune is hidden')
        player.events:expectNotInEvent()

        player.entities:gotoAndTrigger(rune)
        player.events:finish(100, 1)
        player.events:expect({ eventId = 102 })
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
        assert(player:getCharVar('AssaultComplete') == 1)
    end)

    it('plays the exit event when it fails', function()
        enter(0):fail()
        player.events:expect({ eventId = 102 })
        player.assert:inZone(xi.zone.CAEDARVA_MIRE)
        assert(player:getCharVar('AssaultFailed') == 1)
    end)
end)
