describe('Physical and Magic Shield', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    before_each(function()
        player = xi.test.world:spawnPlayer(
        {
            zone  = xi.zone.WEST_RONFAURE,
            job   = xi.job.RDM,
            level = 99,
        })
        player:addSpell(xi.magic.spell.DISPEL)

        mob = player.entities:moveTo('Wild_Rabbit')
        mob:respawn()
        mob.assert:isAlive()
        local pos = player:getPos()
        mob:setMobMod(xi.mobMod.NO_MOVE, 1)
        mob:setPos(pos.x + 3, pos.y, pos.z)
        mob:clearPath()

        -- Dispel always lands, even through Magic Shield, so only the shield's own flags decide whether it is removed.
        stub('xi.combat.magicHitRate.calculateResistRate', 1)
    end)

    -- Other files share these rabbits.
    after_each(function()
        mob:setMobMod(xi.mobMod.NO_MOVE, 0)
        mob:delStatusEffect(xi.effect.PHYSICAL_SHIELD)
        mob:delStatusEffect(xi.effect.MAGIC_SHIELD)
    end)

    it('keeps the Physical Shield from Polar Bulwark through Dispel', function()
        mob:useMobAbility(xi.mobSkill.POLAR_BULWARK, mob, 0)
        xi.test.world:skipTime(5)
        mob.assert:hasEffect(xi.effect.PHYSICAL_SHIELD)

        player.actions:useSpell(mob, xi.magic.spell.DISPEL)
        xi.test.world:skipTime(10)

        mob.assert:hasEffect(xi.effect.PHYSICAL_SHIELD)
    end)

    it('keeps the Magic Shield from Pyric Bulwark through Dispel', function()
        mob:useMobAbility(xi.mobSkill.PYRIC_BULWARK, mob, 0)
        xi.test.world:skipTime(5)
        mob.assert:hasEffect(xi.effect.MAGIC_SHIELD)

        player.actions:useSpell(mob, xi.magic.spell.DISPEL)
        xi.test.world:skipTime(10)

        mob.assert:hasEffect(xi.effect.MAGIC_SHIELD)
    end)
end)
