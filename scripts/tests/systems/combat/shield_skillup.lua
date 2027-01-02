-----------------------------------
-- TEST: Shield skill rises only on a blocked hit
--
-- The 24 July 2012 update let parry and guard rise on hits that do not trigger
-- them. Shield was not part of it: retail captures show shield rises only on blocks.
-----------------------------------
describe('Shield skill-up', function()
    ---@type CClientEntityPair
    local player

    ---@type CTestEntity
    local mob

    before_each(function()
        player = xi.test.world:spawnPlayer({ zone = xi.zone.WEST_RONFAURE, job = xi.job.PLD, level = 75 })
        player:setSkillLevel(xi.skill.SHIELD, 0)
        -- Doubles the capped skill-up chance, so every roll succeeds.
        player:setMod(xi.mod.COMBAT_SKILLUP_RATE, 100)

        mob = player.entities:get('Forest_Hare')
        mob:respawn()
    end)

    it('does not rise on a hit that is not blocked', function()
        stub('xi.combat.physical.canBlock', true)
        stub('xi.combat.physical.calculateBlockRate', 0)

        assert(not xi.combat.physical.isBlocked(player, mob), 'setup: the hit should not be blocked')
        assert(player:getCharSkillLevel(xi.skill.SHIELD) == 0, 'Shield skill rose on a hit that was not blocked')
    end)

    it('rises on a blocked hit', function()
        stub('xi.combat.physical.canBlock', true)
        stub('xi.combat.physical.calculateBlockRate', 100)

        assert(xi.combat.physical.isBlocked(player, mob), 'setup: the hit should be blocked')
        assert(player:getCharSkillLevel(xi.skill.SHIELD) > 0, 'Shield skill did not rise on a blocked hit')
    end)
end)
