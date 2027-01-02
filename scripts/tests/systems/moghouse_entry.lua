describe('Mog House entry', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.LOWER_JEUNO, job = xi.job.WAR, level = 75 })
        if player:isInEvent() then
            player.events:finish()
        end
    end)

    it('wears off damage over time and keeps other ailments', function()
        player:addStatusEffect(xi.effect.BIO, { power = 3, duration = 180, tick = 3, origin = player })
        player:addStatusEffect(xi.effect.PARALYSIS, { power = 20, duration = 180, origin = player })
        player:addStatusEffect(xi.effect.SLOW, { power = 1500, duration = 180, origin = player })
        player:addStatusEffect(xi.effect.PROTECT, { power = 50, duration = 1800, origin = player })

        player:gotoMogHouse(xi.zone.LOWER_JEUNO)

        assert(player:inMogHouse(), 'player not in the Mog House')
        player.assert.no:hasEffect(xi.effect.BIO)
        player.assert:hasEffect(xi.effect.PARALYSIS)
        player.assert:hasEffect(xi.effect.SLOW)
        player.assert:hasEffect(xi.effect.PROTECT)
    end)
end)
