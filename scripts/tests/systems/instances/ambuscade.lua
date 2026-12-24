local instances = require('scripts.tests.helpers.instances')

describe('Ambuscade', function()
    it('plays the exit event and returns the player to Mhaura when it fails', function()
        local player   = xi.test.world:spawnPlayer({ zone = xi.zone.MHAURA, level = 75 })
        local instance = instances.create(player, xi.zone.MAQUETTE_ABDHALJS_LEGION_B, 'ambuscade')
        instances.arrive(player, xi.zone.MAQUETTE_ABDHALJS_LEGION_B)

        instance:fail()
        player.events:expect({ eventId = 10001 })
        player.assert:inZone(xi.zone.MHAURA)
    end)
end)
