-----------------------------------
-- Conflict (Ballista): dying in a match.
--
-- A match revives its own dead where they fell after a delay, or at the team camp when they take
-- the home point, and either way they rejoin after 30 seconds of preparations.
-----------------------------------

describe('Conflict (Ballista) death', function()
    ---@type CClientEntityPair
    local player

    -- Red Mage so MP is worth asserting on.
    local playerConfig =
    {
        zone  = xi.zone.JUGNER_FOREST,
        job   = xi.job.RDM,
        level = 75,
    }

    local function startMatch()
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

        return conflict
    end

    -- Brings a dead player back with an ordinary Raise, which the match leaves alone.
    local function acceptRaise(target)
        target:sendRaise(1)
        target.actions:acceptRaise()
        for _ = 1, 10 do
            if target:getHP() > 0 then
                return
            end

            xi.test.world:skipTime(1)
        end
    end

    before_each(function()
        player = xi.test.world:spawnPlayer(playerConfig)
    end)

    after_each(function()
        local zone = GetZone(xi.zone.JUGNER_FOREST)
        assert(zone, 'teardown: Jugner Forest should be loaded')

        -- Test characters reuse ids, and a later spawn would rejoin this case's match on zone-in.
        zone:initializeConflict({ length = xi.conflict.vanaTime.MINUTES_PER_DAY })
    end)

    -- A Raise is the one way back that keeps them, so a body still holds its petras.
    it('drops held petras at the revival, not at the death', function()
        startMatch()

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        entry:addPetras(4)
        assert(entry:getHeldPetras() == 4, 'setup: player should be holding 4 petras')

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)

        assert(entry:getHeldPetras() == 4, 'a body waiting on a Raise should still hold its petras')

        xi.test.world:skipTime(35)
        xi.test.world:tick(xi.tick.ZONE)

        assert(entry:getHeldPetras() == 0, 'the revival should take them')
    end)

    -- Being taken out ends your own breach, so a reraised player cannot score off it.
    it('clears the gate breach of the player who was taken out', function()
        startMatch()

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')

        entry:addGateBreach()
        assert(entry:hasGateBreach(), 'setup: the player should hold a Gate Breach')

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)

        assert(not entry:hasGateBreach(), 'a Gate Breach should not survive being taken out')
    end)

    it('revives the player where they fell after the delay', function()
        startMatch()

        -- Drained first, or the floor of half MP is met by MP never spent and proves nothing.
        player:setMP(0)
        player:setTP(3000)

        local fellX = player:getXPos()
        local fellZ = player:getZPos()

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:getHP() == 0, 'the player should still be dead immediately after dying')

        xi.test.world:skipTime(25)
        xi.test.world:tick(xi.tick.ZONE)
        assert(player:getHP() == 0, 'the revival should wait its full delay')

        xi.test.world:skipTime(10)
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:getHP() == player:getMaxHP(), 'the revival should restore full HP')
        assert(player:getMP() >= player:getMaxMP() / 2, 'MP should be restored to at least half')
        assert(player:getTP() <= 1500, string.format('at most half TP should survive, kept %d', player:getTP()))
        assert(math.abs(player:getXPos() - fellX) < 1 and math.abs(player:getZPos() - fellZ) < 1, 'the player should revive where they fell')
        assert(not player:hasStatusEffect(xi.effect.WEAKNESS), 'a revival in place should not weaken the player')
        assert(player:hasStatusEffect(xi.effect.PREPARATIONS), 'the revived player should be preparing')
        assert(player:hasStatusEffect(xi.effect.INVISIBLE), 'the revived player should be covered by Invisible')
    end)

    -- The death menu's home point sends the player to their camp, still in the match.
    it('takes the home point to the team camp without leaving the match', function()
        startMatch()

        local zoneInfo = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST)
        assert(zoneInfo, 'setup: Jugner Forest should carry Conflict zone data')

        local camp = zoneInfo.camps[1]

        player:setMP(0)
        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)

        player.actions:acceptHomepoint()

        assert(player:isPendingZone(), 'the home point should rezone the player')
        assert(
            math.abs(player:getXPos() - camp[1]) < 1 and
            math.abs(player:getZPos() - camp[3]) < 1,
            'the server should send the player to the team camp'
        )
        assert(player:getHP() == player:getMaxHP(), 'the camp should restore full HP')
        assert(player:getMP() == player:getMaxMP(), 'the camp should restore full MP')

        -- The test client can't follow a server-driven rezone, so it zones back in at the camp.
        player:gotoZone(xi.zone.JUGNER_FOREST, { x = camp[1], y = camp[2], z = camp[3] })

        assert(player:getConflictEntry(), 'the player should still be in the match')
    end)

    it('uses the ordinary home point while combat is off', function()
        local conflict = startMatch()
        conflict:setCombatEnabled(false)

        local camp = xi.conflict.getZoneInfo(xi.zone.JUGNER_FOREST).camps[1]

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)

        player.actions:acceptHomepoint()
        xi.test.world:tick(xi.tick.ZONE)

        local atCamp =
            player:getZoneID() == xi.zone.JUGNER_FOREST and
            math.abs(player:getXPos() - camp[1]) < 1 and
            math.abs(player:getZPos() - camp[3]) < 1

        assert(not atCamp, 'a home point with combat off should not go to the team camp')
    end)

    it('makes each later revival wait longer', function()
        startMatch()

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)
        xi.test.world:skipTime(35)
        xi.test.world:tick(xi.tick.ZONE)
        assert(player:getHP() > 0, 'setup: the first revival should have landed')

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)
        xi.test.world:skipTime(35)
        xi.test.world:tick(xi.tick.ZONE)
        assert(player:getHP() == 0, 'the second revival should wait longer than the first')

        xi.test.world:skipTime(15)
        xi.test.world:tick(xi.tick.ZONE)
        assert(player:getHP() > 0, 'the second revival should land after its longer delay')
    end)

    it('resets the revival delay at the camp', function()
        startMatch()

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)
        player.actions:acceptHomepoint()
        xi.test.world:tick(xi.tick.ZONE)
        player:gotoZone(xi.zone.JUGNER_FOREST)
        assert(player:getHP() > 0, 'setup: the camp should have revived the player')

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)
        xi.test.world:skipTime(35)
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:getHP() > 0, 'the camp should reset the revival delay')
    end)

    it('does not weaken a player who had a Raise offered', function()
        startMatch()

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)
        player:sendRaise(1)

        xi.test.world:skipTime(35)
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:getHP() > 0, 'setup: the player should have been revived')
        assert(not player:hasStatusEffect(xi.effect.WEAKNESS), 'a pending Raise should not weaken the revival')
    end)

    it('ends the preparations when the player leaves the match', function()
        startMatch()

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)
        xi.test.world:skipTime(35)
        xi.test.world:tick(xi.tick.ZONE)
        assert(player:hasStatusEffect(xi.effect.PREPARATIONS), 'setup: the player should be preparing')

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        entry:leave()

        assert(not player:hasStatusEffect(xi.effect.PREPARATIONS), 'preparations should not outlive the match')
    end)

    it('raises the dead and refills HP and MP at a round break', function()
        local conflict = startMatch()
        conflict:setPhase(1)

        player:setMP(0)
        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)

        conflict:setPhase(2)

        assert(player:getHP() > 0, 'the round break should raise the dead')
        assert(player:getHP() == player:getMaxHP(), 'the round break should restore full HP')
        assert(player:getMP() == player:getMaxMP(), 'the round break should restore full MP')
    end)

    it('gives the killer Gate Breach', function()
        local conflict = startMatch()

        local opponent = xi.test.world:spawnPlayer(playerConfig)
        conflict:addPlayer(opponent, 1)

        local killerEntry = opponent:getConflictEntry()
        assert(killerEntry, 'setup: the player should hold an entry')

        assert(not killerEntry:hasGateBreach(), 'setup: nobody should start with a Gate Breach')

        player:takeDamage(player:getMaxHP(), opponent)
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:isDead(), 'setup: the victim should have been killed')
        assert(killerEntry:hasGateBreach(), 'killing an opponent should open scoring for the killer')
    end)

    it('does not give Gate Breach for killing a teammate', function()
        local conflict = startMatch()

        local teammate = xi.test.world:spawnPlayer(playerConfig)
        conflict:addPlayer(teammate, 0)

        local killerEntry = teammate:getConflictEntry()
        assert(killerEntry, 'setup: the player should hold an entry')

        player:takeDamage(player:getMaxHP(), teammate)
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:isDead(), 'setup: the victim should have been killed')
        assert(not killerEntry:hasGateBreach(), 'a teammate kill should not open scoring')
    end)

    -- Dying resets allegiance so the corpse does not auto-homepoint.
    it('puts the player back on their team after a revival', function()
        startMatch()

        assert(player:isInConflict(), 'setup: a live participant should be fighting for a nation')

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)

        xi.test.world:skipTime(35)
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:getHP() > 0, 'setup: the player should have been revived')
        assert(player:isInConflict(), 'the revived player should be back on their team')
    end)

    -- Observed on retail: in a match, Weakness comes only from Raise (300 s) or Arise (180 s).
    it('revives a player who accepts a Raise where they fell, still holding petras', function()
        startMatch()

        local entry = player:getConflictEntry()
        assert(entry, 'setup: the player should hold an entry')
        entry:addPetras(2)

        local fellX = player:getXPos()
        local fellZ = player:getZPos()

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)

        acceptRaise(player)

        assert(player:getHP() > 0, 'the Raise did not revive the player')
        assert(math.abs(player:getXPos() - fellX) < 1 and math.abs(player:getZPos() - fellZ) < 1, 'the Raise should revive the player where they fell')
        assert(entry:getHeldPetras() == 2, 'a Raise should keep the petras')
        assert(player:hasStatusEffect(xi.effect.WEAKNESS), 'an accepted Raise should weaken the player')
    end)

    it('revives a player who died with Reraise up without weakening them', function()
        startMatch()

        player:addStatusEffect(xi.effect.RERAISE, { power = 1, duration = 3600, origin = player })

        player:setHP(0)
        xi.test.world:tick(xi.tick.ZONE)
        xi.test.world:skipTime(35)
        xi.test.world:tick(xi.tick.ZONE)

        assert(player:getHP() == player:getMaxHP(), 'the match revival should restore full HP')
        assert(not player:hasStatusEffect(xi.effect.WEAKNESS), 'a Reraise left pending should not weaken the match revival')
    end)

    it('costs no EXP to die in a match', function()
        -- An operator can switch EXP loss off, which would make this pass for the wrong reason.
        xi.test.world:setSetting('map.EXP_RETAIN', 0)
        xi.test.world:setSetting('map.EXP_LOSS_RATE', 1)
        xi.test.world:setSetting('map.EXP_LOSS_LEVEL', 31)

        startMatch()
        player:setCharVar('expLost', 0)

        player:die()
        xi.test.world:tickEntity(player)

        assert(player:isDead(), 'setup: the player should be dead')
        assert(player:getCharVar('expLost') == 0, 'a death in a match should not cost EXP')
    end)

    -- Not retail: a killer is paid for the same victim once per five minutes, so two players cannot farm each other.
    describe('kill points', function()
        local function spawnVictim(conflict)
            local victim = xi.test.world:spawnPlayer(playerConfig)
            conflict:addPlayer(victim, 1)

            return victim
        end

        local function kill(victim)
            victim:takeDamage(victim:getHP(), player)
            xi.test.world:tick(xi.tick.ZONE)
            assert(victim:isDead(), 'setup: the victim should have been killed')
        end

        -- Long enough for the victim's revival, which grows by 15 seconds each time.
        -- The raise leaves the death state a few seconds after the HP comes back, and the entry rearms
        -- its kill credit on the first tick after that.
        local function revive(victim)
            for _ = 1, 20 do
                if not victim:isDead() then
                    break
                end

                xi.test.world:skipTime(5)
                xi.test.world:tick(xi.tick.ZONE)
            end

            assert(not victim:isDead(), 'setup: the victim should have been revived')
            xi.test.world:tick(xi.tick.ZONE)
        end

        it('pays once for the same victim twice in the window, with Gate Breach both times', function()
            local conflict = startMatch()
            local victim   = spawnVictim(conflict)

            local entry = player:getConflictEntry()
            assert(entry, 'setup: the player should hold an entry')

            local before = entry:getPoints()
            kill(victim)
            local perKill = entry:getPoints() - before
            assert(perKill > 0, 'the first kill should pay')

            revive(victim)
            entry:removeGateBreach()

            local beforeSecond = entry:getPoints()
            kill(victim)

            assert(entry:getPoints() == beforeSecond, 'the same victim paid twice in five minutes')
            assert(entry:hasGateBreach(), 'the second kill should still give Gate Breach')
        end)

        it('pays for a different victim in the window', function()
            local conflict = startMatch()
            local first    = spawnVictim(conflict)
            local second   = spawnVictim(conflict)

            local entry = player:getConflictEntry()
            assert(entry, 'setup: the player should hold an entry')

            local before = entry:getPoints()
            kill(first)
            local perKill = entry:getPoints() - before
            assert(perKill > 0, 'setup: the first kill should pay')

            local beforeSecond = entry:getPoints()
            kill(second)

            assert(entry:getPoints() - beforeSecond == perKill, 'a different victim should pay in the window')
        end)

        it('pays for the same victim again after five minutes', function()
            local conflict = startMatch()
            local victim   = spawnVictim(conflict)

            local entry = player:getConflictEntry()
            assert(entry, 'setup: the player should hold an entry')

            local before = entry:getPoints()
            kill(victim)
            local perKill = entry:getPoints() - before
            assert(perKill > 0, 'setup: the first kill should pay')

            xi.test.world:skipTime(301)
            xi.test.world:tick(xi.tick.ZONE)
            revive(victim)

            local beforeSecond = entry:getPoints()
            kill(victim)

            assert(entry:getPoints() - beforeSecond == perKill, 'the same victim should pay again after five minutes')
        end)
    end)
end)
