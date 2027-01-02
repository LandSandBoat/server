describe('Bard song limit', function()
    ---@type CClientEntityPair
    local bard

    local function sing(effect)
        assert(bard:addBardSong(bard, effect, 10, 0, 120, bard:getID(), 0, 1), 'expected the song to land')
        xi.test.world:skipTime(1)
    end

    before_each(function()
        bard = xi.test.world:spawnPlayer({ zone = xi.zone.GM_HOME, job = xi.job.BRD, level = 75 })

        -- Without an instrument the limit is one song, so raise it to two.
        bard:setMod(xi.mod.MAXIMUM_SONGS_BONUS, 1)

        sing(xi.effect.MARCH)
        sing(xi.effect.BALLAD)
    end)

    it('keeps the older song when the newer one is recast', function()
        sing(xi.effect.BALLAD)

        bard.assert:hasEffect(xi.effect.MARCH)
        bard.assert:hasEffect(xi.effect.BALLAD)
    end)

    it('keeps the newer song when the older one is recast', function()
        sing(xi.effect.MARCH)

        bard.assert:hasEffect(xi.effect.MARCH)
        bard.assert:hasEffect(xi.effect.BALLAD)
    end)

    it('replaces the oldest song when a new kind goes over the limit', function()
        sing(xi.effect.MINUET)

        bard.assert.no:hasEffect(xi.effect.MARCH)
        bard.assert:hasEffect(xi.effect.BALLAD)
        bard.assert:hasEffect(xi.effect.MINUET)
    end)
end)
