-----------------------------------
-- Ambient behaviour of Bastok's townsfolk.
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

describe('Bastok townsfolk', function()
    -- Seconds is one lap plus the longest stop, so every stop is seen from start to end.
    local walkers =
    {
        {
            name    = 'Subodh',
            zone    = xi.zone.ZERUHN_MINES,
            seconds = 140,
            stops   =
            {
                { x = 19.110, z = -158.396, rotation = 1,   wait = 31 },
                { x = 15.971, z = -137.205, rotation = 235, wait = 8  },
            },
        },
        {
            name    = 'Tomasa',
            zone    = xi.zone.METALWORKS,
            seconds = 65,
            stops   =
            {
                { x = -13.796, z = -19.127, rotation = 126, wait = 8 },
                { x = -12.339, z = -29.710, rotation = 3,   wait = 8 },
            },
        },
        {
            name    = 'Melloa',
            zone    = xi.zone.PORT_BASTOK,
            seconds = 65,
            stops   =
            {
                { x = -161.454, z = -0.954, rotation = 218, wait = 10 },
                { x = -168.236, z = 4.670,  rotation = 245, wait = 10 },
            },
        },
        {
            name    = 'Hilda',
            zone    = xi.zone.PORT_BASTOK,
            seconds = 420,
            stops   =
            {
                { x = -155.438, z = 18.663, rotation = 123, wait = 153 },
                { x = -162.547, z = 12.438, rotation = 217, wait = 33  },
            },
        },
    }

    for _, walker in ipairs(walkers) do
        it(string.format('walks %s between stops, turning at each', walker.name), function()
            local player  = xi.test.world:spawnPlayer({ zone = walker.zone })
            local npc     = player.entities:get(walker.name)
            local arrived = {}
            local longest = { 0, 0 }
            local turned  = { false, false }

            runFor(walker.seconds, function(now)
                local pos = npc:getPos()
                for index, stop in ipairs(walker.stops) do
                    -- A walker stops within a tenth of a yalm of its point.
                    if math.abs(pos.x - stop.x) < 0.1 and math.abs(pos.z - stop.z) < 0.1 then
                        arrived[index] = arrived[index] or now
                        turned[index]  = turned[index] or npc:getRotPos() == stop.rotation
                    elseif arrived[index] then
                        longest[index] = math.max(longest[index], now - arrived[index])
                        arrived[index] = nil
                    end
                end
            end)

            for index, stop in ipairs(walker.stops) do
                assert(turned[index], string.format('Never faced %d at stop %d', stop.rotation, index))
                assert(math.abs(longest[index] - stop.wait) <= 1, string.format('Stood %.1f seconds at stop %d, expected about %d', longest[index], index, stop.wait))
            end
        end)
    end

    -- The value at an offset of each packet of a type the NPC sent over the given time.
    local function sentBy(player, npc, packetType, seconds, read)
        player.packets:clear()
        runFor(seconds)

        local values = {}
        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == packetType and
                packetReader.readU32(packet.data, 0x04) == npc:getID()
            then
                table.insert(values, read(packet.data))
            end
        end

        return values
    end

    local gestures =
    {
        { name = 'Nangst',       zone = xi.zone.BASTOK_MINES, interval = 10 },
        { name = 'Smoke_Breath', zone = xi.zone.ZERUHN_MINES, interval = 20 },
    }

    for _, gesture in ipairs(gestures) do
        it(string.format('%s gestures every %d seconds', gesture.name, gesture.interval), function()
            local player = xi.test.world:spawnPlayer({ zone = gesture.zone })
            local npc    = player.entities:moveTo(gesture.name)

            local motions = sentBy(player, npc, 0x038, gesture.interval * 3 + 5, function(data)
                return packetReader.readU32(data, 0x0C)
            end)

            assert(#motions >= 2 and #motions <= 4, string.format('Got %d gestures', #motions))

            for _, motion in ipairs(motions) do
                assert(motion == 0x30736F67, string.format('Expected gos0, got 0x%08X', motion))
            end
        end)
    end

    it('Shamarhaan cheers and laughs in turn', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.BASTOK_MARKETS })
        local npc    = player.entities:moveTo('Shamarhaan')

        local emotes = sentBy(player, npc, 0x05A, 36, function(data)
            return packetReader.readU16(data, 0x10)
        end)

        assert(#emotes >= 3 and #emotes <= 5, string.format('Got %d emotes', #emotes))

        for index, emote in ipairs(emotes) do
            assert(emote == xi.emote.CHEER or emote == xi.emote.LAUGH, string.format('Unexpected emote %d', emote))
            assert(emote ~= emotes[index - 1], 'The same emote came twice in a row')
        end
    end)

    local posed =
    {
        { name = 'Styi_Palneh', event = 200 },
        { name = 'Dalba',       event = 260 },
    }

    for _, poser in ipairs(posed) do
        it(string.format('%s drops the pose during an event', poser.name), function()
            local player = xi.test.world:spawnPlayer({ zone = xi.zone.PORT_BASTOK })
            local npc    = player.entities:gotoAndTrigger(poser.name)

            assert(player:isInEvent(), 'No event started')
            assert(npc:getAnimation() == xi.animation.NONE, 'Kept the pose during the event')

            player.events:expect({ eventId = poser.event, finishOption = 0 })
            assert(npc:getAnimation() == xi.animation.ANIMATION_34, 'Did not return to the pose')
        end)
    end
end)
