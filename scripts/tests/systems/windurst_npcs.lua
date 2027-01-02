-----------------------------------
-- Ambient behaviour of Windurst's townsfolk.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')

-- Runs the server tick by tick, so NPCs walk at their real pace.
local function runFor(seconds, onTick)
    local finish = xi.test.world:getSteadyTime() + seconds
    while xi.test.world:getSteadyTime() < finish do
        xi.test.world:tick()

        if onTick then
            onTick(xi.test.world:getSteadyTime())
        end
    end
end

describe('Windurst townsfolk', function()
    -- Seconds is at least one lap plus the longest stop.
    local walkers =
    {
        {
            name    = 'Eugie',
            zone    = xi.zone.PORT_WINDURST,
            seconds = 60,
            points  =
            {
                { x = -6.238, z = 65.630 },
                { x = -6.312, z = 81.380 },
            },
        },
        {
            name    = 'Kinono',
            zone    = xi.zone.HEAVENS_TOWER,
            seconds = 40,
            points  =
            {
                { x = 9.220,  z = -11.300 },
                { x = 13.140, z = -5.880  },
            },
        },
        {
            name    = 'Machichi',
            zone    = xi.zone.PORT_WINDURST,
            seconds = 70,
            points  =
            {
                { x = -106.567, z = 169.822, rotation = 110, wait = 4.4 },
                { x = -113.700, z = 178.268, wait = 3.7 },
            },
        },
        {
            name    = 'Chuqui-Chanqui',
            zone    = xi.zone.HEAVENS_TOWER,
            seconds = 50,
            points  =
            {
                { x = -18.800, z = -7.050 },
                { x = -21.262, z = 0.276, wait = 2 },
            },
        },
        {
            name    = 'Komomo',
            zone    = xi.zone.WINDURST_WALLS,
            seconds = 30,
            points  =
            {
                { x = -186.102, z = 151.227, rotation = 100, wait = 5.2 },
            },
        },
        {
            name    = 'Dhakih',
            zone    = xi.zone.WINDURST_WOODS,
            seconds = 80,
            points  =
            {
                { x = -4.010, z = 79.261, rotation = 143, wait = 10.3 },
                { x = 3.596,  z = 78.553, rotation = 248, wait = 18.7 },
            },
        },
    }

    for _, walker in ipairs(walkers) do
        it(string.format('walks %s along the route', walker.name), function()
            local player  = xi.test.world:spawnPlayer({ zone = walker.zone })
            local npc     = player.entities:get(walker.name)
            local arrived = {}
            local reached = {}
            local turned  = {}
            local longest = {}

            runFor(walker.seconds, function(now)
                local pos = npc:getPos()
                for index, point in ipairs(walker.points) do
                    -- An NPC that does not stop can walk 0.3 yalms past the point within a tick.
                    if utils.distance(pos, point, true) < (point.wait and 0.1 or 0.35) then
                        reached[index] = true
                        arrived[index] = arrived[index] or now
                        turned[index]  = turned[index] or (point.rotation and math.abs(npc:getRotPos() - point.rotation) <= 1)
                    elseif arrived[index] then
                        longest[index] = math.max(longest[index] or 0, now - arrived[index])
                        arrived[index] = nil
                    end
                end
            end)

            for index, point in ipairs(walker.points) do
                assert(reached[index], string.format('Never reached point %d', index))

                if point.rotation then
                    assert(turned[index], string.format('Never faced %d at point %d', point.rotation, index))
                end

                if point.wait then
                    assert(math.abs((longest[index] or 0) - point.wait) <= 1, string.format('Stood %.1f seconds at point %d, expected about %.1f', longest[index] or 0, index, point.wait))
                end
            end
        end)
    end

    local turners =
    {
        { name = 'Ten_of_Hearts', zone = xi.zone.WINDURST_WATERS, headings = { 107, 47  } },
        { name = 'Bulolo',        zone = xi.zone.WINDURST_WATERS, headings = { 97,  250 } },
        { name = 'Luuh_Koplehn',  zone = xi.zone.WINDURST_WALLS,  headings = { 137, 119 } },
        { name = 'Pakeke',        zone = xi.zone.WINDURST_WALLS,  headings = { 230, 130 } },
        { name = 'Mosusu',        zone = xi.zone.PORT_WINDURST,   headings = { 129, 46  } },
    }

    for _, turner in ipairs(turners) do
        it(string.format('turns %s between two headings without moving', turner.name), function()
            local player = xi.test.world:spawnPlayer({ zone = turner.zone })
            local npc    = player.entities:get(turner.name)
            local start  = npc:getPos()
            local seen   = {}

            runFor(25, function()
                assert(utils.distance(npc:getPos(), start, true) < 0.1, 'Moved off the spot')
                seen[npc:getRotPos()] = true
            end)

            for _, heading in ipairs(turner.headings) do
                assert(seen[heading], string.format('Never faced %d', heading))
            end
        end)
    end

    local wanderers =
    {
        {
            name  = 'Naih_Arihmepp',
            stops =
            {
                { x = -63.660, z = 204.874 },
                { x = -67.755, z = 192.724, rotation = 93 },
                { x = -69.092, z = 184.991 },
            },
        },
        {
            name  = 'Migi_Centa',
            stops =
            {
                { x = 47.213, z = 20.012 },
                { x = 52.357, z = 31.661 },
                { x = 59.035, z = 32.812, rotation = 125 },
            },
        },
        {
            name  = 'Suhie-Kaihie',
            stops =
            {
                { x = -151.199, z = 149.671 },
                { x = -156.332, z = 149.692, rotation = 209 },
                { x = -166.101, z = 149.860, rotation = 162 },
            },
        },
    }

    for _, wanderer in ipairs(wanderers) do
        it(string.format('sends %s to each of three stops', wanderer.name), function()
            local player    = xi.test.world:spawnPlayer({ zone = xi.zone.WINDURST_WALLS })
            local npc       = player.entities:get(wanderer.name)
            local randomInt = stub('math.randomInt', 1)

            for index, stop in ipairs(wanderer.stops) do
                -- Always pick this stop. Once there, picking it again turns the NPC to 0.
                randomInt:returnValue(index)
                local turned = stop.rotation == nil
                local reset  = false

                runFor(60, function()
                    if utils.distance(npc:getPos(), stop, true) < 0.1 then
                        turned = turned or npc:getRotPos() == stop.rotation
                        reset  = reset or npc:getRotPos() == 0
                    end
                end)

                assert(utils.distance(npc:getPos(), stop, true) < 0.1, string.format('Not standing at stop %d', index))
                assert(turned, string.format('Never faced %d at stop %d', stop.rotation or 0, index))
                assert(reset, string.format('Never turned to 0 at stop %d', index))
            end
        end)
    end

    it('Chomomo watches Juna Moshal walk past', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WINDURST_WALLS })
        local npc    = player.entities:get('Chomomo')
        local lowest = 255
        local top    = 0

        runFor(40, function()
            lowest = math.min(lowest, npc:getRotPos())
            top    = math.max(top, npc:getRotPos())
        end)

        -- The headings of the two ends of Juna Moshal's walk.
        assert(math.abs(lowest - 58) <= 3, string.format('Lowest heading was %d', lowest))
        assert(math.abs(top - 106) <= 3, string.format('Highest heading was %d', top))
    end)

    it('Rabiri-Tabiri chases Janta-Jonta', function()
        local player     = xi.test.world:spawnPlayer({ zone = xi.zone.WINDURST_WATERS })
        local rabiri     = player.entities:get('Rabiri-Tabiri')
        local janta      = player.entities:get('Janta-Jonta')
        local lastRabiri = rabiri:getPos()
        local lastJanta  = janta:getPos()
        local standing   = false -- A run already under way at the start is not counted.
        local target     = nil
        local arrivals   = 0

        runFor(60, function()
            local pos   = rabiri:getPos()
            local moved = pos.x ~= lastRabiri.x or pos.z ~= lastRabiri.z

            if moved and standing then
                target = lastJanta
            elseif not moved and target then
                -- A tick or two of Janta-Jonta's run separates the two readings.
                local distance = utils.distance(pos, target, true)
                assert(distance < 1.5, string.format('Stopped %.2f yalms from where Janta-Jonta was', distance))
                arrivals = arrivals + 1
                target   = nil
            end

            standing   = not moved
            lastRabiri = pos
            lastJanta  = janta:getPos()
        end)

        assert(arrivals >= 3, string.format('Only %d runs in a minute', arrivals))
    end)

    it('Jatan-Paratan and Yuli Yaam take turns posing', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WINDURST_WATERS })
        local jatan  = player.entities:get('Jatan-Paratan')
        local yuli   = player.entities:get('Yuli_Yaam')
        local zone   = player:getZone()

        local shifts =
        {
            { hour = 5,  jatan = xi.animation.ANIMATION_34, yuli = xi.animation.NONE         },
            { hour = 6,  jatan = xi.animation.NONE,         yuli = xi.animation.ANIMATION_34 },
            { hour = 17, jatan = xi.animation.NONE,         yuli = xi.animation.ANIMATION_34 },
            { hour = 18, jatan = xi.animation.ANIMATION_34, yuli = xi.animation.NONE         },
        }

        local vanadielHour = stub('VanadielHour', 0)

        jatan:setLocalVar('stopped', 0)
        yuli:setLocalVar('stopped', 0)

        for _, shift in ipairs(shifts) do
            vanadielHour:returnValue(shift.hour)
            xi.zones.Windurst_Waters.Zone.onGameHour(zone)

            assert(jatan:getAnimation() == shift.jatan, string.format('Wrong pose for Jatan-Paratan at %d:00', shift.hour))
            assert(yuli:getAnimation() == shift.yuli, string.format('Wrong pose for Yuli Yaam at %d:00', shift.hour))
        end
    end)

    it('Jatan-Paratan and Yuli Yaam stop performing once someone talks to them outside their shift', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WINDURST_WATERS })
        local zone   = player:getZone()

        local performers =
        {
            { name = 'Jatan-Paratan', onShift = 18, offShift = 6,  eventId = 610 },
            { name = 'Yuli_Yaam',     onShift = 6,  offShift = 18, eventId = 612 },
        }

        local vanadielHour = stub('VanadielHour', 0)

        for _, performer in ipairs(performers) do
            local npc = player.entities:get(performer.name)
            npc:setLocalVar('stopped', 0)

            vanadielHour:returnValue(performer.onShift)
            player.entities:gotoAndTrigger(performer.name)
            xi.zones.Windurst_Waters.Zone.onGameHour(zone)
            assert(npc:getAnimation() == xi.animation.ANIMATION_34, string.format('%s stopped after a talk during the shift', performer.name))

            vanadielHour:returnValue(performer.offShift)
            player.entities:gotoAndTrigger(performer.name, { eventId = performer.eventId })

            vanadielHour:returnValue(performer.onShift)
            xi.zones.Windurst_Waters.Zone.onGameHour(zone)
            assert(npc:getAnimation() == xi.animation.NONE, string.format('%s still performs after a talk outside the shift', performer.name))
        end
    end)

    it('Jatan-Paratan and Yuli Yaam change what they say at 6:00 and 18:00', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.WINDURST_WATERS })
        local ID     = zones[xi.zone.WINDURST_WATERS]

        local talks =
        {
            { hour = 5,  name = 'Jatan-Paratan', text    = ID.text.JATAN_PARATAN_NIGHT_DIALOG },
            { hour = 6,  name = 'Jatan-Paratan', eventId = 610                                },
            { hour = 17, name = 'Jatan-Paratan', eventId = 610                                },
            { hour = 18, name = 'Jatan-Paratan', text    = ID.text.JATAN_PARATAN_NIGHT_DIALOG },
            { hour = 5,  name = 'Yuli_Yaam',     eventId = 612                                },
            { hour = 6,  name = 'Yuli_Yaam',     text    = ID.text.YULI_YAAM_DAY_DIALOG       },
            { hour = 17, name = 'Yuli_Yaam',     text    = ID.text.YULI_YAAM_DAY_DIALOG       },
            { hour = 18, name = 'Yuli_Yaam',     eventId = 612                                },
        }

        local vanadielHour = stub('VanadielHour', 0)

        for _, talk in ipairs(talks) do
            vanadielHour:returnValue(talk.hour)
            player.packets:clear()

            if talk.eventId then
                player.entities:gotoAndTrigger(talk.name, { eventId = talk.eventId })
            else
                player.entities:gotoAndTrigger(talk.name)
                assert(packetReader.saidMessage(player, talk.text), string.format('%s said nothing at %d:00', talk.name, talk.hour))
                assert(not player:isInEvent(), string.format('%s started an event at %d:00', talk.name, talk.hour))
            end
        end
    end)

    it('Satata casts every 12 seconds', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.PORT_WINDURST })
        local npc    = player.entities:moveTo('Satata')

        player.packets:clear()
        runFor(40)

        local casts = 0
        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == 0x038 and
                packetReader.readU32(packet.data, 0x04) == npc:getID() and
                packetReader.readU32(packet.data, 0x0C) == 0x6B626163 -- cabk
            then
                casts = casts + 1
            end
        end

        assert(casts >= 2 and casts <= 4, string.format('Got %d casts', casts))
    end)
end)
