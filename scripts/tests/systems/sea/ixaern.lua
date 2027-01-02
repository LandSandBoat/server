local mobMoves = require('scripts.tests.helpers.mob_moves')

describe('Ix\'Aern', function()
    local mnkId = zones[xi.zone.GRAND_PALACE_OF_HUXZOI].mob.IXAERN_MNK
    local drkId = zones[xi.zone.THE_GARDEN_OF_RUHMET].mob.IXAERN_DRK
    local drgId = zones[xi.zone.THE_GARDEN_OF_RUHMET].mob.IXAERN_DRG

    ---@type CClientEntityPair
    local player
    local ixaern
    local moves
    local spells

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
        moves  = 0
        spells = 0
        SpawnMob(mobId)
        player.entities:moveTo(ixaern)
        ixaern:addListener('WEAPONSKILL_USE', 'TEST_IXAERN_MOVES', function(_, _, skill)
            if skill:getID() ~= xi.mobSkill.BLOOD_WEAPON_1 then
                moves = moves + 1
            end
        end)

        ixaern:addListener('MAGIC_START', 'TEST_IXAERN_SPELLS', function()
            spells = spells + 1
        end)

        ixaern:updateEnmity(player)
        waitTicks(3)
    end

    -- It finishes a move or spell first.
    local function waitForBloodWeapon()
        for _ = 1, 60 do
            if ixaern:hasStatusEffect(xi.effect.BLOOD_WEAPON) then
                break
            end

            waitTicks(1)
        end

        ixaern.assert:hasEffect(xi.effect.BLOOD_WEAPON)
    end

    local function expectMovesAndSpells()
        moves  = 0
        spells = 0
        ixaern:setTP(3000)
        for _ = 1, 150 do
            if moves > 0 and spells > 0 then
                break
            end

            waitTicks(1)
        end

        assert(moves > 0, 'used no moves')
        assert(spells > 0, 'cast no spells')
    end

    local function fade()
        ixaern:removeListener('TEST_IXAERN_MOVES')
        ixaern:removeListener('TEST_IXAERN_SPELLS')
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

    it('(DRK) is back to normal after an earlier one vanished during Blood Weapon', function()
        pop(drkId)
        ixaern:setLocalVar('bloodWeaponTime', 0)
        waitForBloodWeapon()
        fade()

        pop(drkId)
        expectMovesAndSpells()

        ixaern:setMobAbilityEnabled(false)
        ixaern:setMagicCastingEnabled(false)
        waitTicks(15)
        ixaern.assert.no:hasEffect(xi.effect.BLOOD_WEAPON)
        expectAttackGap(ixaern, 40, 4)
        assert(ixaern:getMobMod(xi.mobMod.BASE_DAMAGE_MULTIPLIER) == 0, 'still hits harder')
    end)

    it('(DRK) uses Blood Weapon on a timer at full HP, and only attacks during it', function()
        pop(drkId)
        local magicCool = ixaern:getMobMod(xi.mobMod.MAGIC_COOL)
        local nextAt    = ixaern:getLocalVar('bloodWeaponTime')
        local wait      = nextAt - GetSystemTime()
        assert(wait > 110 and wait <= 155, string.format('the first one is %d seconds away', wait))

        for _ = 1, 2 do
            -- It casts all the time, so that a spell would show during Blood Weapon.
            ixaern:setMobMod(xi.mobMod.MAGIC_COOL, 4)
            xi.test.world:skipTime(nextAt - GetSystemTime() - 5)
            waitTicks(5)
            ixaern.assert.no:hasEffect(xi.effect.BLOOD_WEAPON)
            waitForBloodWeapon()
            nextAt = ixaern:getLocalVar('bloodWeaponTime')
            wait   = nextAt - GetSystemTime()
            assert(wait > 130 and wait <= 210, string.format('the next one is %d seconds away', wait))
            assert(ixaern:getMobMod(xi.mobMod.BASE_DAMAGE_MULTIPLIER) == 150, 'does not hit harder')
            ixaern:setTP(3000)
            moves  = 0
            spells = 0
            expectAttackGap(ixaern, 20, 3)
            ixaern:setMobMod(xi.mobMod.MAGIC_COOL, magicCool)
            assert(moves == 0, string.format('used %d moves during Blood Weapon', moves))
            assert(spells == 0, string.format('cast %d spells during Blood Weapon', spells))

            xi.test.world:skipTime(15)
            waitTicks(2)
            ixaern.assert.no:hasEffect(xi.effect.BLOOD_WEAPON)
            expectMovesAndSpells()
        end
    end)

    it('(DRK) gets up on someone who is still there', function()
        -- Anything but a 10 brings it back.
        stub('math.randomInt', function(low)
            return low
        end)

        pop(drkId)
        local healer = xi.test.world:spawnPlayer({ job = xi.job.WHM, level = 75 })
        healer:gotoZone(xi.zone.THE_GARDEN_OF_RUHMET, player:getPos())
        healer:setUnkillable(true)
        player.actions:inviteToParty(healer)
        healer.actions:acceptPartyInvite()
        waitTicks(2)

        ixaern:updateClaim(player)
        ixaern:setHP(0)
        waitTicks(2)
        player:gotoZone(xi.zone.ALTAIEU)
        waitTicks(35)
        ixaern.assert:isAlive()
        local target = ixaern:getTarget()
        assert(target and target:getID() == healer:getID(), 'it is not fighting the healer')
    end)

    it('(DRG) takes its bracelets out 64 to 80 seconds into the fight', function()
        pop(drgId)
        xi.test.world:skipTime(58)
        waitTicks(3)
        assert(ixaern:getAnimationSub() ~= 2, 'took its bracelets out early')
        xi.test.world:skipTime(22)
        waitTicks(3)
        assert(ixaern:getAnimationSub() == 2, 'did not take its bracelets out')
    end)

    it('(DRG) attacks faster with its bracelets out, until they go away or it stops fighting', function()
        pop(drgId)
        ixaern:setMobAbilityEnabled(false)
        expectAttackGap(ixaern, 40, 3.67)

        ixaern:setLocalVar('braceletTimer', 0)
        waitTicks(2)
        expectAttackGap(ixaern, 28, 2.68)
        assert(ixaern:getAnimationSub() == 2, 'put its bracelets away early')
        xi.test.world:skipTime(4)
        waitTicks(2)
        assert(ixaern:getAnimationSub() == 1, 'kept its bracelets out')
        expectAttackGap(ixaern, 40, 3.67)

        ixaern:setLocalVar('braceletTimer', 0)
        waitTicks(2)
        assert(ixaern:getAnimationSub() == 2, 'did not take its bracelets out')
        ixaern:disengage()
        waitTicks(3)
        ixaern.assert:hasModifier(xi.mod.DELAYP, 0)
        ixaern.assert:hasModifier(xi.mod.ATTP, 0)
    end)
end)
