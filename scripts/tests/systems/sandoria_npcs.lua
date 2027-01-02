-----------------------------------
-- Ambient behaviour of San d'Oria's townsfolk.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
local townsfolk    = require('scripts.tests.helpers.townsfolk')

describe('San d\'Oria townsfolk', function()
    -- Route is the order the points are visited in. Seconds is at least one lap plus the longest stop.
    local walkers =
    {
        {
            name    = 'Raminel',
            zone    = xi.zone.SOUTHERN_SAN_DORIA,
            seconds = 150,
            route   = '12',
            points  =
            {
                { x = -140.347, z = 15.665,  rotation = 92,  wait = 3.1 },
                { x = -13.241,  z = -29.616, rotation = 137, wait = 11  },
            },
        },
        {
            name    = 'Clainomille',
            zone    = xi.zone.SOUTHERN_SAN_DORIA,
            seconds = 100,
            route   = '1232',
            points  =
            {
                { x = -66.767, z = -11.673, rotation = 221, wait = 12  },
                { x = -74.918, z = -4.125,  rotation = 224, wait = 6.2 },
                { x = -75.314, z = 1.616,   rotation = 35,  wait = 6.4 },
            },
        },
        {
            name    = 'Glenne',
            zone    = xi.zone.SOUTHERN_SAN_DORIA,
            seconds = 30,
            route   = '12',
            points  =
            {
                { x = -122.450, z = 14.490, wait = 1.3 },
                { x = -125.709, z = 14.805, wait = 1.3 },
            },
        },
        {
            name    = 'Novalmauge',
            zone    = xi.zone.BOSTAUNIEUX_OUBLIETTE,
            seconds = 160,
            route   = '12',
            points  =
            {
                { x = 21.080, z = 19.790 },
                { x = 75.480, z = 20.110 },
            },
        },
        {
            name    = 'Artinien',
            zone    = xi.zone.PORT_SAN_DORIA,
            seconds = 60,
            route   = '1234',
            points  =
            {
                { x = -17.037, z = -74.698, rotation = 38  },
                { x = -20.721, z = -76.425, rotation = 110 },
                { x = -22.984, z = -73.555, rotation = 164 },
                { x = -19.337, z = -71.472, rotation = 234 },
            },
        },
        {
            name    = 'Brifalien',
            zone    = xi.zone.PORT_SAN_DORIA,
            seconds = 60,
            route   = '1234',
            points  =
            {
                { x = -19.298, z = -74.169, rotation = 31  },
                { x = -20.084, z = -75.214, rotation = 90  },
                { x = -21.324, z = -74.370, rotation = 152 },
                { x = -20.134, z = -73.353, rotation = 227 },
            },
        },
    }

    for _, walker in ipairs(walkers) do
        it(string.format('walks %s along the route', walker.name), function()
            -- Raminel leaves the auction house at the first chance.
            stub('math.randomInt', 1)

            townsfolk.checkRoute(walker)
        end)
    end

    it('Raminel stays at the auction house until the roll succeeds', function()
        local roll = stub('math.randomInt', 2)

        local player       = xi.test.world:spawnPlayer({ zone = xi.zone.SOUTHERN_SAN_DORIA })
        local raminel      = player.entities:get('Raminel')
        local auctionHouse = { x = -13.241, z = -29.616 }

        townsfolk.runFor(150)
        assert(utils.distance(raminel:getPos(), auctionHouse, true) < 0.1, 'Not at the auction house')
        assert(raminel:getRotPos() == 8, string.format('Faced %d', raminel:getRotPos()))

        roll:returnValue(1)
        townsfolk.runFor(20)
        assert(utils.distance(raminel:getPos(), auctionHouse, true) > 1, 'Did not leave the auction house')
    end)

    it('Lusiane thanks Raminel without turning', function()
        stub('math.randomInt', 1)

        local ID      = zones[xi.zone.SOUTHERN_SAN_DORIA]
        local player  = xi.test.world:spawnPlayer({ zone = xi.zone.SOUTHERN_SAN_DORIA })
        local lusiane = player.entities:moveTo('Lusiane')
        local heading = lusiane:getRotPos()

        player.packets:clear()
        townsfolk.runFor(150, function()
            assert(lusiane:getRotPos() == heading, string.format('Lusiane turned to %d', lusiane:getRotPos()))
        end)

        assert(packetReader.saidMessage(player, ID.text.RAMINEL_DELIVERY), 'Raminel said nothing')
        assert(packetReader.saidMessage(player, ID.text.LUSIANE_THANK), 'Lusiane said nothing')
    end)

    it('Ferdoulemiont watches the chocobo they picked', function()
        local player        = xi.test.world:spawnPlayer({ zone = xi.zone.SOUTHERN_SAN_DORIA })
        local ferdoulemiont = player.entities:get('Ferdoulemiont')
        local randomInt     = stub('math.randomInt', 1)

        for roll, name in ipairs({ 'Chocobo_2', 'Chocobo_3' }) do
            -- The same roll keeps the chocobo at one point, so the heading can be compared exactly.
            randomInt:returnValue(roll)
            townsfolk.runFor(40)

            local expected = ferdoulemiont:getWorldAngle(player.entities:get(name))
            assert(math.abs(ferdoulemiont:getRotPos() - expected) <= 1, string.format('Faced %d, %s is at %d', ferdoulemiont:getRotPos(), name, expected))
        end
    end)

    it('Auvare looks left and right without moving', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.PORT_SAN_DORIA })
        local auvare = player.entities:get('Auvare')
        local start  = auvare:getPos()
        local looks  = {}

        townsfolk.runFor(40, function()
            assert(utils.distance(auvare:getPos(), start, true) < 0.1, 'Moved off the spot')

            if looks[#looks] ~= auvare:getRotPos() then
                table.insert(looks, auvare:getRotPos())
            end
        end)

        local order = table.concat(looks, ' ')
        assert(#looks >= 12, string.format('Only looked %s', order))
        assert(string.find(string.rep('218 231 243 231 ', #looks), order, 1, true), string.format('Looked %s', order))
    end)

    -- Jourdenaux is in Rabao but uses the same fishing function
    local anglers =
    {
        { name = 'Gallijaux',  zone = xi.zone.PORT_SAN_DORIA, castMin = 30, castMax = 40, catchChance = 17 },
        { name = 'Joulet',     zone = xi.zone.PORT_SAN_DORIA, castMin = 30, castMax = 40, catchChance = 17 },
        { name = 'Jourdenaux', zone = xi.zone.RABAO,          castMin = 25, castMax = 35, catchChance = 33 },
    }

    for _, angler in ipairs(anglers) do
        it(string.format('%s fishes, then stops or lands a catch', angler.name), function()
            local player = xi.test.world:spawnPlayer({ zone = angler.zone })
            local npc    = player.entities:get(angler.name)

            local outcomes =
            {
                {
                    roll  = angler.catchChance,
                    cast  = angler.castMin,
                    cycle = { xi.animation.FISHING, xi.animation.FISHING_FISH, xi.animation.FISHING_CAUGHT, xi.animation.NONE },
                },
                {
                    roll  = angler.catchChance + 1,
                    cast  = angler.castMax,
                    cycle = { xi.animation.FISHING, xi.animation.FISHING_STOP, xi.animation.NONE },
                },
            }

            local current = outcomes[1]

            stub('math.randomInt', function(low, high)
                if high == 100 then
                    return current.roll
                end

                return utils.clamp(current.cast, low, high or low)
            end)

            for _, outcome in ipairs(outcomes) do
                current = outcome
                townsfolk.runFor(60) -- Finish the cycle that was rolled before this outcome

                local seen   = {}
                local starts = {}
                townsfolk.runFor(100, function(now)
                    if seen[#seen] ~= npc:getAnimation() then
                        table.insert(seen, npc:getAnimation())
                        table.insert(starts, now)
                    end
                end)

                local order = table.concat(seen, ' ')
                local cycle = string.format('%s ', table.concat(outcome.cycle, ' '))
                assert(#seen > #outcome.cycle + 1, string.format('Only played %s', order))
                assert(string.find(string.rep(cycle, #seen), order, 1, true), string.format('Played %s', order))

                -- The first animation is already partway through, so time the first full cast after it
                for index = 2, #seen - 1 do
                    if seen[index] == xi.animation.FISHING then
                        local cast = starts[index + 1] - starts[index]
                        assert(math.abs(cast - outcome.cast) <= 1, string.format('Cast for %.1f seconds, expected %d', cast, outcome.cast))
                        break
                    end
                end
            end
        end)
    end
end)
