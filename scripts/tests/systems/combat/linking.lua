local ID = zones[xi.zone.HAZHALM_TESTING_GROUNDS]

describe('Linking', function()
    ---@param seconds integer
    local function run(seconds)
        for _ = 1, seconds do
            xi.test.world:skipTime(1)
            xi.test.world:tick()
        end
    end

    ---@param bossId integer
    ---@param addId integer
    ---@return boolean
    local function bossLinks(bossId, addId)
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.HAZHALM_TESTING_GROUNDS, level = 75 })
        local boss   = GetMobByID(bossId)
        local add    = GetMobByID(addId)
        assert(boss and add, 'precondition: mobs should exist')

        player:setUnkillable(true)
        player:setPos(-519, -66, 162, 0)
        for _, mob in ipairs({ boss, add }) do
            mob:setSpawn(-519, -66, 158, 0)
            mob:spawn()
            mob:setMobMod(xi.mobMod.NO_AGGRO, 1)
        end

        -- Vampyr Jarl leaves these on his bats, and they make the bats run off
        add:removeListener('JARL_ROAM')
        add:removeListener('JARL_COMBAT_TICK')

        run(3)
        add:updateEnmity(player)
        run(6)

        assert(add:isEngaged(), 'precondition: the add should be fighting')

        return boss:isEngaged()
    end

    after_each(function()
        for _, mobId in ipairs({ ID.mob.VAMPYR_JARL, ID.mob.FREKE, ID.mob.UTGARTH_BATS[1], ID.mob.VAMPYR_BATS[1] }) do
            DespawnMob(mobId)
        end

        run(5)
    end)

    it('bats do not link Freke', function()
        assert(not bossLinks(ID.mob.FREKE, ID.mob.UTGARTH_BATS[1]), 'Freke should not link')
    end)

    it('bats do not link Vampyr Jarl', function()
        assert(not bossLinks(ID.mob.VAMPYR_JARL, ID.mob.UTGARTH_BATS[1]), 'Vampyr Jarl should not link')
    end)

    it('Vampyr Bats do not link Vampyr Jarl while he is hidden', function()
        assert(not bossLinks(ID.mob.VAMPYR_JARL, ID.mob.VAMPYR_BATS[1]), 'Vampyr Jarl should not link')
    end)
end)
