-- Tactical Parry pays its TP once per parried auto-attack.
--
-- Original bug: the Lua parry check and the core melee path both paid it, doubling the TP.

describe('Tactical Parry', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.RUN, level = 99 })
        player:setUnkillable(true)

        mob = player.entities:moveTo('Wild_Rabbit')
        mob:respawn()
        mob:setMobAbilityEnabled(false)
        mob:setMod(xi.mod.ACC, 1000)
    end)

    after_each(function()
        mob:setMobAbilityEnabled(true)
        mob:setMod(xi.mod.ACC, 0)
        mob:despawn()
    end)

    it('pays its TP once per parry', function()
        local tpPerParry = player:getMod(xi.mod.TACTICAL_PARRY)
        assert(tpPerParry == 40, string.format('setup: expected Tactical Parry rank 3 (40 TP), got %d', tpPerParry))

        stub('xi.combat.physical.canParry', true)
        stub('xi.combat.physical.calculateParryRate', 100)
        local parryCheck = spy('xi.combat.physical.isParried')

        player:setTP(0)
        mob:addEnmity(player, 1, 1000)

        local parries = 0
        for _ = 1, 30 do
            xi.test.world:skipTime(1)
            xi.test.world:tick()

            parries = 0
            for _, call in ipairs(parryCheck.calls) do
                if call.returned then
                    parries = parries + 1
                end
            end

            if parries > 0 then
                break
            end
        end

        assert(parries > 0, 'the rabbit never swung at the player')
        assert(
            player:getTP() == parries * tpPerParry,
            string.format('expected %d TP from %d parries, got %d', parries * tpPerParry, parries, player:getTP())
        )
    end)
end)
