describe('Signet on the ferry', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.SHIP_BOUND_FOR_SELBINA, job = xi.job.WAR, level = 75 })
        player:setTP(1000)
    end)

    local function rest()
        player:addStatusEffect(xi.effect.HEALING, { tick = 10, origin = player })

        for _ = 1, 3 do
            xi.test.world:skipTime(10)
            xi.test.world:tickEntity(player)
        end
    end

    it('keeps TP while resting with Signet', function()
        player:addStatusEffect(xi.effect.SIGNET, { duration = 3600, origin = player })
        rest()

        assert(player:getTP() == 1000, string.format('Expected 1000 TP, got %d', player:getTP()))
    end)

    it('loses TP while resting without Signet', function()
        rest()

        assert(player:getTP() < 1000, string.format('Expected TP loss, got %d', player:getTP()))
    end)
end)
