-----------------------------------
-- Trust out of combat HP/MP recovery
-----------------------------------
-- From retail captures: 15s after a fight, a Trust recovers 1/33 of its max HP and MP every 10s.
-- From 45s, it recovers 1/20 every 3s. Both run on grids that start when the Trust is summoned.
-- The schedule starts over after every fight.

describe('Trust recovery', function()
    local player
    local trust
    local mob
    local spawnedAt

    -- The harness clock moves in steps of a little over one second, so a tick lands up to one step late.
    local tolerance = 1.5

    -- Advances the clock until the Trust recovers MP, and returns the time and the HP and MP gained.
    local function nextRecovery()
        local hp = trust:getHP()
        local mp = trust:getMP()
        for _ = 1, 40 do
            xi.test.world:skipTime(1)
            if trust:getMP() > mp then
                return xi.test.world:getSteadyTime(), trust:getHP() - hp, trust:getMP() - mp
            end
        end

        assert(false, 'Kupipi did not recover MP within 40 steps')
    end

    -- Fights and kills the rabbit, and returns the time Kupipi left combat.
    local function fight()
        player:setCharVar('TrustEngageType', 1)
        mob:respawn()
        mob:clearPath()
        player.entities:moveTo(mob:getID())
        mob:updateClaim(player)
        mob:updateEnmity(player)
        player.actions:engage(mob)
        for _ = 1, 3 do
            xi.test.world:skipTime(1)
        end

        assert(trust:isEngaged(), 'precondition: Kupipi engaged the rabbit')

        player:claimAndKillMob(mob)
        while trust:isEngaged() do
            xi.test.world:skipTime(1)
        end

        trust:setHP(1)
        trust:setMP(0)

        return xi.test.world:getSteadyTime()
    end

    local function assertOnGrid(time, interval, what)
        local offset = (time - spawnedAt) % interval
        assert(offset < tolerance, string.format('%s came %.1fs after a %ds grid point from the summon', what, offset, interval))
    end

    local function assertGains(hpGain, mpGain, divisor, what)
        local hpWant = math.floor(trust:getMaxHP() / divisor)
        local mpWant = math.floor(trust:getMaxMP() / divisor)
        assert(hpGain == hpWant, string.format('%s restored %d HP, expected %d', what, hpGain, hpWant))
        assert(mpGain == mpWant, string.format('%s restored %d MP, expected %d', what, mpGain, mpWant))
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.WAR, level = 75 })
        player:spawnTrust(xi.magic.spell.KUPIPI)
        spawnedAt = xi.test.world:getSteadyTime()
        xi.test.world:skipTime(1)
        trust = player:getPartyWithTrusts()[2]
        assert(trust and trust:isTrust(), 'precondition: Kupipi was summoned')

        -- Auto Regen would add to every tick
        trust:setMod(xi.mod.REGEN, 0)

        mob = player.entities:get('Wild_Rabbit')
    end)

    it('recovers 1/33 every 10 seconds from 15 seconds after a fight', function()
        local leftAt = fight()

        local first, hpGain, mpGain = nextRecovery()
        assert(first - leftAt >= 15 - tolerance and first - leftAt < 25 + tolerance, string.format('first recovery came %.1fs after the fight', first - leftAt))
        assertOnGrid(first, 10, 'first recovery')
        assertGains(hpGain, mpGain, 33, 'first recovery')

        local second
        second, hpGain, mpGain = nextRecovery()
        assert(math.abs(second - first - 10) < tolerance, string.format('second recovery came %.1fs after the first', second - first))
        assertGains(hpGain, mpGain, 33, 'second recovery')
    end)

    it('recovers 1/20 every 3 seconds from 45 seconds after a fight', function()
        local leftAt = fight()

        local time, hpGain, mpGain = nextRecovery()
        while time - leftAt < 45 - tolerance do
            assert(mpGain == math.floor(trust:getMaxMP() / 33), string.format('recovery %.1fs after the fight was not a slow tick', time - leftAt))
            time, hpGain, mpGain = nextRecovery()
        end

        assert(time - leftAt < 48 + tolerance, string.format('fast recovery started %.1fs after the fight', time - leftAt))
        assertOnGrid(time, 3, 'first fast recovery')
        assertGains(hpGain, mpGain, 20, 'first fast recovery')

        local next
        next, hpGain, mpGain = nextRecovery()
        assert(math.abs(next - time - 3) < tolerance, string.format('second fast recovery came %.1fs after the first', next - time))
        assertGains(hpGain, mpGain, 20, 'second fast recovery')
    end)

    it('restarts the recovery schedule after a fight', function()
        local leftAt = fight()

        local time, hpGain, mpGain = nextRecovery()
        while time - leftAt < 45 - tolerance do
            time, hpGain, mpGain = nextRecovery()
        end

        assertGains(hpGain, mpGain, 20, 'precondition: fast recovery')

        leftAt = fight()

        time, hpGain, mpGain = nextRecovery()
        assert(time - leftAt >= 15 - tolerance, string.format('first recovery came %.1fs after the second fight', time - leftAt))
        assertGains(hpGain, mpGain, 33, 'first recovery after the second fight')
    end)
end)
