describe('Wild Card', function()
    local player

    before_each(function()
        player = xi.test.world:spawnPlayer(
            {
                job   = xi.job.COR,
                level = 75,
            })
    end)

    it('locks the user until the roll animation ends', function()
        local finished = false
        player:addListener('ABILITY_STATE_EXIT', 'TEST_WILD_CARD', function()
            finished = true
        end)

        player.actions:useAbility(player, xi.jobAbility.WILD_CARD)
        xi.test.world:tick()

        xi.test.world:skipTime(2)
        assert(not finished, 'user should still be locked after 2 seconds')

        xi.test.world:skipTime(1)
        assert(finished, 'user should be free after 3 seconds')
    end)
end)
