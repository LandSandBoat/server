describe('Jailer of Justice', function()
    local altaieuMob = zones[xi.zone.ALTAIEU].mob

    ---@type CClientEntityPair
    local player
    local justice
    local paid

    local function waitTicks(count)
        for _ = 1, count do
            xi.test.world:tick()
        end
    end

    before_each(function()
        player = xi.test.world:spawnPlayer({ job = xi.job.WAR, level = 75 })
        player:gotoZone(xi.zone.ALTAIEU)
        player:setUnkillable(true)

        -- Whether each mob that died gave experience.
        paid = {}
        player:addListener('EXPERIENCE_POINTS', 'TEST_XZOMIT_EXP', function(_, mob, exp)
            paid[mob:getID()] = exp > 0
        end)

        justice = player.entities:get(altaieuMob.JAILER_OF_JUSTICE)
        SpawnMob(justice:getID())
        player.entities:moveTo(justice)
    end)

    after_each(function()
        justice:setMobAbilityEnabled(true)
        for mobId = justice:getID(), justice:getID() + 6 do
            DespawnMob(mobId)
        end

        waitTicks(15)
    end)

    it('has Qn\'xzomits that give experience, unlike those of Jailer of Love', function()
        for _, petId in ipairs({ altaieuMob.JAILER_OF_LOVE + 10, altaieuMob.JAILER_OF_JUSTICE + 1 }) do
            local pet = player.entities:get(petId)
            SpawnMob(petId)
            player.entities:moveTo(pet)
            pet.assert:isAlive()
            player:claimAndKillMob(pet)
        end

        assert(not paid[altaieuMob.JAILER_OF_LOVE + 10], 'the one of Jailer of Love gave experience')
        assert(paid[altaieuMob.JAILER_OF_JUSTICE + 1], 'the one of Jailer of Justice gave nothing')
    end)

    it('has Qn\'xzomits that give no experience when they die with it', function()
        justice:setMobAbilityEnabled(false)
        justice:addEnmity(player, 100, 100)
        waitTicks(3)

        local pets = {}
        for n = 1, 2 do
            justice:setLocalVar('petTimer', 0)
            waitTicks(20)
            pets[n] = player.entities:get(altaieuMob.JAILER_OF_JUSTICE + n)
            pets[n].assert:isAlive()
            pets[n]:updateClaim(player)
        end

        -- Rewards come a second after a death, so the first one is still owed when Jailer of Justice dies.
        pets[1]:setHP(0)
        waitTicks(2)
        justice:updateClaim(player)
        justice:setHP(0)
        waitTicks(20)

        pets[2].assert.no:isAlive()
        assert(paid[justice:getID()], 'Jailer of Justice gave nothing')
        assert(paid[pets[1]:getID()], 'the one that died first gave nothing')
        assert(not paid[pets[2]:getID()], 'the one that died with it gave experience')
    end)
end)
