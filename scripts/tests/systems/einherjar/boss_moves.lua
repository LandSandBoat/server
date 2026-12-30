local ID = zones[xi.zone.HAZHALM_TESTING_GROUNDS]

describe('Einherjar boss moves', function()
    ---@type CClientEntityPair
    local player

    ---@param seconds integer
    local function run(seconds)
        for _ = 1, seconds do
            xi.test.world:skipTime(1)
            xi.test.world:tick()
        end
    end

    ---@param mobId integer
    ---@return CBaseEntity
    local function engageBoss(mobId)
        local mob = GetMobByID(mobId)
        assert(mob, 'precondition: boss should exist')
        mob:setSpawn(-519, -66, 158, 0)
        mob:spawn()
        player:setPos(-518, -66, 158, 0)
        player:setUnkillable(true)
        mob:setMod(xi.mod.REGAIN, 0)
        mob:setAutoAttackEnabled(false)
        mob:updateEnmity(player)
        run(2)

        return mob
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.HAZHALM_TESTING_GROUNDS, level = 75 })
    end)

    after_each(function()
        DespawnMob(ID.mob.GORGIMERA)
        DespawnMob(ID.mob.HAKENMANN)
        run(5)
    end)

    it('Gorgimera raises folded wings again after about 3 minutes', function()
        local systemTime = GetSystemTime()
        stub('GetSystemTime', function()
            return systemTime
        end)

        local gorgimera = engageBoss(ID.mob.GORGIMERA)
        gorgimera:setMobAbilityEnabled(false)
        gorgimera:setAnimationSub(1)
        run(2)

        systemTime = systemTime + 150
        run(2)
        assert(gorgimera:getAnimationSub() == 1, 'the wings should still be folded')

        systemTime = systemTime + 70
        run(2)
        assert(gorgimera:getAnimationSub() == 0, 'the wings should be up again')
    end)

    describe('Hakenmann', function()
        local used

        ---@param roll integer
        ---@param skillId integer
        local function useMove(roll, skillId)
            stub('math.randomInt', roll)
            local hakenmann = engageBoss(ID.mob.HAKENMANN)
            used = {}
            hakenmann:addListener('WEAPONSKILL_STATE_EXIT', 'TEST_MOVES', function(_, usedSkillId)
                used[#used + 1] = usedSkillId
            end)

            hakenmann:useMobAbility(skillId, player)
            run(30)
        end

        it('can use Gnash three times in a row', function()
            useMove(1, xi.mobSkill.GNASH)
            assert(#used == 3, string.format('expected 3 moves, got %d', #used))
            for _, skillId in ipairs(used) do
                assert(skillId == xi.mobSkill.GNASH, 'every move should be Gnash')
            end
        end)

        it('counts a move once when it hits several players', function()
            local other = xi.test.world:spawnPlayer({ zone = xi.zone.HAZHALM_TESTING_GROUNDS, level = 75 })
            other:setPos(-518, -66, 159, 0)
            other:setUnkillable(true)
            player.actions:inviteToParty(other)
            other.actions:acceptPartyInvite()

            useMove(1, xi.mobSkill.SEISMIC_TAIL)
            assert(#used == 3, string.format('expected 3 moves, got %d', #used))
        end)

        it('can use Gnash once', function()
            useMove(100, xi.mobSkill.GNASH)
            assert(#used == 1, string.format('expected 1 move, got %d', #used))
        end)

        it('never repeats Vile Belch', function()
            useMove(1, xi.mobSkill.VILE_BELCH)
            assert(#used == 1, string.format('expected 1 move, got %d', #used))
        end)
    end)
end)
