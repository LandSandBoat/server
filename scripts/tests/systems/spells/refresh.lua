describe('Refresh', function()
    ---@type CClientEntityPair
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer({ job = xi.job.RDM, level = 99 })
        player:addSpell(xi.magic.spell.REFRESH)
        player:addSpell(xi.magic.spell.REFRESH_II)
        player:setMP(player:getMaxMP())
    end)

    local function cast(spellId)
        player.actions:useSpell(player, spellId)
        xi.test.world:tickEntity(player) -- Start casting
        xi.test.world:skipTime(10)       -- Finish casting
        xi.test.world:skipTime(10)       -- Leave the casting state so the next cast is accepted
    end

    it('does not replace a higher tier', function()
        cast(xi.magic.spell.REFRESH_II)
        cast(xi.magic.spell.REFRESH)

        assert(player:getStatusEffect(xi.effect.REFRESH):getPower() == 6, 'Refresh replaced Refresh II')
    end)

    it('replaces a lower tier', function()
        cast(xi.magic.spell.REFRESH)
        cast(xi.magic.spell.REFRESH_II)

        assert(player:getStatusEffect(xi.effect.REFRESH):getPower() == 6, 'Refresh II did not replace Refresh')
    end)

    it('replaces a stronger effect of the same tier', function()
        player:setMod(xi.mod.ENHANCES_REFRESH, 10)
        cast(xi.magic.spell.REFRESH_II)
        player:setMod(xi.mod.ENHANCES_REFRESH, 0)
        player:resetRecasts()
        cast(xi.magic.spell.REFRESH_II)

        assert(player:getStatusEffect(xi.effect.REFRESH):getPower() == 6, 'Refresh II did not replace a stronger Refresh II')
    end)

    it('replaces a stronger juice', function()
        player:addItem(xi.item.BOTTLE_OF_AMRITA)
        local amrita = player:findItem(xi.item.BOTTLE_OF_AMRITA)
        assert(amrita)
        player.actions:useItem(player, amrita:getSlotID(), xi.inv.INVENTORY)
        xi.test.world:tickEntity(player)
        xi.test.world:skipTime(10)
        xi.test.world:skipTime(10)
        assert(player:getStatusEffect(xi.effect.REFRESH):getPower() == 5, 'Amrita did not give Refresh')

        cast(xi.magic.spell.REFRESH)

        assert(player:getStatusEffect(xi.effect.REFRESH):getPower() == 3, 'Refresh did not replace Amrita')
    end)

    it('replaces a stronger Battery Charge', function()
        player:changeJob(xi.job.BLU)
        player:setLevel(99)
        player:changesJob(xi.job.RDM)
        player:setsLevel(49)
        player:setSkillLevel(xi.skill.BLUE_MAGIC, 424)
        player:addSpell(xi.magic.spell.BATTERY_CHARGE)
        player:addSpell(xi.magic.spell.REFRESH)
        player.actions:setBlueSpells({ xi.magic.spell.BATTERY_CHARGE })
        player:resetRecasts() -- Setting a blue spell puts it on recast
        player:setMP(player:getMaxMP())

        player:setMod(xi.mod.ENHANCES_REFRESH, 2)
        cast(xi.magic.spell.BATTERY_CHARGE)
        assert(player:getStatusEffect(xi.effect.REFRESH):getPower() == 5, 'Battery Charge did not give Refresh')

        player:setMod(xi.mod.ENHANCES_REFRESH, 0)
        cast(xi.magic.spell.REFRESH)

        assert(player:getStatusEffect(xi.effect.REFRESH):getPower() == 3, 'Refresh did not replace Battery Charge')
    end)
end)
