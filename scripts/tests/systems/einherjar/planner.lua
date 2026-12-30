local ID = zones[xi.zone.HAZHALM_TESTING_GROUNDS]

describe('Einherjar mob HP', function()
    it('is higher when fewer families share the chamber', function()
        local chamberId = xi.einherjar.chamber.ROSSWEISSE
        local seen      = {}

        -- Chambers left open by other tests may hold the family
        for id in pairs(xi.einherjar.chambers) do
            xi.einherjar.unlockMobs(id)
        end

        for _ = 1, 2000 do
            local plan = xi.einherjar.makeChamberPlan(chamberId)
            assert(plan, 'precondition: the chamber should be planned')
            xi.einherjar.unlockMobs(chamberId)

            local batHP = plan.maxHP[ID.mob.HAZHALM_BAT[1]]
            if batHP then
                local isAlone = #plan.waves[1] == #ID.mob.HAZHALM_BAT
                assert(batHP == (isAlone and 22117 or 8517), string.format('%d HP with %d mobs in the chamber', batHP, #plan.waves[1]))
                seen[isAlone] = true
            end
        end

        assert(seen[true] and seen[false], 'precondition: the family should come up both alone and with another')
    end)

    it('is set when a planned mob spawns', function()
        local player = xi.test.world:spawnPlayer({ zone = xi.zone.HAZHALM_TESTING_GROUNDS, level = 75 })
        local maxHP  =
        {
            [ID.mob.BERSERKR_WAR[1]] = 17815,
            [ID.mob.HAFGYGR[1]]      = 46560,
            [ID.mob.NICKUR[1]]       = 13843,
            [ID.mob.ORMR[1]]         = 51104,
        }

        local wave = {}
        for mobId in pairs(maxHP) do
            table.insert(wave, mobId)
        end

        stub('xi.einherjar.makeChamberPlan', { boss = ID.mob.FREKE, waves = { wave }, waveCount = 1, maxHP = maxHP })
        assert(xi.einherjar.createNewChamber(xi.einherjar.chamber.ORTLINDE, player), 'precondition: the chamber should open')

        for mobId, hp in pairs(maxHP) do
            local mob = GetMobByID(mobId)
            assert(mob, 'precondition: the mob should exist')
            assert(mob:getMaxHP() == hp and mob:getHP() == hp, string.format('expected %s to have %d HP, got %d of %d', mob:getName(), hp, mob:getHP(), mob:getMaxHP()))
        end
    end)
end)
