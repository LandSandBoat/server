describe('Sublimation', function()
    ---@type CClientEntityPair
    local scholar

    before_each(function()
        scholar = xi.test.world:spawnPlayer({ zone = xi.zone.LOWER_JEUNO, job = xi.job.SCH, level = 75 })
        if scholar:isInEvent() then
            scholar.events:finish()
        end

        scholar.actions:useAbility(scholar, xi.jobAbility.SUBLIMATION)
        xi.test.world:tickEntity(scholar)
        scholar.assert:hasEffect(xi.effect.SUBLIMATION_ACTIVATED)
    end)

    it('keeps charging through a zone line', function()
        scholar:gotoZone(xi.zone.PORT_JEUNO)

        scholar.assert:hasEffect(xi.effect.SUBLIMATION_ACTIVATED)
    end)

    it('stops charging on entering the Mog House', function()
        scholar:gotoMogHouse(xi.zone.LOWER_JEUNO)

        assert(scholar:inMogHouse(), 'scholar not in the Mog House')
        scholar.assert.no:hasEffect(xi.effect.SUBLIMATION_ACTIVATED)
    end)
end)
