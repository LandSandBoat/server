-----------------------------------
-- Conflict (Ballista): game hints for players holding the Ballista Earring.
--
-- A hint comes when the first petra lands in the pouch, a second after a score, and with a new Gate
-- Breach. Nothing repeats them and nothing else triggers them.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

describe('Conflict (Ballista) hints', function()
    ---@type CClientEntityPair
    local player

    -- Seats the player in a running match. The earring is read when combat starts.
    local function startMatch(withEarring)
        if withEarring then
            player:addKeyItem(xi.keyItem.BALLISTA_EARRING)
        end

        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        conflict:addPlayer(player, 0)
        conflict:setState(xi.conflictState.PREPARING)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        return entry
    end

    local function sawMessage(messageId)
        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == 0x02A and
                bit.band(packetReader.readU16(packet.data, 0x1A), 0x7FFF) == messageId
            then
                return true
            end
        end

        return false
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    it('gives no hint when combat starts', function()
        local hints = spy('xi.conflict.showGameHint')

        startMatch(true)
        xi.test.world:skipTime(5)
        xi.test.world:tick(xi.tick.ZONE)

        hints:called(0)
    end)

    it('hints at once when the first petra lands in the pouch', function()
        local entry = startMatch(true)
        local hints = spy('xi.conflict.showGameHint')

        entry:addPetras(1)
        hints:called(1)

        entry:addPetras(1)
        hints:called(1)
    end)

    it('hints once, a second after a score, and never repeats', function()
        local entry = startMatch(true)
        entry:addPetras(2)

        local hints = spy('xi.conflict.showGameHint')

        assert(entry:scorePetras() > 0, 'setup: the petras should have scored')
        hints:called(0)

        xi.test.world:skipTime(2)
        xi.test.world:tick(xi.tick.ZONE)
        hints:called(1)

        xi.test.world:skipTime(600)
        xi.test.world:tick(xi.tick.ZONE)
        hints:called(1)
    end)

    it('gives no hints without the earring', function()
        local entry = startMatch(false)
        local hints = spy('xi.conflict.showGameHint')

        entry:addPetras(2)
        entry:scorePetras()
        xi.test.world:skipTime(2)
        xi.test.world:tick(xi.tick.ZONE)

        hints:called(0)
    end)

    it('tells an earring holder to throw petras on gaining Gate Breach', function()
        local entry    = startMatch(true)
        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        player.packets:clear()
        entry:addGateBreach()

        assert(sawMessage(zoneInfo.text.THROW_PETRAS_INTO_ROOK), 'no rook hint came with the Gate Breach')
    end)

    it('gives no Gate Breach hint without the earring', function()
        local entry    = startMatch(false)
        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        player.packets:clear()
        entry:addGateBreach()

        assert(not sawMessage(zoneInfo.text.THROW_PETRAS_INTO_ROOK), 'a player without the earring got the rook hint')
    end)
end)
