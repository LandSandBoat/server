-----------------------------------
-- Conflict (Ballista): rook data and the engine hooks that read it.
--
-- The engine asks Lua which rooks a match uses and when their gates should stand open, because
-- both answers are per-zone data rather than engine state.
-----------------------------------

describe('Conflict (Ballista) rooks', function()
    ---@type CClientEntityPair
    local player

    local function startMatch()
        local zone = player:getZone()
        assert(zone, 'setup: the player should be in a zone')

        zone:initializeConflict({
            team1  = xi.allegiance.SAN_DORIA,
            team2  = xi.allegiance.BASTOK,
            length = xi.conflict.vanaTime.MINUTES_PER_DAY,
        })

        return zone:getConflict()
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({
            zone  = xi.zone.JUGNER_FOREST,
            job   = xi.job.WAR,
            level = 75,
        })
    end)

    it('resolves zone info for every Ballista zone', function()
        for _, zoneId in ipairs({ xi.zone.JUGNER_FOREST, xi.zone.PASHHOW_MARSHLANDS, xi.zone.MERIPHATAUD_MOUNTAINS }) do
            local zoneInfo = xi.conflict.getZoneInfo(zoneId)

            assert(zoneInfo, string.format('no conflict zone info for zone %d', zoneId))
            assert(#zoneInfo.rookAlternates > 0, string.format('zone %d has no rook spots', zoneId))
            assert(#zoneInfo.camps == 2, string.format('zone %d should have one camp per team', zoneId))
        end
    end)

    -- The post is read off the Herald its npcs.yaml spawns, so it needs the zone loaded.
    it('takes the Herald post from the spawned Herald', function()
        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        local herald   = xi.conflict.getHeraldEntity(player:getZone())

        assert(zoneInfo and zoneInfo.herald, 'Jugner Forest has no Herald post')
        assert(herald, 'setup: Jugner Forest should spawn a Herald')
        assert(zoneInfo.herald.pos.x == herald:getXPos(), 'the post is not where the Herald stands')
        assert(zoneInfo.herald.pos.z == herald:getZPos(), 'the post is not where the Herald stands')
    end)

    it('returns the requested number of rook ids', function()
        local conflict = startMatch()

        local rooks = xi.conflict.getRookIds(conflict, 2)
        assert(#rooks == 2, string.format('expected 2 rook ids, got %d', #rooks))

        local entities = xi.conflict.getRookEntities(conflict:getZone())
        assert(rooks[1] == entities[1]:getID(), 'first rook id does not match the resolved entity')
        assert(rooks[2] == entities[2]:getID(), 'second rook id does not match the resolved entity')
    end)

    it('asks for no more rooks than the zone has standing', function()
        local conflict = startMatch()

        -- The cap is the number of rook entities in the zone, which is not the same number as the
        -- position sets in zoneinfo. Asserting against the entities is what this actually bounds.
        local entities = xi.conflict.getRookEntities(conflict:getZone())
        local rooks    = xi.conflict.getRookIds(conflict, #entities + 5)

        assert(#rooks == #entities, 'should not invent rooks the zone does not have')
    end)

    it('opens and closes the rook gates', function()
        local conflict = startMatch()

        conflict:configureGameSetup(6, 1)

        local rook = xi.conflict.getRookEntities(conflict:getZone())[1]
        assert(rook, 'the first Jugner Forest rook could not be resolved by name')

        xi.conflict.updateRookState(conflict, true)
        assert(rook:getAnimation() == xi.conflict.rookAnimation.OPEN, 'the rook gate should be open')

        xi.conflict.updateRookState(conflict, false)
        assert(rook:getAnimation() == xi.conflict.rookAnimation.CLOSED, 'the rook gate should be closed')
    end)

    it('refuses a throw from an invisible player', function()
        local conflict = startMatch()
        conflict:configureGameSetup(6, 1)
        conflict:addPlayer(player, 0)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        entry:addPetras(1)
        entry:addGateBreach()

        local rook = xi.conflict.getRookEntities(conflict:getZone())[1]
        assert(rook, 'setup: the first Jugner Forest rook should resolve')
        player:setPos(rook:getXPos(), rook:getYPos(), rook:getZPos())

        player:addStatusEffect(xi.effect.INVISIBLE, { tick = 10, duration = 300, origin = player })
        xi.conflict.rook.onTrigger(player, rook)
        assert(not player:isInEvent(), 'an invisible player should not throw')

        player:delStatusEffect(xi.effect.INVISIBLE)
        xi.conflict.rook.onTrigger(player, rook)
        assert(player:isInEvent(), 'setup: a visible player should be able to throw')
    end)

    -- A throw set up and standing beside the first rook, ready for the event to open.
    local function readyThrow(conflict)
        conflict:configureGameSetup(6, 1)
        conflict:addPlayer(player, 0)
        conflict:setState(xi.conflictState.ACTIVE)
        conflict:setCombatEnabled(true)
        xi.conflict.setRookVisibility(conflict, true)

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        entry:addPetras(2)
        entry:addGateBreach()

        local rook = xi.conflict.getRookEntities(conflict:getZone())[1]
        assert(rook, 'setup: the first Jugner Forest rook should resolve')
        player:setPos(rook:getXPos(), rook:getYPos(), rook:getZPos())

        xi.conflict.rook.onTrigger(player, rook)
        assert(player:isInEvent(), 'setup: the throw should open its event')

        return entry, rook
    end

    it('scores the held petras when the throw lands', function()
        local conflict = startMatch()
        local entry, rook = readyThrow(conflict)
        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        xi.conflict.rook.onEventFinish(player, zoneInfo.events.ROOK_THROW, 0, rook)

        local score1 = conflict:getTeamScores()
        assert(score1 == 2, string.format('the team scored %d', score1))
        assert(entry:getHeldPetras() == 0, 'the thrown petras are still held')
    end)

    -- The client closes the event when it likes, so the throw is checked again as it lands.
    it('throws nothing once the match has stopped mid-throw', function()
        local conflict = startMatch()
        local entry, rook = readyThrow(conflict)
        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        conflict:setCombatEnabled(false)
        xi.conflict.rook.onEventFinish(player, zoneInfo.events.ROOK_THROW, 0, rook)

        local score1 = conflict:getTeamScores()
        assert(score1 == 0, string.format('the team scored %d', score1))
        assert(entry:getHeldPetras() == 2, 'the petras were spent without scoring')
    end)

    it('throws nothing once the player has walked out of range mid-throw', function()
        local conflict = startMatch()
        local entry, rook = readyThrow(conflict)
        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        player:setPos(rook:getXPos() + 20, rook:getYPos(), rook:getZPos())
        xi.conflict.rook.onEventFinish(player, zoneInfo.events.ROOK_THROW, 0, rook)

        local score1 = conflict:getTeamScores()
        assert(score1 == 0, string.format('the team scored %d', score1))
        assert(entry:getHeldPetras() == 2, 'the petras were spent without scoring')
    end)
end)
