local ID = zones[xi.zone.HAZHALM_TESTING_GROUNDS]

describe('Einherjar moves', function()
    it('Growing Logi only self-destructs at full size', function()
        local systemTime = GetSystemTime()
        stub('GetSystemTime', function()
            return systemTime
        end)

        -- Self-Destruct is the last move of its list
        stub('utils.randomEntry', function(entries)
            return entries[#entries]
        end)

        -- skipTime() does not move GetSystemTime()
        ---@param seconds integer
        local function run(seconds)
            for _ = 1, seconds do
                systemTime = systemTime + 1
                xi.test.world:skipTime(1)
                xi.test.world:tick()
            end
        end

        local player = xi.test.world:spawnPlayer({ zone = xi.zone.HAZHALM_TESTING_GROUNDS, level = 75 })
        player:setUnkillable(true)
        player:setPos(-519, -66, 160, 0)

        local logi = GetMobByID(ID.mob.LOGI_GROW[1])
        assert(logi, 'precondition: the mob should exist')

        -- The chamber tests can leave it spawned
        DespawnMob(ID.mob.LOGI_GROW[1])
        run(5)
        logi:setSpawn(-519, -66, 158, 0)
        logi:spawn()
        logi:setMod(xi.mod.REGAIN, 1000)
        logi:updateEnmity(player)
        assert(logi:getAnimationSub() == 4, 'it should spawn at its smallest size')

        local uses = {}
        logi:addListener('WEAPONSKILL_STATE_ENTER', 'RECORD_MOVES', function(_, skillId)
            uses[skillId] = true
        end)

        run(60)
        assert(uses[xi.mobSkill.BERSERK_BOMB_BIG], 'it should use Berserk while small')
        assert(not uses[xi.mobSkill.SELF_DESTRUCT_BOMB_BIG], 'it should not self-destruct while small')
        assert(logi:getAnimationSub() == 4, 'it should not grow at full HP')

        logi:setMobAbilityEnabled(false)
        logi:setHP(logi:getMaxHP() * 0.5)
        run(3)
        assert(logi:getAnimationSub() == 5, 'it should grow one size at a time')

        run(20)
        assert(logi:getAnimationSub() == 7, 'it should reach full size')

        logi:setMobAbilityEnabled(true)
        run(60)
        assert(uses[xi.mobSkill.SELF_DESTRUCT_BOMB_BIG], 'it should self-destruct at full size')
        logi:removeListener('RECORD_MOVES')
    end)
end)
