-----------------------------------
-- Timing for the moves a mob uses.
-----------------------------------
local mobMoves = {}

-- Seconds the mob readies the move for, once it picks the move on its own.
function mobMoves.getReadySeconds(mob, moveId)
    local startedAt
    local readySeconds
    mob:addListener('WEAPONSKILL_STATE_ENTER', 'TEST_READY_START', function(_, skillId)
        if skillId == moveId then
            startedAt = xi.test.world:getSteadyTime()
        end
    end)

    mob:addListener('WEAPONSKILL_USE', 'TEST_READY_END', function(_, _, skill)
        if skill:getID() == moveId then
            readySeconds = readySeconds or xi.test.world:getSteadyTime() - startedAt
        end
    end)

    for _ = 1, 1000 do
        if readySeconds then
            break
        end

        mob:setTP(3000)
        xi.test.world:tick()
    end

    mob:removeListener('TEST_READY_START')
    mob:removeListener('TEST_READY_END')
    assert(readySeconds, 'precondition: it never used the move')

    return readySeconds
end

return mobMoves
