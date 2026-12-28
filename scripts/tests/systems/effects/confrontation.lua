describe('Confrontation', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.SOUTHERN_SAN_DORIA })
    end)

    it('uses the new effect right after replacing an old one', function()
        player:addStatusEffect(xi.effect.CONFRONTATION, { power = 1, origin = player })
        assert(player:getConfrontationEffect() == 1, 'precondition: the first effect should be active')

        player:delStatusEffectSilent(xi.effect.CONFRONTATION)
        assert(player:getConfrontationEffect() == 0, 'a removed effect should not count')

        player:addStatusEffect(xi.effect.CONFRONTATION, { power = 2, origin = player })
        assert(player:getConfrontationEffect() == 2, 'the new effect should count')
    end)
end)
