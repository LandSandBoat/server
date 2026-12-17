-----------------------------------
-- Trust out of combat HP/MP recovery
-----------------------------------
-- Recovery ticks come faster the longer a Trust stays out of combat.
-- On retail the schedule starts over after every fight.

describe('Trust recovery', function()
    local player
    local trust
    local mob

    -- Advances the clock one second at a time until the Trust recovers MP,
    -- and returns the time it did.
    local function nextRecovery()
        local mp = trust:getMP()
        for _ = 1, 30 do
            xi.test.world:skipTime(1)
            if trust:getMP() > mp then
                return xi.test.world:getSteadyTime()
            end
        end

        assert(false, 'Kupipi did not recover MP within 30 seconds')
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.WAR, level = 75 })
        player:spawnTrust(xi.magic.spell.KUPIPI)
        xi.test.world:skipTime(1)
        trust = player:getPartyWithTrusts()[2]
        assert(trust and trust:isTrust(), 'precondition: Kupipi was summoned')

        mob = player.entities:get('Wild_Rabbit')
        mob:respawn()
        mob:clearPath()
        player.entities:moveTo(mob:getID())
    end)

    it('restarts the recovery schedule after a fight', function()
        trust:setMP(0)
        local last = nextRecovery()
        local gap  = 0
        for _ = 1, 4 do
            local now = nextRecovery()
            gap       = now - last
            last      = now
        end

        assert(gap < 10, string.format('precondition: Kupipi reached the fast interval, last gap was %d seconds', gap))

        player:setCharVar('TrustEngageType', 1)
        mob:updateClaim(player)
        mob:updateEnmity(player)
        player.actions:engage(mob)
        for _ = 1, 3 do
            xi.test.world:skipTime(1)
        end

        assert(trust:isEngaged(), 'precondition: Kupipi engaged the rabbit')

        trust:setMP(0)
        local killedAt = xi.test.world:getSteadyTime()
        player:claimAndKillMob(mob)

        local first = nextRecovery()
        assert(not trust:isEngaged(), 'precondition: Kupipi left combat')
        local second = nextRecovery()

        assert(first - killedAt >= 15, string.format('first recovery came %d seconds after the fight', first - killedAt))
        assert(second - first >= 10, string.format('second recovery came %d seconds after the first', second - first))
    end)
end)
