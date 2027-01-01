describe('Knockback', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    before_each(function()
        player = xi.test.world:spawnPlayer({ level = 99, zone = xi.zone.BEAUCEDINE_GLACIER_S })
        mob    = player.entities:moveTo('Ruszor')
        mob:respawn()
    end)

    it('works', function()
        local s = stub('xi.combat.knockback.calculate')
        mob:useMobAbility(xi.mobSkill.AQUA_BLAST, player, 0)
        xi.test.world:skipTime(1)
        s:called(1)
        s:returnValue(xi.action.knockback.LEVEL5)
    end)

    it('can be reduced with appropriate gear', function()
        local s = stub('xi.combat.knockback.calculate')
        player:setMod(xi.mod.KNOCKBACK_REDUCTION, 2)
        mob:useMobAbility(xi.mobSkill.AQUA_BLAST, player, 0)
        xi.test.world:skipTime(1)
        s:called(1)
        s:returnValue(xi.action.knockback.LEVEL3)
    end)

    it('can be negated entirely', function()
        local s = stub('xi.combat.knockback.calculate')
        player:setMod(xi.mod.KNOCKBACK_REDUCTION, 8)
        mob:useMobAbility(xi.mobSkill.AQUA_BLAST, player, 0)
        xi.test.world:skipTime(1)
        s:called(1)
        s:returnValue(xi.action.knockback.NONE)
    end)

    it('works for blue magic cast by players', function()
        local s = stub('xi.combat.knockback.calculate')
        player:changeJob(xi.job.BLU)
        player:setLevel(99)
        player:addSpell(xi.magic.spell.HEAVY_STRIKE)
        player.actions:setBlueSpells({ xi.magic.spell.HEAVY_STRIKE })
        player:resetRecasts()
        stub('xi.combat.physicalHitRate.getPhysicalHitRate', 1)
        player.actions:useSpell(mob, xi.magic.spell.HEAVY_STRIKE)
        xi.test.world:skipTime(10)
        s:called()
        s:returnValue(xi.action.knockback.LEVEL4)
    end)

    it('is set on blue magic that knocks back on retail', function()
        local expected =
        {
            [xi.magic.spell.HYDRO_SHOT]   = xi.action.knockback.LEVEL1,
            [xi.magic.spell.TAIL_SLAP]    = xi.action.knockback.LEVEL3,
            [xi.magic.spell.SUDDEN_LUNGE] = xi.action.knockback.LEVEL4,
            [xi.magic.spell.TOURBILLION]  = xi.action.knockback.LEVEL7,
        }

        for spellId, knockback in pairs(expected) do
            local spell = GetSpell(spellId)
            assert(spell, string.format('Spell %d not found', spellId))
            local actual = spell:getKnockback()
            assert(actual == knockback, string.format('Spell %d: expected knockback %d, got %d', spellId, knockback, actual))
        end
    end)
end)
