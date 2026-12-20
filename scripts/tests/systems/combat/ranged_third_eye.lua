-----------------------------------
-- TEST: Third Eye anticipates auto ranged attacks (CBattleEntity::OnRangedAttack)
--
-- Fomor Rangers use the player ranged attack, not the RANGED_ATTACK mobskill,
-- so they previously bypassed Third Eye.
-----------------------------------
describe('Ranged attack vs Third Eye', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    local shotMessage

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.LUFAISE_MEADOWS, job = xi.job.SAM, level = 75 })
        player:setUnkillable(true)

        mob = player.entities:get(zones[xi.zone.LUFAISE_MEADOWS].mob.FOMOR_RANGER[1])
        mob:respawn()
        mob.assert:isAlive()
        assert(mob:isRangedAttackEnabled(), 'setup: Fomor Ranger should use the auto ranged attack')

        -- Only the auto ranged attack should act on the player.
        mob:setMobMod(xi.mobMod.NO_MOVE, 1)
        mob:clearPath()
        mob:setMagicCastingEnabled(false)
        mob:setMobAbilityEnabled(false)
        mob:setMod(xi.mod.RACC, 1000)

        -- Stand outside melee range but inside ranged range, with a clear shot.
        local pos       = mob:getPos()
        local clearShot = false
        for _, offset in ipairs({ { -8, 0 }, { 8, 0 }, { 0, -8 }, { 0, 8 } }) do
            player:setPos(pos.x + offset[1], pos.y, pos.z + offset[2], 0)
            if mob:canSee(player) then
                clearShot = true
                break
            end
        end

        assert(clearShot, 'setup: no clear eight-yalm shot for the Fomor Ranger')

        shotMessage = nil
        mob:addListener('RANGE_STATE_EXIT', 'TEST_RANGED_THIRD_EYE', function(_, target, action)
            if not target or shotMessage ~= nil then
                return
            end

            -- The 95% hit rate cap still lets a shot miss, and a miss leaves Third Eye up.
            local message = action:getMsg(target:getID())
            if message ~= xi.msg.basic.RANGED_ATTACK_MISS then
                shotMessage = message
            end
        end)
    end)

    -- Other files share these Fomors.
    after_each(function()
        mob:removeListener('TEST_RANGED_THIRD_EYE')
        mob:setMobMod(xi.mobMod.NO_MOVE, 0)
        mob:setMagicCastingEnabled(true)
        mob:setMobAbilityEnabled(true)
        mob:setMod(xi.mod.RACC, 0)
        mob:respawn()
    end)

    local function waitForShot()
        mob:addEnmity(player, 100, 100)
        mob:engage(player:getTargID())

        for _ = 1, 10 do
            xi.test.world:tickEntity(mob)
            xi.test.world:skipTime(2)
            if shotMessage ~= nil then
                return
            end
        end

        assert(false, 'Fomor Ranger never fired its ranged attack')
    end

    it('is anticipated by Third Eye', function()
        player:addStatusEffect(xi.effect.THIRD_EYE, { duration = 30, origin = player })
        waitForShot()

        assert(shotMessage == xi.msg.basic.TARGET_ANTICIPATES, string.format('expected the shot to be anticipated, got message %s', tostring(shotMessage)))
        player.assert.no:hasEffect(xi.effect.THIRD_EYE)
    end)

    it('hits normally without Third Eye', function()
        waitForShot()

        assert(
            shotMessage == xi.msg.basic.RANGED_ATTACK_HIT or shotMessage == xi.msg.basic.RANGED_ATTACK_CRIT,
            string.format('expected the shot to hit, got message %s', tostring(shotMessage))
        )
    end)
end)
