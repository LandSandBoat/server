-----------------------------------
-- Conflict (Ballista): Garrison stands down in a zone while a match is underway.
-----------------------------------
local packetReader = require('scripts.tests.helpers.packet_reader')
-----------------------------------

describe('Conflict (Ballista) and Garrison', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.JUGNER_FOREST, job = xi.job.WAR, level = 75 })
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    -- The client holds the Garrison cutscene open as long as it likes, so a match can begin first.
    it('refuses to start Garrison when the cutscene ends during a match', function()
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')

        local start = stub('xi.garrison.start')
        player:setLocalVar('GARRISON_NPC', zones[xi.zone.JUGNER_FOREST].npc.OVERSEER_BASE)

        -- The Garrison confirmation cutscene for the player's nation starts Garrison before the match.
        local garrisonEvent = 32753 + player:getNation()
        xi.garrison.onEventFinish(player, garrisonEvent, 0)
        start:called(1)

        conflict:setState(xi.conflictState.ACTIVE)
        assert(xi.conflict.isMatchUnderway(zone), 'setup: the match should be underway')

        xi.garrison.onEventFinish(player, garrisonEvent, 0)
        start:called(1)
    end)

    it('turns away a trade to the Overseer during a match and keeps the item', function()
        xi.test.world:setSetting('main.ENABLE_GARRISON', true)

        -- The outpost and its Overseer only stand while their nation holds the region.
        xi.test.world:setRegionOwner(xi.region.NORVALLEN, xi.nation.SANDORIA)
        player:setNation(xi.nation.SANDORIA)

        -- Garrison zone data outlives the case, and a Garrison still running would answer first.
        xi.garrison.zoneData[xi.zone.JUGNER_FOREST].isRunning = false

        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        local conflict = zone:getConflict()
        assert(conflict, 'setup: the zone should be running a match')
        conflict:setState(xi.conflictState.ACTIVE)

        player:addItem(xi.item.JADE_CRYPTEX)
        player.packets:clear()

        player.actions:tradeNpc('Chaplion_RK', { xi.item.JADE_CRYPTEX })

        local refusal = zones[xi.zone.JUGNER_FOREST].text.GARRISON_BASE + 41
        local refused = false
        for _, packet in ipairs(player.packets:getIncoming()) do
            if
                packet.type == 0x036 and
                bit.band(packetReader.readU16(packet.data, 0x0A), 0x7FFF) == refusal
            then
                refused = true
            end
        end

        assert(refused, 'the Overseer did not give the match refusal')
        assert(not player:isInEvent(), 'the Garrison cutscene started during a match')
        assert(player:hasItem(xi.item.JADE_CRYPTEX), 'the refused trade took the Cryptex')
    end)
end)
