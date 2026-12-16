-----------------------------------
-- sleep_at_night mixin
-- Jnun sleep 6:00 to 17:59, a window that does not cross midnight.
-- Wild Karakul sleep 20:00 to 5:59, a window that does.
-----------------------------------

local asleep = 1
local awake  = 0

-- ROAM_TICK fires at most every 3 seconds.
local function roam(mob)
    for _ = 1, 3 do
        xi.test.world:skipTime(5)
        xi.test.world:tickEntity(mob)
    end
end

describe('sleep_at_night', function()
    ---@type CClientEntityPair
    local player

    describe('Jnun', function()
        ---@type CTestEntity
        local mob

        before_each(function()
            player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE })
            mob    = player.entities:get('Jnun')
        end)

        it('sleeps when spawned during the day', function()
            xi.test.world:setVanaTime(12, 0)
            mob:respawn()
            assert(mob:getAnimationSub() == asleep, 'Jnun spawned awake during the day')
        end)

        it('is awake when spawned at night', function()
            xi.test.world:setVanaTime(20, 0)
            mob:respawn()
            assert(mob:getAnimationSub() == awake, 'Jnun spawned asleep at night')
        end)

        it('wakes up at nightfall', function()
            xi.test.world:setVanaTime(12, 0)
            mob:respawn()
            assert(mob:getAnimationSub() == asleep, 'precondition: Jnun is asleep')

            xi.test.world:setVanaTime(18, 0)
            roam(mob)
            assert(mob:getAnimationSub() == awake, 'Jnun did not wake up at 18:00')
        end)

        it('falls asleep at daybreak', function()
            xi.test.world:setVanaTime(20, 0)
            mob:respawn()
            assert(mob:getAnimationSub() == awake, 'precondition: Jnun is awake')

            xi.test.world:setVanaTime(6, 0)
            roam(mob)
            assert(mob:getAnimationSub() == asleep, 'Jnun did not fall asleep at 6:00')
        end)
    end)

    describe('Wild Karakul', function()
        ---@type CTestEntity
        local mob

        before_each(function()
            player = xi.test.world:spawnPlayer({ zone = xi.zone.CAEDARVA_MIRE })
            mob    = player.entities:get('Wild_Karakul')
        end)

        it('sleeps when spawned after midnight', function()
            xi.test.world:setVanaTime(2, 0)
            mob:respawn()
            assert(mob:getAnimationSub() == asleep, 'Wild Karakul spawned awake after midnight')
        end)

        it('is awake when spawned during the day', function()
            xi.test.world:setVanaTime(12, 0)
            mob:respawn()
            assert(mob:getAnimationSub() == awake, 'Wild Karakul spawned asleep during the day')
        end)
    end)
end)
