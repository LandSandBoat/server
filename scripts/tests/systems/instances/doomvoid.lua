local instances = require('scripts.tests.helpers.instances')

describe('Doomvoid', function()
    it('sends the player out when it fails', function()
        local player   = xi.test.world:spawnPlayer({ zone = xi.zone.BATALLIA_DOWNS_S, level = 75 })
        local instance = instances.create(player, xi.zone.GHOYUS_REVERIE, 'doomvoid')
        instances.arrive(player, xi.zone.GHOYUS_REVERIE)

        instance:fail()
        xi.test.world:tick()
        player.assert.no:inZone(xi.zone.GHOYUS_REVERIE)
    end)
end)
