local mobMoves = require('scripts.tests.helpers.mob_moves')

describe('Ix\'Aern', function()
    local mnkId = zones[xi.zone.GRAND_PALACE_OF_HUXZOI].mob.IXAERN_MNK

    ---@type CClientEntityPair
    local player
    local ixaern

    local function waitTicks(count)
        for _ = 1, count do
            xi.test.world:tick()
        end
    end

    -- Checks how long it waits between its attack rounds, on average.
    local function expectAttackGap(mob, seconds, expected)
        local first
        local last
        local rounds = 0
        mob:addListener('ATTACK', 'TEST_IXAERN_ROUNDS', function()
            last   = xi.test.world:getSteadyTime()
            first  = first or last
            rounds = rounds + 1
        end)

        local stopAt = xi.test.world:getSteadyTime() + seconds
        while xi.test.world:getSteadyTime() < stopAt do
            waitTicks(1)
        end

        mob:removeListener('TEST_IXAERN_ROUNDS')
        assert(rounds > 4, string.format('only attacked %d times', rounds))
        local gap = (last - first) / (rounds - 1)
        assert(math.abs(gap - expected) < 0.2, string.format('attacks %.2f seconds apart, expected %.2f', gap, expected))
    end

    local function pop(mobId)
        ixaern = player.entities:get(mobId)
        SpawnMob(mobId)
        player.entities:moveTo(ixaern)
        ixaern:updateEnmity(player)
        waitTicks(3)
    end

    local function fade()
        DespawnMob(ixaern:getID())
        waitTicks(15)
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        player:gotoZone(xi.zone.THE_GARDEN_OF_RUHMET)
        player:setUnkillable(true)

        -- Makes skipTime() move it too.
        local clockOffset = GetSystemTime() - xi.test.world:getSteadyTime()
        stub('GetSystemTime', function()
            return math.floor(clockOffset + xi.test.world:getSteadyTime())
        end)
    end)

    after_each(function()
        ixaern:setMobAbilityEnabled(true)
        ixaern:setMagicCastingEnabled(true)
        fade()
    end)

    it('(MNK) readies Sideswipe for 0.8 seconds', function()
        player:gotoZone(xi.zone.GRAND_PALACE_OF_HUXZOI)
        player:setUnkillable(true)
        pop(mnkId)
        local seconds = mobMoves.getReadySeconds(ixaern, xi.mobSkill.SIDESWIPE)
        assert(seconds >= 0.8 and seconds < 1.3, string.format('readied it for %.1f seconds', seconds))
    end)

    it('(MNK) takes 30 percent less magic damage', function()
        player:gotoZone(xi.zone.GRAND_PALACE_OF_HUXZOI)
        player:setUnkillable(true)
        pop(mnkId)
        local taken = xi.combat.damage.calculateDamageAdjustment(ixaern, false, true, false, false)
        assert(math.abs(taken - 0.7) < 0.001, string.format('takes %.2f of magic damage', taken))
    end)

    it('(MNK) uses Hundred Fists when a helper is below 60 percent HP, and then all three put on bracelets', function()
        player:gotoZone(xi.zone.GRAND_PALACE_OF_HUXZOI)
        player:setUnkillable(true)
        pop(mnkId)
        local helpers = {}
        for i = 1, 2 do
            helpers[i] = player.entities:get(mnkId + i)
            SpawnMob(mnkId + i)
            helpers[i]:setPos(player:getXPos() + i, player:getYPos(), player:getZPos())
            helpers[i]:setMagicCastingEnabled(false)
            helpers[i]:setMobAbilityEnabled(false)
            helpers[i]:updateEnmity(player)
        end

        ixaern:setMobAbilityEnabled(false)
        expectAttackGap(ixaern, 40, 4)
        ixaern.assert.no:hasEffect(xi.effect.HUNDRED_FISTS)
        helpers[1]:setHP(math.ceil(helpers[1]:getMaxHP() * 0.61))
        waitTicks(5)
        ixaern.assert.no:hasEffect(xi.effect.HUNDRED_FISTS)

        helpers[1]:setHP(math.ceil(helpers[1]:getMaxHP() * 0.55))
        waitTicks(15)
        ixaern.assert:hasEffect(xi.effect.HUNDRED_FISTS)
        assert(helpers[1]:getAnimationSub() ~= 2, 'a helper has its bracelets on early')

        -- The helpers put them on at once, but it waits for Hundred Fists to be over.
        local attack = ixaern:getStat(xi.mod.ATT)
        helpers[1]:setHP(math.ceil(helpers[1]:getMaxHP() * 0.45))
        waitTicks(3)
        helpers[1]:setHP(helpers[1]:getMaxHP())
        for i = 1, 2 do
            assert(helpers[i]:getAnimationSub() == 2, string.format('helper %d has no bracelets on', i))
            expectAttackGap(helpers[i], 15, 2)
        end

        assert(ixaern:getAnimationSub() == 1, 'it put its bracelets on during Hundred Fists')
        xi.test.world:skipTime(20)
        waitTicks(3)
        ixaern.assert.no:hasEffect(xi.effect.HUNDRED_FISTS)
        assert(ixaern:getAnimationSub() == 2, 'it has no bracelets on')
        assert(ixaern:getStat(xi.mod.ATT) == attack + 200, string.format('its attack went from %d to %d', attack, ixaern:getStat(xi.mod.ATT)))
        expectAttackGap(ixaern, 20, 2)

        for i = 1, 2 do
            helpers[i]:setMagicCastingEnabled(true)
            helpers[i]:setMobAbilityEnabled(true)
        end
    end)
end)
