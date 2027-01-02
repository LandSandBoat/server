-----------------------------------
-- The rafts from Palborough Mines to Zeruhn Mines.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')

describe('Palborough Mines raft', function()
    ---@type CClientEntityPair
    local player

    local docks =
    {
        { lever = '_3z2', pull = 3, stuck = 6, mustZone = '[dock1]mustZone', rider = xi.animation.ANIMATION_28, raft = { 130.7, -29.0, 13.6 }, gateway = { 132.0, -29.7, 16.3 }, landing = { -96.258, 68.492 }, arrival = 151 },
        { lever = '_3z3', pull = 5, stuck = 7, mustZone = '[dock2]mustZone', rider = xi.animation.ANIMATION_31, raft = { 131.8, -29.0, 24.1 }, gateway = { 132.7, -29.7, 26.4 }, landing = { -106.584, 68.444 }, arrival = 150 },
    }

    local function runFor(seconds)
        local finish = xi.test.world:getSteadyTime() + seconds
        while xi.test.world:getSteadyTime() < finish do
            xi.test.world:tick()
        end
    end

    local function expectAnimations(expected, message)
        for name, animation in pairs(expected) do
            assert(player.entities:get(name):getAnimation() == animation, string.format('%s: %s', name, message))
        end
    end

    -- The status the client last got for its own player.
    local function sentStatus()
        local status
        for _, packet in ipairs(player.packets:getIncoming()) do
            if packet.type == 0x037 then
                status = packet.data[0x30]
            end
        end

        return status
    end

    local function pullLever(dock)
        player.entities:gotoAndTrigger(docks[dock].lever)
        player.events:expect({ eventId = docks[dock].pull, finishOption = 1 })
    end

    local function standAt(position)
        player:setPos(unpack(position))
        xi.test.world:tick(xi.tick.TRIGGER_AREAS)
        player.packets:clear()
    end

    -- The zone keeps its rafts between tests, so let the last crossing finish, then swap them if needed.
    local function bringIn(dock)
        local lever = player.entities:get(docks[dock].lever)
        local other = player.entities:get(docks[3 - dock].lever)

        if
            lever:getAnimation() == xi.animation.OPEN_DOOR and
            other:getAnimation() == xi.animation.OPEN_DOOR
        then
            runFor(47)
        end

        if lever:getAnimation() == xi.animation.OPEN_DOOR then
            pullLever(3 - dock)
            standAt({ 131.9, -29.7, 20.0 }) -- on the dock, clear of both gateways
            runFor(47)
        end

        assert(lever:getAnimation() == xi.animation.CLOSE_DOOR, 'The raft is not in')
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.PALBOROUGH_MINES, level = 75 }) -- too strong for the mobs by the docks
    end)

    for index, dock in ipairs(docks) do
        it(string.format('carries a rider from %s to Zeruhn Mines', dock.lever), function()
            bringIn(index)
            pullLever(index)
            standAt(dock.raft)
            runFor(3.5)

            local start = packetReader.lastEventStart(player)
            assert(start.eventId == 1, string.format('Expected event 1, got %d', start.eventId))
            assert(start.params[0] == index - 1, 'Wrong raft in the event')
            assert(math.abs(start.params[3] - 0x100000000 + 29000) <= 1, string.format('Wrong height in the event: 0x%X', start.params[3]))
            assert(start.mode == 0x0C, string.format('Unexpected cutscene flags 0x%X', start.mode))
            player.events:expect({ eventId = 1, updates = { 112 }, finishOption = 112 })

            runFor(1)
            assert(sentStatus() == dock.rider, 'The client was not told to carry the player')

            player.packets:clear()
            runFor(11.5)
            assert(player:isInEvent(), 'The ride did not end')
            assert(sentStatus() == dock.rider, 'The last event stopped the client carrying the player')

            -- Only the player's own tick, to read what they are sent just before the zone change.
            player.packets:clear()
            player.events:finish(14, 0)
            xi.test.world:tickEntity(player)
            assert(sentStatus() == dock.rider, 'The client stopped carrying the player before the zone change')

            xi.test.world:tick()
            player:tick()

            assert(player:getZoneID() == xi.zone.ZERUHN_MINES, 'Did not reach Zeruhn Mines')
            assert(math.abs(player:getXPos() - dock.landing[1]) < 0.01 and math.abs(player:getZPos() - dock.landing[2]) < 0.01, 'Landed in the wrong place')
            assert(player:getCharVar(dock.mustZone) == 0, 'The finished ride was not cleared')
            player.events:expect({ eventId = dock.arrival, finishOption = 0 })
        end)

        it(string.format('lands a rider from %s in Zeruhn Mines when their client stops answering', dock.lever), function()
            bringIn(index)
            pullLever(index)
            standAt(dock.raft)
            runFor(3.5)
            player.events:expect({ eventId = 1, updates = { 112 }, finishOption = 112 })
            assert(player:getCharVar(dock.mustZone) == xi.zone.PALBOROUGH_MINES, 'The ride was not saved')

            -- Event 14 starts and is never answered.
            runFor(23)

            assert(player:getZoneID() == xi.zone.ZERUHN_MINES, 'Did not reach Zeruhn Mines')
            assert(math.abs(player:getXPos() - dock.landing[1]) < 0.01 and math.abs(player:getZPos() - dock.landing[2]) < 0.01, 'Landed in the wrong place')
            assert(player:getCharVar(dock.mustZone) == 0, 'The finished ride was not cleared')
            player.events:expect({ eventId = dock.arrival, finishOption = 0 })
        end)

        it(string.format('finishes the trip for a login in Palborough Mines with a ride from %s unfinished', dock.lever), function()
            local rider = xi.test.world:spawnPlayer({ zone = xi.zone.BASTOK_MINES })
            rider:setCharVar(dock.mustZone, xi.zone.PALBOROUGH_MINES)
            rider:gotoZone(xi.zone.PALBOROUGH_MINES)

            rider.events:expect({ eventId = 14, finishOption = 0 })
            assert(rider:getZoneID() == xi.zone.ZERUHN_MINES, 'Did not reach Zeruhn Mines')
            assert(math.abs(rider:getXPos() - dock.landing[1]) < 0.01 and math.abs(rider:getZPos() - dock.landing[2]) < 0.01, 'Landed in the wrong place')
            rider.events:expect({ eventId = dock.arrival, finishOption = 0 })
        end)

        it(string.format('moves a player out of the gateway by %s', dock.lever), function()
            bringIn(index)
            pullLever(index)
            standAt(dock.gateway)
            runFor(3.5)

            player.events:expect({ eventId = 15, finishOption = 0 })
            runFor(13)
            assert(not player:isInEvent(), 'Took a player who was not aboard')
            assert(player:getZoneID() == xi.zone.PALBOROUGH_MINES, 'Left with the raft')
        end)
    end

    it('leaves behind a player the client says is not aboard', function()
        bringIn(1)
        pullLever(1)
        standAt(docks[1].raft)
        runFor(3.5)
        player.events:expect({ eventId = 1, updates = { 113 }, finishOption = 113 })

        runFor(13)
        assert(player:getAnimation() == xi.animation.NONE, 'Carried a player who was not aboard')
        assert(not player:isInEvent(), 'Took a player who was not aboard')
        assert(player:getCharVar(docks[1].mustZone) == 0, 'Saved a ride for a player who was not aboard')
    end)

    it('leaves a login alone when no ride is unfinished', function()
        player.events:expectNotInEvent()
        assert(player:getZoneID() == xi.zone.PALBOROUGH_MINES, 'The player was moved')
    end)

    -- The client puts a despawned raft back at its berth.
    it('keeps both rafts loaded through a whole crossing', function()
        local rafts = { [player.entities:get('_3zb'):getID()] = '_3zb', [player.entities:get('_3zc'):getID()] = '_3zc' }

        bringIn(1)
        pullLever(1)
        standAt({ 131.9, -29.7, 20.0 })
        runFor(47)

        for _, packet in ipairs(player.packets:getIncoming()) do
            if packet.type == 0x00E then
                local raft = rafts[packetReader.readU32(packet.data, 0x04)]
                assert(not raft or bit.band(packet.data[0x0A], 0x20) == 0, string.format('%s was despawned', raft or ''))
            end
        end

        for _, name in pairs(rafts) do
            assert(player.entities:get(name):getStatus() == xi.status.NORMAL, string.format('%s is hidden', name))
        end
    end)

    it('lets a player target only the lever whose raft is in', function()
        for index, dock in ipairs(docks) do
            local lever = player.entities:get(dock.lever)
            local other = player.entities:get(docks[3 - index].lever)

            bringIn(index)
            assert(not lever:getUntargetable(), string.format('%s cannot be targeted', dock.lever))
            assert(other:getUntargetable(), string.format('%s can be targeted with its raft away', docks[3 - index].lever))

            pullLever(index)
            assert(lever:getUntargetable() and other:getUntargetable(), 'A lever can be targeted mid-crossing')
        end
    end)

    it('swaps the rafts and jams both levers until the other is in', function()
        bringIn(1)
        pullLever(1)
        expectAnimations({ _3z2 = xi.animation.OPEN_DOOR, _3z1 = xi.animation.CLOSE_DOOR }, 'The dock did not close')

        for _, dock in ipairs(docks) do
            player.entities:gotoAndTrigger(dock.lever)
            player.events:expect({ eventId = dock.stuck, finishOption = 0 })
        end

        runFor(12)
        expectAnimations({ _3zx = xi.animation.OPEN_DOOR, _3zc = xi.animation.ANIMATION_26 }, 'The raft did not leave')

        runFor(13)
        expectAnimations({ _3zx = xi.animation.CLOSE_DOOR }, 'The tunnel did not shut behind the raft')

        runFor(7)
        expectAnimations({ _3zy = xi.animation.OPEN_DOOR, _3zb = xi.animation.ANIMATION_30 }, 'The other raft did not come in')

        runFor(15)
        expectAnimations({ _3zy = xi.animation.CLOSE_DOOR }, 'The other tunnel did not shut')
        expectAnimations({ _3z3 = xi.animation.CLOSE_DOOR, _3z0 = xi.animation.OPEN_DOOR }, 'The other dock did not open')
        expectAnimations({ _3z2 = xi.animation.OPEN_DOOR, _3z1 = xi.animation.CLOSE_DOOR }, 'The first dock opened again')
    end)
end)
