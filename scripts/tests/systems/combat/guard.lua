describe('Guard', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.THF, level = 75 })
        mob    = player.entities:moveTo('Wild_Rabbit')
        mob:respawn()
        mob:setUnkillable(true)
        player:setUnkillable(true)
    end)

    after_each(function()
        mob:despawn()
    end)

    describe('during a weapon skill', function()
        before_each(function()
            stub('xi.combat.physicalHitRate.getPhysicalHitRate', 1)
            stub('xi.combat.physical.isParried', false)
            stub('xi.combat.physical.isBlocked', false)
            stub('xi.combat.physical.calculateMeleePDIF', 2)
            player:changeJob(xi.job.WAR)
            player:setLevel(75)
            player:setSkillLevel(xi.skill.SWORD, 2000)
            player:addItem(xi.item.BRONZE_SWORD)
            player:equipItem(xi.item.BRONZE_SWORD, nil, xi.slot.MAIN)
            player.actions:engage(mob)
            xi.test.world:tickEntity(player)
        end)

        it('lowers the damage of a guarded hit', function()
            local guard = false
            stub('xi.combat.physical.isGuarded', function()
                return guard
            end)

            local ws = spy('xi.weaponskills.doPhysicalWeaponskill')

            for _, guardOn in ipairs({ false, true }) do
                guard = guardOn
                player:setTP(1000)
                player.actions:useWeaponskill(mob, xi.weaponskill.FLAT_BLADE)
                xi.test.world:tickEntity(player)
                xi.test.world:skipTime(5)
            end

            ws:called(2)

            local plain   = ws.calls[1].returned
            local guarded = ws.calls[2].returned
            assert(plain > 0, 'precondition: the unguarded Flat Blade should deal damage')
            assert(guarded < plain, string.format('guarded Flat Blade dealt %d, unguarded %d', guarded, plain))
        end)
    end)
end)
