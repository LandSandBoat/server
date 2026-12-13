describe('Patrolling mobs', function()
    ---@type CTestEntity
    local mob

    local spellList
    local casts

    before_each(function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.CASTLE_OZTROJA })
        player:setGMHidden(true)

        mob = player.entities:get('Yagudo_Conductor')
        mob:respawn()
        player.entities:moveTo(mob)
        mob:delStatusEffect(xi.effect.MINNE)
        spellList = mob:getSpellListId()
        mob:setSpellList(xi.mobSpellList.DEFAULT_BUFF) -- Knights Minne

        casts = 0
        mob:addListener('MAGIC_START', 'TEST_PATROL_CAST', function()
            casts = casts + 1
        end)
    end)

    after_each(function()
        mob:removeListener('TEST_PATROL_CAST')
        mob:setSpellList(spellList)
        mob:pathThrough({}) -- Ends the patrol
    end)

    it('resume their patrol instead of casting buffs', function()
        local pos = mob:getPos()
        mob:pathThrough(
        {
            { x = pos.x + 1, y = pos.y, z = pos.z },
            { x = pos.x,     y = pos.y, z = pos.z },
        }, xi.path.flag.PATROL)

        -- Combat clears the path but keeps the patrol.
        mob:clearPath()
        assert(not mob:isFollowingPath(), 'the conductor is still walking')

        xi.test.world:skipTime(60)

        assert(casts == 0, 'the patrolling conductor started casting')
        assert(mob:isFollowingPath(), 'the conductor did not resume its patrol')
    end)

    it('cast buffs when they have no patrol', function()
        mob:clearPath()

        xi.test.world:skipTime(60)

        assert(casts > 0, 'the idle conductor did not cast')
    end)
end)
