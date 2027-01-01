-----------------------------------
-- Scenery effects (0x039), in the order retail sends them.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')

describe('Zone-in scenery', function()
    local promyvion    = { 'kil1', 'kil2', 'kil3', 'saa1', 'saa2', 'saa3' }
    local walkOfEchoes = { 'sta1', 'sta2', 'sta3', 'sta4' }

    -- Retail names the player in the packet in some zones and nobody in the rest.
    local zoneEffects =
    {
        { name = 'The Shrouded Maw',     zone = xi.zone.THE_SHROUDED_MAW,     effects = { 'kill' },                                         namesPlayer = true  },
        { name = 'Promyvion - Holla',    zone = xi.zone.PROMYVION_HOLLA,      effects = promyvion,                                          namesPlayer = false },
        { name = 'Promyvion - Dem',      zone = xi.zone.PROMYVION_DEM,        effects = promyvion,                                          namesPlayer = false },
        { name = 'Promyvion - Mea',      zone = xi.zone.PROMYVION_MEA,        effects = promyvion,                                          namesPlayer = false },
        { name = 'Promyvion - Vahzl',    zone = xi.zone.PROMYVION_VAHZL,      effects = promyvion,                                          namesPlayer = false },
        { name = 'Ranguemont Pass',      zone = xi.zone.RANGUEMONT_PASS,      effects = { 'fust' },                                         namesPlayer = true  },
        { name = 'Chamber of Oracles',   zone = xi.zone.CHAMBER_OF_ORACLES,   effects = { 'makm', 'mbkm', 'mckm', 'mdkm', 'makc', 'crki' }, namesPlayer = true  },
        { name = 'Walk of Echoes',       zone = xi.zone.WALK_OF_ECHOES,       effects = walkOfEchoes,                                       namesPlayer = false },
        { name = 'Inner Horutoto Ruins', zone = xi.zone.INNER_HORUTOTO_RUINS, effects = { 'sbas' },                                         namesPlayer = true  },
        { name = 'Ifrit\'s Cauldron',    zone = xi.zone.IFRITS_CAULDRON,      effects = { 'st01', 'st02' },                                 namesPlayer = true  },
        { name = 'Walk of Echoes [P2]',  zone = xi.zone.WALK_OF_ECHOES_P2,    effects = walkOfEchoes,                                       namesPlayer = false },
        { name = 'Walk of Echoes [P1]',  zone = xi.zone.WALK_OF_ECHOES_P1,    effects = walkOfEchoes,                                       namesPlayer = false },
    }

    for _, case in ipairs(zoneEffects) do
        it(string.format('is sent in %s', case.name), function()
            local player = xi.test.world:spawnPlayer()
            player.packets:clear()
            player:gotoZone(case.zone)

            local expectedId = case.namesPlayer and player:getID() or 0
            local sent       = {}
            for _, effect in ipairs(packetReader.visualEffects(player)) do
                table.insert(sent, effect.code)
                assert(effect.entityId == expectedId, string.format('The packet names %d, expected %d', effect.entityId, expectedId))
            end

            local sentList     = table.concat(sent, ' ')
            local expectedList = table.concat(case.effects, ' ')
            assert(sentList == expectedList, string.format('Sent "%s", expected "%s"', sentList, expectedList))
        end)
    end

    it('is sent again to players already in the Chamber of Oracles', function()
        local resident = xi.test.world:spawnPlayer({ zone = xi.zone.CHAMBER_OF_ORACLES })
        local arrival  = xi.test.world:spawnPlayer()
        resident.packets:clear()
        arrival:gotoZone(xi.zone.CHAMBER_OF_ORACLES)

        local sent = {}
        for _, effect in ipairs(packetReader.visualEffects(resident)) do
            if effect.entityId == arrival:getID() then
                table.insert(sent, effect.code)
            end
        end

        local sentList = table.concat(sent, ' ')
        assert(sentList == 'makm mbkm mckm mdkm makc crki', string.format('Sent "%s"', sentList))
    end)
end)

describe('Ranguemont Pass Stone Plat', function()
    ---@type CClientEntityPair
    local player
    ---@type CClientEntityPair
    local bystander

    -- Everything the client was told to play on the Stone Plat since the last clear.
    local function platEffects(client)
        local platId = client.entities:get('Stone_Plat'):getID()
        local sent   = {}
        for _, effect in ipairs(packetReader.visualEffects(client)) do
            if effect.entityId == platId then
                table.insert(sent, effect.code)
            end
        end

        return table.concat(sent, ' ')
    end

    before_each(function()
        player    = xi.test.world:spawnPlayer({ zone = xi.zone.RANGUEMONT_PASS })
        bystander = xi.test.world:spawnPlayer({ zone = xi.zone.RANGUEMONT_PASS })
        bystander.entities:moveTo('Myffore')
        player.entities:gotoAndTrigger('Myffore')
        player.packets:clear()
        bystander.packets:clear()
    end)

    it('keeps its effect when the player leaves the door shut', function()
        player.events:expect({ eventId = 1, finishOption = utils.EVENT_CANCELLED_OPTION })
        xi.test.world:skipTime(12)

        assert(platEffects(player) == '', string.format('Sent "%s"', platEffects(player)))
        assert(player.entities:get('_4m0'):getAnimation() == xi.animation.CLOSE_DOOR, 'The door opened')
    end)

    it('loses its effect while the door is open, for everyone nearby', function()
        player.events:expect({ eventId = 1, finishOption = 0 })
        xi.test.world:skipTime(9)

        for _, client in ipairs({ player, bystander }) do
            assert(platEffects(client) == 'fust fued', string.format('Sent "%s" with the door open', platEffects(client)))
        end

        assert(player.entities:get('_4m0'):getAnimation() == xi.animation.OPEN_DOOR, 'The door is not open')
        xi.test.world:skipTime(3)

        for _, client in ipairs({ player, bystander }) do
            assert(platEffects(client) == 'fust fued fust', string.format('Sent "%s" after the door shut', platEffects(client)))
        end

        assert(player.entities:get('_4m0'):getAnimation() == xi.animation.CLOSE_DOOR, 'The door did not shut')
    end)

    it('ignores a second player while the door is open', function()
        player.events:expect({ eventId = 1, finishOption = 0 })
        xi.test.world:skipTime(5)
        bystander.entities:gotoAndTrigger('Myffore', { eventId = 1, finishOption = 0 })
        xi.test.world:skipTime(13)

        assert(platEffects(player) == 'fust fued fust', string.format('Sent "%s"', platEffects(player)))
    end)

    it('stays out when the door is opened again just after it shuts', function()
        player.events:expect({ eventId = 1, finishOption = 0 })
        xi.test.world:skipTime(10)
        bystander.entities:gotoAndTrigger('Myffore', { eventId = 1, finishOption = 0 })
        xi.test.world:skipTime(2)
        assert(platEffects(player) == 'fust fued fust fued', string.format('Sent "%s" with the door open again', platEffects(player)))

        xi.test.world:skipTime(10)
        assert(platEffects(player) == 'fust fued fust fued fust', string.format('Sent "%s" after the door shut', platEffects(player)))
    end)
end)
