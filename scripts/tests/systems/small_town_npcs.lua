-----------------------------------
-- Ambient behaviour of the townsfolk in Norg, Rabao, Kazham, Tavnazian Safehold and Nashmau.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
local townsfolk    = require('scripts.tests.helpers.townsfolk')

describe('Small town townsfolk', function()
    local walkers =
    {
        {
            name    = 'Keal',
            zone    = xi.zone.NORG,
            seconds = 100,
            route   = '12',
            points  =
            {
                { x = -10.726, z = -7.600,  wait = 15.2 },
                { x = -6.013,  z = -22.997, wait = 9.3  },
            },
        },
        {
            name    = 'Louartain',
            zone    = xi.zone.NORG,
            seconds = 80,
            route   = '1323', -- Passes the third stop on the way to the second.
            points  =
            {
                { x = 42.095, z = 9.847,  wait = 15.4 },
                { x = 42.105, z = 17.735, wait = 4.2  },
                { x = 42.129, z = 14.679, wait = 12.2 },
            },
        },
        {
            name    = 'Oruga',
            zone    = xi.zone.NORG,
            seconds = 170,
            route   = '12',
            points  =
            {
                { x = 23.568, z = -13.450, wait = 18.3 },
                { x = -2.536, z = -30.651, wait = 9.2  },
            },
        },
        {
            name    = 'Paito-Maito',
            zone    = xi.zone.NORG,
            seconds = 70,
            route   = '123',
            points  =
            {
                { x = -69.042, z = 73.076, wait = 9.3 },
                { x = -76.106, z = 69.945, wait = 6.3 },
                { x = -80.902, z = 72.279, wait = 3.2 },
            },
        },
        {
            name    = 'Parlemaille',
            zone    = xi.zone.NORG,
            seconds = 100,
            route   = '12',
            points  =
            {
                { x = -19.795, z = -13.058, wait = 6.3 },
                { x = -26.212, z = -34.709, wait = 9.2 },
            },
        },
        {
            name    = 'Shivivi',
            zone    = xi.zone.NORG,
            seconds = 110,
            route   = '12',
            points  =
            {
                { x = 48.345, z = 2.369,  wait = 6.1 },
                { x = 76.157, z = -9.745, wait = 6.4 },
            },
        },
        {
            name    = 'Deigoff',
            zone    = xi.zone.NORG,
            seconds = 100,
            route   = '12',
            points  =
            {
                { x = -17.648, z = 23.175, wait = 6.3  },
                { x = -0.834,  z = 33.366, wait = 12.2 },
            },
        },
        {
            name    = 'Laisrean',
            zone    = xi.zone.NORG,
            seconds = 80,
            route   = '14234', -- Passes the fourth stop on the way to the second.
            points  =
            {
                { x = -3.547, z = 21.651, wait = 15.3 },
                { x = 0.000,  z = 21.389, wait = 4.2  },
                { x = -0.379, z = 20.052, wait = 12.2 },
                { x = -2.251, z = 21.654, wait = 7.2  },
            },
        },
        {
            name    = 'pirate_1',
            zone    = xi.zone.NORG,
            seconds = 80,
            route   = '12345432',
            points  =
            {
                { x = -16.922, z = -28.715, wait = 6.2 },
                { x = -17.732, z = -28.989, wait = 6.2 },
                { x = -18.865, z = -28.059, wait = 6.2 },
                { x = -18.838, z = -26.681, wait = 6.2 },
                { x = -17.028, z = -25.639, wait = 6.2 },
            },
        },
        {
            name    = 'Bald_Aurochs',
            zone    = xi.zone.RABAO,
            seconds = 110,
            route   = '12345',
            points  =
            {
                { x = 9.343,  z = -64.403, wait = 4.2 },
                { x = 10.698, z = -76.171, wait = 4.2 },
                { x = 8.973,  z = -82.601, wait = 4.2 },
                { x = -1.666, z = -79.405, wait = 6.3 },
                { x = -2.386, z = -73.129, wait = 4.2 },
            },
        },
        {
            name    = 'Iron_Muscles',
            zone    = xi.zone.RABAO,
            seconds = 130,
            route   = '1234567',
            points  =
            {
                { x = -37.999, z = 93.404, wait = 4   },
                { x = -34.586, z = 92.395, wait = 4.3 },
                { x = -24.117, z = 98.863, wait = 6.4 },
                { x = -25.753, z = 90.349, wait = 4.5 },
                { x = -24.164, z = 83.717, wait = 4.4 },
                { x = -31.508, z = 83.290, wait = 4.2 },
                { x = -42.686, z = 89.524, wait = 4   },
            },
        },
        {
            name    = 'Yabehbeh',
            zone    = xi.zone.RABAO,
            seconds = 150,
            route   = '12345678',
            points  =
            {
                { x = 19.299, z = -13.748, wait = 12.4 },
                { x = 20.922, z = -14.281, wait = 2.1  },
                { x = 26.475, z = -10.882, wait = 5.3  },
                { x = 29.758, z = -3.327,  wait = 9.5  },
                { x = 24.072, z = -0.058,  wait = 3.3  },
                { x = 12.959, z = -6.366,  wait = 6.2  },
                { x = 11.901, z = -14.138, wait = 4.2  },
                { x = 15.458, z = -15.967, wait = 7.3  },
            },
        },
        {
            name    = 'Lulupp',
            zone    = xi.zone.KAZHAM,
            seconds = 30,
            route   = '12',
            points  =
            {
                { x = -26.567, z = -3.544,  wait = 5.3 },
                { x = -26.494, z = -17.409, wait = 5.2 },
            },
        },
        {
            name    = 'Lalapp',
            zone    = xi.zone.KAZHAM,
            seconds = 20,
            route   = '12',
            points  =
            {
                { x = -65.712, z = -95.579, wait = 5   },
                { x = -64.885, z = -96.929, wait = 3.7 },
            },
        },
        {
            name    = 'Thali_Mhobrum',
            zone    = xi.zone.KAZHAM,
            seconds = 30,
            route   = '12',
            points  =
            {
                { x = 47.224, z = -44.392, wait = 3.3 },
                { x = 53.530, z = -44.170 },
            },
        },
        {
            name    = 'Quelveuiat',
            zone    = xi.zone.TAVNAZIAN_SAFEHOLD,
            seconds = 100,
            route   = '12',
            points  =
            {
                { x = -3.177, z = -25.970, wait = 25.2 },
                { x = 2.783,  z = -25.896, wait = 25.2 },
            },
        },
    }

    for _, walker in ipairs(walkers) do
        it(string.format('walks %s along the route', walker.name), function()
            townsfolk.checkRoute(walker)
        end)
    end

    -- Stops with a single point, in the order the scripts list them.
    local wanderers =
    {
        {
            name  = 'rarab_1',
            stops =
            {
                { x = 99.602,  z = -102.022 },
                { x = 96.452,  z = -100.231 },
                { x = 102.684, z = -100.433 },
            },
        },
        {
            name  = 'rarab_2',
            stops =
            {
                { x = 103.182, z = -102.051 },
                { x = 95.923,  z = -101.755 },
                { x = 101.724, z = -104.611 },
                { x = 100.370, z = -101.878 },
            },
        },
        {
            name  = 'rarab_3',
            stops =
            {
                { x = 102.717, z = -102.371 },
                { x = 98.460,  z = -102.772 },
                { x = 100.370, z = -101.878 },
            },
        },
        {
            name  = 'Kukupp',
            stops =
            {
                { x = 46.417, z = -176.672 },
                { x = 44.089, z = -178.976 },
                { x = 40.132, z = -176.322 },
            },
        },
        {
            name  = 'Mumupp',
            stops =
            {
                { x = 92.853, z = -115.625 },
                { x = 93.222, z = -116.799 },
                { x = 96.145, z = -116.425 },
            },
        },
        {
            name  = 'Roropp',
            stops =
            {
                { x = 17.314, z = -110.064 },
                { x = 12.576, z = -113.211 },
                { x = 13.323, z = -102.821 },
                { x = 17.388, z = -99.219 },
            },
        },
        {
            name  = 'Nenepp',
            stops =
            {
                { x = 25.149, z = -182.746 },
                { x = 26.716, z = -183.499 },
                { x = 27.824, z = -183.392 },
                { x = 24.707, z = -181.891 },
            },
        },
    }

    for _, wanderer in ipairs(wanderers) do
        it(string.format('walks %s to the stop rolled', wanderer.name), function()
            local player = xi.test.world:spawnPlayer({ zone = xi.zone.KAZHAM })
            local npc    = player.entities:get(wanderer.name)
            local roll   = 1

            -- Every random pick returns the roll, within the range asked for.
            stub('math.randomInt', function(low, high)
                return math.min(roll, high or low)
            end)

            for index, stop in ipairs(wanderer.stops) do
                roll = index
                townsfolk.runFor(40)

                local distance = utils.distance(npc:getPos(), stop, true)
                assert(distance < 0.1, string.format('Is %.1f yalms from stop %d', distance, index))

                -- Rolling the same stop again turns the NPC to heading 0.
                assert(npc:getRotPos() == 0, string.format('Faced %d at stop %d', npc:getRotPos(), index))
            end
        end)
    end

    local trips =
    {
        { name = 'Roropp', points = { { x = 15.511, z = -112.292 }, { x = 13.605, z = -109.863 } } },
        { name = 'Nenepp', points = { { x = 28.652, z = -183.719 }, { x = 34.467, z = -183.475 } } },
    }

    for _, trip in ipairs(trips) do
        it(string.format('walks %s to both points of the two-point stop', trip.name), function()
            stub('math.randomInt', function(low, high)
                return math.min(5, high or low)
            end)

            local player  = xi.test.world:spawnPlayer({ zone = xi.zone.KAZHAM })
            local npc     = player.entities:get(trip.name)
            local visited = {}

            townsfolk.runFor(50, function()
                for index, point in ipairs(trip.points) do
                    visited[index] = visited[index] or utils.distance(npc:getPos(), point, true) < 0.1
                end
            end)

            assert(visited[1], 'Never reached the first point')
            assert(visited[2], 'Never reached the second point')
        end)
    end

    it('Coyah Neblahe turns between three headings', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.KAZHAM })
        local coyah  = player.entities:get('Coyah_Neblahe')
        local looks  = {}

        townsfolk.runFor(75, function()
            if looks[#looks] ~= coyah:getRotPos() then
                table.insert(looks, coyah:getRotPos())
            end
        end)

        local order = table.concat(looks, ' ')
        assert(#looks >= 4, string.format('Only looked %s', order))
        assert(string.find(string.rep('92 160 231 ', #looks), order, 1, true), string.format('Looked %s', order))
    end)

    it('Yohj Dukonlhy calls out the ferry and walks to meet it', function()
        local ID     = zones[xi.zone.NASHMAU]
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.NASHMAU })
        local yohj   = player.entities:moveTo('Yohj_Dukonlhy')

        local calls =
        {
            { hour = 4, message = ID.text.FERRY_ARRIVING,  x = 10.049, z = -103.451 },
            { hour = 7, message = ID.text.FERRY_DEPARTING, x = 12.082, z = -103.393 },
        }

        for _, call in ipairs(calls) do
            -- Jumping the clock sets off every call missed on the way, so clear those first.
            xi.test.world:setVanaTime(call.hour, 58)
            xi.test.world:tick(xi.tick.TIME)
            player.packets:clear()

            xi.test.world:setVanaTime(call.hour, 59)
            xi.test.world:tick(xi.tick.TIME)
            townsfolk.runFor(5)

            assert(packetReader.saidMessage(player, call.message), string.format('Did not say %d', call.message))
            assert(utils.distance(yohj:getPos(), call, true) < 0.1, string.format('Not at the spot for %d', call.message))
            assert(yohj:getRotPos() == 191, string.format('Faced %d', yohj:getRotPos()))
        end
    end)
end)
